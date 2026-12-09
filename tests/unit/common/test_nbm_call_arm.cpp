// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 90): aggancio di un nominativo col tasto destro su «Abilita TX» (widgets/NbmCallArm)
#include <QtTest>

#include "widgets/NbmCallArm.hpp"

using nbm::CallArm;
using nbm::CallArmAction;
using nbm::CallArmContext;
using nbm::CallArmState;
using nbm::CallArmTexts;

namespace
{
  // FT8: periodi di 15 s, l'ora del periodo n
  qint64 at (int period, int extraMs = 1500) {return qint64 (period) * 15000 + extraMs;}

  CallArmContext ctx (int period, bool tx, int watchdog = 2)
  {
    CallArmContext c;
    c.nowMs = at (period);
    c.trPeriod = 15.0;
    c.watchdogMinutes = watchdog;
    c.txEnabled = tx;
    return c;
  }
}

class TestNbmCallArm : public QObject
{
  Q_OBJECT

private slots:
  // voce 89: scritta e fumetto rifatti solo al cambio di stato sono uguali a quelli rifatti a ogni giro (prima)
  void textsOnlyOnChange ()
  {
    struct Step {bool armed; CallArmState state; QString call; int cycles; int max;};
    QList<Step> const steps {
      {false, CallArmState::Off, {}, 0, 0}, {false, CallArmState::Off, {}, 0, 0},
      {true, CallArmState::Waiting, "K1ABC", 0, 4}, {true, CallArmState::Waiting, "K1ABC", 0, 4},
      {true, CallArmState::Calling, "K1ABC", 1, 4}, {true, CallArmState::Calling, "K1ABC", 1, 4},
      {true, CallArmState::Calling, "K1ABC", 2, 4}, {true, CallArmState::Calling, "K1ABC", 2, 6},
      {true, CallArmState::InQso, "K1ABC", 2, 6}, {true, CallArmState::Waiting, "JA1ZZZ", 0, 6},
      {false, CallArmState::Off, {}, 0, 0}, {true, CallArmState::Waiting, "JA1ZZZ", 0, 6}};
    CallArmTexts cached;
    int changes = 0;
    for (auto const& s : steps)
      {
        changes += cached.update (s.armed, s.state, s.call, s.cycles, s.max);
        QString text, tip;
        CallArmTexts::compute (s.armed, s.state, s.call, s.cycles, s.max, text, tip);   // come a ogni giro, prima
        QCOMPARE (cached.text (), text);
        QCOMPARE (cached.tipSuffix (), tip);
        QVERIFY (tip.startsWith (QStringLiteral ("\n\n▶ ")));
      }
    QCOMPARE (changes, 9);   // 12 giri, 3 senza cambi
    QCOMPARE (cached.text (), QStringLiteral ("Waiting for JA1ZZZ"));
  }

  void armAndDisarm ()
  {
    CallArm a;
    QVERIFY (!a.armed ());
    QVERIFY (!a.toggle (QString {}));          // campo vuoto: non fa nulla
    QVERIFY (!a.toggle (QStringLiteral ("  ")));
    QVERIFY (!a.armed ());
    QVERIFY (a.toggle (QStringLiteral (" k1abc ")));
    QVERIFY (a.armed ());
    QCOMPARE (a.state (), CallArmState::Waiting);
    QCOMPARE (a.call (), QStringLiteral ("K1ABC"));
    QVERIFY (!a.toggle (QStringLiteral ("K1ABC")));   // lo stesso gesto disarma
    QVERIFY (!a.armed ());
    QCOMPARE (a.state (), CallArmState::Off);
    QVERIFY (a.call ().isEmpty ());
  }

  void senderParsing ()
  {
    QCOMPARE (CallArm::senderOf (QStringLiteral ("CQ K1ABC FN42")), QStringLiteral ("K1ABC"));
    QCOMPARE (CallArm::senderOf (QStringLiteral ("CQ DX K1ABC FN42")), QStringLiteral ("K1ABC"));
    QCOMPARE (CallArm::senderOf (QStringLiteral ("CQ POTA K1ABC FN42")), QStringLiteral ("K1ABC"));
    QCOMPARE (CallArm::senderOf (QStringLiteral ("IC8TEM K1ABC -10")), QStringLiteral ("K1ABC"));
    QCOMPARE (CallArm::senderOf (QStringLiteral ("<PJ4/K1ABC> IC8TEM")), QStringLiteral ("IC8TEM"));   // lui destinatario
    QCOMPARE (CallArm::senderOf (QStringLiteral ("IC8TEM <PJ4/K1ABC> R-05")), QStringLiteral ("PJ4/K1ABC"));
    QCOMPARE (CallArm::senderOf (QStringLiteral ("TU; IC8TEM K1ABC 599 NJ")), QStringLiteral ("K1ABC"));
    QCOMPARE (CallArm::senderOf (QStringLiteral ("K1ABC IC8TEM RR73")), QStringLiteral ("IC8TEM"));
    QCOMPARE (CallArm::senderOf (QStringLiteral ("CQ")), QString {});
    QVERIFY (CallArm::sameCall (QStringLiteral ("PJ4/K1ABC"), QStringLiteral ("K1ABC")));
    QVERIFY (CallArm::sameCall (QStringLiteral ("<K1ABC/P>"), QStringLiteral ("k1abc")));
    QVERIFY (!CallArm::sameCall (QStringLiteral ("K1ABD"), QStringLiteral ("K1ABC")));
  }

  // la riga del nominativo agganciato vale anche se i filtri dell'Attivita' di banda la nascondono: la logica
  // la riceve prima dei filtri, e solo se e' lui il mittente
  void decodeEvenIfFiltered ()
  {
    CallArm a;
    QVERIFY (a.arm (QStringLiteral ("K1ABC")));
    QVERIFY (!a.offerDecode (QStringLiteral ("K1ABC IC8TEM RR73"), QStringLiteral ("IC8TEM"), 0));   // lui destinatario
    QVERIFY (!a.offerDecode (QStringLiteral ("CQ K2XYZ FN31"), QStringLiteral ("IC8TEM"), 1));
    QVERIFY (!a.hasCandidate ());
    QVERIFY (a.offerDecode (QStringLiteral ("CQ K1ABC FN42"), QStringLiteral ("IC8TEM"), 2));
    QCOMPARE (a.candidate (), 2);
    QVERIFY (a.offerDecode (QStringLiteral ("IC8TEM K1ABC -10"), QStringLiteral ("IC8TEM"), 3));   // diretta a me: vince
    QVERIFY (a.offerDecode (QStringLiteral ("W1AW K1ABC R-03"), QStringLiteral ("IC8TEM"), 4));
    QCOMPARE (a.candidate (), 3);
    QCOMPARE (a.onDecodeComplete (ctx (10, false)), CallArmAction::Fire);
    QCOMPARE (a.state (), CallArmState::Calling);
    QCOMPARE (a.fires (), 1);
    QVERIFY (!a.hasCandidate ());
    // senza la riga non scatta; con Fox/Hound, Multi Answer o Caccia (bloccato) nemmeno
    CallArm b;
    b.arm (QStringLiteral ("K1ABC"));
    QCOMPARE (b.onDecodeComplete (ctx (10, false)), CallArmAction::None);
    b.offerDecode (QStringLiteral ("CQ K1ABC FN42"), QStringLiteral ("IC8TEM"), 0);
    auto blocked = ctx (10, false);
    blocked.blocked = true;
    QCOMPARE (b.onDecodeComplete (blocked), CallArmAction::None);
    QCOMPARE (b.state (), CallArmState::Waiting);
    b.offerDecode (QStringLiteral ("CQ K1ABC FN42"), QStringLiteral ("IC8TEM"), 0);
    auto busy = ctx (12, false);
    busy.busyOtherQso = true;
    QCOMPARE (b.onDecodeComplete (busy), CallArmAction::None);
  }

  void watchdogCycles ()
  {
    QCOMPARE (CallArm::maxCycles (2, 15.0), 4);    // FT8: 2 minuti = 4 TX
    QCOMPARE (CallArm::maxCycles (6, 15.0), 12);
    QCOMPARE (CallArm::maxCycles (6, 7.5), 24);    // FT4
    QCOMPARE (CallArm::maxCycles (1, 60.0), 1);    // mai meno di una
    QCOMPARE (CallArm::maxCycles (0, 15.0), 12);   // watchdog spento: 6 minuti, mai all'infinito

    CallArm a;
    a.arm (QStringLiteral ("K1ABC"));
    a.offerDecode (QStringLiteral ("CQ K1ABC FN42"), QStringLiteral ("IC8TEM"), 0);
    // scatto alla passata anticipata del periodo 10: la finale dello stesso periodo non conta
    auto early = ctx (10, false);
    early.nowMs = at (10, -2500);
    QCOMPARE (a.onDecodeComplete (early), CallArmAction::Fire);
    QCOMPARE (a.onDecodeComplete (ctx (10, true)), CallArmAction::None);
    QCOMPARE (a.cycles (), 0);
    // TX nei periodi 11, 13, 15, 17; RX nei pari
    QCOMPARE (a.onDecodeComplete (ctx (12, true)), CallArmAction::None);
    QCOMPARE (a.cycles (), 1);
    QCOMPARE (a.onDecodeComplete (ctx (12, true, 2)), CallArmAction::None);   // seconda passata: stesso ciclo
    QCOMPARE (a.cycles (), 1);
    QCOMPARE (a.onDecodeComplete (ctx (14, true)), CallArmAction::None);
    QCOMPARE (a.onDecodeComplete (ctx (16, true)), CallArmAction::None);
    QCOMPARE (a.cycles (), 3);
    QCOMPARE (a.onDecodeComplete (ctx (18, true)), CallArmAction::GiveUp);   // 4 TX = 2 minuti: basta
    QCOMPARE (a.state (), CallArmState::Waiting);
    QVERIFY (a.armed ());
  }

  void backToWaiting ()
  {
    CallArm a;
    a.arm (QStringLiteral ("K1ABC"));
    a.offerDecode (QStringLiteral ("CQ K1ABC FN42"), QStringLiteral ("IC8TEM"), 0);
    QCOMPARE (a.onDecodeComplete (ctx (10, false)), CallArmAction::Fire);
    // TX spenta da altri (watchdog vero, operatore): di nuovo in attesa, ancora armato
    QCOMPARE (a.onDecodeComplete (ctx (12, false)), CallArmAction::Resume);
    QCOMPARE (a.state (), CallArmState::Waiting);
    // nessuna riga: resta in attesa; alla riga dopo riparte con il conto da zero
    QCOMPARE (a.onDecodeComplete (ctx (14, false)), CallArmAction::None);
    a.offerDecode (QStringLiteral ("CQ DX K1ABC FN42"), QStringLiteral ("IC8TEM"), 7);
    QCOMPARE (a.onDecodeComplete (ctx (40, false)), CallArmAction::Fire);
    QCOMPARE (a.fires (), 2);
    QCOMPARE (a.cycles (), 0);
    // lo scatto fallito (TX rifiutata) torna in attesa
    a.fireFailed ();
    QCOMPARE (a.state (), CallArmState::Waiting);
    // risposta: QSO avanti, poi la sequenza normale; i cicli non si contano piu'
    a.offerDecode (QStringLiteral ("CQ K1ABC FN42"), QStringLiteral ("IC8TEM"), 0);
    QCOMPARE (a.onDecodeComplete (ctx (50, false)), CallArmAction::Fire);
    auto adv = ctx (52, true);
    adv.qsoAdvanced = true;
    QCOMPARE (a.onDecodeComplete (adv), CallArmAction::None);
    QCOMPARE (a.state (), CallArmState::InQso);
    for (int p = 54; p < 80; p += 2)
      QCOMPARE (a.onDecodeComplete (ctx (p, true)), CallArmAction::None);
    // finestra di log aperta: si aspetta l'OK
    auto pend = ctx (80, false);
    pend.logPending = true;
    QCOMPARE (a.onDecodeComplete (pend), CallArmAction::None);
    QCOMPARE (a.state (), CallArmState::InQso);
    // log annullato: si riprende ad attendere
    QCOMPARE (a.onDecodeComplete (ctx (82, false)), CallArmAction::Resume);
    QCOMPARE (a.state (), CallArmState::Waiting);
  }

  void disarmOnLogAndHalt ()
  {
    CallArm a;
    a.arm (QStringLiteral ("K1ABC"));
    QVERIFY (!a.qsoLogged (QStringLiteral ("K2XYZ")));   // un altro QSO non lo spegne
    QVERIFY (a.armed ());
    a.offerDecode (QStringLiteral ("IC8TEM K1ABC -10"), QStringLiteral ("IC8TEM"), 0);
    QCOMPARE (a.onDecodeComplete (ctx (10, false)), CallArmAction::Fire);
    QVERIFY (a.qsoLogged (QStringLiteral ("k1abc/p")));
    QVERIFY (!a.armed ());
    QCOMPARE (a.onDecodeComplete (ctx (12, true)), CallArmAction::None);
    // Halt TX e' prioritario: spegne l'aggancio
    a.arm (QStringLiteral ("K1ABC"));
    QVERIFY (a.halt ());
    QVERIFY (!a.armed ());
    QVERIFY (!a.halt ());
    // spento: le righe non contano
    QVERIFY (!a.offerDecode (QStringLiteral ("CQ K1ABC FN42"), QStringLiteral ("IC8TEM"), 0));
  }
};

QTEST_GUILESS_MAIN (TestNbmCallArm)
#include "test_nbm_call_arm.moc"
