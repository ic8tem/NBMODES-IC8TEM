// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, S4): client rtl_tcp, vedi NbmRtlTcp.hpp.
#include "Audio/NbmRtlTcp.hpp"
#include "lib/nbm_qt_thread_stack.hpp"   // IC8TEM-Claude (20/12, voce 551)

#include <QDateTime>
#include <QObject>
#include <QRegularExpression>
#include <QTcpSocket>
#include <QThread>
#include <QTimer>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace nbm
{
  namespace rtltcp
  {
    namespace
    {
      int constexpr ChunkBytes = 65536;      // si convertono al massimo 32768 coppie I/Q per volta

      quint32 be32 (char const * p)
      {
        auto const * u = reinterpret_cast<unsigned char const *> (p);
        return quint32 (u[0]) << 24 | quint32 (u[1]) << 16 | quint32 (u[2]) << 8 | quint32 (u[3]);
      }

      qint64 nowMs () {return QDateTime::currentMSecsSinceEpoch ();}
    }

    QByteArray command (unsigned char cmd, quint32 param)
    {
      QByteArray b (5, '\0');
      b[0] = char (cmd);
      b[1] = char (param >> 24 & 0xff);
      b[2] = char (param >> 16 & 0xff);
      b[3] = char (param >> 8 & 0xff);
      b[4] = char (param & 0xff);
      return b;
    }

    bool parseHeader (QByteArray const& h, quint32 * tuner, quint32 * gains)
    {
      if (h.size () < HeaderSize || !h.startsWith ("RTL0")) return false;
      if (tuner) *tuner = be32 (h.constData () + 4);
      if (gains) *gains = be32 (h.constData () + 8);
      return true;
    }

    QString tunerName (quint32 type)
    {
      switch (type)
        {
        case 1: return "E4000";
        case 2: return "FC0012";
        case 3: return "FC0013";
        case 4: return "FC2580";
        case 5: return "R820T";
        case 6: return "R828D";
        default: return QString {"sconosciuto (%1)"}.arg (type);
        }
    }

    quint32 legalRate (double r)
    {
      if (!(r > 0)) return 240000;
      if ((r > 225000 && r <= 300000) || (r > 900000 && r <= 3200000)) return quint32 (r);
      if (r <= 300000) return 240000;          // 5 x 48 kHz: la piu' leggera per i PC vecchi
      if (r <= 900000) return 960000;          // 20 x 48 kHz
      return 2400000;                          // oltre 2,4 MS/s molte chiavette perdono campioni
    }

    quint32 frequencyParam (double hz)
    {
      if (!(hz > 0)) return 0;
      if (hz >= 4294967295.0) return 4294967295u;
      return quint32 (std::llround (hz));
    }

    void u8ToIq (unsigned char const * p, int pairs, std::complex<float> * out)
    {
      float constexpr k = 1.f / 127.5f;
      for (int i = 0; i < pairs; ++i)
        out[i] = {(float (p[2 * i]) - 127.5f) * k, (float (p[2 * i + 1]) - 127.5f) * k};
    }

    qint64 bytesToDrop (qint64 available, quint32 rate, int maxMs)
    {
      qint64 const limit = qint64 (rate) * 2 * maxMs / 1000;
      if (available <= limit) return 0;
      // si tiene la meta' del limite, i dati piu' recenti
      return (available - limit / 2) & ~qint64 (1);
    }

    Options parseDevice (QString const& text)
    {
      Options o;
      auto t = text.trimmed ();
      for (auto const& prefix : {QStringLiteral ("rtl_tcp://"), QStringLiteral ("tcp://")})
        if (t.startsWith (prefix, Qt::CaseInsensitive)) t = t.mid (prefix.size ());
      if (t.isEmpty ()) return o;
      // percorso rimasto da un'altra sorgente (file WAV, DLL): si usa l'indirizzo predefinito
      if (t.contains ('\\') || t.contains ('/') || t.endsWith (".dll", Qt::CaseInsensitive)
          || t.endsWith (".wav", Qt::CaseInsensitive))
        {
          o.ignoredPath = true;
          return o;
        }
      auto fail = [&o] (QString const& token) {
          o.ok = false;
          o.error = QObject::tr ("rtl_tcp: cannot read «%1» (example: 127.0.0.1:1234 gain=30 ppm=0 agc=0 direct=0)").arg (token);
          return o;
        };
      bool haveAddress = false;
      for (auto const& token : t.split (QRegularExpression {"[\\s,;&?]+"}, Qt::SkipEmptyParts))
        {
          int const eq = token.indexOf ('=');
          if (eq >= 0)
            {
              auto const key = token.left (eq).toLower ();
              auto const val = token.mid (eq + 1).toLower ();
              bool ok = false;
              if (key == "gain")
                {
                  if (val == "auto") {o.gainTenths = -1; continue;}
                  double const db = val.toDouble (&ok);
                  if (!ok || db < 0 || db > 60) return fail (token);
                  o.gainTenths = int (std::lround (db * 10));
                }
              else if (key == "ppm")
                {
                  int const p = val.toInt (&ok);
                  if (!ok || p < -500 || p > 500) return fail (token);
                  o.ppm = p;
                }
              else if (key == "agc")
                {
                  if (val == "1" || val == "on" || val == "yes" || val == "true") o.agc = true;
                  else if (val == "0" || val == "off" || val == "no" || val == "false") o.agc = false;
                  else return fail (token);
                }
              else if (key == "direct")
                {
                  if (val == "0" || val == "off") o.direct = 0;
                  else if (val == "1" || val == "i") o.direct = 1;
                  else if (val == "2" || val == "q") o.direct = 2;
                  else return fail (token);
                }
              else
                return fail (token);
              continue;
            }
          if (haveAddress) return fail (token);
          haveAddress = true;
          QString host = token, port;
          if (token.startsWith ('['))                  // [::1]:1234
            {
              int const close = token.indexOf (']');
              if (close < 0) return fail (token);
              host = token.mid (1, close - 1);
              if (close + 1 < token.size ())
                {
                  if (token[close + 1] != ':') return fail (token);
                  port = token.mid (close + 2);
                }
            }
          else if (token.count (':') == 1)
            {
              int const c = token.indexOf (':');
              host = token.left (c);
              port = token.mid (c + 1);
            }
          if (host.isEmpty ()) return fail (token);
          o.host = host;
          if (!port.isNull ())
            {
              bool ok = false;
              uint const p = port.toUInt (&ok);
              if (!ok || p < 1 || p > 65535) return fail (token);
              o.port = quint16 (p);
            }
        }
      return o;
    }

    // IC8TEM-Claude (5/12, S4 etichetta): nome leggibile della sorgente con l'indirizzo del server
    QString sourceLabel (QString const& deviceText)
    {
      auto const name = QObject::tr ("RTL-SDR via network (rtl_tcp)");
      auto const o = parseDevice (deviceText);
      if (!o.ok) return name;
      auto const host = o.host.contains (':') ? '[' + o.host + ']' : o.host;   // IPv6 tra parentesi quadre
      return QString {"%1 %2:%3"}.arg (name, host).arg (o.port);
    }
  }

  using namespace rtltcp;

  void StreamReader::reset (quint32 rate)
  {
    rate_ = rate;
    haveHeader_ = false;
    odd_ = false;
    raw_.assign (size_t (ChunkBytes) + 1, 0);
    iq_.resize ((size_t (ChunkBytes) + 1) / 2);
  }

  qint64 StreamReader::read (QIODevice& dev, std::function<void (std::complex<float> const *, int)> const& sink,
                             std::function<void (QString const&)> const& log, qint64 nowMs)
  {
    if (raw_.empty ()) reset (rate_);
    qint64 consumed = 0;
    int off = 0;
    if (!haveHeader_)
      {
        if (dev.bytesAvailable () < HeaderSize) return 0;
        auto const h = dev.read (HeaderSize);
        consumed += h.size ();
        quint32 tuner = 0, gains = 0;
        haveHeader_ = true;
        if (parseHeader (h, &tuner, &gains))
          {
            tuner_ = tuner;
            if (log) log (QString {"rtl_tcp: chiavetta con sintonizzatore %1, %2 valori di guadagno"}.arg (tunerName (tuner)).arg (gains));
          }
        else
          {
            // server compatibile senza intestazione: i 12 byte (numero pari) sono gia' I/Q
            if (log) log ("rtl_tcp: intestazione RTL0 assente, si leggono subito gli I/Q");
            std::memcpy (raw_.data (), h.constData (), size_t (h.size ()));
            off = h.size ();
          }
      }
    qint64 avail = dev.bytesAvailable ();
    qint64 const drop = bytesToDrop (avail + off, rate_, MaxBacklogMs);
    if (drop > 0)
      {
        // il PC resta indietro: si scartano i dati piu' vecchi per non perdere l'orario. Numero pari di byte e
        // byte I in sospeso conservato: le coppie restano allineate
        off = 0;
        qint64 const skipped = dev.skip (std::min (drop, avail) & ~qint64 (1));
        if (skipped > 0)
          {
            consumed += skipped;
            avail -= skipped;
            if (skipped & 1)                       // non dovrebbe succedere: si rimette a posto la parita'
              {
                if (odd_) odd_ = false;
                else {odd_ = true; oddByte_ = 128;}
              }
            dropped_ += skipped;
            if (!droppedOnce_ || nowMs - lastDropLog_ >= 60000)     // al massimo una riga al minuto
              {
                droppedOnce_ = true;
                lastDropLog_ = nowMs;
                if (log) log (QString {"rtl_tcp: PC in ritardo, scartati in tutto %1 kB di I/Q"}.arg (dropped_ / 1024));
              }
          }
      }
    for (;;)
      {
        if (odd_) {raw_[size_t (off)] = oddByte_; ++off; odd_ = false;}
        qint64 n = 0;
        if (avail > 0)
          {
            n = dev.read (reinterpret_cast<char *> (raw_.data () + off), std::min<qint64> (avail, ChunkBytes - off));
            if (n < 0) n = 0;
            avail -= n;
            consumed += n;
          }
        int const total = off + int (n);
        int const pairs = total / 2;
        if (total & 1) {odd_ = true; oddByte_ = raw_[size_t (total - 1)];}
        off = 0;
        if (pairs > 0)
          {
            u8ToIq (raw_.data (), pairs, iq_.data ());
            if (sink) sink (iq_.data (), pairs);
          }
        if (n <= 0 || avail <= 0) break;
      }
    return consumed;
  }

  RtlTcpClient::~RtlTcpClient ()
  {
    stop ();
  }

  void RtlTcpClient::start (Options const& options, quint32 rate, double centerHz)
  {
    stop ();
    opt_ = options;
    rate_ = rate;
    center_ = centerHz;
    running_ = true;
    streaming_ = false;
    failures_ = 0;
    retryMs_ = 1000;
    reader_.reset (rate);
    thread_ = new QThread;
    thread_->setObjectName ("rtl_tcp");
    nbm::applySafeStack (thread_);   // IC8TEM-Claude (20/12, voce 551): pila sicura sul Mac (lib/nbm_qt_thread_stack.hpp), su Windows invariata
    ctx_ = new QObject;
    ctx_->moveToThread (thread_);
    thread_->start ();
    QMetaObject::invokeMethod (ctx_, [this] {setup ();}, Qt::QueuedConnection);
  }

  void RtlTcpClient::stop ()
  {
    if (!thread_) return;
    QMetaObject::invokeMethod (ctx_, [this] {
        running_ = false;
        connected_ = false;
        if (socket_) socket_->abort ();
        auto const kids = ctx_->children ();
        socket_ = nullptr;
        retry_ = nullptr;
        watch_ = nullptr;
        qDeleteAll (kids);
      }, Qt::BlockingQueuedConnection);
    thread_->quit ();
    thread_->wait ();
    delete ctx_;
    ctx_ = nullptr;
    delete thread_;
    thread_ = nullptr;
  }

  void RtlTcpClient::setCenterHz (double hz)
  {
    center_ = hz;
    if (!ctx_) return;
    QMetaObject::invokeMethod (ctx_, [this] {
        // niente frequenza 0 (sintonia della radio non ancora nota): rtl_tcp la rifiuterebbe
        if (socket_ && connected_ && center_ > 0) send (SetFrequency, frequencyParam (center_));
      }, Qt::QueuedConnection);
  }

  void RtlTcpClient::setup ()
  {
    socket_ = new QTcpSocket {ctx_};
    socket_->setReadBufferSize (qint64 (rate_) * 2);          // al massimo 1 s di dati nel buffer di Qt
    QObject::connect (socket_, &QTcpSocket::connected, ctx_, [this] {
        connected_ = true;
        ++connects_;
        streaming_ = false;
        reader_.reset (rate_);
        lastData_ = nowMs ();
        // dopo tentativi falliti (server occupato che accetta e non manda niente) si scrive solo ogni tanto
        bool const loud = failures_ == 0 || failures_ % 10 == 0;
        if (loud) log (QString {"rtl_tcp: connesso a %1:%2"}.arg (opt_.host).arg (opt_.port));
        sendInitial (loud);
      });
    QObject::connect (socket_, &QTcpSocket::readyRead, ctx_, [this] {readData ();});
    QObject::connect (socket_, &QTcpSocket::disconnected, ctx_, [this] {
        if (!connected_) return;
        connected_ = false;
        if (streaming_) log ("rtl_tcp: connessione chiusa dal server, riconnessione");
        else failure (QString {"rtl_tcp: %1:%2 ha chiuso la connessione senza mandare dati"}.arg (opt_.host).arg (opt_.port));
        scheduleReconnect ();
      });
    QObject::connect (socket_, &QTcpSocket::errorOccurred, ctx_, [this] (QAbstractSocket::SocketError) {
        if (connected_ || !running_) return;        // connessione gia' aperta: ci pensa disconnected
        failure (QString {"rtl_tcp: %1:%2 non risponde (%3)"}.arg (opt_.host).arg (opt_.port).arg (socket_->errorString ()));
        scheduleReconnect ();
      });
    retry_ = new QTimer {ctx_};
    retry_->setSingleShot (true);
    QObject::connect (retry_, &QTimer::timeout, ctx_, [this] {connectNow ();});
    watch_ = new QTimer {ctx_};
    watch_->setInterval (1000);
    QObject::connect (watch_, &QTimer::timeout, ctx_, [this] {tick ();});
    watch_->start ();
    connectNow ();
  }

  void RtlTcpClient::connectNow ()
  {
    if (!running_ || !socket_) return;
    socket_->abort ();
    connectStarted_ = nowMs ();
    socket_->connectToHost (opt_.host, opt_.port);
  }

  void RtlTcpClient::failure (QString const& line)
  {
    ++failures_;
    if (failures_ == 1 || failures_ % 10 == 0)
      log (QString {"%1, tentativo %2, riprovo tra %3 s"}.arg (line).arg (failures_).arg (retryMs_ / 1000));
  }

  void RtlTcpClient::scheduleReconnect ()
  {
    connected_ = false;
    if (!running_ || !retry_ || retry_->isActive ()) return;
    retry_->start (retryMs_);
    retryMs_ = std::min (retryMs_ * 2, RetryMaxMs);
  }

  void RtlTcpClient::send (unsigned char cmd, quint32 param)
  {
    if (socket_ && socket_->state () == QAbstractSocket::ConnectedState) socket_->write (command (cmd, param));
  }

  void RtlTcpClient::sendInitial (bool loud)
  {
    send (SetSampleRate, rate_);
    if (opt_.ppm) send (SetFreqCorrection, quint32 (qint32 (opt_.ppm)));
    if (opt_.direct) send (SetDirectSampling, quint32 (opt_.direct));
    send (SetGainMode, opt_.gainTenths >= 0 ? 1 : 0);
    if (opt_.gainTenths >= 0) send (SetGain, quint32 (opt_.gainTenths));
    send (SetAgcMode, opt_.agc ? 1 : 0);
    if (center_ > 0) send (SetFrequency, frequencyParam (center_));
    if (!loud) return;
    log (QString {"rtl_tcp: %1 S/s, centro %2 Hz, guadagno %3, correzione %4 ppm, AGC %5%6"}
         .arg (rate_).arg (qint64 (frequencyParam (center_)))
         .arg (opt_.gainTenths < 0 ? QString {"automatico"} : QString::number (opt_.gainTenths / 10.0, 'f', 1) + " dB")
         .arg (opt_.ppm).arg (opt_.agc ? "acceso" : "spento")
         .arg (opt_.direct ? QString {", campionamento diretto ramo %1"}.arg (opt_.direct == 1 ? 'I' : 'Q') : QString {}));
  }

  void RtlTcpClient::readData ()
  {
    if (!socket_) return;
    qint64 const now = nowMs ();
    // conta come «dati arrivati» solo l'I/Q consegnato, non la sola intestazione RTL0 (che il server manda
    // anche con la chiavetta bloccata)
    qint64 pairs = 0;
    reader_.read (*socket_, [this, &pairs] (std::complex<float> const * x, int n) {
        pairs += n;
        if (onSamples) onSamples (x, n);
      }, onLog, now);
    tuner_ = reader_.tuner ();
    dropped_ = reader_.dropped ();
    if (pairs <= 0) return;
    lastData_ = now;
    if (!streaming_)
      {
        // solo ora la connessione conta come riuscita: si azzerano tentativi e attesa
        streaming_ = true;
        if (failures_ > 0) log (QString {"rtl_tcp: dati in arrivo dopo %1 tentativi non riusciti"}.arg (failures_));
        failures_ = 0;
        retryMs_ = 1000;
      }
  }

  void RtlTcpClient::tick ()
  {
    if (!running_ || !socket_) return;
    qint64 const now = nowMs ();
    auto const state = socket_->state ();
    if ((state == QAbstractSocket::HostLookupState || state == QAbstractSocket::ConnectingState)
        && now - connectStarted_ > 5000)
      {
        failure (QString {"rtl_tcp: connessione a %1:%2 scaduta dopo 5 s"}.arg (opt_.host).arg (opt_.port));
        socket_->abort ();
        scheduleReconnect ();
      }
    else if (connected_ && now - lastData_ > StallMs)
      {
        connected_ = false;
        if (streaming_) log ("rtl_tcp: nessun dato da 10 s (chiavetta scollegata?), riconnessione");
        else failure ("rtl_tcp: collegato ma nessun dato in 10 s (server occupato da un altro programma?)");
        socket_->abort ();
        scheduleReconnect ();
      }
  }
}
