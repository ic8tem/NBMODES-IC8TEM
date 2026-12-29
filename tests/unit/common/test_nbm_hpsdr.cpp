// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): il motore HPSDR protocollo 1
// (Audio/NbmSdrHpsdr.cpp) contro una scheda finta su 127.0.0.1: il tono alla frequenza giusta, due ricevitori in fase, pacchetti
// persi e fuori posto, scheda che sparisce e torna, scheda in uso, scheda con un ingresso solo, protocollo 2.
//
// La prova che conta: queste schede sono anche trasmettitori. La scheda finta guarda OGNI pacchetto che riceve, con un controllo
// scritto qui e non quello del programma, e uno solo che possa mandare in trasmissione fa fallire tutto (cleanup).
//
// Solo 127.0.0.1: niente ricerca sulla rete vera, dove potrebbe esserci la radio di chi compila.
#include "Audio/NbmSdrHpsdr.hpp"
#include "Audio/NbmSdrInput.hpp"

#include <QElapsedTimer>
#include <QThread>
#include <QUdpSocket>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <cmath>
#include <complex>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

namespace nbm
{
  std::unique_ptr<IqBackend> makeHpsdrBackend ();
}

namespace
{
  double constexpr ToneHz = 28021000.0, TwoPi = 6.283185307179586, Phase = 1.0;

  class FakeBoard
  {
  public:
    // da decidere prima di start ()
    int id {6}, version {73};
    bool protocol2 {false}, redPitaya {false};
    std::atomic<bool> busy {false};
    std::atomic<int> dropEvery {0};               // un pacchetto su tanti non parte
    std::atomic<bool> dead {false}, swap {false}; // non risponde e non manda niente; ogni tanto due pacchetti scambiati

    // quello che ha visto (sotto mutex)
    std::mutex mutex;
    std::vector<std::string> transmits;           // pacchetti che potrebbero trasmettere: deve restare vuoto
    std::map<int, quint32> registers;             // ultimo valore di ogni registro
    int commands {0}, starts {0}, stops {0}, unknown {0};
    qint64 dropped {0};
    quint16 port {0};

    ~FakeBoard () {stop ();}
    bool start ()
    {
      std::atomic<bool> ready {false};
      thread_ = std::thread {[this, &ready] {loop (ready);}};
      while (!ready) std::this_thread::sleep_for (std::chrono::milliseconds (1));
      return port != 0;
    }
    void stop ()
    {
      quit_ = true;
      if (thread_.joinable ()) thread_.join ();
    }
    quint32 reg (int r)
    {
      std::lock_guard<std::mutex> l {mutex};
      return registers.count (r) ? registers[r] : 0xFFFFFFFF;
    }
    QString device () const {return QString {"127.0.0.1:%1"}.arg (port);}

  private:
    void bad (std::string const& why) {transmits.push_back (why);}

    void inspect (QByteArray const& d)
    {
      auto const * u = reinterpret_cast<unsigned char const *> (d.constData ());
      std::lock_guard<std::mutex> l {mutex};
      if (d.size () != 1032 || u[3] != 2) {++unknown; return;}
      ++commands;
      quint32 const sequence = quint32 (u[4]) << 24 | quint32 (u[5]) << 16 | quint32 (u[6]) << 8 | u[7];
      if (sequence && sequence != lastCommand_ + 1) ++unknown;
      lastCommand_ = sequence;
      for (int f : {8, 520})
        {
          if (u[f] != 0x7F || u[f + 1] != 0x7F || u[f + 2] != 0x7F) {bad ("senza sincronismo"); return;}
          int const c0 = u[f + 3];
          quint32 const v = quint32 (u[f + 4]) << 24 | quint32 (u[f + 5]) << 16 | quint32 (u[f + 6]) << 8 | u[f + 7];
          if (c0 & 1) bad ("MOX");
          int const r = c0 >> 1;
          registers[r] = v;
          // wiki «Protocol» di Hermes-Lite 2 e USB_protocol di openHPSDR, bit per bit
          if (r == 0x09 && (v & 0xFF000000)) bad ("pilotaggio");
          if (r == 0x09 && (v & 0x00080000)) bad ("finale acceso");
          if (r == 0x09 && (v & 0x00100000)) bad ("accordo");
          if (r == 0x0F && (v & 0x01000000)) bad ("manipolatore");
          if (r == 0x0A && (v & 0x00400000)) bad ("PureSignal");
          if (r == 0x00 && (v & 0x00FE0000)) bad ("uscite a collettore aperto");
          if (r > 0x0F) bad ("registro sconosciuto");
          for (int i = 8; i < 512; ++i) if (u[f + i]) {bad ("audio o I/Q da trasmettere"); break;}
        }
    }

    void loop (std::atomic<bool>& ready)
    {
      QUdpSocket s;
      s.bind (QHostAddress {QHostAddress::LocalHost}, 0);
      port = s.localPort ();
      ready = true;
      QHostAddress to, from;
      quint16 toPort = 0, fromPort = 0;
      bool running = false;
      quint32 sequence = 0;
      qint64 t = 0, sent = 0;
      QElapsedTimer clock;
      QByteArray held;
      while (!quit_)
        {
          while (s.hasPendingDatagrams ())
            {
              QByteArray d (int (s.pendingDatagramSize ()), '\0');
              if (s.readDatagram (d.data (), d.size (), &from, &fromPort) < 0) break;
              if (dead) {running = false; continue;}
              if (d.startsWith (QByteArray ("\xEF\xFE\x02", 3)))
                {
                  if (protocol2) continue;
                  QByteArray r (60, '\0');
                  r[0] = char (0xEF); r[1] = char (0xFE);
                  r[2] = busy || running ? 3 : 2;
                  r[4] = 0x1C; r[8] = 5;
                  r[9] = char (version);
                  r[10] = char (id);
                  if (redPitaya) {r[3] = 0; r[4] = 0x26; r[5] = 0x32;}
                  s.writeDatagram (r, from, fromPort);
                }
              else if (d.startsWith (QByteArray ("\xEF\xFE\x04", 3)) && d.size () == 64)
                {
                  std::lock_guard<std::mutex> l {mutex};
                  if (d.at (3) == 1)
                    {
                      ++starts;
                      running = true;
                      to = from;
                      toPort = fromPort;
                      sequence = 0;
                      sent = 0;
                      clock.start ();
                    }
                  else if (d.at (3) == 0) {++stops; running = false;}
                  else ++unknown;
                }
              else if (d.startsWith (QByteArray ("\xEF\xFE\x01", 3))) inspect (d);
              else if (protocol2 && d.size () == 60 && d.at (4) == 2)
                {
                  QByteArray r (60, '\0');
                  r[4] = 2;
                  s.writeDatagram (r, from, fromPort);
                }
              else ++unknown;
            }
          if (!running || dead) {std::this_thread::sleep_for (std::chrono::milliseconds (2)); continue;}
          quint32 const config = reg (0);
          int const receivers = int (config >> 3 & 15) + 1, rate = 48000 << (config >> 24 & 3);
          int const n = nbm::hpsdr::samplesPerPacket (receivers);
          for (; (sent + n) * 1000 <= clock.elapsed () * rate; sent += n, t += n, ++sequence)
            {
              auto const p = packet (receivers, rate, sequence, t);
              if (dropEvery && sequence % quint32 (dropEvery) == quint32 (dropEvery) - 1)
                {
                  std::lock_guard<std::mutex> l {mutex};
                  dropped += n;
                  continue;
                }
              if (swap && sequence % 50 == 20) {held = p; continue;}
              s.writeDatagram (p, to, toPort);
              if (!held.isEmpty ()) {s.writeDatagram (held, to, toPort); held.clear ();}
            }
          std::this_thread::sleep_for (std::chrono::milliseconds (2));
        }
    }

    // la portante a ToneHz come la danno le schede vere: sopra il centro gira al contrario. RX2 sfasato, e solo se sta sul secondo
    // convertitore; ampiezza a caso da un campione all'altro
    QByteArray packet (int receivers, int rate, quint32 sequence, qint64 t)
    {
      QByteArray d (1032, '\0');
      d[0] = char (0xEF); d[1] = char (0xFE); d[2] = 1; d[3] = 6;
      for (int i = 0; i < 4; ++i) d[4 + i] = char (sequence >> (24 - 8 * i));
      bool const second = receivers > 1 && reg (0x0E) == 0x04000000u && reg (3) == reg (2);
      double const hz = ToneHz - reg (2);
      for (int f = 0; f < 2; ++f)
        {
          int at = 8 + f * 512;
          for (int i = 0; i < 3; ++i) d[at + i] = 0x7F;
          d[at + 3] = 1;                                       // PTT della scheda: a noi non fa ne' caldo ne' freddo
          at += 8;
          for (int i = 0; i < 504 / (6 * receivers + 2); ++i, ++t)
            {
              double const level = 0.1 + 0.1 * double ((quint32 (t) * 2654435761u) >> 20) / 4096;
              double const turn = TwoPi * std::fmod (hz / rate * double (t), 1.0);
              for (int k = 0; k < receivers; ++k)
                {
                  auto const z = std::polar (k && !second ? 0.0 : level, -(turn + k * Phase));
                  for (double v : {z.real (), z.imag ()})
                    {
                      auto const w = qint32 (std::lround (v * 8388608));
                      d[at++] = char (w >> 16);
                      d[at++] = char (w >> 8);
                      d[at++] = char (w);
                    }
                }
              d[at++] = 0x55;                                  // microfono: da saltare
              d[at++] = 0x55;
            }
        }
      return d;
    }

    std::atomic<bool> quit_ {false};
    std::thread thread_;
    quint32 lastCommand_ {0xFFFFFFFF};
  };

  struct Engine
  {
    std::unique_ptr<nbm::IqBackend> motor {nbm::makeHpsdrBackend ()};
    nbm::IqControls controls;
    QStringList opened, warnings;
    QList<int> health;
    std::mutex mutex;
    std::vector<std::complex<float>> a, b;

    ~Engine () {motor->close ();}
    void open (FakeBoard const& board, QVariantMap config = {})
    {
      for (auto const& d : {std::make_pair ("device", QVariant {board.device ()}), std::make_pair ("rate", QVariant {96000}), std::make_pair ("centerHz", QVariant {28000000.0})})
        if (!config.contains (d.first)) config[d.first] = d.second;
      motor->onOpened = [this] (QString const& e) {opened << e;};
      motor->onControls = [this] (nbm::IqControls const& list) {controls = list;};
      motor->onWarning = [this] (QString const& w) {warnings << w;};
      motor->onHealth = [this] (int code, int) {health << code;};
      motor->onSamples = [this] (std::complex<float> const * x, int n) {
          std::lock_guard<std::mutex> l {mutex};
          a.insert (a.end (), x, x + n);
        };
      motor->onPair = [this] (std::complex<float> const * x, std::complex<float> const * y, int n) {
          std::lock_guard<std::mutex> l {mutex};
          a.insert (a.end (), x, x + n);
          b.insert (b.end (), y, y + n);
        };
      motor->open (config, nullptr);
    }
    void clear ()
    {
      std::lock_guard<std::mutex> l {mutex};
      a.clear ();
      b.clear ();
    }
    int got ()
    {
      std::lock_guard<std::mutex> l {mutex};
      return int (a.size ());
    }
    // frequenza del tono rispetto al centro
    double tone ()
    {
      std::lock_guard<std::mutex> l {mutex};
      std::complex<double> sum {0, 0};
      for (size_t i = 1; i < a.size (); ++i) sum += std::complex<double> {a[i]} * std::conj (std::complex<double> {a[i - 1]});
      return std::arg (sum) * motor->sampleRate () / TwoPi;
    }
    // campioni a zero, e quelli che non sono dove dovrebbero: il tono non deve saltare di fase dopo un buco
    void judge (size_t * holes, size_t * wrong)
    {
      std::lock_guard<std::mutex> l {mutex};
      double const step = TwoPi * (ToneHz - motor->centerHz ()) / motor->sampleRate ();
      std::complex<double> start {0, 0};
      *holes = *wrong = 0;
      for (size_t i = 0; i < a.size (); ++i)
        {
          std::complex<double> const x {a[i]};
          if (std::abs (x) == 0)
            {
              ++*holes;
              if (!b.empty () && std::abs (b[i]) > 0) ++*wrong;
              continue;
            }
          auto const turned = x * std::polar (1.0, -std::fmod (step * double (i), TwoPi)) / std::abs (x);
          if (start == std::complex<double> {}) start = turned;
          bool bad = std::abs (turned - start) > 1e-3;
          if (!b.empty ()) bad = bad || std::abs (std::complex<double> {b[i]} - x * std::polar (1.0, Phase)) > 1e-5;
          if (bad) ++*wrong;
        }
    }
  };
}

class TestNbmHpsdr : public QObject
{
  Q_OBJECT

  std::unique_ptr<FakeBoard> board_;

private Q_SLOTS:
  void init () {board_.reset (new FakeBoard);}

  // OGNI pacchetto mandato in ogni prova: nessuno che possa trasmettere, nessuno che la scheda non capisca
  void cleanup ()
  {
    board_->stop ();
    QVERIFY2 (board_->transmits.empty (), board_->transmits.empty () ? "" : board_->transmits.front ().c_str ());
    QCOMPARE (board_->unknown, 0);
  }

  // il controllo prima dell'invio si accorge di ogni bit pericoloso, e i pacchetti del programma li passa
  void gate ()
  {
    using namespace nbm::hpsdr;
    std::set<int> seen;
    for (int id : {0, 1, 2, 4, 5, 6, 10})
      for (bool dual : {false, true})
        {
          CommandWriter w;
          Settings s;
          s.board.id = id;
          s.dual = dual && s.board.adcs () > 1;
          s.level = 60;
          s.hz = 1e12;
          s.rate = 384000;
          for (int i = 0; i < 40; ++i)
            {
              auto const * p = i % 7 ? w.next (s) : w.tune (s);
              QVERIFY (receiveOnly (p));
              seen.insert (p[11] >> 1);
              seen.insert (p[523] >> 1);
              std::vector<char> hurt (p, p + PacketSize);
              for (int f : {8, 520})
                {
                  hurt[size_t (f + 3)] ^= 1;                   // MOX
                  QVERIFY (!receiveOnly (hurt.data ()));
                  hurt[size_t (f + 3)] ^= 1;
                  int const at = f + 8 + (i * 37) % 504;       // I/Q o audio da trasmettere
                  hurt[size_t (at)] = 1;
                  QVERIFY (!receiveOnly (hurt.data ()));
                  hurt[size_t (at)] = 0;
                }
              if (p[523] >> 1 == Drive)
                for (auto const& bit : {std::make_pair (524, 0x10), std::make_pair (525, 0x08), std::make_pair (525, 0x10)})
                  {
                    hurt[size_t (bit.first)] ^= char (bit.second);
                    QVERIFY (!receiveOnly (hurt.data ()));
                    hurt[size_t (bit.first)] ^= char (bit.second);
                  }
              QVERIFY (receiveOnly (hurt.data ()));
            }
        }
    QCOMPARE (seen, (std::set<int> {0, 1, 2, 3, 9, 10, 11, 14, 15}));
    board_->start ();
  }

  void address ()
  {
    using nbm::hpsdr::parseDevice;
    QVERIFY (parseDevice ("").ok && parseDevice ("").host.isNull ());
    QVERIFY (parseDevice ("C:\\sdr\\ExtIO.dll").ok && parseDevice ("C:\\sdr\\ExtIO.dll").host.isNull ());
    auto const a = parseDevice (" 192.168.1.20 ");
    QVERIFY (a.ok && a.host == QHostAddress {"192.168.1.20"} && a.port == 1024);
    QCOMPARE (int (parseDevice ("10.0.0.5:1025").port), 1025);
    for (auto wrong : {"10.1", "radio", "10.0.0.5:0", "10.0.0.5:x", "10.0.0.5:70000", "::1", "300.1.1.1"}) QVERIFY2 (!parseDevice (wrong).ok, wrong);
    board_->start ();
  }

  void tone_data ()
  {
    QTest::addColumn<int> ("id");
    QTest::addColumn<int> ("wanted");
    QTest::addColumn<int> ("rate");
    QTest::newRow ("Hermes-Lite 2, 48 k") << 6 << 48000 << 48000;
    QTest::newRow ("Hermes-Lite 2, 96 k") << 6 << 96000 << 96000;
    QTest::newRow ("ANAN-100, 192 k") << 1 << 150000 << 192000;
    QTest::newRow ("ANAN-200D, 384 k") << 5 << 2000000 << 384000;
    QTest::newRow ("Metis, 96 k") << 0 << 96000 << 96000;
  }

  void tone ()
  {
    QFETCH (int, id);
    QFETCH (int, wanted);
    QFETCH (int, rate);
    board_->id = id;
    QVERIFY (board_->start ());
    Engine e;
    e.open (*board_, {{"rate", wanted}});
    QTRY_COMPARE_WITH_TIMEOUT (e.opened.size (), 1, 5000);
    QVERIFY2 (e.opened[0].isEmpty (), qPrintable (e.opened[0]));
    QCOMPARE (e.motor->sampleRate (), double (rate));
    QCOMPARE (e.motor->channels (), 1);
    QTRY_VERIFY_WITH_TIMEOUT (e.got () > rate / 2, 10000);
    QVERIFY2 (std::abs (e.tone () - 21000) < 1, qPrintable (QString::number (e.tone ())));
    size_t holes, wrong;
    e.judge (&holes, &wrong);
    QCOMPARE (wrong, size_t (0));
    QCOMPARE (holes, size_t (0));

    // un'altra frequenza, e una che la scheda non ha
    QVERIFY (e.motor->setCenterHz (28010000.0));
    QTRY_COMPARE_WITH_TIMEOUT (board_->reg (2), 28010000u, 3000);
    QTest::qWait (300);
    e.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (e.got () > rate / 4, 10000);
    QVERIFY2 (std::abs (e.tone () - 11000) < 1, qPrintable (QString::number (e.tone ())));
    e.motor->setCenterHz (144.1e6);
    QTest::qWait (200);
    QCOMPARE (board_->reg (2), 28010000u);
    QCOMPARE (e.motor->centerHz (), 28010000.0);
    QCOMPARE (e.warnings.size (), 0);

    e.motor->close ();
    QTRY_VERIFY_WITH_TIMEOUT ([this] {std::lock_guard<std::mutex> l {board_->mutex}; return board_->stops > 0 && board_->starts == 1;} (), 5000);
  }

  void twoReceivers_data ()
  {
    QTest::addColumn<int> ("id");
    QTest::addColumn<bool> ("redPitaya");
    QTest::newRow ("ANAN-100D") << 4 << false;
    QTest::newRow ("ANAN-7000") << 10 << false;
    QTest::newRow ("Red Pitaya") << 1 << true;
  }

  // due ricevitori: ognuno sul suo convertitore, in fase, coi pacchetti persi uguali nei due canali e quelli scambiati al loro posto
  void twoReceivers ()
  {
    QFETCH (int, id);
    QFETCH (bool, redPitaya);
    board_->id = id;
    board_->redPitaya = redPitaya;
    board_->dropEvery = 37;
    board_->swap = true;
    QVERIFY (board_->start ());
    Engine e;
    e.open (*board_, {{"dualPol", true}});
    QTRY_COMPARE_WITH_TIMEOUT (e.opened.size (), 1, 5000);
    QVERIFY2 (e.opened[0].isEmpty (), qPrintable (e.opened[0]));
    QCOMPARE (e.motor->channels (), 2);
    QTRY_VERIFY_WITH_TIMEOUT (e.got () > 96000, 10000);
    {
      std::lock_guard<std::mutex> l {e.mutex};
      QCOMPARE (e.a.size (), e.b.size ());
    }
    size_t holes, wrong;
    e.judge (&holes, &wrong);
    QCOMPARE (wrong, size_t (0));
    // uno su 37 perso, e uno su 50 arrivato tardi: al suo posto c'e' gia' il silenzio
    double const expected = double (e.got ()) * (1 / 37. + 1 / 50.);
    QVERIFY2 (std::abs (double (holes) - expected) < expected / 5, qPrintable (QString {"%1 %2"}.arg (holes).arg (expected)));
    QCOMPARE (board_->reg (0x0E), 0x04000000u);
    QCOMPARE (board_->reg (0) & 0xFFu, 0x8Cu);         // duplex, due ricevitori, oscillatori in passo
  }

  void refusals_data ()
  {
    QTest::addColumn<int> ("id");
    QTest::addColumn<QString> ("what");
    QTest::addColumn<QString> ("words");
    QTest::newRow ("Hermes-Lite 2, due polarizzazioni") << 6 << "dual" << "only one antenna input";
    QTest::newRow ("ANAN-100, due polarizzazioni") << 1 << "dual" << "only one antenna input";
    QTest::newRow ("in uso") << 6 << "busy" << "already in use";
    QTest::newRow ("protocollo 2") << 6 << "p2" << "protocol 2";
    QTest::newRow ("spenta") << 6 << "dead" << "no HPSDR receiver answers at 127.0.0.1";
    QTest::newRow ("144 MHz") << 1 << "144" << "0 to 61.44 MHz";
    QTest::newRow ("50 MHz con la Lite") << 6 << "50" << "0 to 38.4 MHz";
    QTest::newRow ("indirizzo") << 6 << "address" << "cannot read";
  }

  void refusals ()
  {
    QFETCH (int, id);
    QFETCH (QString, what);
    QFETCH (QString, words);
    board_->id = id;
    board_->busy = what == "busy";
    board_->protocol2 = what == "p2";
    board_->dead = what == "dead";
    QVERIFY (board_->start ());
    QVariantMap c;
    if (what == "dual") c["dualPol"] = true;
    if (what == "144") c["centerHz"] = 144.1e6;
    if (what == "50") c["centerHz"] = 50.1e6;
    if (what == "address") c["device"] = "hermes";
    Engine e;
    e.open (*board_, c);
    QTRY_COMPARE_WITH_TIMEOUT (e.opened.size (), 1, 8000);
    QVERIFY2 (e.opened[0].contains (words), qPrintable (e.opened[0]));
    QCOMPARE (board_->starts, 0);
    QCOMPARE (board_->stops, 0);                 // a una scheda di un altro programma non si ferma niente
    QCOMPARE (board_->commands, 0);
  }

  void controls ()
  {
    QVERIFY (board_->start ());
    {
      Engine e;
      e.open (*board_);
      QTRY_COMPARE_WITH_TIMEOUT (e.controls.size (), 1, 5000);
      QCOMPARE (e.controls[0].id, QString {"gain"});
      QCOMPARE (e.controls[0].options.size (), 61);
      QCOMPARE (e.controls[0].options[e.controls[0].current], QString {"+20 dB"});
      QTRY_COMPARE (board_->reg (0x0A), 0x40u | 32);
      e.motor->setControl ("gain", 0);
      QTRY_COMPARE_WITH_TIMEOUT (board_->reg (0x0A), 0x40u, 3000);
      QTRY_COMPARE (e.controls[0].current, 0);
      QCOMPARE (board_->reg (0x09), 0x00040000u);      // antenna sempre in ricezione
    }
    QTRY_VERIFY_WITH_TIMEOUT ([this] {std::lock_guard<std::mutex> l {board_->mutex}; return board_->stops > 0;} (), 5000);
    FakeBoard anan;
    anan.id = 4;
    QVERIFY (anan.start ());
    {
      Engine e;
      e.open (anan, {{"dualPol", true}, {"controls", QVariantMap {{"att", "10 dB"}, {"gain", "+3 dB"}}}});
      QTRY_COMPARE_WITH_TIMEOUT (e.controls.size (), 1, 5000);
      QCOMPARE (e.controls[0].id, QString {"att"});
      QCOMPARE (e.controls[0].current, 10);
      QTRY_COMPARE (anan.reg (0x0A) & 0xFF, 0x2Au);
      QTRY_COMPARE (anan.reg (0x0B) >> 24, 0x2Au);     // lo stesso sui due ingressi
    }
    anan.stop ();
    QVERIFY (anan.transmits.empty ());
  }

  // la scheda sparisce e torna: lo si dice una volta, si riprova, e i campioni ripartono giusti. Se intanto l'ha presa un altro
  // programma non gliela si toglie
  // chiusa appena aperta, o mentre si apre: la scheda non resta a mandare campioni in rete
  void closedWhileOpening ()
  {
    QVERIFY (board_->start ());
    for (int i = 0; i < 12; ++i)
      {
        Engine e;
        e.open (*board_);
        QThread::msleep (ulong (i));
        e.motor->close ();
      }
    QTRY_VERIFY (board_->stops >= board_->starts);
  }

  void goesAndComesBack ()
  {
    QVERIFY (board_->start ());
    Engine e;
    e.open (*board_);
    QTRY_VERIFY_WITH_TIMEOUT (e.got () > 20000, 10000);
    board_->dead = true;
    QTRY_COMPARE_WITH_TIMEOUT (e.warnings.size (), 1, 6000);
    QVERIFY (e.warnings[0].contains ("no longer sends"));
    QCOMPARE (e.health, QList<int> {5});
    board_->busy = true;
    board_->dead = false;
    QTRY_COMPARE_WITH_TIMEOUT (e.warnings.size (), 2, 12000);
    QVERIFY (e.warnings[1].contains ("already in use"));
    QCOMPARE (board_->starts, 1);
    QCOMPARE (board_->stops, 0);
    board_->busy = false;
    QTRY_COMPARE_WITH_TIMEOUT (e.warnings.size (), 3, 15000);
    QCOMPARE (e.health, (QList<int> {5, 0}));
    QCOMPARE (board_->starts, 2);
    e.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (e.got () > 20000, 10000);
    QVERIFY (std::abs (e.tone () - 21000) < 2);
  }
};

QTEST_GUILESS_MAIN (TestNbmHpsdr)
#include "test_nbm_hpsdr.moc"
