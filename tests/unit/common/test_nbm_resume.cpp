// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Spegne Abilita TX e riconnette»): ripresa dopo standby o ibernazione
#include <QtTest>
#include "widgets/NbmResume.hpp"
#include "widgets/NbmPowerEvents.hpp"
#ifdef Q_OS_MACOS
#include <CoreFoundation/CoreFoundation.h>
#include <time.h>
#endif
#ifdef Q_OS_WIN
#include <windows.h>
#endif

using nbm::resume::Detector;
using nbm::resume::kGapMs;
using nbm::resume::kQuietMs;
using nbm::resume::kClockJumpMs;

class TestNbmResume : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  // IC8TEM-Claude (20/12, voce 551, IK0LYL: errore sulla porta USB dopo uno stop del Mac): messaggi di IOKit
  void macPowerMessages ()
  {
    using nbm::power::MacAction;
    QCOMPARE (nbm::power::mapMacMessage (nbm::power::kMacCanSystemSleep), MacAction::Allow);
    QCOMPARE (nbm::power::mapMacMessage (nbm::power::kMacSystemWillSleep), MacAction::SuspendThenAllow);
    QCOMPARE (nbm::power::mapMacMessage (nbm::power::kMacSystemHasPoweredOn), MacAction::Resume);
    QCOMPARE (nbm::power::mapMacMessage (0xE0000290u), MacAction::Ignore);   // kIOMessageSystemWillNotSleep
    QCOMPARE (nbm::power::mapMacMessage (0xE0000320u), MacAction::Ignore);   // kIOMessageSystemWillPowerOn
    QCOMPARE (nbm::power::mapMacMessage (0u), MacAction::Ignore);
  }

  // voce 551: sul Mac il tempo dall'avvio deve contare lo stop (mach_continuous_time = CLOCK_MONOTONIC_RAW). Fino
  // alla 1.12.0 era un QElapsedTimer (mach_absolute_time, fermo durante lo stop): partiva da 0 alla prima chiamata
  void macUptimeCountsSleep ()
  {
#ifndef Q_OS_MACOS
    QSKIP ("solo macOS");
#else
    // letto prima e dopo: un Mac carico fra le due letture non fa fallire la prova
    qint64 const awake = qint64 (clock_gettime_nsec_np (CLOCK_UPTIME_RAW) / 1000000);
    qint64 const before = qint64 (clock_gettime_nsec_np (CLOCK_MONOTONIC_RAW) / 1000000);
    qint64 const got = nbm::power::uptimeMs ();
    qint64 const after = qint64 (clock_gettime_nsec_np (CLOCK_MONOTONIC_RAW) / 1000000) + 1;
    QVERIFY2 (before <= got && got <= after, qPrintable (QStringLiteral ("%1 %2 %3").arg (before).arg (got).arg (after)));
    // mai piu' piccolo dell'orologio che si ferma nello stop (CLOCK_UPTIME_RAW). Su un Mac che non e' mai andato in stop
    // (runner della CI) i due orologi sono uguali: li' la prova non distingue quello sbagliato
    QVERIFY2 (got >= awake, qPrintable (QStringLiteral ("%1 %2").arg (got).arg (awake)));
#endif
  }

  // voce 551: sul Mac la registrazione con IOKit riesce anche senza schermo (runner di nbmodes-macos.yml)
  void macInstallRegistersWithIoKit ()
  {
#ifndef Q_OS_MACOS
    QSKIP ("solo macOS");
#else
    int calls = 0;
    nbm::power::install ([&calls] (nbm::power::Event) {++calls;});
    QVERIFY (nbm::power::systemEventsInstalled ());
    nbm::power::install ([] (nbm::power::Event) {});   // la seconda sostituisce solo la funzione
    QVERIFY (nbm::power::systemEventsInstalled ());
    QCOMPARE (calls, 0);
#endif
  }

  // voce 934: PC sveglio finche' si riceve o si trasmette; fra RX e TX nessun buco; si lascia a Monitor spento e in chiusura
  void awakeWhileMonitoring ()
  {
    nbm::power::AwakeHold h;
    QVERIFY (!h.want (false, false, false, 1000));
    QVERIFY (h.want (true, false, false, 2000));
    QVERIFY (h.want (false, false, false, 3000));                  // PTT che sale: ne' RX ne' TX
    QVERIFY (h.want (false, true, false, 4000));
    QVERIFY (h.want (true, false, false, 9000000));                // risveglio dopo ore
    QVERIFY (h.want (false, false, false, 9000000 + 29999));
    QVERIFY (!h.want (false, false, false, 9000000 + 30000));      // Monitor spento dall'operatore
    QVERIFY (!h.want (false, false, false, 9000000 + 31000));
    QVERIFY (h.want (true, false, false, 9100000));
    QVERIFY (!h.want (true, false, true, 9101000));                // in chiusura subito
#ifdef Q_OS_WIN
    QVERIFY (nbm::power::keepAwake (true));
    // la richiesta di prima torna indietro: solo il sistema, mai lo schermo
    EXECUTION_STATE const before = SetThreadExecutionState (ES_CONTINUOUS);
    QVERIFY (before & ES_SYSTEM_REQUIRED);
    QVERIFY (!(before & ES_DISPLAY_REQUIRED));
    QVERIFY (nbm::power::keepAwake (true) && nbm::power::keepAwake (false));
    QVERIFY (!(SetThreadExecutionState (ES_CONTINUOUS) & ES_SYSTEM_REQUIRED));
#else
    QVERIFY (!nbm::power::keepAwake (true));
#endif
  }

  // voce 604: sul Mac la domanda «riaprire le finestre?» si toglie con una preferenza dell'applicazione, valida da subito
  void macNoReopenQuestion ()
  {
#ifndef Q_OS_MACOS
    QSKIP ("solo macOS");
#else
    auto const key = CFSTR ("ApplePersistenceIgnoreState");
    // voce 733: QtTest accende la stessa chiave nei valori di riserva del processo, e CFPreferencesGetAppBooleanValue li
    // vede: si guarda solo quello che e' scritto nelle preferenze dell'applicazione
    auto const written = [key] {
        auto const value = CFPreferencesCopyValue (key, kCFPreferencesCurrentApplication, kCFPreferencesCurrentUser, kCFPreferencesAnyHost);
        bool const yes = value && CFGetTypeID (value) == CFBooleanGetTypeID () && CFBooleanGetValue (static_cast<CFBooleanRef> (value));
        if (value) CFRelease (value);
        return yes;
      };
    CFPreferencesSetAppValue (key, nullptr, kCFPreferencesCurrentApplication);
    QVERIFY (!written ());
    nbm::noReopenQuestion ();
    QVERIFY (written ());
    QVERIFY (CFPreferencesGetAppBooleanValue (key, kCFPreferencesCurrentApplication, nullptr));
#endif
  }

  // voce 551: sul Mac dopo l'avviso di stop conta solo il risveglio detto dal sistema, non il buco nel timer
  void timerGapWaitsForSystemEvent ()
  {
    Detector d;
    d.tick (1000, 1000);
    d.suspending (true);
    QVERIFY (!d.tick (1000 + 2 * kGapMs, 1000 + 2 * kGapMs));   // risveglio a schermo spento (Power Nap)
    QVERIFY (d.event (3000 + 2 * kGapMs));                      // risveglio vero, pochi secondi dopo: conta
    QVERIFY (!d.event (3100 + 2 * kGapMs));
    // senza la promessa del sistema (Windows, Linux) il buco vale come prima
    Detector w;
    w.tick (1000, 1000);
    w.suspending ();
    QVERIFY (w.tick (1000 + 2 * kGapMs, 1000 + 2 * kGapMs));
  }

  // voce 551, seconda revisione: la riapertura in attesa di un risveglio cade se il Mac si riaddormenta subito
  void announcedSleepCancelsThePendingReopen ()
  {
    Detector d;
    QCOMPARE (d.announcedSleeps (), 0);
    d.suspending (true);
    QVERIFY (d.event (200000));
    int const waiting = d.announcedSleeps ();   // nbmPcResumed: riapertura fra kReopenDelayMs
    QCOMPARE (d.announcedSleeps (), waiting);   // nessun altro stop: vale
    d.suspending (true);                        // coperchio richiuso prima dei 5 s
    QVERIFY (d.announcedSleeps () != waiting);
    // Windows e Linux: nessuno stop annunciato cosi', la riapertura vale sempre (come prima)
    Detector w;
    w.suspending ();
    QCOMPARE (w.announcedSleeps (), 0);
  }

  // voce 551, IK0LYL: errore sulla porta USB dopo lo stop. Con la porta ancora mancante non si apre da qui
  void rigAfterResume ()
  {
    using nbm::resume::Rig;
    using nbm::resume::rigAction;
    QVERIFY (rigAction (false, false, false, false) == Rig::None);
    QVERIFY (rigAction (true, true, false, false) == Rig::SettingsOpen);
    QVERIFY (rigAction (true, false, true, false) == Rig::Retrying);
    QVERIFY (rigAction (true, false, false, true) == Rig::PortMissing);
    QVERIFY (rigAction (true, false, false, false) == Rig::Reopen);
#ifdef Q_OS_WIN
    QVERIFY (!nbm::resume::revisedRules ());   // Windows come prima
#else
    QVERIFY (nbm::resume::revisedRules ());
#endif
  }

  void normalTicksAreQuiet ()
  {
    Detector d;
    QVERIFY (!d.tick (0, 1000000));   // primo giro: solo la partenza
    for (qint64 t = 1000; t < 600000; t += 1000) QVERIFY (!d.tick (t, 1000000 + t));
  }

  void monotonicGapIsAResume ()
  {
    // il tempo dall'avvio del PC (GetTickCount64, CLOCK_BOOTTIME) va avanti anche in standby
    Detector d;
    d.tick (0, 0);
    d.tick (1000, 1000);
    QVERIFY (d.tick (1000 + kGapMs + 1, 1000 + kGapMs + 1));
    QVERIFY (!d.tick (2000 + kGapMs + 1, 2000 + kGapMs + 1));
  }

  // IC8TEM-Claude (18/12, voce 495, generale: «un salto dell'ora dovuto alla correzione non deve sembrare uno
  // standby»): la voce 476 sposta l'ora di Windows (NTP o DT medio). Prima su Linux un salto avanti di un'ora era uno
  // standby; ora decide solo il tempo dall'avvio del PC e il salto si legge in clockJumpMs per il registro
  void clockSetForwardIsNotAResume ()
  {
    Detector d;
    d.tick (0, 0);
    QVERIFY (!d.tick (1000, 3601000));          // ora di Windows avanti di un'ora in un giro di 1 s
    QCOMPARE (d.clockJumpMs (), qint64 {3600000});
    QVERIFY (!d.tick (2000, 3602000));          // il giro dopo e' normale
    QCOMPARE (d.clockJumpMs (), qint64 {0});
  }

  void clockSetBackwardsIsNot ()
  {
    Detector d;
    d.tick (0, 3600000);
    QVERIFY (!d.tick (1000, 0));   // orologio del PC corretto all'indietro
    QCOMPARE (d.clockJumpMs (), qint64 {-3601000});
  }

  void smallCorrectionIsNotLogged ()
  {
    // la 476 di solito sposta l'ora di poco (DT medio): sotto kClockJumpMs niente riga nel registro
    Detector d;
    d.tick (0, 0);
    QVERIFY (!d.tick (1000, 1000 + kClockJumpMs));
    QCOMPARE (d.clockJumpMs (), qint64 {0});
    QVERIFY (!d.tick (2000, 2000 + kClockJumpMs + kClockJumpMs + 1));
    QCOMPARE (d.clockJumpMs (), kClockJumpMs + 1);
  }

  void standbyAndClockJumpTogetherIsAResume ()
  {
    // standby vero mentre l'ora e' stata corretta: conta lo standby, e il salto non si scrive a parte
    Detector d;
    d.tick (0, 0);
    QVERIFY (d.tick (1000 + kGapMs + 1, 7200000));
    QCOMPARE (d.clockJumpMs (), qint64 {0});
  }

  void shortFreezeIsNot ()
  {
    Detector d;
    d.tick (0, 0);
    QVERIFY (!d.tick (kGapMs, kGapMs));   // un minuto esatto: non ancora
  }

  void windowsMessageAndGapCountOnce ()
  {
    Detector d;
    d.tick (0, 0);
    QVERIFY (d.event (500000));              // avviso di Windows al risveglio
    QVERIFY (!d.event (500100));             // lo stesso avviso a un'altra finestra
    QVERIFY (!d.tick (500200, 500200));      // e il buco del timer dello stesso risveglio
    QVERIFY (d.event (500000 + kQuietMs));   // un altro standby, piu' tardi: si'
  }

  void onlyUptimeGapCounts ()
  {
    // l'ora di Windows ferma (o tornata indietro) mentre il tempo dall'avvio salta di oltre un minuto: standby
    Detector d;
    d.tick (0, 3600000);
    QVERIFY (!d.tick (1000, 3600000));
    QVERIFY (d.tick (1000 + kGapMs + 1, 3600000));
  }

  void secondStandbySoonAfterCounts ()
  {
    // revisione: coperchio richiuso subito dopo il risveglio: il secondo risveglio conta anche entro kQuietMs
    Detector d;
    d.tick (0, 0);
    QVERIFY (d.event (100000));
    d.suspending ();
    QVERIFY (d.event (130000));
    QVERIFY (!d.event (130500));   // lo stesso avviso a un'altra finestra
  }

  void uptimeMovesForward ()
  {
    // nbm::power::uptimeMs: mai 0 (0 = «mai» nei controlli) e sempre in avanti
    qint64 const a = nbm::power::uptimeMs ();
    QTest::qSleep (60);
    qint64 const b = nbm::power::uptimeMs ();
    QVERIFY (a > 0);
    QVERIFY (b - a >= 30);
    QVERIFY (b - a < 10000);
  }

  void gapThenMessageCountOnce ()
  {
    Detector d;
    d.tick (0, 0);
    QVERIFY (d.tick (400000, 400000));
    QVERIFY (!d.event (401000));
  }
};

QTEST_GUILESS_MAIN (TestNbmResume)
#include "test_nbm_resume.moc"
