// IC8TEM-Claude (24/12, voce 748): DX che interessa in FT4 mentre si e' in FT8 (regole in widgets/NbmFt4Alert.hpp)
#include <QtTest>

#include "widgets/NbmFt4Alert.hpp"

using namespace nbm::ft4alert;
namespace dx = nbm::dx;

class TestNbmFt4Alert final : public QObject
{
  Q_OBJECT

  static Dx make (QString const& call, int flags, qint64 at, QString const& spotter = {}, QString const& band = QStringLiteral ("20m"))
  {
    Dx d;
    d.call = call;
    d.band = band;
    d.flags = flags;
    d.atMs = at;
    d.spotter = spotter;
    d.dialHz = 14.080e6;
    return d;
  }

  Q_SLOT void whatInterests ()
  {
    QVERIFY (interesting (dx::NewDxcc));
    QVERIFY (interesting (dx::NewBand));
    QVERIFY (interesting (dx::Dxpedition));
    QVERIFY (interesting (dx::Wanted | dx::NewMode));
    QVERIFY (!interesting (dx::NewMode));
    QVERIFY (!interesting (0));
    Watch w;
    w.offer (make ("K1ABC", dx::NewMode, 1000), 1000);
    w.offer (make ("", dx::NewDxcc, 1000), 1000);
    w.offer (make ("K1ABC", dx::NewDxcc, 1000, {}, ""), 1000);
    QCOMPARE (w.waiting (), 0);
    QVERIFY (!w.pick (1000, false));
  }

  Q_SLOT void expires ()
  {
    Watch w;
    w.offer (make ("3Y0J", dx::NewDxcc, 0), 0);
    QVERIFY (w.pick (kDecodeMs, false));
    QVERIFY (w.pick (kDecodeMs + 1, true));     // col mouse sopra resta
    QVERIFY (!w.pick (kDecodeMs + 1, false));
    w.offer (make ("3Y0J", dx::NewDxcc, 0, "IK7XXX"), kClusterMs);
    QVERIFY (w.pick (kClusterMs, false));
    w.offer (make ("VP8X", dx::NewDxcc, 0, "IK7XXX"), kClusterMs + 1);   // spot gia' vecchio: neanche entra
    QCOMPARE (w.waiting (), 1);
    QVERIFY (!w.pick (kClusterMs + 1, false));
  }

  // la riga non deve cambiare DX sotto il mouse, ne' saltare fra due pari
  Q_SLOT void staysStill ()
  {
    Watch w;
    w.offer (make ("AA1A", dx::NewBand, 0), 0);
    QCOMPARE (w.pick (0, false)->call, QStringLiteral ("AA1A"));
    w.offer (make ("BB2B", dx::NewBand, 10), 10);
    QCOMPARE (w.pick (10, false)->call, QStringLiteral ("AA1A"));
    w.offer (make ("CC3C", dx::NewDxcc, 20), 20);
    QCOMPARE (w.pick (20, true)->call, QStringLiteral ("AA1A"));
    QCOMPARE (w.shown ()->call, QStringLiteral ("AA1A"));
    QCOMPARE (w.pick (20, false)->call, QStringLiteral ("CC3C"));
  }

  Q_SLOT void decodeBeatsSpot ()
  {
    Watch w;
    auto heard = make ("3Y0J", dx::NewDxcc, 1000);
    heard.audio = 1234;
    w.offer (heard, 1000);
    w.offer (make ("3Y0J", dx::NewDxcc, 2000, "IK7XXX"), 2000);
    QCOMPARE (w.pick (2000, false)->audio, 1234);
    QCOMPARE (w.waiting (), 1);
    Watch v;
    v.offer (make ("3Y0J", dx::NewDxcc, 2000, "IK7XXX"), 2000);
    v.offer (heard, 2000);
    QCOMPARE (v.pick (2000, false)->audio, 1234);
    // altra banda = altro avviso
    v.offer (make ("3Y0J", dx::NewDxcc, 2000, {}, "17m"), 2000);
    QCOMPARE (v.waiting (), 2);
  }

  Q_SLOT void quietAfterRightClick ()
  {
    Watch w;
    w.offer (make ("3Y0J", dx::NewDxcc, 0), 0);
    w.quiet (w.pick (0, false)->key (), 0);
    QVERIFY (!w.shown ());
    w.offer (make ("3Y0J", dx::NewDxcc, 1000), 1000);
    QCOMPARE (w.waiting (), 0);
    w.offer (make ("3Y0J", dx::NewDxcc, kQuietMs), kQuietMs);
    QCOMPARE (w.waiting (), 1);
  }

  Q_SLOT void leavesOnceWorked ()
  {
    Watch w;
    w.offer (make ("3Y0J", dx::NewDxcc, 0), 0);
    w.pick (0, false);
    w.setFlags ("3Y0J|20m", dx::NewMode);
    QVERIFY (!w.shown ());
    QCOMPARE (w.waiting (), 0);
  }

  Q_SLOT void cap ()
  {
    Watch w;
    w.offer (make ("PRIMO", dx::Wanted, 0), 0);
    w.pick (0, false);
    for (int i = 0; i < 200; ++i) w.offer (make (QStringLiteral ("X%1").arg (i), i == 7 ? int (dx::NewDxcc) : int (dx::NewBand), i), i);
    QCOMPARE (w.waiting (), kMax);
    QCOMPARE (w.shown ()->call, QStringLiteral ("PRIMO"));
    QCOMPARE (w.pick (200, false)->call, QStringLiteral ("X7"));
  }

  Q_SLOT void clusterFrequency ()
  {
    QList<double> const dials {7.0475e6, 14.080e6, 50.318e6};
    double dial;
    int audio;
    splitRf (14.0812e6, dials, dial, audio);
    QCOMPARE (dial, 14.080e6);
    QCOMPARE (audio, 1200);
    splitRf (14.080e6, dials, dial, audio);        // spot sulla dial: nota sconosciuta
    QCOMPARE (dial, 14.080e6);
    QCOMPARE (audio, 0);
    splitRf (14.0801e6, dials, dial, audio);
    QCOMPARE (dial, 14.080e6);
    QCOMPARE (audio, 0);
    splitRf (14.095e6, dials, dial, audio);        // fuori dalle frequenze di lavoro
    QCOMPARE (dial, 14.095e6);
    QCOMPARE (audio, 0);
  }

  // voce 766: il DX resta udibile anche fuori dalle frequenze di lavoro
  Q_SLOT void spotOutsideList ()
  {
    QList<double> const dials {14.074e6, 14.090e6};
    struct Row {double rf, now, dial; int audio;};
    for (auto const& r : {Row {14.0753e6, 7.074e6, 14.074e6, 1300},     // in lista
                          Row {14.0740e6, 7.074e6, 14.074e6, 0},        // solo la dial: nota com'era
                          Row {14.0741e6, 7.074e6, 14.074e6, 0},
                          Row {14.0950e6, 7.074e6, 14.095e6, 0},        // kHz tondo: dial annunciata
                          Row {14.0950e6, 14.0935e6, 14.095e6, 0},
                          Row {14.0952e6, 7.074e6, 14.094e6, 1200},
                          Row {14.0953e6, 7.074e6, 14.095e6, 300},
                          Row {14.0955e6, 7.074e6, 14.095e6, 500},
                          Row {14.0959e6, 7.074e6, 14.095e6, 900},
                          Row {14.0952e6, 14.0935e6, 14.0935e6, 1700},  // gia' in banda audio: ferma
                          Row {14.0952e6, 14.0951e6, 14.094e6, 1200},   // troppo in basso
                          Row {14.0952e6, 14.0920e6, 14.094e6, 1200}})  // troppo in alto
      {
        double dial = 0;
        int audio = -1;
        spotDial (r.rf, dials, r.now, dial, audio);
        QCOMPARE (dial, r.dial);
        QCOMPARE (audio, r.audio);
      }
  }

  Q_SLOT void onlyInPlainFt8 ()
  {
    Place p;
    p.mode = "FT8";
    QVERIFY (canShow (p));
    for (char const * m : {"FT4", "Q65", "MSK144", "JTTY"}) {auto q = p; q.mode = m; QVERIFY (!canShow (q));}
    {auto q = p; q.foxHound = true; QVERIFY (!canShow (q));}
    {auto q = p; q.listenOnly = true; QVERIFY (!canShow (q));}
    {auto q = p; q.satellite = true; QVERIFY (!canShow (q));}
    {auto q = p; q.on = false; QVERIFY (!canShow (q));}
  }

  // voce 765: spot preso dal cluster, dal POTA o dal Telnet
  Q_SLOT void takeSpot ()
  {
    QCOMPARE (take ("FT4", "FT8"), Take::ChangeMode);
    QCOMPARE (take ("FT8", "FT4"), Take::ChangeMode);
    for (char const * m : {"FT8", "FT4", "Q65", "MSK144"}) QCOMPARE (take (m, m), Take::SameMode);
    QCOMPARE (take ("FSK441", "MSK144"), Take::SameMode);
    // con gli altri modi solo la frequenza, mai la TX
    for (char const * m : {"Q65", "MSK144", "CW/SSB", "WSPR", ""}) QCOMPARE (take (m, "FT8"), Take::FrequencyOnly);
    for (char const * m : {"Q65", "MSK144", "JTTY"}) QCOMPARE (take ("FT4", m), Take::FrequencyOnly);
  }

  // a meta' QSO il clic non cambia niente
  Q_SLOT void clickRules ()
  {
    Qso idle;
    QCOMPARE (click (true, true, idle), Click::Go);
    QCOMPARE (click (false, true, idle), Click::Gone);
    QCOMPARE (click (true, false, idle), Click::Gone);
    Qso calling;                         // CQ o prima chiamata: si puo' lasciare
    calling.txOn = calling.hasDx = true;
    QCOMPARE (click (true, true, calling), Click::Go);
    Qso busy = calling;
    busy.pastCall = true;
    QCOMPARE (click (true, true, busy), Click::InQso);
    busy.txOn = false;                   // Abilita TX spento: il QSO di prima e' finito o lasciato
    QCOMPARE (click (true, true, busy), Click::Go);
    Qso multi;
    multi.txOn = multi.multiAnswer = true;
    QCOMPARE (click (true, true, multi), Click::InQso);
  }
};

QTEST_APPLESS_MAIN (TestNbmFt4Alert);

#include "test_nbm_ft4_alert.moc"
