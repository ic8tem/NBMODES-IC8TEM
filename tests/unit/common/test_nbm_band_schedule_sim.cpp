// NBMODES-IC8TEM: prove simulate delle bande programmate FT8 (JTDX-2)
// IC8TEM-Claude (4/12, prove simulate): orologio finto, radio finta (solo il nome della banda),
// stato di TX/QSO finto. Nessuna radio, nessuna porta seriale, nessuna rete: si prova la
// decisione «cambio banda adesso?» estratta da MainWindow::nbmBandScheduleTick nelle
// funzioni pure di widgets/NbmBandSchedule.hpp, più tabella (QSettings) e finestra.
#include <QtTest>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>

#include "widgets/NbmBandSchedule.hpp"

namespace
{
  // IC8TEM-Claude (4/12, prove simulate): istante UTC in ms (data fissa, nessun orologio vero)
  qint64 utcMs (int h, int m, int s = 0, int ms = 0, QDate const& d = QDate {2026, 12, 4})
  {
    return QDateTime {d, QTime {h, m, s, ms}, Qt::UTC}.toMSecsSinceEpoch ();
  }

  // IC8TEM-Claude (4/12, prove simulate): stazione finta che ricompone le funzioni pure
  // esattamente come MainWindow::nbmBandScheduleTick (stesso ordine, stessi campi).
  // Il «cambio banda» qui scrive solo il nome della banda: nessun CAT, nessuna QSY vera.
  struct SimStation
  {
    nbm::BandSchedule sched;
    bool ft8 {true};
    QString band {"40m"};             // banda letta dalla radio finta
    int doneHour {-1};
    int warnHour {-1};
    qint64 busyMs {0};
    QString lastQso;
    // stato finto della finestra principale
    bool monitoring {true};
    bool radioModeYielded {false};
    bool transmitting {false};
    bool autoTx {false};
    bool tune {false};
    bool maOn {false};
    QString maTarget;
    QString huntTarget;
    bool bandHopping {false};
    bool recoveryRequired {false};
    bool changeAllowed {true};
    QsoProgress progress {QsoProgress::Calling};
    QString dxCall;
    bool rigAccepts {true};           // requestBandChange finto
    // risultati
    QStringList log;                  // righe «PROGRAMMA BANDE» (come nel log vero)
    QStringList changes;              // "HH:MM -> banda"
    int ticks {0};

    // un giro del minuteTimer; restituisce il ritardo del singleShot (0 = nessuno)
    int tick (qint64 nowMs)
    {
      ++ticks;
      nbm::bandScheduleNoteActivity (busyMs, lastQso, nowMs,
                                     transmitting || autoTx || tune, progress, dxCall);
      if (!sched.on || !ft8) return 0;
      auto const step = nbm::bandScheduleStep (sched, ft8, nowMs, doneHour, band);
      switch (step.kind)
        {
        case nbm::BandScheduleStep::WaitBoundary: return step.retryInMs;
        case nbm::BandScheduleStep::Settled: doneHour = step.hour; return 0;
        case nbm::BandScheduleStep::Off:
        case nbm::BandScheduleStep::AlreadyDone: return 0;
        case nbm::BandScheduleStep::Pending: break;
        }
      nbm::BandScheduleBlockers b;
      b.monitoring = monitoring;
      b.radioModeYielded = radioModeYielded;
      b.transmitting = transmitting;
      b.tune = tune;
      b.txEnabled = autoTx;
      b.qsoOpen = nbm::bandScheduleQsoOpen (progress, nowMs, busyMs);
      b.multiAnswerInQso = maOn && !maTarget.isEmpty ();
      b.huntActive = !huntTarget.isEmpty ();
      b.bandHopping = bandHopping;
      b.recoveryRequired = recoveryRequired;
      b.changeAllowed = changeAllowed;
      auto const hh = QString {"%1"}.arg (step.hour, 2, 10, QChar {'0'});
      if (auto const why = nbm::bandScheduleBlockReason (b))
        {
          if (warnHour != step.hour)
            {
              warnHour = step.hour;
              log << QString {"%1 -> %2 rinviato (%3)"}.arg (hh, step.target, QString::fromUtf8 (why));
            }
          return 0;
        }
      if (rigAccepts)
        {
          band = step.target;
          auto const t = QDateTime::fromMSecsSinceEpoch (nowMs, Qt::UTC).time ();
          changes << QString {"%1 -> %2"}.arg (t.toString ("HH:mm"), step.target);
          log << QString {"%1 cambio banda a %2"}.arg (hh, step.target);
        }
      else
        {
          log << QString {"%1 cambio a %2 rifiutato"}.arg (hh, step.target);
        }
      doneHour = step.hour;
      return 0;
    }

    // come il toggled del menu e l'OK della finestra: l'ora in corso va rivalutata
    void setOn (bool on)
    {
      sched.on = on;
      doneHour = -1;
      warnHour = -1;
    }

    // minuteTimer finto: scatta ogni minuto con jitterMs rispetto al confine (negativo =
    // in anticipo, come il timer libero vero); se la decisione chiede un singleShot lo eseguo
    template<typename Each>
    void runMinutes (qint64 fromMinuteMs, int minutes, int jitterMs, Each each)
    {
      for (int i = 0; i < minutes; ++i)
        {
          auto const boundary = fromMinuteMs + qint64 {i} * 60 * 1000;
          each (boundary);
          auto t = boundary + jitterMs;
          int retry = tick (t);
          int guard = 0;
          while (retry > 0 && ++guard < 3)
            {
              t += retry;
              retry = tick (t);
            }
        }
    }
    void runMinutes (qint64 fromMinuteMs, int minutes, int jitterMs)
    {
      runMinutes (fromMinuteMs, minutes, jitterMs, [] (qint64) {});
    }
  };
}

class TestNbmBandScheduleSim : public QObject
{
  Q_OBJECT

private slots:
  // ---------------------------------------------------------------- tabella

  void bandForHourRejectsOutOfRange ()
  {
    nbm::BandSchedule s;
    s.band[0] = "80m";
    s.band[23] = "40m";
    QCOMPARE (s.bandForHour (0), QString {"80m"});
    QCOMPARE (s.bandForHour (23), QString {"40m"});
    QVERIFY (s.bandForHour (-1).isEmpty ());
    QVERIFY (s.bandForHour (24).isEmpty ());
    QVERIFY (s.bandForHour (12).isEmpty ());   // «Nessun cambio»
  }

  void settingsRoundTripAndTrim ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const path = dir.filePath ("sched.ini");
    {
      nbm::BandSchedule s;
      s.on = true;
      s.band[0] = "20m";
      s.band[13] = "17m";
      QSettings ini {path, QSettings::IniFormat};
      s.save (&ini);
      ini.setValue ("NBM/BandSchedule/H07", "  15m  ");   // valore scritto a mano con spazi
      ini.sync ();
      QCOMPARE (ini.value ("NBM/BandSchedule/H13").toString (), QString {"17m"});
      QCOMPARE (ini.value ("NBM/BandSchedule/On").toBool (), true);
    }
    QSettings ini {path, QSettings::IniFormat};
    nbm::BandSchedule r;
    r.load (&ini);
    QVERIFY (r.on);
    QCOMPARE (r.band[0], QString {"20m"});
    QCOMPARE (r.band[13], QString {"17m"});
    QCOMPARE (r.band[7], QString {"15m"});
    QVERIFY (r.band[1].isEmpty ());
  }

  void loadDefaultsWhenMissing ()
  {
    QTemporaryDir dir;
    QSettings ini {dir.filePath ("empty.ini"), QSettings::IniFormat};
    nbm::BandSchedule r;
    r.on = true;
    r.band[3] = "x";
    r.load (&ini);
    QVERIFY (!r.on);
    for (int h = 0; h < 24; ++h) QVERIFY (r.band[h].isEmpty ());
  }

  // ---------------------------------------------------------------- passo puro

  void stepOffWhenDisabledOrNotFt8 ()
  {
    nbm::BandSchedule s;
    s.band[13] = "20m";
    auto r = nbm::bandScheduleStep (s, true, utcMs (13, 0, 0, 500), -1, "40m");
    QCOMPARE (r.kind, nbm::BandScheduleStep::Off);
    s.on = true;
    r = nbm::bandScheduleStep (s, false, utcMs (13, 0, 0, 500), -1, "40m");
    QCOMPARE (r.kind, nbm::BandScheduleStep::Off);
    r = nbm::bandScheduleStep (s, true, utcMs (13, 0, 0, 500), -1, "40m");
    QCOMPARE (r.kind, nbm::BandScheduleStep::Pending);
  }

  void stepWaitsForMinuteBoundary_data ()
  {
    QTest::addColumn<int> ("second");
    QTest::addColumn<int> ("ms");
    QTest::addColumn<bool> ("wait");
    QTest::addColumn<int> ("retry");
    QTest::newRow ("in anticipo 0.8 s") << 59 << 200 << true << 900;
    QTest::newRow ("in anticipo 29.999 s") << 30 << 1 << true << 30099;
    QTest::newRow ("esattamente :30") << 30 << 0 << false << 0;
    QTest::newRow ("sul confine") << 0 << 0 << false << 0;
    QTest::newRow ("in ritardo 0.3 s") << 0 << 300 << false << 0;
  }

  void stepWaitsForMinuteBoundary ()
  {
    QFETCH (int, second);
    QFETCH (int, ms);
    QFETCH (bool, wait);
    QFETCH (int, retry);
    nbm::BandSchedule s;
    s.on = true;
    s.band[12] = "17m";
    s.band[13] = "20m";
    auto const now = utcMs (12, 59, second, ms);
    auto const r = nbm::bandScheduleStep (s, true, now, -1, "40m");
    if (wait)
      {
        QCOMPARE (r.kind, nbm::BandScheduleStep::WaitBoundary);
        QCOMPARE (r.retryInMs, retry);
        // il singleShot cade dopo il confine: si legge l'ora nuova
        auto const again = nbm::bandScheduleStep (s, true, now + r.retryInMs, -1, "40m");
        QCOMPARE (again.kind, nbm::BandScheduleStep::Pending);
        QCOMPARE (again.hour, 13);
        QCOMPARE (again.target, QString {"20m"});
      }
    else
      {
        QCOMPARE (r.kind, nbm::BandScheduleStep::Pending);
        QCOMPARE (r.hour, 12);
        QCOMPARE (r.target, QString {"17m"});
      }
  }

  void stepNoChangeHourAndSameBandAreSettled ()
  {
    nbm::BandSchedule s;
    s.on = true;
    s.band[14] = "20m";
    auto r = nbm::bandScheduleStep (s, true, utcMs (13, 0, 1), -1, "40m");   // ore 13: «Nessun cambio»
    QCOMPARE (r.kind, nbm::BandScheduleStep::Settled);
    QCOMPARE (r.hour, 13);
    r = nbm::bandScheduleStep (s, true, utcMs (14, 0, 1), -1, "20m");        // già in 20m
    QCOMPARE (r.kind, nbm::BandScheduleStep::Settled);
    QCOMPARE (r.hour, 14);
    r = nbm::bandScheduleStep (s, true, utcMs (14, 0, 1), 14, "40m");        // ora già sistemata
    QCOMPARE (r.kind, nbm::BandScheduleStep::AlreadyDone);
  }

  void stepMidnightWrap ()
  {
    nbm::BandSchedule s;
    s.on = true;
    s.band[23] = "15m";
    s.band[0] = "80m";
    auto const late = utcMs (23, 59, 59, 400);
    auto r = nbm::bandScheduleStep (s, true, late, 23, "15m");
    QCOMPARE (r.kind, nbm::BandScheduleStep::WaitBoundary);
    QCOMPARE (r.retryInMs, 700);
    // dopo mezzanotte (giorno nuovo) l'ora è 0: doneHour 23 non blocca
    r = nbm::bandScheduleStep (s, true, late + r.retryInMs, 23, "15m");
    QCOMPARE (r.kind, nbm::BandScheduleStep::Pending);
    QCOMPARE (r.hour, 0);
    QCOMPARE (r.target, QString {"80m"});
    QCOMPARE (late + 700, utcMs (0, 0, 0, 100, QDate {2026, 12, 5}));
    // doneHour 0 del giorno prima vale anche oggi (l'indice è l'ora, non la data):
    // come nell'originale, un'ora sistemata non si rifà dopo 24 h senza un cambio di stato
    r = nbm::bandScheduleStep (s, true, utcMs (0, 1, 0, 0, QDate {2026, 12, 5}), 0, "15m");
    QCOMPARE (r.kind, nbm::BandScheduleStep::AlreadyDone);
  }

  // ---------------------------------------------------------------- blocchi

  void blockReasons_data ()
  {
    QTest::addColumn<int> ("which");
    QTest::addColumn<QString> ("reason");
    QTest::newRow ("Monitor spento") << 0 << "Monitor spento";
    QTest::newRow ("radio all'operatore") << 1 << "modo della radio cambiato dall'operatore";
    QTest::newRow ("TX") << 2 << "in trasmissione";
    QTest::newRow ("Tune") << 3 << "Tune attivo";
    QTest::newRow ("Enable TX") << 4 << "Enable TX attivo";
    QTest::newRow ("QSO") << 5 << "QSO in corso";
    QTest::newRow ("Multi Answer") << 6 << "Multi Answer in QSO";
    QTest::newRow ("Hunt") << 7 << "Hunt attivo";
    QTest::newRow ("Band Hopping") << 8 << "Band Hopping acceso";
    QTest::newRow ("ripristino") << 9 << "frequenza della radio da ripristinare";
    QTest::newRow ("non permesso") << 10 << "cambio frequenza non permesso ora";
  }

  void blockReasons ()
  {
    QFETCH (int, which);
    QFETCH (QString, reason);
    nbm::BandScheduleBlockers b;
    QVERIFY (!nbm::bandScheduleBlockReason (b));   // default: via libera
    switch (which)
      {
      case 0: b.monitoring = false; break;
      case 1: b.radioModeYielded = true; break;
      case 2: b.transmitting = true; break;
      case 3: b.tune = true; break;
      case 4: b.txEnabled = true; break;
      case 5: b.qsoOpen = true; break;
      case 6: b.multiAnswerInQso = true; break;
      case 7: b.huntActive = true; break;
      case 8: b.bandHopping = true; break;
      case 9: b.recoveryRequired = true; break;
      case 10: b.changeAllowed = false; break;
      }
    auto const why = nbm::bandScheduleBlockReason (b);
    QVERIFY (why);
    QCOMPARE (QString::fromUtf8 (why), reason);
  }

  void blockPriorityFollowsLogOrder ()
  {
    nbm::BandScheduleBlockers b;
    b.transmitting = true;
    b.qsoOpen = true;
    b.changeAllowed = false;
    QCOMPARE (QString::fromUtf8 (nbm::bandScheduleBlockReason (b)), QString {"in trasmissione"});
    b.monitoring = false;   // Monitor spento vince su tutto
    QCOMPARE (QString::fromUtf8 (nbm::bandScheduleBlockReason (b)), QString {"Monitor spento"});
  }

  // ---------------------------------------------------------------- QSO / attività

  void qsoOpenWindow ()
  {
    auto const busy = utcMs (13, 0);
    using P = QsoProgress;
    QVERIFY (nbm::bandScheduleQsoOpen (P::Report, busy + 179999, busy));
    QVERIFY (!nbm::bandScheduleQsoOpen (P::Report, busy + 180000, busy));   // 3 minuti esatti: chiuso
    QVERIFY (nbm::bandScheduleQsoOpen (P::Replying, busy, busy));
    QVERIFY (nbm::bandScheduleQsoOpen (P::RogerReport, busy, busy));
    QVERIFY (nbm::bandScheduleQsoOpen (P::Rogers, busy, busy));
    QVERIFY (!nbm::bandScheduleQsoOpen (P::Calling, busy, busy));
    QVERIFY (!nbm::bandScheduleQsoOpen (P::Signoff, busy, busy));
  }

  void activityTracking ()
  {
    qint64 busy {0};
    QString last;
    // primo giro (avvio): lo stato vecchio non conta come attività
    nbm::bandScheduleNoteActivity (busy, last, 1000, false, QsoProgress::Report, "IK8ABC");
    QCOMPARE (busy, qint64 {0});
    QCOMPARE (last, QString {"2 IK8ABC"});
    // stesso stato: niente
    nbm::bandScheduleNoteActivity (busy, last, 2000, false, QsoProgress::Report, "IK8ABC");
    QCOMPARE (busy, qint64 {0});
    // doppio clic su un altro nominativo (decodifica finta) senza Enable TX: è attività
    nbm::bandScheduleNoteActivity (busy, last, 3000, false, QsoProgress::Replying, "EA8XYZ");
    QCOMPARE (busy, qint64 {3000});
    // ritorno a CQ: cambia lo stato ma non è attività
    nbm::bandScheduleNoteActivity (busy, last, 4000, false, QsoProgress::Calling, "");
    QCOMPARE (busy, qint64 {3000});
    QCOMPARE (last, QString {"0 "});
    // TX abilitato/in corso: sempre attività
    nbm::bandScheduleNoteActivity (busy, last, 5000, true, QsoProgress::Calling, "");
    QCOMPARE (busy, qint64 {5000});
  }

  // ---------------------------------------------------------------- simulazioni intere

  void simHourBoundaryAndNoChangeHour ()
  {
    SimStation st;
    st.sched.band[13] = "20m";        // 14: «Nessun cambio»
    st.sched.band[15] = "40m";
    st.setOn (true);
    st.tick (utcMs (12, 58));         // primo giro
    // timer in anticipo di 0.7 s, dalle 12:58 alle 15:02
    st.runMinutes (utcMs (12, 59), 4 * 60 - 56, -700);
    QCOMPARE (st.changes, (QStringList {"13:00 -> 20m", "15:00 -> 40m"}));
    QCOMPARE (st.band, QString {"40m"});
    QCOMPARE (st.doneHour, 16);   // ore 16 «Nessun cambio»: sistemata
  }

  void simTransmittingPostponesAndLogsOnce ()
  {
    SimStation st;
    st.sched.band[13] = "20m";
    st.setOn (true);
    st.tick (utcMs (12, 59, 0, 200));
    st.runMinutes (utcMs (13, 0), 6, 150, [&] (qint64 boundary) {
        // TX (CQ) dalle 13:00 alle 13:02 compresa, poi TX finito e QSO chiuso
        st.transmitting = boundary <= utcMs (13, 2);
        st.autoTx = st.transmitting;
      });
    QCOMPARE (st.changes, (QStringList {"13:03 -> 20m"}));
    QCOMPARE (st.log.size (), 2);
    QCOMPARE (st.log.at (0), QString {"13 -> 20m rinviato (in trasmissione)"});
    QCOMPARE (st.log.at (1), QString {"13 cambio banda a 20m"});
  }

  void simQsoInProgressWithoutTx ()
  {
    SimStation st;
    st.sched.band[13] = "20m";
    st.setOn (true);
    st.tick (utcMs (12, 58, 0, 100));
    // 12:59: doppio clic su una decodifica finta, QSO impostato senza Enable TX
    st.progress = QsoProgress::Replying;
    st.dxCall = "EA8XYZ";
    st.tick (utcMs (12, 59, 0, 100));
    QCOMPARE (st.busyMs, utcMs (12, 59, 0, 100));
    // il QSO resta lì fermo: 3 minuti dopo l'ultima attività non è più «in corso»
    st.runMinutes (utcMs (13, 0), 4, 100);
    QCOMPARE (st.log.value (0), QString {"13 -> 20m rinviato (QSO in corso)"});
    QCOMPARE (st.changes, (QStringList {"13:02 -> 20m"}));
  }

  void simQsoReachesSignoff ()
  {
    SimStation st;
    st.sched.band[13] = "20m";
    st.setOn (true);
    st.progress = QsoProgress::Report;
    st.dxCall = "JA1AAA";
    st.tick (utcMs (12, 59, 0, 100));
    st.autoTx = true;
    st.tick (utcMs (13, 0, 0, 100));          // Enable TX acceso: rinvio
    QVERIFY (st.changes.isEmpty ());
    st.autoTx = false;
    st.progress = QsoProgress::Signoff;       // 73 inviato: il QSO è finito
    st.tick (utcMs (13, 1, 0, 100));
    QCOMPARE (st.changes, (QStringList {"13:01 -> 20m"}));
    QCOMPARE (st.log.value (0), QString {"13 -> 20m rinviato (Enable TX attivo)"});
  }

  void simMonitorOffNeverMovesTheRig ()
  {
    SimStation st;
    st.sched.band[13] = "20m";
    st.setOn (true);
    st.monitoring = false;
    st.runMinutes (utcMs (12, 59), 62, -300);   // fino alle 14:00
    QVERIFY (st.changes.isEmpty ());
    QCOMPARE (st.band, QString {"40m"});
    QCOMPARE (st.log, (QStringList {"13 -> 20m rinviato (Monitor spento)"}));
    QCOMPARE (st.doneHour, 14);   // ore 14 «Nessun cambio»: sistemata senza QSY
  }

  void simRadioModeYielded ()
  {
    SimStation st;
    st.sched.band[13] = "20m";
    st.setOn (true);
    st.radioModeYielded = true;
    st.runMinutes (utcMs (13, 0), 3, 50);
    QVERIFY (st.changes.isEmpty ());
    QCOMPARE (st.log, (QStringList {"13 -> 20m rinviato (modo della radio cambiato dall'operatore)"}));
    st.radioModeYielded = false;              // l'operatore ridà la radio al programma
    st.runMinutes (utcMs (13, 3), 1, 50);
    QCOMPARE (st.changes, (QStringList {"13:03 -> 20m"}));
  }

  void simOtherBlockersPostpone_data ()
  {
    QTest::addColumn<int> ("which");
    QTest::addColumn<QString> ("reason");
    QTest::newRow ("Tune") << 0 << "Tune attivo";
    QTest::newRow ("Multi Answer") << 1 << "Multi Answer in QSO";
    QTest::newRow ("Hunt") << 2 << "Hunt attivo";
    QTest::newRow ("Band Hopping") << 3 << "Band Hopping acceso";
    QTest::newRow ("ripristino") << 4 << "frequenza della radio da ripristinare";
    QTest::newRow ("non permesso") << 5 << "cambio frequenza non permesso ora";
  }

  void simOtherBlockersPostpone ()
  {
    QFETCH (int, which);
    QFETCH (QString, reason);
    SimStation st;
    st.sched.band[13] = "20m";
    st.setOn (true);
    switch (which)
      {
      case 0: st.tune = true; break;
      case 1: st.maOn = true; st.maTarget = "K1ABC"; break;
      case 2: st.huntTarget = "VP8XYZ"; break;
      case 3: st.bandHopping = true; break;
      case 4: st.recoveryRequired = true; break;
      case 5: st.changeAllowed = false; break;
      }
    st.runMinutes (utcMs (13, 0), 2, 200);
    QVERIFY (st.changes.isEmpty ());
    QCOMPARE (st.log, (QStringList {QString {"13 -> 20m rinviato (%1)"}.arg (reason)}));
  }

  void simMultiAnswerOnButIdleDoesNotBlock ()
  {
    SimStation st;
    st.sched.band[13] = "20m";
    st.setOn (true);
    st.maOn = true;                    // Multi Answer acceso ma senza QSO
    st.runMinutes (utcMs (13, 0), 1, 200);
    QCOMPARE (st.changes, (QStringList {"13:00 -> 20m"}));
  }

  void simMidnightWrap ()
  {
    SimStation st;
    st.sched.band[23] = "15m";
    st.sched.band[0] = "10m";          // ore 1: «Nessun cambio»
    st.setOn (true);
    st.runMinutes (utcMs (22, 58), 6, -900);     // 22:58 -> 23:03
    st.runMinutes (utcMs (23, 58), 70, -900);   // fino all'01:07 del giorno dopo
    QCOMPARE (st.changes, (QStringList {"23:00 -> 15m", "00:00 -> 10m"}));
    QCOMPARE (st.band, QString {"10m"});
    QCOMPARE (st.doneHour, 1);
  }

  void simManualQsyAndReactivation ()
  {
    SimStation st;
    st.sched.band[13] = "20m";
    st.setOn (true);
    st.runMinutes (utcMs (13, 0), 1, 100);
    QCOMPARE (st.band, QString {"20m"});
    st.band = "40m";                   // l'operatore torna a mano in 40m alle 13:10
    st.runMinutes (utcMs (13, 10), 5, 100);
    QCOMPARE (st.band, QString {"40m"});   // nella stessa ora non si insiste
    st.setOn (false);
    st.runMinutes (utcMs (13, 15), 2, 100);
    QCOMPARE (st.band, QString {"40m"});
    st.setOn (true);                   // come JTDX: riattivando, l'ora in corso si applica subito
    st.runMinutes (utcMs (13, 17), 1, 100);
    QCOMPARE (st.band, QString {"20m"});
    QCOMPARE (st.changes, (QStringList {"13:00 -> 20m", "13:17 -> 20m"}));
  }

  void simNotFt8NeverChanges ()
  {
    SimStation st;
    st.sched.band[13] = "20m";
    st.setOn (true);
    st.ft8 = false;                    // FT4 / WSPR / JTTY attivi
    st.runMinutes (utcMs (12, 59), 3, 100);
    QVERIFY (st.changes.isEmpty ());
    QVERIFY (st.log.isEmpty ());
    st.ft8 = true;
    st.runMinutes (utcMs (13, 2), 1, 100);
    QCOMPARE (st.changes, (QStringList {"13:02 -> 20m"}));
  }

  void simRigRefusesOnlyOncePerHour ()
  {
    SimStation st;
    st.sched.band[13] = "6m";
    st.sched.band[14] = "20m";
    st.setOn (true);
    st.rigAccepts = false;             // requestBandChange finto rifiutato
    st.runMinutes (utcMs (13, 0), 5, 100);
    QCOMPARE (st.log, (QStringList {"13 cambio a 6m rifiutato"}));
    st.rigAccepts = true;
    st.runMinutes (utcMs (14, 0), 1, 100);
    QCOMPARE (st.changes, (QStringList {"14:00 -> 20m"}));
  }

  // ---------------------------------------------------------------- finestra

  void dialogOkWritesTable ()
  {
    nbm::BandSchedule s;
    s.band[5] = "6m";                  // banda salvata non più nell'elenco FT8
    nbm::BandScheduleDialog d {&s, QStringList {"40m", "20m", "15m"}, nullptr};
    QSignalSpy changed {&d, &nbm::BandScheduleDialog::changed};
    auto const combos = d.findChildren<QComboBox *> ();
    QCOMPARE (combos.size (), 24);
    QCOMPARE (combos.at (5)->currentData ().toString (), QString {"6m"});
    QCOMPARE (combos.at (0)->currentIndex (), 0);   // «Nessun cambio»
    combos.at (13)->setCurrentIndex (combos.at (13)->findData (QString {"20m"}));
    combos.at (23)->setCurrentIndex (combos.at (23)->findData (QString {"15m"}));
    auto * on = d.findChild<QCheckBox *> ();
    QVERIFY (on);
    on->setChecked (true);
    auto * bb = d.findChild<QDialogButtonBox *> ();
    QVERIFY (bb);
    bb->button (QDialogButtonBox::Ok)->click ();
    QCOMPARE (changed.count (), 1);
    QVERIFY (s.on);
    QCOMPARE (s.band[13], QString {"20m"});
    QCOMPARE (s.band[23], QString {"15m"});
    QCOMPARE (s.band[5], QString {"6m"});
    QVERIFY (s.band[0].isEmpty ());
  }

  void dialogCancelKeepsTable ()
  {
    nbm::BandSchedule s;
    s.band[13] = "20m";
    nbm::BandScheduleDialog d {&s, QStringList {"40m", "20m"}, nullptr};
    QSignalSpy changed {&d, &nbm::BandScheduleDialog::changed};
    auto const combos = d.findChildren<QComboBox *> ();
    QCOMPARE (combos.size (), 24);
    combos.at (13)->setCurrentIndex (0);
    d.findChild<QCheckBox *> ()->setChecked (true);
    d.findChild<QDialogButtonBox *> ()->button (QDialogButtonBox::Cancel)->click ();
    QCOMPARE (changed.count (), 0);
    QVERIFY (!s.on);
    QCOMPARE (s.band[13], QString {"20m"});
  }
};

QTEST_MAIN (TestNbmBandScheduleSim)
#include "test_nbm_band_schedule_sim.moc"
