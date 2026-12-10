// SPDX-License-Identifier: GPL-3.0-or-later
// NBMODES-IC8TEM, voce 102: collaudo guidato IC-7300 in HF (logica pura nbm::ic7300check).
#include <QtTest>
#include <QSet>

#include "widgets/NbmIc7300Checkup.hpp"

using namespace nbm::ic7300check;

class TestNbmIc7300Checkup : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void stepsCoverTheProposal ()
  {
    auto const steps = defaultSteps ();
    QStringList ids;
    for (auto const& s : steps) ids << s.id;
    // i passi chiesti per la voce 102, nell'ordine
    QStringList const want {"cat_usb", "freq_read", "freq_write", "mode_data", "ptt_cat", "rf_power", "audio_rx",
                            "tune_dummy", "alc_zero", "ft8_decodes", "dt_check", "ft8_qso", "watchdog", "hold_call",
                            "split", "band_return"};
    QCOMPARE (ids, want);
    QCOMPARE (QSet<QString> (ids.begin (), ids.end ()).size (), ids.size ());   // id unici
    for (auto const& s : steps)
      {
        QVERIFY2 (!s.title.isEmpty () && !s.action.isEmpty () && !s.expected.isEmpty (), qPrintable (s.id));
        QCOMPARE (s.outcome, Outcome::Pending);
        for (auto const& d : s.dependsOn)
          {
            QVERIFY2 (ids.contains (d), qPrintable (s.id + " -> " + d));
            QVERIFY2 (ids.indexOf (d) < ids.indexOf (s.id), qPrintable (s.id + " dipende da un passo successivo"));
          }
      }
    QVERIFY (steps.first ().dependsOn.isEmpty ());
    QVERIFY (steps.first ().action.contains ("3073"));   // Hamlib IC-7300
  }

  // il collaudo non trasmette mai: i passi con la TX nominano il pulsante che preme l'operatore, gli altri nessuno
  void txOnlyByTheOperator ()
  {
    QSet<QString> const tx {"ptt_cat", "tune_dummy", "alc_zero", "ft8_qso", "watchdog", "hold_call", "split"};
    for (auto const& s : defaultSteps ())
      {
        QCOMPARE (s.needsTx (), tx.contains (s.id));
        if (s.needsTx ())
          {
            QVERIFY2 (s.action.contains (s.txButton) || s.id == "alc_zero", qPrintable (s.id));
            QVERIFY2 (s.action.contains ("yourself") || s.id == "alc_zero" || s.id == "hold_call", qPrintable (s.id));
            // ogni passo che trasmette viene dopo la prova del PTT
            QVERIFY2 (s.id == "ptt_cat" || s.dependsOn.contains ("ptt_cat"), qPrintable (s.id));
          }
      }
    // potenza e frequenza si provano senza trasmettere (voce 47: la potenza si legge e scrive via CAT)
    QVERIFY (!defaultSteps ().at (5).needsTx ());
    QCOMPARE (defaultSteps ().at (5).id, QStringLiteral ("rf_power"));
  }

  void outcomesAndNavigation ()
  {
    Session s;
    QCOMPARE (s.current (), 0);
    QVERIFY (!s.isComplete ());
    s.setOutcome (0, Outcome::Passed);
    QCOMPARE (s.current (), 1);
    s.setOutcome (1, Outcome::Skipped, "  manopola rotta  ");
    QCOMPARE (s.step (1).note, QStringLiteral ("manopola rotta"));
    QCOMPARE (s.current (), 2);
    // esito dato a un passo più avanti: si torna al primo ancora da fare dopo di lui, poi dall'inizio
    s.setOutcome (s.count () - 1, Outcome::Failed);
    QCOMPARE (s.current (), 2);
    QCOMPARE (s.nextPending (s.count () - 1), 2);
    s.setCurrent (99);   // fuori misura: ignorato
    QCOMPARE (s.current (), 2);
    for (int i = 2; i < s.count () - 1; ++i) s.setOutcome (i, Outcome::Passed);
    QVERIFY (s.isComplete ());
    QCOMPARE (s.nextPending (0), -1);
    QCOMPARE (s.countOf (Outcome::Passed), s.count () - 2);
    QCOMPARE (s.countOf (Outcome::Skipped), 1);
    QCOMPARE (s.countOf (Outcome::Failed), 1);
    // si può cambiare idea
    s.setOutcome (1, Outcome::Pending);
    QVERIFY (!s.isComplete ());
    s.setOutcome (-1, Outcome::Passed);   // ignorato
    s.setOutcome (s.count (), Outcome::Passed);
    QCOMPARE (s.countOf (Outcome::Pending), 1);
  }

  void dependenciesAreReported ()
  {
    Session s;
    int const ptt = 4, tune = 7, qso = 11;
    QCOMPARE (s.step (ptt).id, QStringLiteral ("ptt_cat"));
    QVERIFY (s.blockedBy (tune).isEmpty ());   // ancora da fare: nessun avviso
    s.setOutcome (ptt, Outcome::Failed);
    QCOMPARE (s.blockedBy (tune), QStringList {s.step (ptt).title});
    s.setOutcome (9, Outcome::Skipped);   // ft8_decodes
    QCOMPARE (s.blockedBy (qso).size (), 2);
    s.setOutcome (ptt, Outcome::Passed);
    QCOMPARE (s.blockedBy (qso), QStringList {s.step (9).title});
    QVERIFY (s.blockedBy (0).isEmpty ());
    QVERIFY (s.blockedBy (-1).isEmpty ());
  }

  void reportHasVersionDateAndOutcomes ()
  {
    Session s;
    s.setOutcome (0, Outcome::Passed, "COM5, 115200");
    s.setOutcome (1, Outcome::Failed, "riga uno\r\nriga due");
    s.setOutcome (2, Outcome::Skipped);
    QDateTime const t {QDate {2026, 12, 10}, QTime {6, 30, 5}, Qt::UTC};
    auto const r = s.report ("1.7.1", t);
    QVERIFY (r.contains ("IC-7300"));
    QVERIFY (r.contains ("Version: 1.7.1"));
    QVERIFY (r.contains ("2026-12-10 06:30:05 UTC"));
    QVERIFY (r.contains ("Passed 1, failed 1, skipped 1, not done 13 (of 16)"));
    QVERIFY (r.contains ("1. [PASSED] CAT over USB (cat_usb)"));
    QVERIFY (r.contains ("2. [FAILED]"));
    QVERIFY (r.contains ("3. [SKIPPED]"));
    QVERIFY (r.contains ("16. [NOT DONE] Frequency after a band change (band_return)"));
    QVERIFY (r.contains ("Note: COM5, 115200"));
    QVERIFY (r.contains ("Note: riga uno\n         riga due\n"));   // nota su più righe rientrata
    QVERIFY (!r.contains ('\r'));
    QVERIFY (r.contains ("never transmits"));
    QCOMPARE (Session::reportFileName (t), QStringLiteral ("collaudo-IC7300-20261210-063005.txt"));
  }
};

QTEST_GUILESS_MAIN (TestNbmIc7300Checkup)
#include "test_nbm_ic7300_checkup.moc"
