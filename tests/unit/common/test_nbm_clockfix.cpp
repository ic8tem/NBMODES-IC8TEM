// IC8TEM-Claude (9/12, COMMIT-MANCANTI voce 2): prove della logica di avviso e correzione dell'orologio
// (widgets/NbmClockFix.hpp): soglie, DT medio (mediana dei periodi), scelta fra NTP e DT, correzione.
#include <QtTest>
#include "widgets/NbmClockFix.hpp"
#include "widgets/NbmNtp.hpp"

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

  // 17/12: correzione automatica da NTP; dal DT medio solo senza NTP
  void autoFromNtp ()
  {
    Measures m;
    m.ntpValid = true; m.ntpOffset = 0.9; m.ntpDelay = 0.05;
    auto const a = advise (m);
    QVERIFY (autoApplies (m, a));
    QCOMPARE (a.suggested, 0.9);
  }

  void autoFromDtOnlyWithoutNtp ()
  {
    Measures m;
    m.dtReady = true; m.dtMedian = -0.8;
    auto a = advise (m);                // NTP mai arrivato
    QCOMPARE (a.source, Source::Dt);
    QVERIFY (autoApplies (m, a));
    m.ntpValid = true; m.ntpOffset = 0.2; m.ntpDelay = 0.9;   // NTP lento: risponde, quindi il DT avvisa e basta
    a = advise (m);
    QVERIFY (a.warn);
    QVERIFY (!autoApplies (m, a));
    m.ntpDelay = 0.05;                  // NTP buono e orologio a posto: il DT fuori e' l'audio, niente da solo
    a = advise (m);
    QVERIFY (a.warn);
    QCOMPARE (a.source, Source::Dt);
    QVERIFY (!autoApplies (m, a));
  }

  void autoNeverAtLimit ()
  {
    Measures m;
    m.correction = -3.0;
    m.ntpValid = true; m.ntpOffset = -4.5; m.ntpDelay = 0.05;
    auto const a = advise (m);
    QVERIFY (a.warn && !a.canFix);
    QVERIFY (!autoApplies (m, a));
    // IC8TEM: «Avvisa e corregge fino a 3 s»: lo scarto vero (-4,5 s) e l'avviso di sistemare Windows
    QVERIFY (atLimit (m, a));
    QCOMPARE (totalOffset (m, a), -4.5);
    // prima del limite: si corregge (a passi), niente avviso di limite
    m.correction = -2.0;
    auto const b = advise (m);
    QVERIFY (b.canFix && autoApplies (m, b));
    QVERIFY (!atLimit (m, b));
    QCOMPARE (stepToward (m.correction, b.suggested), -2.5);   // scendendo al massimo 0,5 s
    // dal DT, senza NTP: stessa cosa
    Measures d;
    d.correction = 3.0;
    d.dtReady = true; d.dtMedian = 0.9;
    auto const c = advise (d);
    QVERIFY (atLimit (d, c));
    QCOMPARE (totalOffset (d, c), 3.9);
  }

  void popupChoice ()
  {
    Advice none;
    QCOMPARE (popupFor (none, false, 1e9), Popup::None);
    QCOMPARE (popupFor (none, true, 1e9), Popup::Applied);
    Advice w;
    w.warn = true; w.suggested = 0.7;
    QCOMPARE (popupFor (w, false, 1e9), Popup::Warn);
    QCOMPARE (popupFor (w, false, 0.6), Popup::None);    // chiusa con la ✕: resta chiusa
    QCOMPARE (popupFor (w, false, 0.4), Popup::Warn);    // la proposta e' cambiata: torna
  }

  // voce 476: passi limitati, 1 s salendo (l'ora torna indietro) e 0,5 s scendendo (l'ora salta avanti)
  void stepIsLimited ()
  {
    QCOMPARE (stepToward (0., 2.4), 1.0);
    QCOMPARE (stepToward (1.0, 2.4), 2.0);
    QCOMPARE (stepToward (2.0, 2.4), 2.4);
    QCOMPARE (stepToward (0., -0.72), -0.5);
    QCOMPARE (stepToward (-0.5, -0.72), -0.72);
    QCOMPARE (stepToward (0., -0.3), -0.3);
    QCOMPARE (stepToward (2.5, 5.0), 3.0);      // mai oltre ±3 s
  }

  // voce 476: mai in TX, mai a meta' periodo: subito dopo il confine
  void safeMomentOnlyAtPeriodStart ()
  {
    QVERIFY (!safeMoment (7000, 15000, false));     // meta' periodo
    QVERIFY (!safeMoment (13500, 15000, false));    // fine periodo: la passata finale non e' ancora fatta
    QVERIFY (!safeMoment (20, 15000, false));       // troppo vicino al confine
    QVERIFY (safeMoment (100, 15000, false));
    QVERIFY (safeMoment (400, 15000, false));
    QVERIFY (!safeMoment (500, 15000, false));      // i segnali cominciano a 0,5 s
    QVERIFY (!safeMoment (100, 15000, true));       // in TX mai
    QVERIFY (safeMoment (200, 7500, false));        // FT4
    QVERIFY (safeMoment (200, 3000, false));        // Echo
    QVERIFY (!safeMoment (100, 1000, false));       // periodo troppo corto
    QVERIFY (!safeMoment (100, 0, false));          // periodo sconosciuto
    QCOMPARE (msToSafe (1000, 15000), qint64 (14150));
    QCOMPARE (msToSafe (100, 15000), qint64 (50));
    QVERIFY (safeMoment ((1000 + msToSafe (1000, 15000)) % 15000, 15000, false));
    QVERIFY (safeMoment ((14990 + msToSafe (14990, 15000)) % 15000, 15000, false));
  }

  // voce 476: DT dalle sole righe affidabili, una per stazione, mediana per periodo e fra i periodi
  void dtPeriodsFilters ()
  {
    DtPeriods d;
    QVERIFY (d.addLine ("120000", "IK0AAA", 0.8, -10, true));
    QVERIFY (!d.addLine ("120000", "IK0AAA", 0.9, -5, true));     // stessa stazione
    QVERIFY (!d.addLine ("120000", "IK0BBB", 0.8, -21, true));    // SNR troppo basso
    QVERIFY (!d.addLine ("120000", "IK0CCC", 0.8, 0, false));     // incerta / a priori
    QVERIFY (!d.addLine ("120000", "IK0DDD", 2.7, 0, true));      // EME o ritardo, non l'orologio
    QVERIFY (!d.addLine ("120000", QString {}, 0.8, 0, true));
    QVERIFY (d.addLine ("120000", "IK0EEE", 0.7, -15, true));
    d.periodDone ("120000");
    QCOMPARE (d.periods (), 0);                                     // solo 2 stazioni
    QVERIFY (d.addLine ("120000", "IK0FFF", 2.4, -3, true));      // passata dopo: terza stazione
    d.periodDone ("120000");
    QCOMPARE (d.periods (), 1);                                     // lo stesso periodo, non due
    QCOMPARE (d.median (), 0.8);                                    // mediana, non media (1,3)
  }

  void dtPeriodsMedianAndKeep ()
  {
    DtPeriods d;
    auto period = [&d] (QString const& k, double dt) {
      for (auto const& c : {"A1", "B2", "C3"}) d.addLine (k, c, dt, -5, true);
      d.periodDone (k);
    };
    period ("235930", 0.6);
    period ("235945", 0.7);
    QVERIFY (!d.ready ());
    period ("000000", 2.2);                 // un periodo strano non sposta la mediana
    QVERIFY (d.ready ());
    QCOMPARE (d.median (), 0.7);
    for (int i = 0; i < 8; ++i) period (QStringLiteral ("0001%1").arg (i * 15 % 60, 2, 10, QChar ('0')) + QString::number (i), -0.1);
    QCOMPARE (d.periods (), kKeepPeriods);  // dopo mezzanotte restano gli ultimi 8 arrivati
    QCOMPARE (d.median (), -0.1);
    d.clear ();
    QCOMPARE (d.periods (), 0);
    // dopo un cambio della correzione: i periodi misurati con la correzione di prima non contano
    d.restart ({"120000", "120015"});
    QVERIFY (!d.addLine ("120000", "A1", 0.1, -5, true));
    QVERIFY (!d.addLine ("120015", "A1", 0.1, -5, true));
    QVERIFY (d.addLine ("120030", "A1", 0.1, -5, true));
  }

  void ntpServerList ()
  {
    QCOMPARE (nbm::NtpCheck::serverList (QStringLiteral ("pool.ntp.org")),
              (QStringList {"pool.ntp.org", "time.google.com", "time.cloudflare.com", "time.windows.com"}));
    QCOMPARE (nbm::NtpCheck::serverList (QStringLiteral (" ntp1.inrim.it ")).first (), QStringLiteral ("ntp1.inrim.it"));
    QCOMPARE (nbm::NtpCheck::serverList (QStringLiteral ("TIME.GOOGLE.COM")).size (), 4);   // niente doppioni
    QCOMPARE (nbm::NtpCheck::serverList (QString {}).first (), QStringLiteral ("pool.ntp.org"));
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

  // IC8TEM-Claude (22/12, voce 590, controllo incrociato della 1.13): PC avanti di 1 s. La copia dell'audio per la fase
  // tardiva parte a 14,4 s del periodo vero, quando per Windows sono gia' passati 15 s: con l'ora di Windows le righe (L)
  // portavano l'ora del periodo dopo
  void latePhaseKeepsThePeriodOfTheAudio ()
  {
    qint64 const start = QDateTime {QDate {2026, 12, 22}, QTime {12, 0}, Qt::UTC}.toMSecsSinceEpoch ();
    setCorrectionSeconds (1.0);
    qint64 const pc = start + 14400 + 1000;                                  // quello che dice Windows
    QCOMPARE (periodUtc (pc, 15.0), QStringLiteral ("120015"));              // il difetto
    QCOMPARE (periodUtc (fromPc (pc), 15.0), QStringLiteral ("120000"));
    // PC indietro: all'inizio del periodo dopo per Windows siamo ancora in quello di prima
    setCorrectionSeconds (-1.0);
    QCOMPARE (periodUtc (fromPc (start + 14500), 15.0), QStringLiteral ("120015"));
    // FT4, 7,5 s: i periodi cominciano a 0, 7, 15, 22, 30...
    setCorrectionSeconds (1.5);
    QCOMPARE (periodUtc (fromPc (start + 7500 + 6300 + 1500), 7.5), QStringLiteral ("120007"));
    // periodo non ancora impostato: come prima, 15 s; a cavallo della mezzanotte torna alle 23:59:45
    setCorrectionSeconds (0.);
    QCOMPARE (periodUtc (start + 16000, 0.), QStringLiteral ("120015"));
    qint64 const midnight = QDateTime {QDate {2026, 12, 23}, QTime {0, 0}, Qt::UTC}.toMSecsSinceEpoch ();
    setCorrectionSeconds (1.0);
    QCOMPARE (periodUtc (fromPc (midnight + 400), 15.0), QStringLiteral ("235945"));
    // la data del file: la decodifica finale finisce dopo la mezzanotte, il periodo e' di ieri
    QCOMPARE (periodDate (midnight + 900, QStringLiteral ("235945")), QStringLiteral ("261222"));
    QCOMPARE (periodDate (midnight - 300, QStringLiteral ("235945")), QStringLiteral ("261222"));
    QCOMPARE (periodDate (midnight + 15500, QStringLiteral ("000000")), QStringLiteral ("261223"));
  }
};

QTEST_MAIN (TestNbmClockFix)
#include "test_nbm_clockfix.moc"
