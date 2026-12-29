// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voci 693, 694, 695 e 697, dal registro di IU1DOF): doppio clic su una stazione con la Multi Answer accesa.
// Le decisioni sono provate per intero; che la finestra principale le usi si legge dal sorgente (MainWindow non si apre qui).
#include <QtTest>
#include <QFile>

#include "widgets/NbmAutoSeqRepeat.hpp"
#include "widgets/NbmMaLogic.hpp"

using namespace nbm::ma;

namespace
{
  struct Entry
  {
    QString call;
    int score {0};
    qint64 ms {0};
    bool qso {false};
    int path {0};
    int trendAdj {0};
    bool clicked {false};
    bool bye {false};      // voce 831
  };

  struct Slot
  {
    QString call;
    QString sent, rcvd;
    int state {0};
    int tries {0};
    bool logged {false};
    QString rr73At;
    bool rFirst {false};
    bool tx1 {false};
    QString since;
    bool answered {false};
    bool clicked {false};
  };

  Entry entry (char const * call, int score, bool clicked = false, bool qso = false)
  {
    Entry e;
    e.call = QLatin1String (call);
    e.score = score;
    e.clicked = clicked;
    e.qso = qso;
    return e;
  }

  QString source (char const * name)
  {
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/") + QLatin1String (name)};
    return f.open (QIODevice::ReadOnly) ? QString::fromUtf8 (f.readAll ()).remove ('\r') : QString {};
  }

  // il corpo di una funzione, senza i commenti
  QString body (QString const& text, char const * signature)
  {
    int const from = text.indexOf (QLatin1String (signature));
    if (from < 0) return {};
    QStringList out;
    for (auto const& line : text.mid (from, text.indexOf (QStringLiteral ("\n}\n"), from) - from).split ('\n'))
      out << line.section (QStringLiteral ("//"), 0, 0);
    return out.join ('\n');
  }

  auto const any = [] (Entry const&) {return true;};
}

class TestNbmMaClick : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // 17:30:39 e 17:50:06: clic su A33AA a TX ferma, e al periodo dopo in aria andava «CQ IU1DOF JN34»
  void txOffAnswersAtOnce ()
  {
    ClickFacts f;
    f.txWasOff = true;
    QCOMPARE (clickStep (f), ClickStep::Now);
    f.busy = true;                  // DJ1FH chiamato prima, che non rispondeva
    QCOMPARE (clickStep (f), ClickStep::Now);
    f.answered = true;              // TX fermata dall'operatore a meta' QSO: sceglie lui
    QCOMPARE (clickStep (f), ClickStep::Now);
    f.ft = false;                   // Q65 Pile-up
    QCOMPARE (clickStep (f), ClickStep::Now);
  }

  // il CQ acceso e in attesa del mio periodo: il clic non aspetta la decodifica (17:55:15, «parte per qualche secondo con cq»)
  void cqWaitingForItsPeriod ()
  {
    ClickFacts f;
    QCOMPARE (clickStep (f), ClickStep::Now);
    f.onAir = f.cqOnAir = true;     // CQ gia' in aria: ci pensa la voce 555
    QCOMPARE (clickStep (f), ClickStep::Queue);
    f = {};
    f.ft = false;                   // in Q65 con la TX accesa resta la coda
    QCOMPARE (clickStep (f), ClickStep::Queue);
  }

  // 17:40:25: «clicco 2 volte su a33aa ma rimane piantato su g7mnp»
  void silentTargetLeavesItsPlace ()
  {
    ClickFacts f;
    f.busy = true;
    QCOMPARE (clickStep (f), ClickStep::Now);
    f.onAir = true;
    QCOMPARE (clickStep (f), ClickStep::Now);
    f.hearsMe = false;              // sto trasmettendo nel suo stesso periodo
    QCOMPARE (clickStep (f), ClickStep::AtNextDecode);
    f.busy = false;
    QCOMPARE (clickStep (f), ClickStep::Queue);
  }

  void startedQsoIsFinishedFirst ()
  {
    ClickFacts f;
    f.busy = f.answered = true;
    QCOMPARE (clickStep (f), ClickStep::Queue);
    f.onAir = true;
    f.hearsMe = false;
    QCOMPARE (clickStep (f), ClickStep::Queue);
    f = {};
    f.finishing = true;             // il mio RR73 o 73: mai tagliato, nemmeno se Abilita TX si e' gia' spento da solo
    QCOMPARE (clickStep (f), ClickStep::Queue);
    f.txWasOff = f.onAir = true;
    QCOMPARE (clickStep (f), ClickStep::Queue);
  }

  void clickedGoesBeforeCallers ()
  {
    QList<Entry> q {entry ("S53AK", 3000), entry ("A33AA", 10, true), entry ("DD5DD", 500)};
    QCOMPARE (pickBest (q, any), 0);
    QCOMPARE (pickNext (q, any), 1);
    q << entry ("G7MNP", 1, false, true);   // mi ha gia' mandato R+rapporto: il QSO a meta' si chiude prima
    QCOMPARE (pickNext (q, any), 3);
    QCOMPARE (pickNext (q, [] (Entry const& e) {return !e.clicked && !e.qso;}), 0);
    QCOMPARE (pickNext (QList<Entry> {}, any), -1);
  }

  // revisione: X lasciato tornava «cliccato» o «rispondi subito» e si riprendeva il posto di chi era stato cliccato dopo
  void whoYieldsGoesBehind ()
  {
    QList<Entry> q {entry ("A33AA", 10, true)};
    auto x = entry ("G7MNP", 3000, true);
    QCOMPARE (backToQueue (x).score, 3000);
    x.score = std::numeric_limits<int>::max ();
    q << backToQueue (x);
    QVERIFY (!q.last ().clicked);
    QCOMPARE (pickNext (q, any), 0);
  }

  void delayedChange ()
  {
    QCOMPARE (yieldStep (false, true, true), Yield::Now);
    QCOMPARE (yieldStep (false, true, false), Yield::Later);    // TX fermata: resta il bersaglio, si cambia quando riparte
    QCOMPARE (yieldStep (true, true, true), Yield::Never);      // intanto mi ha risposto
    QCOMPARE (yieldStep (false, false, true), Yield::Never);    // tolta dalla coda: niente CQ al suo posto
    QVERIFY (waitsForMe (entry ("A33AA", 0, true)));
    QVERIFY (waitsForMe (entry ("S53AK", 0, false, true)));     // QSO a meta': si chiude prima di fermare la TX
    QVERIFY (!waitsForMe (entry ("DD5DD", 3000)));
  }

  // voce 697: DX cancellato dopo la sua conferma, il QSO si registra da solo
  void loggedAloneDoesNotTurnTheTxOn ()
  {
    QCOMPARE (loggedStep (false, "K1ABC", QString {}, QString {}, true), LoggedStep::Other);
    QCOMPARE (loggedStep (false, "K1ABC", QString {}, QString {}), LoggedStep::Advance);
    QCOMPARE (loggedStep (false, "K1ABC", "K1ABC", "K1ABC", true), LoggedStep::Advance);
    QCOMPARE (loggedStep (false, "K1ABC", "A33AA", "A33AA", true), LoggedStep::Other);
    QVERIFY (cqAfterLog (true, false, false));    // QSO finito col 73: la TX si riaccende col CQ, come prima
    QVERIFY (!cqAfterLog (true, true, false));    // l'ha spenta l'operatore
    QVERIFY (cqAfterLog (true, true, true));
    QVERIFY (!cqAfterLog (false, false, true));
  }

  void slotOfWhoNeverAnswered ()
  {
    QList<Slot> l;
    QCOMPARE (slotToYield (l), -1);
    for (int i = 0; i < 4; ++i) l << Slot {};
    l[0].answered = true;
    l[1].state = 1;
    l[2].clicked = true;
    l[2].tries = 9;
    QCOMPARE (slotToYield (l), 3);
    l << Slot {};
    l[4].tries = 2;
    QCOMPARE (slotToYield (l), 4);
    l[3].state = 2;
    l[4].answered = true;
    QCOMPARE (slotToYield (l), -1);
  }

  void slotFollowsTheOperatorsRepeats ()
  {
    auto const callsMade = [] (int maxTries, bool chosen) {
        Slot sl;
        sl.tx1 = true;
        for (int n = 1; n <= 60; ++n)
          if (slotStep (sl, QString {}, true, true, QString::number (n), maxTries, false, chosen) == SlotStep::NoAnswer) return n;
        return 0;
      };
    QCOMPARE (callsMade (4, false), 3);     // chi mi chiama: regola della voce 499, com'era
    QCOMPARE (callsMade (20, true), 20);    // chi ho cliccato: le ripetizioni delle Impostazioni
    QCOMPARE (callsMade (2, true), 2);
    QCOMPARE (callsMade (0, true), 0);      // 0 = mai: resta il watchdog
    Slot sl;                                // si lascia solo alla passata finale
    QCOMPARE (slotStep (sl, QString {}, true, false, QStringLiteral ("a"), 1, false, true), SlotStep::Keep);
    QCOMPARE (slotStep (sl, QString {}, false, true, QStringLiteral ("a"), 1, false, true), SlotStep::NoAnswer);
  }

  // a uno slot conta la regola di sempre: 20 chiamate, poi la TX non riparte (17:47-17:48: 4 chiamate e poi il CQ)
  void serialUsesTheRepeatRule ()
  {
    nbm::repeat::Context c;
    c.maxRepeats = 20;
    c.txEnabled = c.autoSeq = true;
    c.mode = QStringLiteral ("FT8");
    auto const text = QStringLiteral ("A33AA IU1DOF JN34");
    nbm::repeat::State s;
    qint64 now = 1000000;
    int calls = 0;
    while (calls < 60 && !nbm::repeat::wouldStop (c, text, now, 15.0, s))
      {
        QCOMPARE (nbm::repeat::onTxStart (c, text, now, 15.0, s, text), nbm::repeat::Outcome::Counted);
        ++calls;
        now += 30000;
      }
    QCOMPARE (calls, 20);
    c.multiAnswer = true;                   // chi non e' stato cliccato: le prove della MA
    QVERIFY (!nbm::repeat::applies (c, text));
  }

  void mainWindowUsesThem ()
  {
    auto const ma = source ("mainwindow_multianswer.cpp"), window = source ("mainwindow.cpp");
    auto const click = body (ma, "bool MainWindow::nbmMaEnqueueClicked");
    QCOMPARE (click.count (QStringLiteral ("nbmMaClickServe (call, txWasOff);")), 2);
    QVERIFY (click.indexOf (QStringLiteral ("txWasOff = !m_auto")) >= 0);
    QVERIFY (click.indexOf (QStringLiteral ("txWasOff = !m_auto")) < click.indexOf (QStringLiteral ("setAutoTxEnabled (true")));
    QCOMPARE (click.count (QStringLiteral ("chosen (e.calledMe);\n")), 2);      // prima scelta, poi TX accesa, poi servita
    QVERIFY (click.lastIndexOf (QStringLiteral ("chosen (e.calledMe);")) < click.lastIndexOf (QStringLiteral ("enableTx ();")));
    QVERIFY (click.lastIndexOf (QStringLiteral ("enableTx ();")) < click.lastIndexOf (QStringLiteral ("nbmMaClickServe (call")));
    QVERIFY (body (ma, "void MainWindow::nbmMaClickServe").contains (QStringLiteral ("nbm::ma::clickStep (f)")));
    auto const step = body (ma, "bool MainWindow::nbmMaComplete");
    int const chosen = step.indexOf (QStringLiteral ("if (nbmMaChosenActive ()) {nbmMaRefresh (); return true;}"));
    QVERIFY (chosen > 0);
    QVERIFY (chosen < step.indexOf (QStringLiteral ("triesLimit (")));
    QVERIFY (step.contains (QStringLiteral ("&& !nbmMaChosenActive ()")));     // W2 non porta via da chi ho scelto
    QVERIFY (step.contains (QStringLiteral ("pickNext (m_nbmMaQueue")));
    QVERIFY (window.contains (QStringLiteral ("rc.multiAnswer = m_nbmMaOn && !nbmMaChosenActive ();")));
    QVERIFY (step.contains (QStringLiteral ("nbm::ma::yieldStep (")));
    QVERIFY (body (ma, "void MainWindow::nbmMaQsoLogged").contains (QStringLiteral ("m_hisCall, alone)")));
    QVERIFY (window.contains (QStringLiteral ("m_openLogQso && m_openLogQso->nbmAlone);")));
    int const next = window.indexOf (QStringLiteral ("if (nbmMaNextChosen ()) return true;"));
    QVERIFY (next > 0);
    QVERIFY (next < window.indexOf (QStringLiteral ("nbmRepeatLimitStop (m_nbmRepeatMsg, rc.maxRepeats);")));
  }
};

QTEST_GUILESS_MAIN (TestNbmMaClick)

#include "test_nbm_ma_click.moc"
