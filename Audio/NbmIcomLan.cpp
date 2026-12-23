// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM (voce 68): Icom LAN. Descrizione e riconoscimenti in NbmIcomLan.hpp.
// Il protocollo segue riga per riga MSHV-IC8TEM icomlan.cpp (IC8TEM); qui l'audio e' sempre a
// 48 kHz (niente conversione a 44,1 kHz) e passa per due code al posto degli agganci di MSHV.
#include "NbmIcomLan.hpp"
#include "lib/nbm_qt_thread_stack.hpp"   // IC8TEM-Claude (20/12, voce 551)

#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QHostInfo>
#include <QMetaObject>
#include <QMutexLocker>
#include <QRandomGenerator>
#include <QThread>
#include <QTimer>
#include <QUdpSocket>

#include <algorithm>

#include "moc_NbmIcomLan.cpp"

namespace
{
  int const timeoutMs = 10000;
  int const txBufferMs = 150;                 // ritardo TX chiesto alla radio
  int const frameBytes = 1920;                // 20 ms, 48 kHz mono S16LE
  int const maxAttempts = 3;
  size_t const rxQueueMax = 2 * 48000;        // 2 s non letti: si perde il piu' vecchio
  size_t const txQueueMax = 48000;            // al massimo 1 s in coda per la radio
  int const txPrimeSamples = 3 * 960;         // 60 ms prima di cominciare a mandare

  // tabella di offuscamento delle credenziali del protocollo Icom (caratteri 0x20..0x7e)
  unsigned char const passcodeTable[95] =
  {
    0x47,0x5d,0x4c,0x42,0x66,0x20,0x23,0x46,0x4e,0x57,0x45,0x3d,0x67,0x76,0x60,0x41,
    0x62,0x39,0x59,0x2d,0x68,0x7e,0x7c,0x65,0x7d,0x49,0x29,0x72,0x73,0x78,0x21,0x6e,
    0x5a,0x5e,0x4a,0x3e,0x71,0x2c,0x2a,0x54,0x3c,0x3a,0x63,0x4f,0x43,0x75,0x27,0x79,
    0x5b,0x35,0x70,0x48,0x6b,0x56,0x6f,0x34,0x32,0x6c,0x30,0x61,0x6d,0x7b,0x2f,0x4b,
    0x64,0x38,0x2b,0x2e,0x50,0x40,0x3f,0x55,0x33,0x37,0x25,0x77,0x24,0x26,0x74,0x6a,
    0x28,0x53,0x4d,0x69,0x22,0x5c,0x44,0x31,0x36,0x58,0x3b,0x7a,0x51,0x5f,0x52
  };

  inline void putLE16 (QByteArray & p, int o, quint16 v)
  {
    p[o] = char (v & 0xff);
    p[o + 1] = char ((v >> 8) & 0xff);
  }
  inline void putLE32 (QByteArray & p, int o, quint32 v)
  {
    for (int i = 0; i < 4; ++i) p[o + i] = char ((v >> (8 * i)) & 0xff);
  }
  inline void putBE16 (QByteArray & p, int o, quint16 v)
  {
    p[o] = char ((v >> 8) & 0xff);
    p[o + 1] = char (v & 0xff);
  }
  inline void putBE32 (QByteArray & p, int o, quint32 v)
  {
    for (int i = 0; i < 4; ++i) p[o + i] = char ((v >> (8 * (3 - i))) & 0xff);
  }
  inline quint8 b8 (QByteArray const& p, int o) {return quint8 (p.at (o));}
  inline quint16 le16 (QByteArray const& p, int o) {return quint16 (b8 (p, o) | (b8 (p, o + 1) << 8));}
  inline quint32 le32 (QByteArray const& p, int o)
  {
    return quint32 (b8 (p, o)) | (quint32 (b8 (p, o + 1)) << 8) | (quint32 (b8 (p, o + 2)) << 16) | (quint32 (b8 (p, o + 3)) << 24);
  }
  inline quint16 be16 (QByteArray const& p, int o) {return quint16 ((b8 (p, o) << 8) | b8 (p, o + 1));}
  inline quint32 be32 (QByteArray const& p, int o)
  {
    return (quint32 (b8 (p, o)) << 24) | (quint32 (b8 (p, o + 1)) << 16) | (quint32 (b8 (p, o + 2)) << 8) | quint32 (b8 (p, o + 3));
  }
  inline int distance (quint16 a, quint16 b) {return int (quint16 (a - b));}
  inline bool after (quint16 a, quint16 b)
  {
    int const d = distance (a, b);
    return d > 0 && d < 0x8000;
  }

  struct Shared
  {
    QMutex mutex;
    nbm::icomlan::Settings settings;
    std::atomic<bool> routed {false};
    std::function<QString (QString const&, QString const&)> load;
    std::function<bool (QString const&, QString const&, QString const&)> store;
    QMap<QString, QString> sessionSecrets;     // senza portachiavi: solo per questa sessione
  };
  Shared & shared ()
  {
    static Shared s;
    return s;
  }
}

namespace nbm
{
  namespace icomlan
  {
    bool credentialValid (QString const& s)
    {
      if (s.isEmpty () || s.size () > 16) return false;
      for (QChar const c : s)
        if (c.unicode () < 0x20 || c.unicode () > 0x7e) return false;
      return true;
    }

    QByteArray passcode (QString const& s)
    {
      QByteArray out (16, 0);
      for (int i = 0; i < s.size () && i < 16; ++i)
        {
          int c = int (s.at (i).unicode ()) + i;
          if (c > 126) c = 32 + c % 127;
          if (c < 32) c = 32;
          out[i] = char (passcodeTable[c - 32]);
        }
      return out;
    }

    QByteArray packet (int length, quint16 type, quint32 sender, quint32 receiver, quint16 seq)
    {
      QByteArray p (length, 0);
      putLE32 (p, 0, quint32 (length));
      putLE16 (p, 4, type);
      putLE16 (p, 6, seq);
      putBE32 (p, 8, sender);
      putBE32 (p, 12, receiver);
      return p;
    }

    QByteArray civFrame (int to, int from, QByteArray const& body)
    {
      QByteArray f;
      f.append (char (0xFE)).append (char (0xFE)).append (char (to)).append (char (from));
      f.append (body);
      f.append (char (0xFD));
      return f;
    }

    QByteArray bcdFrequency (quint64 hz, int bytes)
    {
      QByteArray out (bytes, 0);
      for (int i = 0; i < bytes; ++i)
        {
          int const lo = int (hz % 10);
          hz /= 10;
          int const hi = int (hz % 10);
          hz /= 10;
          out[i] = char ((hi << 4) | lo);
        }
      return out;
    }

    quint64 frequencyFromBcd (QByteArray const& data, int offset, int bytes)
    {
      quint64 f = 0;
      for (int i = offset + bytes - 1; i >= offset; --i)
        {
          if (i < 0 || i >= data.size ()) return 0;
          int const v = quint8 (data.at (i));
          int const hi = v >> 4, lo = v & 0x0f;
          if (hi > 9 || lo > 9) return 0;
          f = f * 100 + quint64 (hi * 10 + lo);
        }
      return f;
    }

    QString modelName (int civAddress)
    {
      switch (civAddress)
        {
        case 0x94: return "IC-7300";
        case 0xB6: return "IC-7300MK2";
        case 0xA4: return "IC-705";
        case 0xA2: return "IC-9700";
        case 0x98: return "IC-7610";
        case 0xAC: return "IC-905";
        case 0x8E: return "IC-7851";
        case 0x7A: return "IC-7850";
        case 0x96: return "IC-R8600";
        case 0xB0: return "IC-7760";
        default: return {};
        }
    }

    void splitHostPort (QString const& text, QString * host, int * port)
    {
      QString t = text.trimmed ();
      int p = defaultControlPort;
      if (t.startsWith ('['))                 // [IPv6]:porta
        {
          int const close = t.indexOf (']');
          if (close > 0)
            {
              if (t.mid (close + 1).startsWith (':')) p = t.mid (close + 2).toInt ();
              t = t.mid (1, close - 1);
            }
        }
      else if (t.count (':') == 1)
        {
          p = t.section (':', 1).toInt ();
          t = t.section (':', 0, 0);
        }
      if (p <= 0 || p > 65535) p = defaultControlPort;
      if (host) *host = t;
      if (port) *port = p;
    }

    void setSettings (Settings const& s)
    {
      QMutexLocker lock {&shared ().mutex};
      shared ().settings = s;
    }

    Settings settings ()
    {
      QMutexLocker lock {&shared ().mutex};
      return shared ().settings;
    }

    void setAudioRouted (bool on) {shared ().routed.store (on);}
    bool audioRouted () {return shared ().routed.load ();}

    void setSecretStore (std::function<QString (QString const&, QString const&)> load,
                         std::function<bool (QString const&, QString const&, QString const&)> store)
    {
      QMutexLocker lock {&shared ().mutex};
      shared ().load = std::move (load);
      shared ().store = std::move (store);
    }

    QString secretService () {return QStringLiteral ("NBMODES-IC8TEM/IcomLAN");}

    QString secretAccount (QString const& user, QString const& host)
    {
      return user.trimmed () + '@' + host.trimmed ();
    }

    QString loadPassword (QString const& user, QString const& host)
    {
      auto const account = secretAccount (user, host);
      std::function<QString (QString const&, QString const&)> load;
      {
        QMutexLocker lock {&shared ().mutex};
        if (shared ().sessionSecrets.contains (account)) return shared ().sessionSecrets.value (account);
        load = shared ().load;
      }
      return load ? load (secretService (), account) : QString {};
    }

    bool storePassword (QString const& user, QString const& host, QString const& password)
    {
      auto const account = secretAccount (user, host);
      std::function<bool (QString const&, QString const&, QString const&)> store;
      {
        QMutexLocker lock {&shared ().mutex};
        store = shared ().store;
        if (!store) shared ().sessionSecrets.insert (account, password);
        else shared ().sessionSecrets.remove (account);
      }
      if (store && store (secretService (), account, password)) return true;
      if (store)                               // portachiavi assente: almeno per la sessione
        {
          QMutexLocker lock {&shared ().mutex};
          shared ().sessionSecrets.insert (account, password);
        }
      return false;
    }
  }

  // ---------------------------------------------------------------- nucleo
  IcomLanCore::IcomLanCore (QObject * parent)
    : QObject {parent}
    , tick_ {new QTimer {this}}
    , txTick_ {new QTimer {this}}
    , retry_ {new QTimer {this}}
  {
    txTick_->setTimerType (Qt::PreciseTimer);
    retry_->setSingleShot (true);
    connect (tick_, &QTimer::timeout, this, &IcomLanCore::tick);
    connect (txTick_, &QTimer::timeout, this, &IcomLanCore::txTick);
    connect (retry_, &QTimer::timeout, this, &IcomLanCore::retryStart);
    clock_.start ();
  }

  IcomLanCore::~IcomLanCore ()
  {
    want_ = false;
    if (running_) closeAll (true);
  }

  int IcomLanCore::readRxAudio (qint16 * dest, int maxSamples)
  {
    QMutexLocker lock {&audioMutex_};
    int const n = int (std::min<size_t> (rxQueue_.size (), size_t (std::max (0, maxSamples))));
    std::copy (rxQueue_.begin (), rxQueue_.begin () + n, dest);
    rxQueue_.erase (rxQueue_.begin (), rxQueue_.begin () + n);
    return n;
  }

  void IcomLanCore::clearRxAudio ()
  {
    QMutexLocker lock {&audioMutex_};
    rxQueue_.clear ();
  }

  void IcomLanCore::writeTxAudio (qint16 const * src, int samples)
  {
    if (samples <= 0) return;
    QMutexLocker lock {&audioMutex_};
    txQueue_.insert (txQueue_.end (), src, src + samples);
    if (txQueue_.size () > txQueueMax) txQueue_.erase (txQueue_.begin (), txQueue_.end () - txQueueMax);
  }

  int IcomLanCore::txQueued () const
  {
    QMutexLocker lock {&audioMutex_};
    return int (txQueue_.size ());
  }

  void IcomLanCore::start (icomlan::Settings settings)
  {
    settings_ = settings;
    settings_.host = settings_.host.trimmed ();
    if (settings_.controlPort <= 0 || settings_.controlPort > 65533) settings_.controlPort = icomlan::defaultControlPort;
    if (settings_.civPort <= 0 || settings_.civPort > 65535) settings_.civPort = settings_.controlPort + 1;
    if (settings_.audioPort <= 0 || settings_.audioPort > 65535) settings_.audioPort = settings_.controlPort + 2;
    retry_->stop ();
    if (running_) closeAll (true);
    if (!icomlan::credentialValid (settings_.user) || !icomlan::credentialValid (settings_.password))
      {
        want_ = false;
        Q_EMIT status (tr ("Icom LAN: user and password must be 1-16 ASCII characters"), Disconnected);
        return;
      }
    want_ = true;
    attempts_ = 0;
    begin ();
  }

  void IcomLanCore::stop ()
  {
    want_ = false;
    retry_->stop ();
    if (running_) closeAll (true);
    Q_EMIT status (tr ("Icom LAN: disconnected"), Disconnected);
  }

  void IcomLanCore::retryStart ()
  {
    if (want_) begin ();
  }

  bool IcomLanCore::bindStream (int i, quint16 remotePort)
  {
    IcomLanStream & s = st_[i];
    s = IcomLanStream {};
    s.remotePort = remotePort;
    s.localId = QRandomGenerator::global ()->generate ();
    if (!s.localId) s.localId = 0x49433854;
    s.sock = new QUdpSocket {this};
    if (!s.sock->bind (QHostAddress {QHostAddress::AnyIPv4}, 0)) return false;
    if (0 == i) connect (s.sock, &QUdpSocket::readyRead, this, &IcomLanCore::readControl);
    else if (1 == i) connect (s.sock, &QUdpSocket::readyRead, this, &IcomLanCore::readCiv);
    else connect (s.sock, &QUdpSocket::readyRead, this, &IcomLanCore::readAudio);
    return true;
  }

  void IcomLanCore::begin ()
  {
    closeAll (false);
    addr_ = QHostAddress {};
    if (!addr_.setAddress (settings_.host))
      {
        auto const list = QHostInfo::fromName (settings_.host).addresses ();
        for (auto const& a : list)
          if (QAbstractSocket::IPv4Protocol == a.protocol ()) {addr_ = a; break;}
        if (addr_.isNull () && !list.isEmpty ()) addr_ = list.first ();
      }
    if (addr_.isNull ())
      {
        want_ = false;
        Q_EMIT status (tr ("Icom LAN: unknown address %1").arg (settings_.host), Disconnected);
        return;
      }
    innerSeq_ = serialSeq_ = audioSeq_ = 0;
    requestId_ = quint16 ((QRandomGenerator::global ()->generate () & 0xffff) | 1);
    authId_.clear ();
    radioId_.clear ();
    radioName_.clear ();
    radioCivAddr_ = 0;
    authenticated_ = requested_ = granted_ = civSeen_ = false;
    pendingRenew_.clear ();
    lastAuth_ = renewDue_ = lastRenewSent_ = lastSerialOpen_ = 0;
    connected_ = false;
    connectedFlag_.store (false);
    txKeyed_ = false;
    txKeyedFlag_.store (false);
    clearRxAudio ();
    bool const ok = bindStream (0, quint16 (settings_.controlPort))
      && bindStream (1, quint16 (settings_.civPort))
      && bindStream (2, quint16 (settings_.audioPort));
    if (!ok)
      {
        closeAll (false);
        want_ = false;
        Q_EMIT status (tr ("Icom LAN: cannot open UDP sockets"), Disconnected);
        return;
      }
    running_ = true;
    startedAt_ = now ();
    startStream (0);
    tick_->start (20);
    // IC8TEM-Claude (12/12, voce 397 C10, IC8TEM: "Timer inutili"): il timer preciso da 5 ms della TX girava anche in
    // ricezione (txTick torna subito senza PTT). Su Windows un timer preciso cosi' corto alza la risoluzione del
    // timer di tutto il sistema (piu' risvegli e consumo sui PC vecchi): ora gira solo col PTT (setTxKeyed)
    if (txKeyed_) txTick_->start (5);
    Q_EMIT status (tr ("Icom LAN: connecting to %1, ports %2/%3/%4")
                   .arg (settings_.host).arg (settings_.controlPort).arg (settings_.civPort).arg (settings_.audioPort)
                   + (attempts_ > 0 ? QString {" (%1)"}.arg (attempts_ + 1) : QString {}), Connecting);
  }

  void IcomLanCore::closeAll (bool polite)
  {
    if (polite)
      {
        if (st_[1].ready && st_[1].sock)
          {
            QByteArray p = icomlan::packet (22, icomlan::Idle, st_[1].localId, st_[1].remoteId, 0);
            p[16] = char (0xc0);
            p[17] = 1;
            putBE16 (p, 19, serialSeq_++);
            p[21] = 0;
            tracked (1, p);
          }
        if (st_[0].ready && st_[0].sock && !authId_.isEmpty ()) sendAuth (1);
        for (int i = 0; i < 3; ++i)
          if (st_[i].sock && st_[i].remoteId)
            raw (i, icomlan::packet (16, icomlan::Disconnect, st_[i].localId, st_[i].remoteId, 0));
      }
    tick_->stop ();
    txTick_->stop ();
    for (auto & s : st_)
      {
        if (s.sock)
          {
            s.sock->disconnect (this);
            s.sock->close ();
            s.sock->deleteLater ();
          }
        s = IcomLanStream {};
      }
    running_ = false;
    connected_ = false;
    connectedFlag_.store (false);
    txKeyed_ = false;
    txKeyedFlag_.store (false);
  }

  void IcomLanCore::fail (QString why, bool retry)
  {
    if (!running_) return;
    bool const wasConnected = connected_;
    closeAll (true);
    int const max = wasConnected ? maxAttempts + 2 : maxAttempts;
    if (wasConnected) attempts_ = 0;
    if (want_ && retry && attempts_ < max - 1)
      {
        ++attempts_;
        Q_EMIT status (tr ("Icom LAN: %1 - retrying").arg (why), Connecting);
        retry_->start (2000);
      }
    else
      {
        want_ = false;
        Q_EMIT status (tr ("Icom LAN: %1").arg (why), Disconnected);
      }
  }

  void IcomLanCore::startStream (int i)
  {
    IcomLanStream & s = st_[i];
    qint64 const t = now ();
    s.started = true;
    s.lastRx = s.lastHandshake = s.lastPing = s.lastIdle = t;
    handshake (i);
  }

  void IcomLanCore::handshake (int i)
  {
    IcomLanStream & s = st_[i];
    QByteArray const p = icomlan::packet (16, s.remoteId ? icomlan::AreYouReady : icomlan::AreYouThere,
                                          s.localId, s.remoteId, s.remoteId ? 1 : 0);
    raw (i, p);
    raw (i, p);
  }

  void IcomLanCore::raw (int i, QByteArray const& p)
  {
    if (st_[i].sock) st_[i].sock->writeDatagram (p, addr_, st_[i].remotePort);
  }

  void IcomLanCore::tracked (int i, QByteArray p)
  {
    IcomLanStream & s = st_[i];
    quint16 const seq = s.txSeq;
    s.txSeq = quint16 (seq + 1);
    putLE16 (p, 6, seq);
    if (s.replay.contains (seq)) s.replayOrder.removeAll (seq);
    s.replay.insert (seq, p);
    s.replayOrder.append (seq);
    while (s.replayOrder.size () > 256) s.replay.remove (s.replayOrder.takeFirst ());
    raw (i, p);
  }

  void IcomLanCore::readControl () {readSocket (0);}
  void IcomLanCore::readCiv () {readSocket (1);}
  void IcomLanCore::readAudio () {readSocket (2);}

  void IcomLanCore::readSocket (int i)
  {
    while (st_[i].sock && st_[i].sock->hasPendingDatagrams ())
      {
        QUdpSocket * sk = st_[i].sock;
        QByteArray d;
        d.resize (int (sk->pendingDatagramSize ()));
        QHostAddress from;
        quint16 port = 0;
        sk->readDatagram (d.data (), d.size (), &from, &port);
        if (!from.isEqual (addr_, QHostAddress::TolerantConversion)) continue;
        receive (i, d);
      }
  }

  void IcomLanCore::receive (int i, QByteArray const& p)
  {
    IcomLanStream & s = st_[i];
    if (!s.started || p.size () < 16 || p.size () > 4096) return;
    quint32 const len = le32 (p, 0);
    quint16 const type = le16 (p, 4);
    quint16 const seq = le16 (p, 6);
    quint32 const sender = be32 (p, 8);
    quint32 const receiver = be32 (p, 12);
    if (len != quint32 (p.size ())
        && !(icomlan::Ping == type && 21 == p.size () && 0 == len)
        && !(icomlan::Retransmit == type && 24 == len && p.size () >= 24 && 0 == (p.size () - 16) % 4)) return;
    if (receiver != s.localId || (s.remoteId && sender != s.remoteId)) return;
    if (!s.remoteId)
      {
        if (icomlan::IAmHere != type || 16 != p.size () || !sender) return;
        s.remoteId = sender;
        s.lastRx = now ();
        handshake (i);
        return;
      }
    s.lastRx = now ();
    if (!s.ready)
      {
        if (icomlan::AreYouReady == type && 16 == p.size ())
          {
            s.ready = true;
            if (0 == i)
              {
                QByteArray l = icomlan::packet (128, icomlan::Idle, s.localId, s.remoteId, 0);
                putBE32 (l, 16, 128 - 16);
                l[20] = 1;
                l[21] = 0;
                putBE16 (l, 22, nextInner ());
                putLE16 (l, 26, requestId_);
                l.replace (64, 16, icomlan::passcode (settings_.user));
                l.replace (80, 16, icomlan::passcode (settings_.password));
                l.replace (96, 7, QByteArray {"icom-pc"});
                tracked (0, l);
                Q_EMIT status (tr ("Icom LAN: %1 - login").arg (settings_.host), Connecting);
              }
            else if (1 == i)
              {
                openSerial ();
                mediaReady ();
              }
            else mediaReady ();
          }
        return;
      }
    if (icomlan::Ping == type && 21 == p.size ())
      {
        if (0 == b8 (p, 16))
          {
            QByteArray r = icomlan::packet (21, icomlan::Ping, s.localId, s.remoteId, seq);
            r[16] = 1;
            for (int k = 17; k < 21; ++k) r[k] = p.at (k);
            raw (i, r);
          }
        return;
      }
    if (icomlan::Disconnect == type)
      {
        fail (tr ("stream closed by the radio"));
        return;
      }
    if (icomlan::Retransmit == type)
      {
        QList<QPair<quint16, quint16>> ranges;
        if (16 == p.size ()) ranges.append (qMakePair (seq, seq));
        for (int at = 16; at + 4 <= p.size (); at += 4)
          {
            quint16 const a = le16 (p, at), b = le16 (p, at + 2);
            if (a || b) ranges.append (qMakePair (a, b));
          }
        int budget = 10;
        for (int r = 0; r < ranges.size () && budget > 0; ++r)
          {
            quint16 const a = ranges.at (r).first, b = ranges.at (r).second;
            int const cnt = distance (b, a);
            for (int n = 0; n <= cnt && budget-- > 0; ++n)
              {
                quint16 const q = quint16 (a + n);
                if (s.replay.contains (q)) raw (i, s.replay.value (q));
                else raw (i, icomlan::packet (16, icomlan::Idle, s.localId, s.remoteId, q));
              }
          }
        return;
      }
    if (icomlan::Idle != type) return;
    if (0 == i)
      {
        if (p.size () > 16) controlPayload (p);
        return;
      }
    if (!s.haveLast)
      {
        s.haveLast = true;
        s.lastDelivered = seq;
        deliver (i, p);
      }
    else if (after (seq, s.lastDelivered))
      {
        if (!s.reorder.contains (seq)) s.reorder.insert (seq, p);
        drain (i);
        if (!st_[i].sock) return;
        if (!s.reorder.isEmpty () && s.gapSince < 0) s.gapSince = now ();
        if (s.reorder.size () > 256) skipGap (i);
      }
  }

  void IcomLanCore::deliver (int i, QByteArray const& p)
  {
    if (p.size () <= 16) return;
    if (1 == i)
      {
        if (p.size () > 21 && 0xc1 == b8 (p, 16) && le16 (p, 17) == p.size () - 21)
          {
            civSeen_ = true;
            Q_EMIT civReceived (p.mid (21));
          }
      }
    else if (2 == i) audioPayload (p);
  }

  void IcomLanCore::drain (int i)
  {
    IcomLanStream & s = st_[i];
    quint16 next = quint16 (s.lastDelivered + 1);
    while (s.reorder.contains (next))
      {
        QByteArray const p = s.reorder.take (next);
        s.lastDelivered = next;
        deliver (i, p);
        if (!st_[i].sock) return;
        next = quint16 (next + 1);
      }
    if (s.reorder.isEmpty ()) s.gapSince = -1;
  }

  void IcomLanCore::skipGap (int i)
  {
    IcomLanStream & s = st_[i];
    if (s.reorder.isEmpty ()) return;
    int best = 0x10000;
    quint16 bseq = 0;
    for (auto it = s.reorder.constBegin (); it != s.reorder.constEnd (); ++it)
      {
        int const d = distance (it.key (), s.lastDelivered);
        if (d < best) {best = d; bseq = it.key ();}
      }
    s.lastDelivered = quint16 (bseq - 1);
    s.gapSince = -1;
    drain (i);
    if (st_[i].sock && !s.reorder.isEmpty ()) s.gapSince = now ();
  }

  quint16 IcomLanCore::nextInner ()
  {
    quint16 const v = innerSeq_;
    innerSeq_ = quint16 (innerSeq_ + 1);
    return v;
  }

  quint16 IcomLanCore::sendAuth (int kind)
  {
    IcomLanStream & s = st_[0];
    quint16 const seq = nextInner ();
    QByteArray p = icomlan::packet (64, icomlan::Idle, s.localId, s.remoteId, 0);
    putBE32 (p, 16, 64 - 16);
    p[20] = 1;
    p[21] = char (kind);
    putBE16 (p, 22, seq);                   // big-endian: altrimenti l'IC-7300MK2 rifiuta il rinnovo
    p.replace (26, 6, authId_.left (6));
    tracked (0, p);
    return seq;
  }

  void IcomLanCore::renew ()
  {
    quint16 const seq = sendAuth (5);
    pendingRenew_.insert (seq, now ());
    while (pendingRenew_.size () > 4) pendingRenew_.erase (pendingRenew_.begin ());
    lastRenewSent_ = now ();
  }

  void IcomLanCore::controlPayload (QByteArray const& p)
  {
    int const n = p.size ();
    qint64 const t = now ();
    if (96 == n && authId_.isEmpty ())
      {
        if (le16 (p, 26) != requestId_) return;
        if (be32 (p, 48) != 0)
          {
            fail (tr ("the radio rejected user or password"), false);
            return;
          }
        authId_ = p.mid (26, 6);
        sendAuth (2);
        renew ();
      }
    else if (64 == n && 2 == b8 (p, 20) && 5 == b8 (p, 21))
      {
        quint16 const seq = be16 (p, 22);
        if (!pendingRenew_.contains (seq)) return;
        quint32 const resp = le32 (p, 48);
        bool const initial = !authenticated_ && !granted_;
        bool const same = p.mid (26, 6) == authId_;
        if (!same && !(initial && 0xffffffff == resp)) return;
        if (resp && !(initial && 0xffffffff == resp))
          {
            fail (tr ("token renewal rejected"));
            return;
          }
        if (!same) authId_ = p.mid (26, 6);
        pendingRenew_.clear ();
        authenticated_ = true;
        lastAuth_ = t;
        renewDue_ = t + (initial ? 30000 : 60000);
        requestStreams ();
      }
    else if (n >= 168 && 0 == (n - 66) % 102 && radioId_.isEmpty ())
      {
        radioId_ = p.mid (66, 16);
        radioName_ = p.mid (82, 32);
        int const z = radioName_.indexOf ('\0');
        if (z >= 0) radioName_ = radioName_.left (z);
        radioCivAddr_ = b8 (p, 148);
        requestStreams ();
      }
    else if (144 == n)
      {
        if (!granted_ && requested_ && authenticated_ && 3 == b8 (p, 20) && 0 == b8 (p, 21)
            && !radioId_.isEmpty () && p.mid (32, 16) == radioId_ && 1 == b8 (p, 96))
          {
            granted_ = true;
            authId_ = p.mid (26, 6);
            Q_EMIT status (tr ("Icom LAN: %1 - opening CI-V and audio").arg (settings_.host), Connecting);
            startStream (1);
            startStream (2);
          }
        else if (connected_ && 3 == b8 (p, 20) && 0 == b8 (p, 21) && 0 == le32 (p, 96) && 0 == b8 (p, 100)
                 && 0 == le32 (p, 132) && p.mid (26, 6) == authId_ && p.mid (32, 16) == radioId_)
          {
            fail (tr ("the radio released the streams (another client?)"));
          }
      }
    else if (80 == n)
      {
        if (0xff == b8 (p, 48) && 0xff == b8 (p, 49) && 0xff == b8 (p, 50))
          {
            if (!granted_) fail (tr ("authentication failed"), false);
          }
        else if (0 == b8 (p, 48) && 0 == b8 (p, 49) && 0 == b8 (p, 50) && 1 == b8 (p, 64))
          {
            fail (tr ("the radio ended the session"));
          }
      }
  }

  void IcomLanCore::requestStreams ()
  {
    if (requested_ || !authenticated_ || radioId_.isEmpty ()) return;
    requested_ = true;
    IcomLanStream & s = st_[0];
    QByteArray p = icomlan::packet (144, icomlan::Idle, s.localId, s.remoteId, 0);
    putBE32 (p, 16, 144 - 16);
    p[20] = 1;
    p[21] = 3;
    putBE16 (p, 22, nextInner ());
    p.replace (26, 6, authId_.left (6));
    p.replace (32, 16, radioId_.left (16));
    QByteArray const name = radioName_.left (32);
    p.replace (64, name.size (), name);
    p.replace (96, 16, icomlan::passcode (settings_.user));
    p[112] = 1;                             // audio RX
    p[113] = 1;                             // audio TX
    p[114] = 4;                             // codec RX: LPCM 16 bit mono
    p[115] = 4;                             // codec TX
    putBE32 (p, 116, icomlan::sampleRate);
    putBE32 (p, 120, icomlan::sampleRate);
    putBE32 (p, 124, st_[1].sock ? st_[1].sock->localPort () : 0);
    putBE32 (p, 128, st_[2].sock ? st_[2].sock->localPort () : 0);
    putBE32 (p, 132, txBufferMs);
    p[136] = 1;
    tracked (0, p);
    Q_EMIT status (tr ("Icom LAN: %1 - radio %2").arg (settings_.host, QString::fromLatin1 (radioName_)), Connecting);
  }

  void IcomLanCore::openSerial ()
  {
    IcomLanStream & s = st_[1];
    if (!s.sock) return;
    lastSerialOpen_ = now ();
    QByteArray p = icomlan::packet (22, icomlan::Idle, s.localId, s.remoteId, 0);
    p[16] = char (0xc0);
    p[17] = 1;
    putBE16 (p, 19, serialSeq_++);
    p[21] = 5;
    tracked (1, p);
  }

  void IcomLanCore::mediaReady ()
  {
    if (connected_ || !st_[1].ready || !st_[2].ready) return;
    connected_ = true;
    connectedFlag_.store (true);
    attempts_ = 0;
    QString name = QString::fromLatin1 (radioName_);
    if (name.isEmpty ()) name = icomlan::modelName (radioCivAddr_);
    Q_EMIT radioInfo (name, radioCivAddr_);
    Q_EMIT status (name.isEmpty () ? tr ("Icom LAN: connected to %1").arg (settings_.host)
                   : tr ("Icom LAN: connected to %1 (%2)").arg (settings_.host, name), Connected);
  }

  void IcomLanCore::sendCiv (QByteArray civ)
  {
    if (!connected_ || !st_[1].ready || civ.isEmpty ()) return;
    IcomLanStream & s = st_[1];
    QByteArray p = icomlan::packet (21 + civ.size (), icomlan::Idle, s.localId, s.remoteId, 0);
    p[16] = char (0xc1);
    putLE16 (p, 17, quint16 (civ.size ()));
    putBE16 (p, 19, serialSeq_++);
    p.replace (21, civ.size (), civ);
    tracked (1, p);
  }

  void IcomLanCore::setTxKeyed (bool on)
  {
    if (on)
      {
        if (txKeyed_) return;
        {
          QMutexLocker lock {&audioMutex_};
          txQueue_.clear ();                // niente audio piu' vecchio della messa in trasmissione
        }
        txPrimed_ = false;
        txKeyed_ = true;
        txKeyedFlag_.store (true);
        if (running_) txTick_->start (5);   // voce 397 C10
        txStatFrames_ = txStatPeak_ = 0;
        txStatSince_ = txStatLast_ = now ();
        Q_EMIT txInfo (QString {"Icom LAN: PTT ON, audio stream "} + (st_[2].ready ? "ready" : "NOT ready"));
      }
    else
      {
        if (txKeyed_) txReport (true);
        txKeyed_ = false;
        txKeyedFlag_.store (false);
        txTick_->stop ();   // voce 397 C10
      }
  }

  void IcomLanCore::sendAudioFrame (QByteArray const& pcm)
  {
    IcomLanStream & s = st_[2];
    if (!s.ready) return;
    int at = 0;
    while (at < pcm.size ())
      {
        int n = pcm.size () - at;
        if (n > 1364) n = 1364;             // in rete: 1364 + 556 byte ogni 20 ms
        QByteArray p = icomlan::packet (24 + n, icomlan::Idle, s.localId, s.remoteId, 0);
        putBE16 (p, 16, 0x8000);
        putBE16 (p, 18, audioSeq_++);
        putBE16 (p, 22, quint16 (n));
        p.replace (24, n, pcm.mid (at, n));
        tracked (2, p);
        at += n;
      }
  }

  void IcomLanCore::txTick ()
  {
    if (!connected_ || !txKeyed_) return;
    qint64 const t = now ();
    if (!txPrimed_)
      {
        if (txQueued () < txPrimeSamples) return;
        txPrimed_ = true;
        txNext_ = t;
      }
    for (int n = 0; n < 2 && t >= txNext_; ++n)
      {
        QByteArray pcm (frameBytes, 0);
        {
          QMutexLocker lock {&audioMutex_};
          if (txQueue_.size () < size_t (icomlan::frameSamples)) break;
          for (int k = 0; k < icomlan::frameSamples; ++k)
            {
              qint16 const v = txQueue_[size_t (k)];
              putLE16 (pcm, 2 * k, quint16 (v));
              int const a = v < 0 ? -int (v) : int (v);
              if (a > txStatPeak_) txStatPeak_ = a;
            }
          txQueue_.erase (txQueue_.begin (), txQueue_.begin () + icomlan::frameSamples);
        }
        sendAudioFrame (pcm);
        ++txStatFrames_;
        txNext_ += 20;
      }
    if (t - txNext_ > 40) txNext_ = t + 20;
    if (t - txStatLast_ >= 3000) txReport (false);
  }

  void IcomLanCore::txReport (bool end)
  {
    qint64 const t = now ();
    double const sec = (t - txStatSince_) / 1000.0;
    QString s = QString {"Icom LAN audio TX%1: %2 frames of 20 ms in %3 s (expected %4), peak %5 %"}
      .arg (end ? " end" : "").arg (txStatFrames_).arg (sec, 0, 'f', 1).arg (int (sec * 50.0))
      .arg (txStatPeak_ * 100 / 32767);
    if (0 == txStatFrames_) s += " - no audio from the modulator";
    else if (txStatPeak_ < 300) s += " - audio almost silent";
    Q_EMIT txInfo (s);
    txStatLast_ = t;
  }

  void IcomLanCore::audioPayload (QByteArray const& p)
  {
    int const n = p.size ();
    if (n <= 24 || 0xc0 == b8 (p, 16) || 0xc1 == b8 (p, 16) || be16 (p, 22) != n - 24 || 0 != (n - 24) % 2) return;
    int const ns = (n - 24) / 2;
    QMutexLocker lock {&audioMutex_};
    for (int i = 0; i < ns; ++i) rxQueue_.push_back (qint16 (le16 (p, 24 + 2 * i)));
    if (rxQueue_.size () > rxQueueMax) rxQueue_.erase (rxQueue_.begin (), rxQueue_.end () - rxQueueMax / 2);
  }

  void IcomLanCore::tick ()
  {
    if (!running_) return;
    qint64 const t = now ();
    if (!connected_ && t - startedAt_ > timeoutMs + 5000)
      {
        if (!st_[0].ready) fail (tr ("no answer from the radio (address, port, Network Control ON?)"));
        else if (!granted_) fail (tr ("no stream grant (radio busy with another client?)"));
        else fail (tr ("CI-V/audio streams did not open"));
        return;
      }
    for (int i = 0; i < 3; ++i)
      {
        IcomLanStream & s = st_[i];
        if (!s.started || !s.sock) continue;
        if (t - s.lastRx >= timeoutMs)
          {
            if (!st_[0].ready) fail (tr ("no answer from the radio (address, port, Network Control ON?)"));
            else fail (tr ("the radio stopped answering"));
            return;
          }
        if (!s.ready)
          {
            if (t - s.lastHandshake >= 500)
              {
                s.lastHandshake = t;
                handshake (i);
              }
            continue;
          }
        if (t - s.lastPing >= 500)
          {
            s.lastPing = t;
            QByteArray p = icomlan::packet (21, icomlan::Ping, s.localId, s.remoteId, s.pingSeq++);
            p[16] = 0;
            putLE32 (p, 17, quint32 (t));
            raw (i, p);
          }
        if (i != 2 && t - s.lastIdle >= 100)
          {
            s.lastIdle = t;
            tracked (i, icomlan::packet (16, icomlan::Idle, s.localId, s.remoteId, 0));
          }
        if (s.gapSince >= 0 && t - s.gapSince >= 80)
          {
            if (t - s.gapSince >= 160) skipGap (i);
            else
              {
                int best = 0x10000;
                for (auto it = s.reorder.constBegin (); it != s.reorder.constEnd (); ++it)
                  best = std::min (best, distance (it.key (), s.lastDelivered));
                int const cnt = std::min (10, best - 1);
                for (int k = 1; k <= cnt; ++k)
                  raw (i, icomlan::packet (16, icomlan::Retransmit, s.localId, s.remoteId, quint16 (s.lastDelivered + k)));
              }
          }
      }
    if (authenticated_ && t - lastAuth_ >= 80000)
      {
        fail (tr ("session token expired"));
        return;
      }
    if (!authId_.isEmpty ()
        && (!pendingRenew_.isEmpty () ? t - lastRenewSent_ >= 3000 : (authenticated_ && t >= renewDue_)))
      renew ();
    if (st_[1].ready && !civSeen_ && t - lastSerialOpen_ >= 500) openSerial ();
  }

  // ---------------------------------------------------------------- sessione
  IcomLanSession & IcomLanSession::instance ()
  {
    static IcomLanSession * s = new IcomLanSession;   // mai distrutta: vedi il costruttore
    return *s;
  }

  IcomLanSession::IcomLanSession ()
    : thread_ {new QThread}
    , core_ {new IcomLanCore}
  {
    thread_->setObjectName ("IcomLAN");
    core_->moveToThread (thread_);
    connect (thread_, &QThread::finished, core_, &QObject::deleteLater);
    // nel thread del nucleo (DirectConnection): coda CI-V e stato
    connect (core_, &IcomLanCore::civReceived, core_, [this] (QByteArray civ) {
        QMutexLocker lock {&mutex_};
        civ_.push_back (civ);
        while (civ_.size () > 256) civ_.pop_front ();
        changed_.wakeAll ();
      }, Qt::DirectConnection);
    connect (core_, &IcomLanCore::status, core_, [this] (QString text, int state) {
        {
          QMutexLocker lock {&mutex_};
          status_ = text;
          state_.store (state);
          changed_.wakeAll ();
        }
        Q_EMIT stateChanged (state, text);
      }, Qt::DirectConnection);
    connect (core_, &IcomLanCore::radioInfo, core_, [this] (QString name, int civ) {
        {
          QMutexLocker lock {&mutex_};
          radioName_ = name;
          civAddress_.store (civ);
        }
        Q_EMIT radioDetected (name, civ);
      }, Qt::DirectConnection);
    connect (core_, &IcomLanCore::txInfo, this, &IcomLanSession::txInfo, Qt::DirectConnection);
    nbm::applySafeStack (thread_);   // IC8TEM-Claude (20/12, voce 551): pila sicura sul Mac (lib/nbm_qt_thread_stack.hpp), su Windows invariata
    thread_->start (QThread::TimeCriticalPriority);
    // IC8TEM-Claude (22/12, voce 650): aboutToQuit arriva ogni volta che finisce il ciclo degli eventi, anche al cambio di profilo
    // completo, che chiude e riapre la finestra nello stesso programma. Prima qui si fermava anche il thread e core_ spariva: il
    // profilo dopo con «Icom LAN» (e l'audio che leggeva ancora) usava un oggetto distrutto. Ora si chiude solo il collegamento;
    // il thread si ferma alla fine vera del programma, quando radio e audio non ci sono piu'
    if (auto * app = QCoreApplication::instance ())
      connect (app, &QCoreApplication::aboutToQuit, app, [this] {
          if (!thread_->isRunning ()) return;
          QMetaObject::invokeMethod (core_, [this] {core_->stop ();}, Qt::BlockingQueuedConnection);
        });
    qAddPostRoutine ([] {
        auto * thread = instance ().thread_;
        if (!thread->isRunning ()) return;
        thread->quit ();
        thread->wait (2000);
      });
  }

  IcomLanSession::~IcomLanSession ()
  {
  }

  void IcomLanSession::open (icomlan::Settings const& settings)
  {
    {
      QMutexLocker lock {&mutex_};
      civ_.clear ();
      radioName_.clear ();
      civAddress_.store (0);
      state_.store (IcomLanCore::Connecting);
      status_.clear ();
    }
    QMetaObject::invokeMethod (core_, [this, settings] {core_->start (settings);}, Qt::QueuedConnection);
  }

  void IcomLanSession::close ()
  {
    if (!thread_->isRunning ()) return;
    QMetaObject::invokeMethod (core_, [this] {core_->stop ();}, Qt::QueuedConnection);
  }

  void IcomLanSession::sendCiv (QByteArray const& civ)
  {
    QMetaObject::invokeMethod (core_, [this, civ] {core_->sendCiv (civ);}, Qt::QueuedConnection);
  }

  void IcomLanSession::setTxKeyed (bool on)
  {
    QMetaObject::invokeMethod (core_, [this, on] {core_->setTxKeyed (on);}, Qt::QueuedConnection);
  }

  QString IcomLanSession::statusText () const
  {
    QMutexLocker lock {&mutex_};
    return status_;
  }

  QString IcomLanSession::radioName () const
  {
    QMutexLocker lock {&mutex_};
    return radioName_;
  }

  int IcomLanSession::waitSettled (int timeoutMs)
  {
    QDeadlineTimer deadline {timeoutMs};
    QMutexLocker lock {&mutex_};
    while (IcomLanCore::Connecting == state_.load ())
      if (!changed_.wait (&mutex_, deadline)) break;
    return state_.load ();
  }

  void IcomLanSession::clearCiv ()
  {
    QMutexLocker lock {&mutex_};
    civ_.clear ();
  }

  bool IcomLanSession::waitCiv (QByteArray * frame, int timeoutMs)
  {
    QDeadlineTimer deadline {timeoutMs};
    QMutexLocker lock {&mutex_};
    while (civ_.empty ())
      if (!changed_.wait (&mutex_, deadline)) return false;
    if (frame) *frame = civ_.front ();
    civ_.pop_front ();
    return true;
  }
}
