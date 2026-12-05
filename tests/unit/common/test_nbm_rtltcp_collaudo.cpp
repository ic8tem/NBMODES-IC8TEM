// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (5/12, S4): collaudo automatico della sorgente rtl_tcp dall'inizio alla fine, senza chiavetta.
// Un finto rtl_tcp in tempo reale manda un periodo FT8 vero (samples/FT8/210703_133430.wav) come I/Q a 8 bit
// senza segno, con una portante forte a 110 kHz dal canale; il client vero (RtlTcpClient) lo riceve, IqChannel lo
// porta all'audio USB come fa la finestra principale, si scende a 12 kHz e il decoder vero di NBMODES
// (nbmodes-decoder, passato da CMake in NBM_DECODER) lo decodifica. Il risultato si confronta con le decodifiche
// del WAV originale. Scenari: 240 kS/s, 2,048 MS/s, server che chiude e client che si riconnette, PC lento
// (il programma resta fermo 3 s: arretrato smaltito o scartato, orario delle decodifiche come nel WAV).
#include "Audio/NbmRtlTcp.hpp"
#include "lib/nbm_iqchan.hpp"

#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QMutex>
#include <QMutexLocker>
#include <QPointer>
#include <QProcess>
#include <QMap>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <memory>
#include <thread>

// con ASan/TSan il collaudo in tempo reale non ha senso (GCC: __SANITIZE_*__, Clang: __has_feature)
#if defined (__SANITIZE_ADDRESS__) || defined (__SANITIZE_THREAD__)
#  define NBM_COLLAUDO_SANITIZER 1
#elif defined (__has_feature)
#  if __has_feature (address_sanitizer) || __has_feature (thread_sanitizer)
#    define NBM_COLLAUDO_SANITIZER 1
#  endif
#endif
#ifndef NBM_COLLAUDO_SANITIZER
#  define NBM_COLLAUDO_SANITIZER 0
#endif

using namespace nbm;

namespace
{
  double constexpr Pi = 3.14159265358979323846;
  int constexpr Fs12 = 12000;
  int constexpr Period12 = 15 * Fs12;            // 180000 campioni a 12 kHz
  double constexpr Dial = 14074000.0;
  double constexpr Center = Dial - 50000.0;      // come applyDial: centro 50 kHz sotto la sintonia

  void fft (std::vector<std::complex<double>>& a, bool inverse)
  {
    size_t const n = a.size ();
    for (size_t i = 1, j = 0; i < n; ++i)
      {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (a[i], a[j]);
      }
    for (size_t len = 2; len <= n; len <<= 1)
      {
        double const ang = 2 * Pi / double (len) * (inverse ? 1 : -1);
        std::complex<double> const wl {std::cos (ang), std::sin (ang)};
        for (size_t i = 0; i < n; i += len)
          {
            std::complex<double> w {1, 0};
            for (size_t k = 0; k < len / 2; ++k, w *= wl)
              {
                auto const u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v;
                a[i + k + len / 2] = u - v;
              }
          }
      }
    if (inverse) for (auto& v : a) v /= double (n);
  }

  bool readWav (QString const& path, std::vector<short>& out)
  {
    QFile f {path};
    if (!f.open (QIODevice::ReadOnly)) return false;
    auto const all = f.readAll ();
    int p = 12;
    while (p + 8 <= all.size ())
      {
        quint32 len;
        std::memcpy (&len, all.constData () + p + 4, 4);
        if (all.mid (p, 4) == "data")
          {
            int const n = int (std::min<qint64> (len, all.size () - p - 8) / 2);
            out.resize (size_t (n));
            std::memcpy (out.data (), all.constData () + p + 8, size_t (n) * 2);
            return n > 0;
          }
        p += 8 + int (len) + (len & 1);
      }
    return false;
  }

  bool writeWav (QString const& path, std::vector<short> const& s)
  {
    QFile f {path};
    if (!f.open (QIODevice::WriteOnly)) return false;
    auto le32 = [] (quint32 v) {return QByteArray (reinterpret_cast<char const *> (&v), 4);};
    auto le16 = [] (quint16 v) {return QByteArray (reinterpret_cast<char const *> (&v), 2);};
    quint32 const bytes = quint32 (s.size () * 2);
    QByteArray h = "RIFF" + le32 (36 + bytes) + "WAVEfmt " + le32 (16) + le16 (1) + le16 (1) + le32 (Fs12)
      + le32 (Fs12 * 2) + le16 (2) + le16 (16) + "data" + le32 (bytes);
    f.write (h);
    f.write (reinterpret_cast<char const *> (s.data ()), qint64 (bytes));
    return true;
  }

  // messaggi decodificati da nbmodes-decoder (testo dopo «~»)
  // decodifiche come messaggio -> DT (s); i doppioni si contano una volta sola
  QMap<QString, double> decode (QString const& wav, QString const& workDir, QString * raw = nullptr)
  {
    QProcess p;
    p.setWorkingDirectory (workDir);
    p.setProcessChannelMode (QProcess::MergedChannels);
    p.start (qEnvironmentVariable ("NBM_DECODER"), {"-8", "-d", "3", "-p", "15", "-a", workDir, "-t", workDir, wav});
    if (!p.waitForFinished (90000)) {p.kill (); return {};}
    auto const text = QString::fromLocal8Bit (p.readAll ());
    if (raw) *raw = text;
    QMap<QString, double> out;
    for (auto const& line : text.split ('\n'))
      {
        // "133430  16  0.3 2571 ~  MESSAGGIO": ora, SNR, DT, frequenza
        int const t = line.indexOf (" ~ ");
        if (t <= 0 || line.startsWith ('<')) continue;
        auto const f = line.left (t).simplified ().split (' ');
        bool ok = false;
        double const dt = f.size () >= 4 ? f[2].toDouble (&ok) : 0.0;
        if (ok) out.insert (line.mid (t + 3).simplified (), dt);
      }
    return out;
  }

  // finto rtl_tcp in tempo reale: rumore leggero prima e dopo, il periodo FT8 quando lo si chiede.
  // I campioni del tempo in cui nessun client e' collegato vanno persi, come con una chiavetta vera.
  class RealTimeRtlTcp : public QObject
  {
  public:
    RealTimeRtlTcp (quint32 rate, std::vector<std::complex<double>> const& xa12) : rate_ {rate}, xa_ {xa12}
    {
      QObject::connect (&server_, &QTcpServer::newConnection, this, [this] {
          while (auto * s = server_.nextPendingConnection ())
            {
              ++accepted;
              if (client_) client_->abort ();
              client_ = s;
              s->write (QByteArray::fromHex ("52544c30000000050000001d"));
              QObject::connect (s, &QTcpSocket::readyRead, this, [this, s] {received += s->readAll ();});
            }
        });
      timer_.setTimerType (Qt::PreciseTimer);
      timer_.setInterval (10);
      QObject::connect (&timer_, &QTimer::timeout, this, [this] {pace ();});
    }

    bool listen () {return server_.listen (QHostAddress::LocalHost);}
    quint16 port () const {return server_.serverPort ();}
    void start () {clock_.start (); timer_.start ();}
    void dropClient () {if (client_) client_->abort ();}
    qint64 sent () const {return sent_;}
    void startPeriod () {periodStart_ = sent_;}
    qint64 periodEnd () const {return periodStart_ < 0 ? -1 : periodStart_ + qint64 (15.0 * rate_);}
    qint64 periodEndSentMs () const {return endSentMs_;}
    bool hasCommand (int cmd, quint32 param) const
    {
      for (int i = 0; i + 5 <= received.size (); i += 5)
        if (received.mid (i, 5) == rtltcp::command (quint8 (cmd), param)) return true;
      return false;
    }

    QByteArray received;
    int accepted {0};

  private:
    void pace ()
    {
      qint64 const due = clock_.elapsed () * qint64 (rate_) / 1000;
      if (!client_ || client_->state () != QAbstractSocket::ConnectedState)
        {
          sent_ = due;                           // nessuno ascolta: i campioni si perdono
          return;
        }
      while (sent_ < due)
        {
          int const n = int (std::min<qint64> (due - sent_, rate_ / 50));
          QByteArray b (2 * n, '\0');
          fill (b, sent_, n);
          client_->write (b);
          sent_ += n;
          if (endSentMs_ < 0 && periodEnd () > 0 && sent_ >= periodEnd ()) endSentMs_ = QDateTime::currentMSecsSinceEpoch ();
        }
    }

    // I/Q: periodo FT8 (segnale analitico a 12 kHz interpolato) alla sintonia + portante forte + 1 LSB di rumore
    // Leggera anche sui PC vecchi a 2,048 MS/s: fase esatta a inizio blocco, poi rotazione per campione, e rumore
    // da un xorshift invece di QRandomGenerator; un generatore lento farebbe arrivare i dati a raffiche.
    void fill (QByteArray& b, qint64 k0, int n)
    {
      double const off = Dial - Center;
      double const carrier = -60000.0;
      double const t0 = double (k0) / rate_;
      auto sig = std::polar (1.0, 2 * Pi * std::fmod (off * t0, 1.0));
      auto car = std::polar (0.25, 2 * Pi * std::fmod (carrier * t0, 1.0));
      auto const sigStep = std::polar (1.0, 2 * Pi * off / rate_);
      auto const carStep = std::polar (1.0, 2 * Pi * carrier / rate_);
      auto noise = [this] {
          rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
          return double (rng_ & 0xffff) / 32768.0 - 1.0;              // uniforme in [-1, 1) LSB
        };
      for (int i = 0; i < n; ++i, sig *= sigStep, car *= carStep)
        {
          qint64 const k = k0 + i;
          std::complex<double> v {0, 0};
          if (periodStart_ >= 0 && k >= periodStart_)
            {
              double const pos = double (k - periodStart_) * Fs12 / rate_;
              size_t const j = size_t (pos);
              if (j + 1 < xa_.size ())
                {
                  double const fr = pos - double (j);
                  v = (xa_[j] * (1 - fr) + xa_[j + 1] * fr) * sig;
                }
            }
          v += car;
          double const re = 127.5 + 127.5 * v.real () + noise ();
          double const im = 127.5 + 127.5 * v.imag () + noise ();
          b[2 * i] = char (std::clamp (std::lround (re), 0L, 255L));
          b[2 * i + 1] = char (std::clamp (std::lround (im), 0L, 255L));
        }
    }

    QTcpServer server_;
    QPointer<QTcpSocket> client_;
    QTimer timer_;
    QElapsedTimer clock_;
    quint32 rate_;
    std::vector<std::complex<double>> const& xa_;
    qint64 sent_ {0};
    qint64 periodStart_ {-1};
    qint64 endSentMs_ {-1};
    quint32 rng_ {0x9e3779b9u};
  };

  struct Outcome
  {
    QMap<QString, double> got;
    double dtShift {0};          // DT medio rispetto al WAV: quanto arretrato c'era all'inizio del periodo
    int matched {0};
    int extra {0};
    qint64 dropped {0};
    qint64 lateMs {0};
    int connects {0};
    bool complete {false};
  };
}

class TestNbmRtlTcpCollaudo : public QObject
{
  Q_OBJECT

  QMap<QString, double> ref_;
  std::vector<std::complex<double>> xa_;          // periodo FT8 come segnale analitico a 12 kHz
  QTemporaryDir tmp_;

  Outcome run (quint32 rate, bool reconnect, int hiccupMs)
  {
    Outcome o;
    RealTimeRtlTcp server {rate, xa_};
    if (!server.listen ()) return o;
    server.start ();

    QMutex m;
    bool capturing = false;
    std::unique_ptr<IqChannel> ch;
    std::vector<short> out48;
    std::atomic<int> hiccup {0};
    RtlTcpClient client;
    client.onSamples = [&] (std::complex<float> const * x, int n) {
        int const h = hiccup.exchange (0);
        if (h > 0) std::this_thread::sleep_for (std::chrono::milliseconds (h));   // PC che si ferma
        QMutexLocker lock {&m};
        if (capturing && ch) ch->process (x, n, out48);
      };
    auto opt = rtltcp::parseDevice (QString {"127.0.0.1:%1 gain=29.7 ppm=1"}.arg (server.port ()));
    client.start (opt, rate, Center);
    if (!QTest::qWaitFor ([&] {return client.connected () && server.hasCommand (rtltcp::SetFrequency, quint32 (Center));}, 5000))
      return o;
    QTest::qWait (1000);                         // un secondo di solo rumore
    if (reconnect)
      {
        server.dropClient ();
        if (!QTest::qWaitFor ([&] {return server.accepted >= 2 && client.connected ();}, 8000)) return o;
        QTest::qWait (500);
      }
    if (hiccupMs > 0)
      {
        hiccup = hiccupMs;
        QTest::qWait (hiccupMs + 1500);          // il client si ferma, poi recupera (scarta o smaltisce l'arretrato)
      }
    {
      QMutexLocker lock {&m};
      ch.reset (new IqChannel {double (rate), Center, Dial});
      out48.clear ();
      capturing = true;
    }
    server.startPeriod ();
    auto const enough = [&] {QMutexLocker lock {&m}; return out48.size () >= size_t (4 * Period12);};
    bool const sentAll = QTest::qWaitFor ([&] {return server.periodEndSentMs () > 0;}, 20000);
    bool const gotAll = QTest::qWaitFor (enough, 5000);
    o.complete = sentAll && gotAll;          // tutto il periodo e' arrivato al canale
    o.lateMs = QDateTime::currentMSecsSinceEpoch () - server.periodEndSentMs ();
    std::vector<short> v12 (size_t (Period12), 0);
    {
      QMutexLocker lock {&m};
      capturing = false;
      for (size_t i = 0; i < v12.size () && 4 * i < out48.size (); ++i) v12[i] = out48[4 * i];   // 48 -> 12 kHz come pump()
    }
    o.dropped = client.droppedBytes ();
    o.connects = client.connects ();
    client.stop ();

    QString const dir = tmp_.filePath (QString {"r%1-%2-%3"}.arg (rate).arg (reconnect).arg (hiccupMs));
    QDir {}.mkpath (dir);
    QString const wav = QDir {dir}.filePath ("210703_133430.wav");
    writeWav (wav, v12);
    o.got = decode (wav, dir);
    double dtSum = 0;
    for (auto it = o.got.cbegin (); it != o.got.cend (); ++it)
      if (ref_.contains (it.key ())) {++o.matched; dtSum += it.value () - ref_.value (it.key ());}
      else ++o.extra;
    if (o.matched > 0) o.dtShift = dtSum / o.matched;
    qInfo ().noquote () << QString {"rtl_tcp %1 S/s%2%3: %4/%5 decodifiche come il WAV, %6 diverse, DT %7 s rispetto al WAV, "
                                    "scartati %8 kB, ritardo a fine periodo %9 ms, connessioni %10"}
      .arg (rate).arg (reconnect ? ", riconnessione" : "").arg (hiccupMs ? QString {", PC fermo %1 ms"}.arg (hiccupMs) : QString {})
      .arg (o.matched).arg (ref_.size ()).arg (o.extra).arg (o.dtShift, 0, 'f', 2).arg (o.dropped / 1024).arg (o.lateMs)
      .arg (o.connects);
    return o;
  }

  static QString list (QMap<QString, double> const& m) {return QStringList {m.keys ()}.join (" | ");}

  // con l'I/Q a 8 bit si accetta di perdere le 2 decodifiche piu' deboli, mai decodifiche inventate oltre 1.
  // Orario: il DT medio deve restare entro 0,3 s da quello del WAV (= arretrato all'inizio del periodo) e il periodo
  // deve finire di arrivare entro 1 s da quando il server l'ha finito di mandare (= arretrato che cresce)
  void checkDecodes (Outcome const& o)
  {
    QVERIFY (o.complete);
    QVERIFY2 (o.matched >= ref_.size () - 2, qPrintable (list (o.got)));
    QVERIFY2 (o.extra <= 1, qPrintable (list (o.got)));
    QVERIFY2 (std::abs (o.dtShift) < 0.3, qPrintable (QString::number (o.dtShift)));
  }

private slots:
  void initTestCase ()
  {
#if NBM_COLLAUDO_SANITIZER
    QSKIP ("collaudo in tempo reale: con i sanitizer il PC non tiene il passo");
#endif
    // senza NBM_DECODER (eseguibile lanciato a mano) si salta; se c'e' ma il file manca e' un errore del build
    auto const decoder = qEnvironmentVariable ("NBM_DECODER");
    if (decoder.isEmpty ()) QSKIP ("NBM_DECODER non impostato");
    QVERIFY2 (QFile::exists (decoder), qPrintable (decoder));
    QVERIFY (tmp_.isValid ());
    std::vector<short> s;
    QVERIFY (readWav (NBM_SAMPLE_FT8_WAV, s));
    QVERIFY (s.size () >= size_t (Period12));
    QDir {}.mkpath (tmp_.filePath ("ref"));
    QString raw;
    ref_ = decode (NBM_SAMPLE_FT8_WAV, tmp_.filePath ("ref"), &raw);
    QVERIFY2 (ref_.size () >= 15, qPrintable (raw));
    // segnale analitico (solo frequenze positive = USB) a 12 kHz, valore efficace 0,12 del fondo scala
    std::vector<std::complex<double>> a (size_t (1) << 18);
    for (size_t i = 0; i < size_t (Period12); ++i) a[i] = s[i];
    fft (a, false);
    for (size_t i = 1; i < a.size () / 2; ++i) a[i] *= 2.0;
    for (size_t i = a.size () / 2 + 1; i < a.size (); ++i) a[i] = 0;
    fft (a, true);
    a.resize (size_t (Period12));
    double p = 0;
    for (auto const& v : a) p += std::norm (v);
    double const k = 0.12 / std::sqrt (p / a.size ());
    for (auto& v : a) v *= k;
    xa_ = std::move (a);
  }

  void period240k ()
  {
    auto const o = run (240000, false, 0);
    QCOMPARE (o.dropped, qint64 (0));
    checkDecodes (o);
  }

  void period2048k ()
  {
    auto const o = run (2048000, false, 0);
    QCOMPARE (o.dropped, qint64 (0));
    checkDecodes (o);
  }

  void periodAfterReconnect ()
  {
    auto const o = run (240000, true, 0);
    QCOMPARE (o.connects, 2);
    checkDecodes (o);
  }

  // PC lento: 3 s fermo poco prima del periodo. Orario (DT, ritardo) e decodifiche devono tornare come senza fermo.
  // Se lo scarto scatta (dipende da quanto trattiene il sistema operativo: l'arretrato resta in gran parte nel
  // server e nel buffer TCP) le coppie I/Q devono restare allineate, altrimenti lo spettro si rovescia e non si
  // decodifica niente; lo scarto in se' e' provato in test_nbm_rtltcp (dropKeepsIqAlignment)
  void periodAfterSlowPcHiccup ()
  {
    auto const o = run (240000, false, 3000);
    checkDecodes (o);
  }
};

QTEST_GUILESS_MAIN (TestNbmRtlTcpCollaudo)
#include "test_nbm_rtltcp_collaudo.moc"
