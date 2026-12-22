// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 101): collaudo delle impostazioni di Wait & Pounce e del tasto destro su «Abilita TX».
// IC8TEM: «mi raccomando al commit per cui io clicco sul tasto destro "abilita tx" e il programma resta in attesa di
// quel dx che è scritto nella casella del nominativo; poi con un commit fai un collaudo delle impostazioni del wait
// and pounce». Qui la logica pura; la prova a vista e' NBM_WP_CHECK (widgets/mainwindow_waitpounce.cpp).
#include <QtTest/QtTest>

#include "widgets/NbmAutoSeqRepeat.hpp"
#include "widgets/NbmCallArm.hpp"
#include "widgets/NbmHunt.hpp"
#include "widgets/NbmJtdxSeq.hpp"
#include "widgets/NbmWaitPounce.hpp"
#include "WaitFeaturePolicy.hpp"

using nbm::CallArm;
using nbm::CallArmAction;
using nbm::CallArmContext;
using nbm::CallArmState;
namespace rep = nbm::repeat;
namespace wp = nbm::wp;

namespace
{
  rep::Context ft8Calling ()
  {
    rep::Context c;
    c.maxRepeats = 4;
    c.txEnabled = true;
    c.autoSeq = true;
    c.mode = QStringLiteral ("FT8");
    c.ntx = 1;
    return c;
  }

  // una TX ogni due periodi (FT8: 30 s) per n volte; torna l'esito dell'ultima e quante TX sono partite prima di uno stop
  rep::Outcome transmit (rep::Context const& c, rep::State & s, int n, int * sentBeforeStop = nullptr,
                         QString const& msg = QStringLiteral ("IK0PRV IC8TEM JN70"), double tr = 15.0)
  {
    rep::Outcome last = rep::Outcome::NotApplicable;
    qint64 t = 1000000;
    for (int i = 0; i < n; ++i, t += qint64 (2000 * tr))
      {
        last = rep::onTxStart (c, msg, t, tr, s);
        if (last == rep::Outcome::Stop || last == rep::Outcome::BackToCq)
          {
            if (sentBeforeStop) *sentBeforeStop = i + 1;
            return last;
          }
      }
    if (sentBeforeStop) *sentBeforeStop = n;
    return last;
  }

  // voce 520: i periodi di TX nello stesso ordine di MainWindow::guiUpdate. Prima del PTT si chiede wouldStop; se la TX parte si conta.
  struct OnAir
  {
    int ptt {0};         // volte che si e' acceso il PTT
    int whole {0};       // TX partite e non fermate dal limite
    bool stopped {false};
  };

  // busy: periodi di TX (da 0) in cui il DX lavora un altro
  OnAir run (rep::Context c, rep::State & s, int periods, QString const& box = QStringLiteral ("IK0PRV IC8TEM JN70"),
             double tr = 15.0, QSet<int> const& busy = {}, qint64 start = 1000000)
  {
    OnAir a;
    qint64 t = start;
    for (int i = 0; i < periods && !a.stopped; ++i, t += qint64 (2000 * tr))
      {
        c.dxBusy = busy.contains (i);
        if (rep::wouldStop (c, box, t, tr, s)) {a.stopped = true; break;}
        ++a.ptt;
        auto const o = rep::onTxStart (c, box, t + 60, tr, s, box);
        if (o == rep::Outcome::Stop) a.stopped = true;   // PTT a vuoto
        else ++a.whole;
      }
    return a;
  }

  CallArmContext ctxAt (qint64 nowMs, bool tx, int watchdog = 6, double tr = 15.0)
  {
    CallArmContext c;
    c.nowMs = nowMs;
    c.trPeriod = tr;
    c.watchdogMinutes = watchdog;
    c.txEnabled = tx;
    return c;
  }
}

class TestNbmWpCollaudo : public QObject
{
  Q_OBJECT

private slots:
  // ---- pulsante / voce di menu W&P (nbmWaitPounceClick) ----
  void clickWithCqNoneWarnsAndStaysOff ()
  {
    QCOMPARE (wp::clickOutcome (false, true, false, true, false), wp::ClickOutcome::NeedCqMode);
    // gia' acceso con «CQ: Nessuna» (cambiata dopo): il clic lo spegne
    QCOMPARE (wp::clickOutcome (true, true, false, true, false), wp::ClickOutcome::Disarm);
  }

  void clickArmsAndDisarms ()
  {
    QCOMPARE (wp::clickOutcome (false, false, false, true, false), wp::ClickOutcome::Arm);
    QCOMPARE (wp::clickOutcome (true, false, false, true, false), wp::ClickOutcome::Disarm);
    QCOMPARE (wp::clickOutcome (true, false, true, true, false), wp::ClickOutcome::Disarm);
  }

  void clickRefusedWithTxOnFoxOrWaitOff ()
  {
    QCOMPARE (wp::clickOutcome (false, false, true, true, false), wp::ClickOutcome::TxBusy);
    QCOMPARE (wp::clickOutcome (false, false, false, false, false), wp::ClickOutcome::Unavailable);
    QCOMPARE (wp::clickOutcome (false, false, false, true, true), wp::ClickOutcome::Unavailable);
  }

  void buttonAndMenuFollowTheAction ()
  {
    QAction a {QStringLiteral ("Wait and Pounce"), nullptr};
    a.setObjectName (QStringLiteral ("nbmActWaitPounce"));
    a.setCheckable (true);
    QWidget w;
    auto * b1 = wp::makeButton (&a, &w, QStringLiteral ("uno"));
    auto * b2 = wp::makeButton (&a, &w, QStringLiteral ("due"));
    wp::setViewHidden (b2, true);
    wp::sync (&a, {b1, b2}, true, true, true);
    QVERIFY (a.isChecked () && b1->isChecked () && b2->isChecked ());
    QVERIFY (!b1->isHidden () && b2->isHidden ());   // la vista che lo nasconde vince
    wp::sync (&a, {b1, b2}, false, false, false);     // modo senza W&P (WSPR) e funzioni Wait spente
    QVERIFY (!a.isChecked () && !a.isEnabled () && !a.isVisible () && b1->isHidden ());
  }

  // la tendina «CQ:» conta se e' nascosta lei (modo, Auto Seq), non se la vista nasconde la scheda che la contiene
  void cqComboHiddenByTheViewStillCounts ()
  {
    QWidget tab;
    auto * combo = new QWidget {&tab};
    QVERIFY (wp::selfShown (combo));
    tab.hide ();                     // vista compatta / MSHV / JTDX: scheda nascosta
    QVERIFY (wp::selfShown (combo));
    combo->setVisible (false);       // modo senza risposta al CQ, o Auto Seq spento
    QVERIFY (!wp::selfShown (combo));
    combo->setVisible (true);
    QVERIFY (wp::selfShown (combo));
    QVERIFY (!wp::selfShown (nullptr));
    QVERIFY (wp::respondAvailable (combo, false));
    QVERIFY (!wp::respondAvailable (combo, true));   // modo SWL: W&P dormiente
  }

  void modesWithWaitAndPounce ()
  {
    for (auto const* m : {"FT8", "FT4", "FST4", "Q65", "MSK144", "JT65", "JT9"})
      QVERIFY2 (wp::modeHasWaitPounce (QString::fromLatin1 (m)), m);
    for (auto const* m : {"WSPR", "FST4W", "Echo", "JT4", "FreqCal", ""})
      QVERIFY2 (!wp::modeHasWaitPounce (QString::fromLatin1 (m)), m);
    // la politica di WSJT-X (avviso su Abilita TX) vale negli stessi modi, JT4 a parte
    QVERIFY (wait_and_reply_mode_supported (QStringLiteral ("MSK144")));
    QVERIFY (!wait_and_reply_mode_supported (QStringLiteral ("WSPR")));
  }

  // ---- Auto Seq: ripetizioni senza risposta, «poi CQ» ----
  void repeatsStopAfterLimit ()
  {
    rep::State s;
    int sent = 0;
    QCOMPARE (transmit (ft8Calling (), s, 20, &sent), rep::Outcome::Stop);
    QCOMPARE (sent, 5);                 // 4 ripetizioni, la quinta TX parte e poi si ferma
    QCOMPARE (s.count, 0);              // conto azzerato
  }

  void repeatsThenCq ()
  {
    auto c = ft8Calling ();
    c.thenCq = true;
    rep::State s;
    int sent = 0;
    QCOMPARE (transmit (c, s, 20, &sent), rep::Outcome::BackToCq);
    QCOMPARE (sent, 5);
  }

  void repeatsZeroMeansNever ()
  {
    auto c = ft8Calling ();
    c.maxRepeats = 0;
    rep::State s;
    QCOMPARE (transmit (c, s, 40), rep::Outcome::NotApplicable);
  }

  void repeatsOnlyConsecutive ()
  {
    auto const c = ft8Calling ();
    rep::State s;
    qint64 t = 0;
    for (int i = 0; i < 4; ++i, t += 30000) QCOMPARE (rep::onTxStart (c, QStringLiteral ("K1ABC IC8TEM JN70"), t + 1, 15.0, s), rep::Outcome::Counted);
    QCOMPARE (s.count, 4);
    t += 60000;   // una pausa di due cicli: si riparte da 1
    QCOMPARE (rep::onTxStart (c, QStringLiteral ("K1ABC IC8TEM JN70"), t, 15.0, s), rep::Outcome::Counted);
    QCOMPARE (s.count, 1);
    // un messaggio diverso (il QSO va avanti) riparte da 1
    QCOMPARE (rep::onTxStart (c, QStringLiteral ("K1ABC IC8TEM R-10"), t + 30000, 15.0, s), rep::Outcome::Counted);
    QCOMPARE (s.count, 1);
  }

  void repeatsNotApplicable_data ()
  {
    QTest::addColumn<int> ("what");
    QTest::newRow ("Abilita TX spento") << 0;
    QTest::newRow ("Auto Seq spento") << 1;
    QTest::newRow ("Accorda") << 2;
    QTest::newRow ("Multi Answer") << 3;
    QTest::newRow ("attivita speciale") << 4;
    QTest::newRow ("modo Q65") << 5;
    QTest::newRow ("Tx4 RR73") << 6;
    QTest::newRow ("Tx5 testo libero") << 7;
    QTest::newRow ("Tx6 CQ") << 8;
    QTest::newRow ("messaggio CQ") << 9;
    QTest::newRow ("aggancio voce 90 che chiama") << 10;
  }

  void repeatsNotApplicable ()
  {
    QFETCH (int, what);
    auto c = ft8Calling ();
    QString msg = QStringLiteral ("K1ABC IC8TEM JN70");
    switch (what)
      {
      case 0: c.txEnabled = false; break;
      case 1: c.autoSeq = false; break;
      case 2: c.tune = true; break;
      case 3: c.multiAnswer = true; break;
      case 4: c.specialOperation = true; break;
      case 5: c.mode = QStringLiteral ("Q65"); break;
      case 6: c.ntx = 4; break;
      case 7: c.ntx = 5; break;
      case 8: c.ntx = 6; break;
      case 9: msg = QStringLiteral ("CQ IC8TEM JN70"); break;
      case 10: c.callArmCalling = true; break;
      }
    QVERIFY (!rep::applies (c, msg));
    rep::State s;
    QCOMPARE (transmit (c, s, 30, nullptr, msg), rep::Outcome::NotApplicable);
  }

  void repeatsAppliesInFt4AndFt2 ()
  {
    for (auto const* m : {"FT4", "FT2"})
      {
        auto c = ft8Calling ();
        c.mode = QString::fromLatin1 (m);
        rep::State s;
        int sent = 0;
        QCOMPARE (transmit (c, s, 20, &sent, QStringLiteral ("K1ABC IC8TEM JN70"), 7.5), rep::Outcome::Stop);
        QCOMPARE (sent, 5);
      }
  }

  // ---- voce 520 (registro di IW2DNI): lo stop si decide prima del PTT ----
  void lastRepeatWholeNextNoPtt_data ()
  {
    QTest::addColumn<QString> ("mode");
    QTest::addColumn<double> ("tr");
    QTest::addColumn<int> ("repeats");
    QTest::newRow ("FT8, 4 di serie") << "FT8" << 15.0 << 4;
    QTest::newRow ("FT8, 1") << "FT8" << 15.0 << 1;
    QTest::newRow ("FT4, 4") << "FT4" << 7.5 << 4;
    QTest::newRow ("FT2, 20") << "FT2" << 3.75 << 20;
  }

  void lastRepeatWholeNextNoPtt ()
  {
    QFETCH (QString, mode);
    QFETCH (double, tr);
    QFETCH (int, repeats);
    auto c = ft8Calling ();
    c.mode = mode;
    c.maxRepeats = repeats;
    rep::State s;
    auto const a = run (c, s, 40, QStringLiteral ("IK0PRV IC8TEM JN70"), tr);
    QVERIFY (a.stopped);
    QCOMPARE (a.whole, repeats);   // l'ultima permessa va in aria per intero
    QCOMPARE (a.ptt, repeats);     // quella dopo non accende il PTT
  }

  void wouldStopLeavesTheCountAlone ()
  {
    auto const c = ft8Calling ();
    rep::State s;
    run (c, s, 4);
    QCOMPARE (s.count, 4);
    auto const t = s.lastMs + 29940;
    for (int i = 0; i < 3; ++i) QVERIFY (rep::wouldStop (c, QStringLiteral (" IK0PRV  IC8TEM JN70 "), t, 15.0, s));
    QCOMPARE (s.count, 4);
    // dopo lo stop MainWindow azzera: Abilita TX riparte da capo
    s.reset ();
    QVERIFY (!rep::wouldStop (c, QStringLiteral ("IK0PRV IC8TEM JN70"), t, 15.0, s));
  }

  // la casella Tx e' cambiata ma il messaggio in aria e' lo stesso (testo tagliato a 37 caratteri): wouldStop non lo vede,
  // resta la rete a TX partita
  void sameMessageFromAnotherBoxStillStops ()
  {
    auto const c = ft8Calling ();
    QString const msg = QStringLiteral ("IK0PRV IC8TEM JN70"), other = QStringLiteral ("IK0PRV IC8TEM JN70 XX");
    rep::State s;
    run (c, s, 4);
    auto const t = s.lastMs + 29940;
    QVERIFY (!rep::wouldStop (c, other, t, 15.0, s));
    QCOMPARE (rep::onTxStart (c, msg, t + 60, 15.0, s, other), rep::Outcome::Stop);
    QCOMPARE (s.count, 0);
    QVERIFY (s.text.isEmpty ());
  }

  // cambio di nominativo in corsa (voce 555), QSO che va avanti, giro saltato: il messaggio nuovo parte sempre
  void wouldStopOnlyForTheSameRepeatedMessage ()
  {
    auto const c = ft8Calling ();
    rep::State s;
    run (c, s, 4);
    auto const t = s.lastMs + 29940;
    QVERIFY (rep::wouldStop (c, QStringLiteral ("IK0PRV IC8TEM JN70"), t, 15.0, s));
    QVERIFY (!rep::wouldStop (c, QStringLiteral ("K1ABC IC8TEM JN70"), t, 15.0, s));     // un altro DX
    auto next = c;
    next.ntx = 3;
    QVERIFY (!rep::wouldStop (next, QStringLiteral ("IK0PRV IC8TEM R-10"), t, 15.0, s)); // il QSO va avanti
    QVERIFY (!rep::wouldStop (c, QStringLiteral ("IK0PRV IC8TEM JN70"), t + 30000, 15.0, s));   // un giro saltato
    QVERIFY (!rep::wouldStop (c, QString {}, t, 15.0, s));
  }

  void wouldStopSameLimitsAsTheRule_data () {repeatsNotApplicable_data ();}

  void wouldStopSameLimitsAsTheRule ()
  {
    QFETCH (int, what);
    rep::State s;
    run (ft8Calling (), s, 4);
    auto c = ft8Calling ();
    QString msg = QStringLiteral ("IK0PRV IC8TEM JN70");
    switch (what)
      {
      case 0: c.txEnabled = false; break;
      case 1: c.autoSeq = false; break;
      case 2: c.tune = true; break;
      case 3: c.multiAnswer = true; break;         // anche con la Multi Answer a uno slot
      case 4: c.specialOperation = true; break;    // Fox, Hound, contest
      case 5: c.mode = QStringLiteral ("Q65"); break;
      case 6: c.ntx = 4; break;
      case 7: c.ntx = 5; break;
      case 8: c.ntx = 6; break;
      case 9: msg = s.text = QStringLiteral ("CQ IC8TEM JN70"); break;
      case 10: c.callArmCalling = true; break;
      }
    QVERIFY (!rep::wouldStop (c, msg, s.lastMs + 29940, 15.0, s));
  }

  // «poi CQ»: la TX parte lo stesso (col CQ), quindi il PTT serve
  void wouldStopNeverWithThenCq ()
  {
    auto c = ft8Calling ();
    c.thenCq = true;
    rep::State s;
    run (c, s, 4);
    QVERIFY (!rep::wouldStop (c, QStringLiteral ("IK0PRV IC8TEM JN70"), s.lastMs + 29940, 15.0, s));
    QCOMPARE (rep::onTxStart (c, QStringLiteral ("IK0PRV IC8TEM JN70"), s.lastMs + 30000, 15.0, s), rep::Outcome::BackToCq);
  }

  void callsWhileDxWorksAnotherAreNotCounted ()
  {
    rep::State s;
    auto a = run (ft8Calling (), s, 40, QStringLiteral ("IK0PRV IC8TEM JN70"), 15.0, {0, 1, 3});
    QVERIFY (a.stopped);
    QCOMPARE (a.whole, 7);    // 4 contate + 3 col DX occupato
    QCOMPARE (a.ptt, 7);
    // finite le ripetizioni col DX occupato si chiama ancora: ci si ferma quando torna libero e non risponde
    s.reset ();
    a = run (ft8Calling (), s, 40, QStringLiteral ("IK0PRV IC8TEM JN70"), 15.0, {4, 5});
    QCOMPARE (a.ptt, 6);
    QVERIFY (a.stopped);
    // dal Tx3 il QSO e' avviato: si contano tutte
    s.reset ();
    auto c = ft8Calling ();
    c.ntx = 3;
    a = run (c, s, 40, QStringLiteral ("IK0PRV IC8TEM R-10"), 15.0, {0, 1, 2, 3, 4, 5});
    QCOMPARE (a.ptt, 4);
  }

  void dxWorkingOther ()
  {
    namespace js = nbm::jtdxseq;
    auto const base = [] (QString const& c) {return c;};
    QString const dx = QStringLiteral ("IK0PRV"), me = QStringLiteral ("IC8TEM");
    qint64 const t0 = qint64 (12) * 3600000;
    js::BusyState b;
    js::noteBusy (b, QStringLiteral ("K1ABC IK0PRV -12"), dx, me, +base, t0 + 14000, QStringLiteral ("120000"));
    QVERIFY (js::workingOther (b, dx, t0 + 15100, 15.0));
    QVERIFY (!js::workingOther (b, QStringLiteral ("K9XYZ"), t0 + 15100, 15.0));   // un altro DX nella casella
    QVERIFY (!js::workingOther (b, QString {}, t0 + 15100, 15.0));
    QVERIFY (!js::workingOther (b, dx, t0 + 45100, 15.0));                         // non lo sento piu' da un giro
    js::noteBusy (b, QStringLiteral ("K1ABC IK0PRV RR73"), dx, me, +base, t0 + 44000, QStringLiteral ("120030"));
    QVERIFY (!js::workingOther (b, dx, t0 + 45100, 15.0));                         // ha chiuso con l'altro
    // riga delle 12:00:00 arrivata tardi, a TX gia' partita (12:00:16): vale per quel giro, non per la TX delle 12:00:45
    js::BusyState late;
    js::noteBusy (late, QStringLiteral ("K1ABC IK0PRV -12"), dx, me, +base, t0 + 16500, QStringLiteral ("120000"));
    QVERIFY (js::workingOther (late, dx, t0 + 17000, 15.0));
    QVERIFY (!js::workingOther (late, dx, t0 + 45000, 15.0));
    // a cavallo della mezzanotte, e in FT4 (periodo di 7,5 s scritto in secondi interi)
    js::BusyState night;
    js::noteBusy (night, QStringLiteral ("K1ABC IK0PRV -12"), dx, me, +base, qint64 (86399000), QStringLiteral ("235945"));
    QVERIFY (js::workingOther (night, dx, qint64 (86400000) + 100, 15.0));
    js::BusyState ft4;
    js::noteBusy (ft4, QStringLiteral ("K1ABC IK0PRV -12"), dx, me, +base, t0 + 13000, QStringLiteral ("120007"));
    QVERIFY (js::workingOther (ft4, dx, t0 + 15100, 7.5));
    QVERIFY (!js::workingOther (ft4, dx, t0 + 30100, 7.5));
    // DX a slot multipli: lavora sempre qualcuno, si contano come prima
    js::noteBusy (b, QStringLiteral ("K1ABC RR73; W9XYZ <IK0PRV> -10"), dx, me, +base, t0 + 74000, QStringLiteral ("120100"));
    js::noteBusy (b, QStringLiteral ("W9XYZ IK0PRV -10"), dx, me, +base, t0 + 104000, QStringLiteral ("120130"));
    QVERIFY (!js::workingOther (b, dx, t0 + 105100, 15.0));
  }

  // ---- watchdog dell'aggancio ----
  void watchdogCycles ()
  {
    QCOMPARE (CallArm::maxCycles (6, 15.0), 12);   // FT8: 6 min = 12 TX
    QCOMPARE (CallArm::maxCycles (6, 7.5), 24);    // FT4
    QCOMPARE (CallArm::maxCycles (0, 15.0), 12);   // watchdog spento: 6 min, mai all'infinito
    QCOMPARE (CallArm::maxCycles (1, 60.0), 1);    // almeno una TX
  }

  // ---- tasto destro su Abilita TX: in attesa del DX della casella, TX per il watchdog, di nuovo in attesa ----
  void rightClickWaitsForTheDxCall ()
  {
    CallArm a;
    QVERIFY (!a.toggle (QString {}));               // casella vuota: niente
    QVERIFY (!a.toggle (QStringLiteral ("CQ")));    // non un nominativo
    QVERIFY (a.toggle (QStringLiteral (" ik0prv ")));
    QCOMPARE (a.state (), CallArmState::Waiting);
    QCOMPARE (a.call (), QStringLiteral ("IK0PRV"));
    // altri nominativi: niente
    QVERIFY (!a.offerDecode (QStringLiteral ("CQ IZ8ABC JN70"), QStringLiteral ("IC8TEM"), 0));
    QCOMPARE (a.onDecodeComplete (ctxAt (0, false)), CallArmAction::None);
    QCOMPARE (a.state (), CallArmState::Waiting);
    // lui, anche se la riga sarebbe nascosta dai filtri (l'offerta avviene prima dei filtri)
    QVERIFY (a.offerDecode (QStringLiteral ("CQ DX IK0PRV JN61"), QStringLiteral ("IC8TEM"), 3));
    QCOMPARE (a.candidate (), 3);
    QCOMPARE (a.onDecodeComplete (ctxAt (0, false)), CallArmAction::Fire);
    QCOMPARE (a.state (), CallArmState::Calling);
  }

  void callsForTheWholeWatchdogThenWaitsAgain ()
  {
    CallArm a;
    a.arm (QStringLiteral ("IK0PRV"));
    a.offerDecode (QStringLiteral ("CQ IK0PRV JN61"), QStringLiteral ("IC8TEM"), 0);
    qint64 t = 15000 * 1000;
    QCOMPARE (a.onDecodeComplete (ctxAt (t, false)), CallArmAction::Fire);
    // in parallelo la regola delle ripetizioni (4 di serie): con l'aggancio che chiama non conta (voce 101)
    auto rc = ft8Calling ();
    rc.callArmCalling = true;
    rep::State rs;
    int tx = 0;
    CallArmAction act = CallArmAction::None;
    for (int i = 0; i < 100 && a.state () == CallArmState::Calling; ++i)
      {
        QCOMPARE (rep::onTxStart (rc, QStringLiteral ("IK0PRV IC8TEM JN70"), t, 15.0, rs), rep::Outcome::NotApplicable);
        ++tx;
        t += 30000;
        act = a.onDecodeComplete (ctxAt (t, true));
      }
    QCOMPARE (act, CallArmAction::GiveUp);
    QCOMPARE (tx, 12);                               // watchdog 6 min in FT8: 12 TX, non 5
    QCOMPARE (a.state (), CallArmState::Waiting);    // resta armato, di nuovo in attesa
    QVERIFY (a.armed ());
    // prima della voce 101 le ripetizioni avrebbero fermato la TX alla quinta
    auto before = ft8Calling ();
    rep::State bs;
    int sent = 0;
    QCOMPARE (transmit (before, bs, 12, &sent), rep::Outcome::Stop);
    QCOMPARE (sent, 5);
    // lo rivede: chiama di nuovo
    a.offerDecode (QStringLiteral ("CQ IK0PRV JN61"), QStringLiteral ("IC8TEM"), 0);
    QCOMPARE (a.onDecodeComplete (ctxAt (t + 30000, false)), CallArmAction::Fire);
    QCOMPARE (a.fires (), 2);
  }

  void disarmByRightClickHaltAndLog ()
  {
    CallArm a;
    a.toggle (QStringLiteral ("IK0PRV"));
    QVERIFY (!a.toggle (QStringLiteral ("IK0PRV")));   // secondo tasto destro
    QVERIFY (!a.armed ());
    a.toggle (QStringLiteral ("IK0PRV"));
    QVERIFY (a.halt ());                                // Halt TX
    QVERIFY (!a.armed ());
    QVERIFY (!a.halt ());
    a.toggle (QStringLiteral ("IK0PRV"));
    QVERIFY (!a.qsoLogged (QStringLiteral ("K1ABC")));  // QSO con un altro: resta
    QVERIFY (a.qsoLogged (QStringLiteral ("IK0PRV/P")));
    QVERIFY (!a.armed ());
  }

  void noFireWhileBlockedOrBusy ()
  {
    CallArm a;
    a.arm (QStringLiteral ("IK0PRV"));
    a.offerDecode (QStringLiteral ("CQ IK0PRV JN61"), QString {}, 0);
    auto c = ctxAt (0, false);
    c.blocked = true;   // Fox/Hound, Multi Answer, Caccia W&P+
    QCOMPARE (a.onDecodeComplete (c), CallArmAction::None);
    a.offerDecode (QStringLiteral ("CQ IK0PRV JN61"), QString {}, 0);
    c.blocked = false;
    c.busyOtherQso = true;
    QCOMPARE (a.onDecodeComplete (c), CallArmAction::None);
    QCOMPARE (a.state (), CallArmState::Waiting);
  }

  // ---- Caccia W&P+ ----
  void huntQueueFirstAndNoDupes ()
  {
    nbm::HuntSettings s;
    s.queue = QStringList {QStringLiteral ("VK9XX"), QStringLiteral ("ZL1AA")};
    nbm::HuntCandidate c;
    c.call = QStringLiteral ("ZL1AA");
    QCOMPARE (nbm::huntScore (s, c, nullptr), 100000 - 1);
    c.workedCallBand = true;
    QCOMPARE (nbm::huntScore (s, c, nullptr), -1);      // mai un doppio sulla banda, nemmeno in coda
    s.queueOn = false;
    c.workedCallBand = false;
    QCOMPARE (nbm::huntScore (s, c, nullptr), -1);      // coda spenta e niente di nuovo: non si chiama
  }

  void huntFilters ()
  {
    nbm::HuntSettings s;
    nbm::HuntCandidate c;
    c.call = QStringLiteral ("JA1ABC");
    c.newDxcc = true;
    c.snr = -10;
    c.continent = QStringLiteral ("AS");
    QVERIFY (nbm::huntScore (s, c, nullptr) > 2000);   // DXCC nuovo: 3000 + SNR
    s.minSnr = -5;
    QCOMPARE (nbm::huntScore (s, c, nullptr), -1);      // SNR minimo
    s.minSnr = -18;
    s.lotwOnly = true;
    QCOMPARE (nbm::huntScore (s, c, nullptr), -1);      // solo LoTW
    c.lotw = true;
    QVERIFY (nbm::huntScore (s, c, nullptr) > 0);
    s.continents = QStringLiteral ("EU NA");
    QCOMPARE (nbm::huntScore (s, c, nullptr), -1);      // continenti scelti
    s.continents = QStringLiteral ("!MY");
    s.myContinent = QStringLiteral ("AS");
    QCOMPARE (nbm::huntScore (s, c, nullptr), -1);      // fuori dal mio continente
    s.myContinent = QStringLiteral ("EU");
    QVERIFY (nbm::huntScore (s, c, nullptr) > 0);
  }

  void huntPriorities ()
  {
    nbm::HuntSettings s;
    nbm::HuntCandidate dxcc, grid, call, caller;
    dxcc.call = QStringLiteral ("A1AA");  dxcc.newDxcc = true;  dxcc.snr = -20 + 5;
    grid.call = QStringLiteral ("B1BB");  grid.newGridBand = true; grid.snr = 10;
    call.call = QStringLiteral ("C1CC");  call.newCallBand = true; call.snr = 20;
    caller.call = QStringLiteral ("D1DD"); caller.callsMe = true; caller.snr = -25;
    int const sd = nbm::huntScore (s, dxcc, nullptr), sg = nbm::huntScore (s, grid, nullptr),
      sc = nbm::huntScore (s, call, nullptr), sm = nbm::huntScore (s, caller, nullptr);
    QVERIFY (sm > sd && sd > sg && sg > sc && sc > 0);   // chi mi chiama, poi DXCC, locatore, nominativo nuovo
    s.answerCallers = false;
    QCOMPARE (nbm::huntScore (s, caller, nullptr), -1);
    // PSK Reporter: chi mi ha sentito passa avanti a parita' di novita'
    nbm::HuntCandidate heard = call;
    heard.call = QStringLiteral ("E1EE");
    heard.heardMe = true;
    heard.snr = -10;
    QVERIFY (nbm::huntScore (s, heard, nullptr) > nbm::huntScore (s, call, nullptr));
    // il piu' lontano
    s.newDxcc = s.newGridBand = false;
    s.farthest = true;
    nbm::HuntCandidate nearC, farC;
    nearC.call = QStringLiteral ("F1FF"); nearC.km = 800;  nearC.snr = 0;
    farC.call = QStringLiteral ("G1GG");  farC.km = 9000;  farC.snr = 0;
    QString why;
    QVERIFY (nbm::huntScore (s, farC, &why) > nbm::huntScore (s, nearC, nullptr));
    QVERIFY (why.contains (QStringLiteral ("9000")));
  }

  // voce 133: «Quando chiamo CQ, rispondi a tutti»: spenta di serie (Caccia come prima); accesa, chi mi chiama gia' a
  // log sulla banda viene risposto; i CQ degli altri gia' a log restano esclusi
  void huntAnswerAllCallers ()
  {
    nbm::HuntSettings s;
    QVERIFY (!s.answerAllCallers);
    nbm::HuntCandidate me;
    me.call = QStringLiteral ("SP9ABC");
    me.callsMe = true;
    me.workedCallBand = true;
    QCOMPARE (nbm::huntScore (s, me, nullptr), -1);
    s.answerAllCallers = true;
    QVERIFY (nbm::huntScore (s, me, nullptr) > 49000);
    me.callsMe = false;
    me.newDxcc = true;
    QCOMPARE (nbm::huntScore (s, me, nullptr), -1);
    // decisione dei filtri «gia' a log» per la stessa riga
    wp::WorkedFilters w;
    w.onBand = true;
    wp::ReplyFacts f;
    f.repliesToMyCq = true;
    f.workedOnBand = true;
    QVERIFY (wp::answerReply (true, f, w));
    QVERIFY (!wp::answerReply (false, f, w));
  }
};

QTEST_MAIN (TestNbmWpCollaudo)
#include "test_nbm_wp_collaudo.moc"
