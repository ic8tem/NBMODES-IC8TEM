// IC8TEM-Claude (9/12, COMMIT-MANCANTI voce 2): prove della logica di avviso e correzione dell'orologio
// (widgets/NbmClockFix.hpp): soglie, DT medio (mediana dei periodi), scelta fra NTP e DT, correzione.
#include <QtTest>
#include "widgets/NbmClockFix.hpp"

using namespace nbm::clockfix;

class TestNbmClockFix : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void cleanup () {setCorrectionSeconds (0.);}

  void dtNeedsThreeGoodPeriods ()
  {
    DtTracker t;
    t.addPeriod (0.9, 2);               // due decodifiche: non conta
    t.addPeriod (0.9, 5);
    t.addPeriod (0.8, 4);
    QVERIFY (!t.ready ());
    t.addPeriod (std::nan (""), 9);     // DT non valido: non conta
    QVERIFY (!t.ready ());
    t.addPeriod (0.7, 3);
    QVERIFY (t.ready ());
    QCOMPARE (t.median (), 0.8);
  }

  void dtMedianIgnoresOneBadPeriod ()
  {
    DtTracker t;
    for (double d : {0.1, 0.12, 2.4, 0.08, 0.11}) t.addPeriod (d, 10);
    QVERIFY (qAbs (t.median () - 0.11) < 1e-9);
    t.clear ();
    QCOMPARE (t.periods (), 0);
  }

  void dtKeepsLastEight ()
  {
    DtTracker t;
    for (int i = 0; i < 8; ++i) t.addPeriod (1.0, 5);
    for (int i = 0; i < 8; ++i) t.addPeriod (0.0, 5);
    QCOMPARE (t.periods (), kKeepPeriods);
    QCOMPARE (t.median (), 0.0);
  }

  void noWarningWithinHalfSecond ()
  {
    Measures m;
    m.ntpValid = true; m.ntpOffset = 0.45; m.ntpDelay = 0.05;
    m.dtReady = true; m.dtMedian = -0.4;
    QVERIFY (!advise (m).warn);
  }

  void dtOffWithClockOffProposesNtp ()
  {
    Measures m;
    m.ntpValid = true; m.ntpOffset = 0.72; m.ntpDelay = 0.04;
    m.dtReady = true; m.dtMedian = 0.85;
    auto const a = advise (m);
    QVERIFY (a.warn && a.canFix);
    QCOMPARE (a.source, Source::Ntp);
    QCOMPARE (a.suggested, 0.72);
    QCOMPARE (a.error, 0.72);
  }

  void dtOffWithGoodClockProposesDt ()
  {
    // NTP a posto ma DT +0,6 s (ritardo dell'audio): si corregge dal DT
    Measures m;
    m.ntpValid = true; m.ntpOffset = 0.03; m.ntpDelay = 0.04;
    m.dtReady = true; m.dtMedian = 0.6;
    auto const a = advise (m);
    QVERIFY (a.warn);
    QCOMPARE (a.source, Source::Dt);
    QCOMPARE (a.suggested, 0.6);
  }

  void dtAddsToCurrentCorrection ()
  {
    // con la correzione gia' a +0,5 s il DT misurato e' il resto: la proposta e' la somma
    Measures m;
    m.correction = 0.5;
    m.dtReady = true; m.dtMedian = -0.7;
    auto const a = advise (m);
    QVERIFY (a.warn);
    QCOMPARE (a.source, Source::Dt);
    QCOMPARE (a.suggested, -0.2);
    QCOMPARE (a.error, -0.7);
  }

  void ntpAloneWhenFewSignals ()
  {
    Measures m;
    m.ntpValid = true; m.ntpOffset = -0.6; m.ntpDelay = 0.1;
    auto const a = advise (m);
    QVERIFY (a.warn);
    QCOMPARE (a.source, Source::Ntp);
    QCOMPARE (a.suggested, -0.6);
    // gia' corretto con NTP: niente avviso
    m.correction = -0.6;
    QVERIFY (!advise (m).warn);
  }

  void slowNtpIsIgnored ()
  {
    Measures m;
    m.ntpValid = true; m.ntpOffset = 1.5; m.ntpDelay = 0.8;
    QVERIFY (!advise (m).warn);
  }

  void ntpBeyondOneSecondWarnsEvenWithGoodDt ()
  {
    // DT buono (audio in ritardo che compensa un PC indietro) ma in TX saremmo fuori tempo di 1,2 s
    Measures m;
    m.ntpValid = true; m.ntpOffset = -1.2; m.ntpDelay = 0.05;
    m.dtReady = true; m.dtMedian = 0.1;
    auto const a = advise (m);
    QVERIFY (a.warn);
    QCOMPARE (a.source, Source::Ntp);
    m.ntpOffset = -0.8;                 // sotto 1 s col DT buono: niente
    QVERIFY (!advise (m).warn);
  }

  void correctionIsClamped ()
  {
    QCOMPARE (clampCorrection (5.0), 3.0);
    QCOMPARE (clampCorrection (-7.2), -3.0);
    QCOMPARE (clampCorrection (0.123), 0.12);
    Measures m;
    m.correction = 3.0;
    m.dtReady = true; m.dtMedian = 1.0;
    auto const a = advise (m);
    QVERIFY (a.warn);                   // l'avviso resta
    QVERIFY (!a.canFix);                // ma non c'e' niente da correggere oltre ±3 s
  }

  void correctedClock ()
  {
    setCorrectionSeconds (0.7);
    QCOMPARE (correctionMs ().load (), qint64 (700));
    QCOMPARE (fromPc (100000), qint64 (99300));
    setCorrectionSeconds (-0.25);
    QCOMPARE (fromPc (100000), qint64 (100250));
    qint64 const pc = QDateTime::currentMSecsSinceEpoch ();
    qint64 const fixed = nowMs ();
    QVERIFY (fixed - pc >= 250 && fixed - pc < 350);
  }

  void modulatorStartShift ()
  {
    // FT8: periodo 15 s, audio a 0,5 s; senza correzione come WSJT-X (nessun anticipo)
    QCOMPARE (startShiftMs (200, 15000, 500, 0), qint64 (300));      // 0,3 s di silenzio
    QCOMPARE (startShiftMs (900, 15000, 500, 0), qint64 (-400));     // in ritardo: si salta 0,4 s
    QCOMPARE (startShiftMs (14500, 15000, 500, 0), qint64 (-14000));
    // con la correzione di 0,7 s: un avvio a 14,5 s e' 0,5 s prima del periodo
    setCorrectionSeconds (0.7);
    QCOMPARE (earlyWindowMs (), qint64 (1200));
    QCOMPARE (startShiftMs (14500, 15000, 500, earlyWindowMs ()), qint64 (1000));
    QCOMPARE (startShiftMs (7000, 15000, 500, earlyWindowMs ()), qint64 (-6500));   // meta' periodo: ritardo vero
    // FT4 7,5 s, correzione -0,3 s
    setCorrectionSeconds (-0.3);
    QCOMPARE (startShiftMs (7300, 7500, 300, earlyWindowMs ()), qint64 (500));
    QCOMPARE (startShiftMs (6000, 7500, 300, earlyWindowMs ()), qint64 (-5700));
    setCorrectionSeconds (0.);
    QCOMPARE (earlyWindowMs (), qint64 (0));
  }
};

QTEST_MAIN (TestNbmClockFix)
#include "test_nbm_clockfix.moc"
