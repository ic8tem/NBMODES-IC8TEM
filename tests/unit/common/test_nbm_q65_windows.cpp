// IC8TEM-Claude (22/12, voce 564, ex 175/195, IC8TEM: «abbassare l'ftol al minimo e creare un ascolto multiplo di spettro
// audio spezzettato»): Q65, FTOL multiplo a finestre strette, la parte della finestra principale (NbmQ65Windows.hpp).
// Tempo massimo per non far tardare la risposta, bit passati al decoder, riga di riepilogo, chiamanti del Pile-up.
#include <QTest>

#include "widgets/NbmQ65Presets.hpp"
#include "widgets/NbmQ65Windows.hpp"

class TestNbmQ65Windows : public QObject
{
  Q_OBJECT

private slots:
  // la risposta deve essere pronta quando comincia il periodo dopo: il tempo massimo e' piu' corto di quello che resta
  // dalla partenza della decodifica (MainWindow::fixStop, passi di 0,288 s) alla fine del periodo
  void answer_is_never_late_data ()
  {
    QTest::addColumn<int> ("period");
    QTest::addColumn<bool> ("eme");
    QTest::addColumn<int> ("hsymStop");
    QTest::newRow ("15") << 15 << false << 48;
    QTest::newRow ("30") << 30 << false << 96;
    QTest::newRow ("30 EME") << 30 << true << 100;
    QTest::newRow ("60") << 60 << false << 196;
    QTest::newRow ("60 EME") << 60 << true << 196;
    QTest::newRow ("120") << 120 << false << 408;
    QTest::newRow ("300") << 300 << false << 1030;
  }
  void answer_is_never_late ()
  {
    using nbm::q65win::maxTenths;
    QFETCH (int, period);
    QFETCH (bool, eme);
    QFETCH (int, hsymStop);
    double const left = period - 0.288 * hsymStop;
    int const tx = maxTenths (period, eme, true);
    QVERIFY (tx > 0);   // 0 per il decoder vuol dire senza limite
    QVERIFY2 (tx / 10. <= left - 0.15, qPrintable (QString {"%1 s su %2 s"}.arg (tx / 10.).arg (left)));
    // solo in ascolto: piu' tempo, ma si finisce ben prima della decodifica dopo (che parte un periodo piu' tardi)
    int const listen = maxTenths (period, eme, false);
    QVERIFY (listen > tx);
    QVERIFY (listen <= nbm::q65win::kTenthsMax);
    QVERIFY (listen / 10. <= period / 3.);
    // un WAV aperto a mano: nessuna fretta
    QCOMPARE (maxTenths (period, eme, true, true), 0);
  }

  void unknown_period_is_prudent ()
  {
    QCOMPARE (nbm::q65win::maxTenths (45, false, true), 10);
    QCOMPARE (nbm::q65win::maxTenths (0, false, false), 10);
  }

  // «Abilita TX» spento non vuol dire solo ascolto: la TX la riaccende il programma a fine decodifica (revisione)
  void answer_can_start_by_itself ()
  {
    using nbm::q65win::txMayFollow;
    QVERIFY (txMayFollow (true, false, false, false, false));    // Abilita TX
    QVERIFY (txMayFollow (false, true, false, false, false));    // Multi Answer: il prossimo della coda, o di nuovo CQ
    QVERIFY (txMayFollow (false, false, true, false, false));    // Aggancio
    QVERIFY (txMayFollow (false, false, false, true, true));     // attese W&R e W&P, con un DX scelto
    QVERIFY (!txMayFollow (false, false, false, true, false));   // attese accese ma nessun DX
    QVERIFY (!txMayFollow (false, false, false, false, true));   // DX scelto, tutto spento: solo ascolto
    QVERIFY (!txMayFollow (false, false, false, false, false));
  }

  // bit di nexp_decode: 16 = acceso, 17-23 = decimi di secondo. Gli altri non si toccano: 0-7 contest, Single decode e
  // Pile-up, 8-15 livello del noise blanker dello streaming, 24-25 FT8
  void bits ()
  {
    using nbm::q65win::decodeBits;
    // voce 716: metrica di Bessel, bit 24: solo in Q65 e senza toccare quelli delle finestre
    QVERIFY (nbm::q65win::kBesselDefault);   // accesa di serie (IC8TEM, 23/12)
    QCOMPARE (nbm::q65win::besselBit (true, nbm::q65win::kBesselDefault), 0x1000000);
    QCOMPARE (nbm::q65win::besselBit (true, false), 0);
    QCOMPARE (nbm::q65win::besselBit (false, true), 0);
    QCOMPARE (nbm::q65win::besselBit (true, true) & decodeBits (127), 0);
    QCOMPARE (decodeBits (0), 0x010000);
    QCOMPARE (decodeBits (32), 0x410000);
    QCOMPARE (decodeBits (127), 0xff0000);
    QCOMPARE (decodeBits (500), decodeBits (127));
    QCOMPARE (decodeBits (-3), decodeBits (0));
    for (int t = 0; t <= 127; ++t)
      {
        QCOMPARE (decodeBits (t) & ~0xff0000, 0);
        QCOMPARE ((decodeBits (t) >> 17) & 127, t);
      }
  }

  void summary_line ()
  {
    using namespace nbm::q65win;
    Summary s;
    QVERIFY (parseSummary ("<Q65Windows> done=152 skipped=17 ms=2180", &s));
    QCOMPARE (s.done, 152);
    QCOMPARE (s.skipped, 17);
    QCOMPARE (s.ms, 2180);
    QVERIFY (parseSummary ("<Q65Windows> done=0 skipped=0 ms=0\r\n", &s));
    QCOMPARE (s.done + s.skipped + s.ms, 0);
    // campi allineati a destra dal Fortran
    QVERIFY (parseSummary ("<Q65Windows> done=   3 skipped=  12 ms=   450  \n", &s));
    QCOMPARE (s.done, 3);
    QCOMPARE (s.skipped, 12);
    QCOMPARE (s.ms, 450);
  }

  void broken_summary_lines_data ()
  {
    QTest::addColumn<QByteArray> ("line");
    QTest::newRow ("vuota") << QByteArray {"<Q65Windows>"};
    QTest::newRow ("manca ms") << QByteArray {"<Q65Windows> done=1 skipped=2"};
    QTest::newRow ("tagliata") << QByteArray {"<Q65Windows> done=1 skipped=2 ms="};
    QTest::newRow ("ordine") << QByteArray {"<Q65Windows> skipped=2 done=1 ms=3"};
    QTest::newRow ("negativo") << QByteArray {"<Q65Windows> done=-1 skipped=2 ms=3"};
    QTest::newRow ("tempo negativo") << QByteArray {"<Q65Windows> done=1 skipped=2 ms=-3"};
    QTest::newRow ("asterischi") << QByteArray {"<Q65Windows> done=**** skipped=2 ms=3"};
    QTest::newRow ("coda") << QByteArray {"<Q65Windows> done=1 skipped=2 ms=3 altro"};
    QTest::newRow ("decimali") << QByteArray {"<Q65Windows> done=1 skipped=2 ms=3.5"};
  }
  // riga del riepilogo ma rotta: si riconosce (non diventa una decodifica), non si usa, i numeri restano quelli di prima
  void broken_summary_lines ()
  {
    using namespace nbm::q65win;
    QFETCH (QByteArray, line);
    Summary s;
    s.done = 7;
    s.ms = 70;
    QVERIFY (isSummary (line.constData ()));
    QVERIFY (!parseSummary (line.constData (), &s));
    QCOMPARE (s.done, 7);
    QCOMPARE (s.ms, 70);
  }

  void other_lines_are_not_a_summary ()
  {
    using namespace nbm::q65win;
    Summary s;
    for (auto const * line : {"", "<DecodeFinished>   0   3        1", "1234 -21  0.3 1500 :  CQ K1JT FN20                 q0",
                              " <Q65Windows> done=1 skipped=2 ms=3", "<Q65Window> done=1 skipped=2 ms=3"})
      {
        QVERIFY2 (!isSummary (line), line);
        QVERIFY2 (!parseSummary (line, &s), line);
      }
    QVERIFY (!isSummary (nullptr));
    QVERIFY (!parseSummary ("<Q65Windows> done=1 skipped=2 ms=3", nullptr));
  }

  // elenco Pile-up: format(i2,'.',i6,2x,a6,2x,a4,i5,f7.1,1x,a1) di lib/get_q3list.f90
  static QString row (int n, int hz, char const * call, char const * grid, double hours = 35.5)
  {
    return QString::asprintf ("%2d.%6d  %-6s  %-4s%5d%7.1f  \n", n, hz, call, grid, 12, hours);
  }
  void callers ()
  {
    using nbm::q65win::callerHz;
    QCOMPARE (callerHz (row (1, 1512, "K1JT", "FN20")), 1512);
    QCOMPARE (callerHz (row (12, 640, "DL7APA", "JO62")), 640);
    QCOMPARE (callerHz (row (50, 2999, "JA6XED", "PM53")), 2999);
    QCOMPARE (callerHz (QString {}), 0);
    QCOMPARE (callerHz (QStringLiteral ("\n")), 0);
    QCOMPARE (callerHz (QStringLiteral (" 1.******  K1JT    FN20")), 0);
    QCOMPARE (callerHz (QStringLiteral ("0412  -24  K1JT  FN20")), 0);
    QCOMPARE (callerHz (row (1, 0, "K1JT", "FN20")), 0);
    QCOMPARE (callerHz (row (1, 99999, "K1JT", "FN20")), 0);
  }

  // sulla cascata si segnano i chiamanti piu' recenti (il decoder parte da loro), non quelli piu' in basso
  void drawn_callers_are_the_recent_ones ()
  {
    using namespace nbm::q65win;
    QCOMPARE (recentCallers (QStringList {}), QVector<int> {});
    QCOMPARE (recentCallers (QStringList {QString {}, QString {}}), QVector<int> {});   // elenco vuoto: righe vuote
    QCOMPARE (recentCallers (QStringList {row (1, 500, "K1JT", "FN20", 0.3), row (2, 900, "G4BCD", "IO91", 0.0),
                                          row (3, 1200, "W9XYZ", "EN37", 0.1), row (4, 1200, "PA3STU", "JO22", 0.2)}),
              (QVector<int> {900, 1200, 500}));
    QStringList many;
    for (int i = 0; i < 40; ++i) many << row (i + 1, 500 + 20 * i, "K1JT", "FN20", i < 16 ? 2.0 : 0.1);
    auto const drawn = recentCallers (many);
    QCOMPARE (drawn.size (), kMaxDrawnCallers);
    QCOMPARE (drawn.first (), 500 + 20 * 16);
    QVERIFY (!drawn.contains (500));
  }

  // voce 791: 3 periodi in ritardo su 5 = un avviso solo
  void slow_pc_is_told_once ()
  {
    using namespace nbm::q65win;
    LateWatch w;
    int const limit = untilNextPeriodMs (60, true);
    QCOMPARE (limit, 3600);
    QVERIFY (!w.observe (3500, 3000, limit));
    QVERIFY (!w.observe (4000, 3000, limit));
    QVERIFY (!w.observe (4000, 3000, limit));
    QVERIFY (!w.observe (9000, 3000, 0));      // solo ascolto: non conta
    QVERIFY (w.observe (4000, 3000, limit));
    QVERIFY (!w.observe (4000, 3000, limit));  // gia' detto
    w.reset ();
    for (int i = 0; i < 10; ++i) QVERIFY (!w.observe (9000, 3000, limit));   // lenta gia' senza finestre
    w.reset ();
    for (int i = 0; i < 12; ++i) QVERIFY (!w.observe (i % 3 ? 3000 : 5000, 2500, limit));   // uno ogni tanto
    for (int const period : {15, 30, 60, 120, 300})
      for (bool const eme : {false, true})
        QVERIFY (untilNextPeriodMs (period, eme) > 100 * maxTenths (period, eme, true));
  }

  // la scheda e la cascata prendono la larghezza dalla tabella del decoder: ogni periodo e sottomodo che si puo' scegliere
  // deve averne una, e le finestre si devono toccare
  void every_choice_has_a_window ()
  {
    for (int const period : {15, 30, 60, 120, 300})
      for (int submode = 0; submode <= nbm::q65preset::maxSubmode (period); ++submode)
        {
          int const half = q65_window_half_hz (period, submode);
          QVERIFY2 (half > 0, qPrintable (QString {"%1%2"}.arg (period).arg (QChar ('A' + submode))));
          QVERIFY (q65_window_step_hz (half) > 0 && q65_window_step_hz (half) <= 2 * half);
        }
    QCOMPARE (q65_window_half_hz (45, 0), 0);
    QCOMPARE (q65_window_half_hz (60, 9), 0);
    QCOMPARE (q65_window_half_hz (60, -1), 0);
  }
};

QTEST_GUILESS_MAIN (TestNbmQ65Windows)

#include "test_nbm_q65_windows.moc"
