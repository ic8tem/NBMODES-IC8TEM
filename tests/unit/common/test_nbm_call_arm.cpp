// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 90): aggancio di un nominativo col tasto destro su «Abilita TX» (widgets/NbmCallArm)
#include <QtTest>

#include "widgets/NbmCallArm.hpp"
#include "widgets/NbmJtdxSeq.hpp"   // IC8TEM-Claude (11/12, IK0NHT): voce 250 «poi attendi il DX»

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

  // IC8TEM-Claude (11/12, IK0NHT via IC8TEM: «se io ti chiamo per x volte senza averti decodificato nbmode si dovrebbe
  // mettere in waiting anziche' necessariamente fermarsi»): la scelta dopo la voce 250
  void notHeardThenWaitChoice ()
  {
    using nbm::jtdxseq::notHeardAction;
    using nbm::jtdxseq::NotHeardAction;
    QCOMPARE (notHeardAction (false, false, false, false), NotHeardAction::Stop);   // casella spenta (di serie): come prima
    QCOMPARE (notHeardAction (false, false, true, true), NotHeardAction::Stop);
    QCOMPARE (notHeardAction (true, false, false, false), NotHeardAction::Wait);    // casella accesa: attesa del DX
    QCOMPARE (notHeardAction (true, false, true, true), NotHeardAction::KeepArm);   // gia' armato su di lui: resta com'e'
    QCOMPARE (notHeardAction (true, false, true, false), NotHeardAction::Stop);     // attesa di un altro: non la si ruba
    QCOMPARE (notHeardAction (true, true, false, false), NotHeardAction::Stop);     // Caccia/MA/Fox: lo scatto non c'e'
  }

  // revisione 11/12: l'attesa armata da sola si chiude se l'operatore fa altro, e dopo 3 richiami senza QSO
  void notHeardAutoWaitLimits ()
  {
    using nbm::jtdxseq::autoWaitOperatorMoved;
    using nbm::jtdxseq::autoWaitExhausted;
    // (TX accesa, CQ, DX attuale = lui, campo DX vuoto, campo DX = lui)
    QVERIFY (!autoWaitOperatorMoved (false, false, true, false, true));   // subito dopo lo stop: si attende
    QVERIFY (!autoWaitOperatorMoved (false, false, false, true, false));  // campo DX svuotato, TX spenta: si attende
    QVERIFY (autoWaitOperatorMoved (false, false, false, false, false));  // doppio clic su un altro (campo DX Y)
    QVERIFY (autoWaitOperatorMoved (true, false, false, false, false));   // TX verso Y
    QVERIFY (autoWaitOperatorMoved (true, true, true, false, true));      // CQ con il campo DX ancora pieno
    QVERIFY (!autoWaitOperatorMoved (true, false, true, false, true));    // l'operatore richiama lui: va bene
    QVERIFY (!autoWaitExhausted (0, 0, 12));
    QVERIFY (!autoWaitExhausted (2, 24, 12));
    QVERIFY (autoWaitExhausted (3, 3, 12));
    QVERIFY (!autoWaitExhausted (0, 35, 12));   // voce 752: solo richiami corti, sotto il tetto delle TX
    QVERIFY (autoWaitExhausted (0, 36, 12));
    // con l'aggancio: ogni ritorno del DX e' uno scatto, fires () li conta
    CallArm a;
    QVERIFY (a.arm (QStringLiteral ("K1ABC")));
    int p = 1;
    for (int call = 1; call <= 3; ++call)
      {
        a.offerDecode (QStringLiteral ("CQ K1ABC FN42"), QStringLiteral ("IC8TEM"), 0);
        QCOMPARE (a.onDecodeComplete (ctx (p, false)), CallArmAction::Fire);
        p += 2;
        QCOMPARE (a.onDecodeComplete (ctx (p, false)), CallArmAction::Resume);   // TX spenta senza QSO
        p += 2;
        QCOMPARE (a.fires (), call);
        QCOMPARE (autoWaitExhausted (a.fullCalls (), a.totalCycles (), 12), call == 3);
      }
  }

  // revisione di rel1100: aggancio messo a mano su K1ABC, lui risponde (InQso) poi sparisce: la voce 250 ferma la TX,
  // ma l'aggancio resta quello dell'operatore (niente riarmo: niente limite dei 3 richiami, conto intatto)
  void notHeardKeepsOperatorArm ()
  {
    using nbm::jtdxseq::notHeardAction;
    using nbm::jtdxseq::NotHeardAction;
    CallArm a;
    QVERIFY (a.arm (QStringLiteral ("K1ABC")));   // tasto destro dell'operatore
    a.offerDecode (QStringLiteral ("IC8TEM K1ABC -10"), QStringLiteral ("IC8TEM"), 0);
    QCOMPARE (a.onDecodeComplete (ctx (1, false)), CallArmAction::Fire);
    CallArmContext inQso = ctx (3, true);
    inQso.qsoAdvanced = true;
    QCOMPARE (a.onDecodeComplete (inQso), CallArmAction::None);
    QCOMPARE (a.state (), CallArmState::InQso);
    int const firesBefore = a.fires ();
    auto const action = notHeardAction (true, false, a.armed (), CallArm::sameCall (QStringLiteral ("k1abc"), a.call ()));
    QCOMPARE (action, NotHeardAction::KeepArm);
    // la finestra non chiama arm (): stato e conto restano; con la TX spenta si torna in attesa come sempre
    QCOMPARE (a.fires (), firesBefore);
    QCOMPARE (a.onDecodeComplete (ctx (5, false)), CallArmAction::Resume);
    QCOMPARE (a.state (), CallArmState::Waiting);
    QCOMPARE (a.call (), QStringLiteral ("K1ABC"));
  }

  // il caso intero: chiamo K1ABC, sparisce per 2 periodi, TX fermata e attesa; ricompare con un CQ e si richiama
  void notHeardThenWaitCallsAgain ()
  {
    using namespace nbm::jtdxseq;
    auto const baseOf = [] (QString const& c) {
      QString best;
      for (auto const& p : c.split ('/')) if (p.size () > best.size ()) best = p;
      return best;
    };
    HeardContext hc;
    hc.maxPeriods = 2; hc.txEnabled = true; hc.autoSeq = true; hc.mode = "FT8"; hc.ntx = 1; hc.dx = "K1ABC";
    HeardState hs;
    QString const tx {"K1ABC IC8TEM JN70"};
    // TX nei periodi pari, RX nei dispari: lui non si sente piu'
    QVERIFY (!onTxStartHeard (hc, tx, at (0), 15.0, hs));
    QVERIFY (!onTxStartHeard (hc, tx, at (2), 15.0, hs));
    QVERIFY (onTxStartHeard (hc, tx, at (4), 15.0, hs));   // voce 250: TX fermata
    CallArm a;
    QCOMPARE (notHeardAction (true, false, a.armed (), CallArm::sameCall (QStringLiteral ("K1ABC"), a.call ())), NotHeardAction::Wait);
    QVERIFY (a.arm (QStringLiteral ("K1ABC")));
    QCOMPARE (a.state (), CallArmState::Waiting);
    // periodi senza di lui: si resta in attesa, TX spenta
    QCOMPARE (a.onDecodeComplete (ctx (5, false)), CallArmAction::None);
    QVERIFY (!a.offerDecode (QStringLiteral ("CQ W9XYZ EN52"), QStringLiteral ("IC8TEM"), 0));
    QCOMPARE (a.onDecodeComplete (ctx (7, false)), CallArmAction::None);
    // ricompare: si richiama da soli
    noteDecode (hs, "CQ K1ABC FN42", "K1ABC", baseOf, at (9));
    QVERIFY (a.offerDecode (QStringLiteral ("CQ K1ABC FN42"), QStringLiteral ("IC8TEM"), 0));
    QCOMPARE (a.onDecodeComplete (ctx (9, false)), CallArmAction::Fire);
    QCOMPARE (a.state (), CallArmState::Calling);
    // voce 752 (IK0NHT): anche mentre chiama l'aggancio, se lui sparisce di nuovo la TX si ferma dopo gli stessi periodi
    QVERIFY (!onTxStartHeard (hc, tx, at (10), 15.0, hs));
    QVERIFY (!onTxStartHeard (hc, tx, at (12), 15.0, hs));
    QVERIFY (onTxStartHeard (hc, tx, at (14), 15.0, hs));
    QCOMPARE (notHeardAction (true, false, a.armed (), CallArm::sameCall (QStringLiteral ("K1ABC"), a.call ())), NotHeardAction::KeepArm);
    QVERIFY (a.notHeard ());
    QCOMPARE (a.state (), CallArmState::Waiting);
    QCOMPARE (a.fires (), 1);
    QCOMPARE (a.fullCalls (), 0);
    // e se ricompare lo si richiama ancora
    QVERIFY (a.offerDecode (QStringLiteral ("CQ K1ABC FN42"), QStringLiteral ("IC8TEM"), 0));
    QCOMPARE (a.onDecodeComplete (ctx (21, false)), CallArmAction::Fire);
  }

  // voce 752: le impostazioni di IK0NHT (6 periodi, watchdog 90 minuti = 180 cicli, attesa accesa). Il DX si sente una
  // volta e poi piu': 6 periodi vuoti e stop, non 180 cicli. Ripetuto finche' il tetto delle TX chiude l'attesa.
  void notHeardAlsoWhileTheWaitCalls ()
  {
    using namespace nbm::jtdxseq;
    auto const baseOf = [] (QString const& c) {return c;};
    int const maxCycles = CallArm::maxCycles (90, 15.0);
    QCOMPARE (maxCycles, 180);
    HeardContext hc;
    hc.maxPeriods = 6; hc.txEnabled = true; hc.autoSeq = true; hc.mode = "FT8"; hc.ntx = 1; hc.dx = "K1ABC";
    HeardState hs;
    CallArm a;
    QVERIFY (a.arm (QStringLiteral ("K1ABC")));
    QVERIFY (!a.notHeard ());   // in attesa: niente da fermare
    int p = 1, total = 0;
    for (int call = 1; call <= 5; ++call)
      {
        noteDecode (hs, "CQ K1ABC FN42", "K1ABC", baseOf, at (p));
        a.offerDecode (QStringLiteral ("CQ K1ABC FN42"), QStringLiteral ("IC8TEM"), 0);
        auto on = ctx (p, false);
        on.watchdogMinutes = 90;
        QCOMPARE (a.onDecodeComplete (on), CallArmAction::Fire);
        int tx = 0;
        bool stop = false;
        while (!stop && tx < 200)
          {
            stop = onTxStartHeard (hc, "K1ABC IC8TEM JN70", at (++p), 15.0, hs);
            ++p;
            if (stop) break;
            ++tx;
            auto c = ctx (p, true);
            c.watchdogMinutes = 90;
            QCOMPARE (a.onDecodeComplete (c), CallArmAction::None);
          }
        QVERIFY (stop);
        QCOMPARE (tx, 6);
        total += tx;
        QVERIFY (a.notHeard ());
        QCOMPARE (a.totalCycles (), total);
        QVERIFY (!autoWaitExhausted (a.fullCalls (), a.totalCycles (), maxCycles));   // i richiami corti non chiudono l'attesa
        p += 21;
      }
  }
};

QTEST_GUILESS_MAIN (TestNbmCallArm)
#include "test_nbm_call_arm.moc"
