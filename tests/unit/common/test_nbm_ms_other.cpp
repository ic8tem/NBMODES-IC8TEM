// IC8TEM-Claude (30/12, voce 903): ping forte non letto riprovato negli altri modi MS, col motore di MSHV vero
#include <QtTest>
#include <QSignalSpy>
#include <cmath>
#include <random>
#include "widgets/NbmFsk441N.hpp"
#include "widgets/NbmMsOther.hpp"
#include "widgets/NbmMshvEngine.hpp"

namespace
{
  // FSK441 a 12000 Hz: rumore + un ping a fase continua
  QVector<short> period (std::string const& text, double t0, double dur, double snrDb, unsigned seed)
  {
    int const fs = 12000, n = 15 * fs;
    double const sigma = 300, amp = std::sqrt (2 * sigma * sigma * 2500 / 6000 * std::pow (10, snrDb / 10));
    std::mt19937 rng {seed};
    std::normal_distribution<double> g {0, sigma};
    std::vector<int> tones;
    for (char c : text + " ")
      {
        int const k = std::max (0, nbm::fsk441n::codeOf (c));
        tones.push_back (k / 16);
        tones.push_back ((k / 4) % 4);
        tones.push_back (k % 4);
      }
    QVector<short> x (n);
    double ph = 0;
    for (int i = 0; i < n; ++i)
      {
        double v = g (rng), t = i / double (fs) - t0;
        if (!text.empty () && t >= 0 && t < dur)
          {
            ph += 2 * M_PI * 441 * (2 + tones[size_t (long (t * 441) % long (tones.size ()))]) / fs;
            v += amp * std::sin (ph);
          }
        x[i] = short (std::max (-32767.0, std::min (32767.0, v)));
      }
    return x;
  }
}

class TestNbmMsOther : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void rules ()
  {
    using namespace nbm::msother;
    QCOMPARE (modesFor ("MSK144"), (QStringList {"FSK441", "JTMS", "ISCAT-A", "JT6M"}));
    QCOMPARE (modesFor ("FSK441"), (QStringList {"MSK144", "JTMS", "ISCAT-A", "JT6M"}));
    QVERIFY (!modesFor ("ISCAT-B").contains ("ISCAT-A"));
    QVERIFY (!modesFor ("MSKMS").contains ("MSK144"));
    QVERIFY (believable ("FSK441", "IC8TEM IK3BNO 26"));
    QVERIFY (believable ("JTMS", "CQ IK3BNO JN55"));
    QVERIFY (!believable ("FSK441", "IK3BNO IK3BNO"));
    QVERIFY (!believable ("FSK441", "7 K9 QZ E"));
    QVERIFY (!believable ("JT6M", "IK3BNO 26"));
    QVERIFY (believable ("MSK144", "K1ABC W9XYZ EN37"));
    QVERIFY (!believable ("MSK144", "  "));
    QVector<nbm::PingSeg> s;
    for (int i = 0; i < 6; ++i) s << nbm::PingSeg {double (i), i + 0.3, 8.0 + i, 1500};
    s << nbm::PingSeg {9, 9.02, 30, 1500};      // forte ma troppo corto
    auto const r = strong (s);
    QCOMPARE (r.size (), kPerPeriod);
    QCOMPARE (r.first ().peakDb, 13.0);
    QVERIFY (r.last ().peakDb >= kStrongDb);
  }

  void fsk441_ping_found_while_in_msk144 ()
  {
    nbm::MsOtherModes o;
    QSignalSpy found {&o, &nbm::MsOtherModes::found}, idle {&o, &nbm::MsOtherModes::idle};
    int asked = 0;
    o.busy = [&] {return ++asked < 3;};         // il motore dell'operatore ha la precedenza
    o.add (period ("IC8TEM IK3BNO 26", 5, 0.6, 12, 1), "120000", nbm::PingSeg {5, 5.6, 14, 1500}, 15, "MSK144");
    QVERIFY (idle.wait (90000));
    QVERIFY (asked >= 3);
    bool ok = false;
    for (auto const& f : found)
      {
        QCOMPARE (f.at (0).toString (), QString {"FSK441"});
        QCOMPARE (f.at (1).toString (), QString {"120000"});
        QVERIFY (std::abs (f.at (2).toDouble () - 5.0) < 1.0);
        ok = ok || f.at (6).toString ().contains ("IK3BNO");
      }
    QVERIFY (ok);
  }

  void noise_gives_nothing ()
  {
    nbm::MsOtherModes o;
    QSignalSpy found {&o, &nbm::MsOtherModes::found}, idle {&o, &nbm::MsOtherModes::idle};
    auto const x = period ("", 0, 0, 0, 7);
    for (int i = 0; i < 3; ++i) o.add (x, "120015", nbm::PingSeg {2.0 + 3 * i, 2.8 + 3 * i, 12, 1500}, 15, "MSK144");
    QVERIFY (idle.wait (120000));
    QCOMPARE (found.size (), 0);
  }

  // voce 903, seguito (1/1): ISCAT con un tratto piu' corto di un frame (1,1 s in ISCAT-A, 0,56 in ISCAT-B) girava a vuoto
  // per sempre: un core occupato e il motore perso, anche per un clic dell'operatore nel modo ISCAT
  void iscat_short_ping_ends_data ()
  {
    QTest::addColumn<QString> ("mode");
    QTest::addColumn<double> ("seconds");
    QTest::newRow ("A, 0,3 s") << "ISCAT-A" << 0.3;
    QTest::newRow ("A, 1,0 s") << "ISCAT-A" << 1.0;
    QTest::newRow ("A, 1,3 s") << "ISCAT-A" << 1.3;
    QTest::newRow ("B, 0,3 s") << "ISCAT-B" << 0.3;
    QTest::newRow ("B, 0,8 s") << "ISCAT-B" << 0.8;
  }

  void iscat_short_ping_ends ()
  {
    QFETCH (QString, mode);
    QFETCH (double, seconds);
    auto const x = period ("", 0, 0, 0, 9);
    nbm::MshvEngine e;
    QVERIFY (e.setMode (mode));
    QSignalSpy rows {&e, &nbm::MshvEngine::decoded}, ended {&e, &nbm::MshvEngine::finished};
    e.decodePick (x.constData (), x.size (), 5.0, 5.0 + seconds, false, "120000");
    QTRY_VERIFY_WITH_TIMEOUT (ended.size () == 1, 10000);
    QTRY_VERIFY_WITH_TIMEOUT (!e.threadBusy (), 2000);
    QCOMPARE (rows.size (), 0);
  }

  void queue_is_bounded ()
  {
    nbm::MsOtherModes o;
    o.busy = [] {return true;};
    auto const x = period ("", 0, 0, 0, 8);
    for (int i = 0; i < 20; ++i) o.add (x, "120030", nbm::PingSeg {2, 2.5, 12, 1500}, 15, "MSK144");
    QCOMPARE (o.waiting (), nbm::msother::kQueue);
    o.clear ();
    QCOMPARE (o.waiting (), 0);
  }
};

QTEST_GUILESS_MAIN (TestNbmMsOther)
#include "test_nbm_ms_other.moc"
