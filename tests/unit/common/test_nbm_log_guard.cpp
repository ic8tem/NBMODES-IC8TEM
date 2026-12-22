// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 5 + V11): registrazione del QSO quando parte il mio RR73 e guardia contro il doppio
// log (stesso nominativo, banda e modo entro 10 minuti una volta sola; il pulsante Log QSO registra sempre).
// Decisioni pure di widgets/NbmLogGuard.hpp, usate da MainWindow::guiUpdate, scheduleLogQso e acceptQSO.
// In fondo un piccolo simulatore rifa' la sequenza di un QSO (parte il mio RR73, arriva il 73 dell'altro) e
// conta le registrazioni.
#include <QTest>
#include <QHash>
#include <QStringList>

#include "widgets/NbmLogGuard.hpp"

using namespace nbm::logguard;

namespace
{
  qint64 const t0 = 1765238400000LL;   // ora qualunque
  qint64 const minute = 60000;

  QStringList parts (QString const& msg) {return msg.split (' ', Qt::SkipEmptyParts);}

  EndOfQso ordinaryEnd (bool rr73)
  {
    EndOfQso s;
    s.endMessage = true;
    s.rr73 = rr73;
    return s;
  }

  // simulatore minimo: le registrazioni automatiche e a mano passano dalla guardia come in scheduleLogQso, quelle
  // accettate sono segnate come in acceptQSO
  struct Logbook
  {
    QHash<QString, qint64> guard;
    int written {0};
    bool request (bool automatic, QString const& call, QString const& band, QString const& mode, qint64 now)
    {
      if (!allowLog (guard, automatic, call, band, mode, now)) return false;
      ++written;
      noteLogged (guard, call, band, mode, now);
      return true;
    }
  };
}

class TestNbmLogGuard : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // V11: stesso nominativo, banda e modo entro 10 minuti -> una volta sola
  void sameQsoWithinTenMinutesLogsOnce ()
  {
    QHash<QString, qint64> g;
    noteLogged (g, "IK0ABC", "20m", "FT8", t0);
    QVERIFY (recentlyLogged (g, "IK0ABC", "20m", "FT8", t0 + 30000));
    QVERIFY (!allowLog (g, true, "IK0ABC", "20m", "FT8", t0 + 9 * minute));
    QVERIFY (recentlyLogged (g, "ik0abc ", "20M", "ft8", t0 + minute));   // maiuscole/spazi non contano
  }

  void otherBandOrModeIsANewQso ()
  {
    QHash<QString, qint64> g;
    noteLogged (g, "IK0ABC", "20m", "FT8", t0);
    QVERIFY (allowLog (g, true, "IK0ABC", "40m", "FT8", t0 + minute));
    QVERIFY (allowLog (g, true, "IK0ABC", "20m", "FT4", t0 + minute));
    QVERIFY (allowLog (g, true, "IK0XYZ", "20m", "FT8", t0 + minute));
  }

  void afterTenMinutesLogsAgain ()
  {
    QHash<QString, qint64> g;
    noteLogged (g, "IK0ABC", "20m", "FT8", t0);
    QVERIFY (!allowLog (g, true, "IK0ABC", "20m", "FT8", t0 + kWindowMs - 1));
    QVERIFY (allowLog (g, true, "IK0ABC", "20m", "FT8", t0 + kWindowMs));
    // le voci scadute si tolgono alla registrazione seguente
    noteLogged (g, "IK0XYZ", "20m", "FT8", t0 + 11 * minute);
    QCOMPARE (g.size (), 1);
  }

  void manualButtonAlwaysLogs ()
  {
    QHash<QString, qint64> g;
    noteLogged (g, "IK0ABC", "20m", "FT8", t0);
    QVERIFY (allowLog (g, false, "IK0ABC", "20m", "FT8", t0 + minute));
  }

  void portableCountsAsSameCall ()
  {
    QHash<QString, qint64> g;
    noteLogged (g, "IK0ABC/P", "6m", "MSK144", t0);
    QVERIFY (recentlyLogged (g, "IK0ABC", "6m", "MSK144", t0 + minute));
  }

  void emptyCallIsNeverAGuardHit ()
  {
    QHash<QString, qint64> g;
    noteLogged (g, "", "20m", "FT8", t0);
    QVERIFY (g.isEmpty ());
    QVERIFY (allowLog (g, true, "", "20m", "FT8", t0));
  }

  // voce 5: il mio RR73 che parte registra subito, senza finestra, anche con le opzioni di log spente
  void myRr73LogsImmediately ()
  {
    QVERIFY (carriesRr73 (parts ("IK0ABC IC8TEM RR73")));
    QVERIFY (!carriesRr73 (parts ("IK0ABC IC8TEM 73")));
    QVERIFY (!carriesRr73 (parts ("IK0ABC IC8TEM RRR")));
    QCOMPARE (endLog (ordinaryEnd (true)), EndLog::AutoAtRr73);
    auto s = ordinaryEnd (true);
    s.loggingEnabled = true;
    QCOMPARE (endLog (s), EndLog::AutoAtRr73);
  }

  // 73 semplice o RRR: resta il comportamento di WSJT-X
  void plain73KeepsUpstreamRules ()
  {
    auto s = ordinaryEnd (false);
    QCOMPARE (endLog (s), EndLog::CeaseTx);
    s.loggingEnabled = true;
    QCOMPARE (endLog (s), EndLog::Upstream);
  }

  void exclusions ()
  {
    EndOfQso none;
    QCOMPARE (endLog (none), EndLog::NotEnd);
    auto s = ordinaryEnd (true);
    s.maDriving = true;
    QCOMPARE (endLog (s), EndLog::MaHandles);        // MA a slot: registra nbmMaLogSlot
    s = ordinaryEnd (true);
    s.tune = true;
    QCOMPARE (endLog (s), EndLog::CeaseTx);
    s = ordinaryEnd (true);
    s.calling = true;
    QCOMPARE (endLog (s), EndLog::CeaseTx);
    s = ordinaryEnd (true);
    s.ownLogPath = true;                              // Fox/Hound/NCCC Sprint: come prima
    QCOMPARE (endLog (s), EndLog::CeaseTx);
    s.loggingEnabled = true;
    QCOMPARE (endLog (s), EndLog::Upstream);
    s = ordinaryEnd (true);
    s.hasDxCall = false;                              // RR73 scritto a mano senza DX
    QCOMPARE (endLog (s), EndLog::CeaseTx);
  }

  // sequenza completa: parte il mio RR73 (log), arriva il 73 dell'altro (log automatico chiesto di nuovo,
  // bloccato), ripeto l'RR73 (bloccato), il pulsante Log QSO registra comunque; 11 minuti dopo nuovo QSO
  void simulatedQsoLogsOnce ()
  {
    Logbook lb;
    QCOMPARE (endLog (ordinaryEnd (carriesRr73 (parts ("IK0ABC IC8TEM RR73")))), EndLog::AutoAtRr73);
    QVERIFY (lb.request (true, "IK0ABC", "20m", "FT8", t0));               // parte il mio RR73
    QVERIFY (!lb.request (true, "IK0ABC", "20m", "FT8", t0 + 15000));      // il suo 73
    QVERIFY (!lb.request (true, "IK0ABC", "20m", "FT8", t0 + 30000));      // RR73 ripetuto
    QCOMPARE (lb.written, 1);
    QVERIFY (lb.request (false, "IK0ABC", "20m", "FT8", t0 + 45000));      // pulsante Log QSO
    QCOMPARE (lb.written, 2);
    QVERIFY (lb.request (true, "IK0ABC", "40m", "FT8", t0 + 2 * minute));  // altra banda
    QVERIFY (!lb.request (true, "IK0ABC", "20m", "FT8", t0 + 10 * minute)); // 10 min dal pulsante
    QVERIFY (lb.request (true, "IK0ABC", "20m", "FT8", t0 + 11 * minute));
    QCOMPARE (lb.written, 4);
  }

  // IC8TEM-Claude (18/12, voce 497, IC8TEM: «Lo registra e avvisa»): QSO doppio entro 10 minuti, chiesto prima di
  // noteLogged; il QSO si registra lo stesso (qui si conta solo l'avviso)
  void duplicateWarnsButLogs ()
  {
    QHash<QString, qint64> g;
    qint64 const t0 = 1000000000;
    qint64 const minute = 60000;
    QCOMPARE (duplicateAgeMs (g, "IK0ABC", "20m", "FT8", t0), qint64 (-1));   // primo QSO: niente
    noteLogged (g, "IK0ABC", "20m", "FT8", t0);
    QCOMPARE (duplicateAgeMs (g, "IK0ABC/P", "20m", "ft8", t0 + 3 * minute), qint64 (3 * minute));   // stesso base
    QCOMPARE (duplicateAgeMs (g, "IK0ABC", "40m", "FT8", t0 + minute), qint64 (-1));    // altra banda
    QCOMPARE (duplicateAgeMs (g, "IK0ABC", "20m", "FT4", t0 + minute), qint64 (-1));    // altro modo
    QCOMPARE (duplicateAgeMs (g, "IK0ABD", "20m", "FT8", t0 + minute), qint64 (-1));    // altra stazione
    QCOMPARE (duplicateAgeMs (g, "IK0ABC", "20m", "FT8", t0 + 10 * minute), qint64 (-1));   // oltre 10 minuti
    QCOMPARE (duplicateAgeMs (g, "", "20m", "FT8", t0), qint64 (-1));
  }

  // Voce 589: lo stesso QSO chiesto due volte prima che il primo sia scritto nel log (recentlyLogged non lo vede ancora)
  void sameQsoStillInTheQueue ()
  {
    qint64 const t0 = 3000000000, minute = 60000;
    auto const a = key ("IK0ABC", "20m", "FT8");
    QVERIFY (allowLog ({}, true, "IK0ABC", "20m", "FT8", t0));   // la guardia dei 10 minuti da sola lo lascia passare
    QVERIFY (sameQso (a, t0, key ("IK0ABC/P", "20M", "ft8"), t0 + 15000));
    QVERIFY (sameQso (a, t0 + 15000, a, t0));
    QVERIFY (!sameQso (a, t0, key ("IK0ABC", "40m", "FT8"), t0));
    QVERIFY (!sameQso (a, t0, key ("IK0ABC", "20m", "FT4"), t0));
    QVERIFY (!sameQso (a, t0, key ("IK0ABD", "20m", "FT8"), t0));
    QVERIFY (!sameQso (a, t0, a, t0 + 10 * minute));   // rilavorato dopo, con la finestra del primo ancora aperta
  }

  // Multi Answer a slot: tre stazioni registrate nello stesso periodo non sono doppi fra loro; solo un secondo log della
  // stessa stazione lo e'. L'avviso non crea registrazioni: si contano quelle fatte
  void multiAnswerSlotsNoFalseDuplicates ()
  {
    QHash<QString, qint64> g;
    qint64 const t0 = 2000000000;
    int written = 0, warned = 0;
    auto log = [&] (QString const& call, qint64 t) {
      if (duplicateAgeMs (g, call, "20m", "FT8", t) >= 0) ++warned;
      noteLogged (g, call, "20m", "FT8", t);
      ++written;
    };
    log ("JF4GRK", t0);
    log ("IQ4JO", t0 + 200);
    log ("<PA1HD/P>", t0 + 400);
    QCOMPARE (warned, 0);
    log ("IQ4JO", t0 + 4 * 60000);   // IQ4JO richiama e si rifa' il QSO
    QCOMPARE (warned, 1);
    QCOMPARE (written, 4);
  }
};

QTEST_GUILESS_MAIN (TestNbmLogGuard)

#include "test_nbm_log_guard.moc"
