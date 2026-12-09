// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (9/12, voce 6): chiamata automatica dei Ricercati provata con CQ finti.
// Niente radio, niente audio, niente MainWindow: solo la decisione di widgets/NbmWantedCall.hpp.
#include <QTest>

#include "widgets/NbmWantedCall.hpp"

using namespace nbm;

// IC8TEM-Claude (9/12, voce 89): decideWantedCall della 1.7.0 copiata com'era, per la prova di risultato identico
namespace nbm
{
  inline WantedDecision decideWantedCallOld (WantedCallContext const& ctx, WantedCallState const& st
                                          , QVector<WantedCq> const& cqs, CallList const& list)
  {
    WantedDecision d;
    auto const why = [&d] (WantedAction a, QString const& r, bool drop = false) {
      d.action = a; d.reason = r; d.drop = drop; return d;
    };
    // 1. un bersaglio gia' in corso
    if (!st.target.isEmpty ())
      {
        if (!ctx.enabled || !ctx.modeOk || ctx.huntOn || ctx.maOn)
          return why (WantedAction::Forget, QStringLiteral ("opzione spenta o Caccia/MA accese"));
        if (ctx.hisCall != st.target || ctx.callingCq)
          return why (WantedAction::Forget, QStringLiteral ("l'operatore ha cambiato chiamata"));
        if (ctx.qsoInProgress) return why (WantedAction::Keep, QStringLiteral ("QSO in corso"));
        if (!ctx.txEnabled) return why (WantedAction::Forget, QStringLiteral ("TX fermata"), true);
        if (st.targetBusy) return why (WantedAction::GiveUp, QStringLiteral ("risponde a un altro"), true);
        if (st.tries >= ctx.maxTries && ctx.finalPass)
          return why (WantedAction::GiveUp, QStringLiteral ("nessuna risposta dopo %1 chiamate").arg (st.tries), true);
        return why (WantedAction::Keep, QStringLiteral ("chiamata %1/%2").arg (st.tries).arg (ctx.maxTries));
      }
    // 2. guardie
    if (!ctx.enabled) return why (WantedAction::None, QStringLiteral ("opzione spenta"));
    if (list.entries.isEmpty ()) return why (WantedAction::None, QStringLiteral ("elenco vuoto"));
    if (!ctx.modeOk) return why (WantedAction::None, QStringLiteral ("solo FT8/FT4"));
    if (!ctx.txEnabled) return why (WantedAction::None, QStringLiteral ("Abilita TX spento"));
    if (ctx.huntOn || ctx.maOn) return why (WantedAction::None, QStringLiteral ("Caccia o Multi Answer accese"));
    if (ctx.qsoInProgress) return why (WantedAction::None, QStringLiteral ("QSO in corso con %1").arg (ctx.hisCall));
    if (ctx.sendingFinal) return why (WantedAction::None, QStringLiteral ("RR73/73 in aria"));
    if (!ctx.callingCq && !ctx.hisCall.isEmpty ())
      return why (WantedAction::None, QStringLiteral ("l'operatore chiama %1").arg (ctx.hisCall));
    // 3. il Ricercato piu' forte fra i CQ del periodo
    QStringList skipped;
    for (int i = 0; i < cqs.size (); ++i)
      {
        auto const& c = cqs[i];
        if (c.call.isEmpty () || c.call == ctx.myCall || c.lowConfidence) continue;
        if (!list.matches (c.call, c.entity, c.grid)) continue;
        if (c.workedOnBand) {skipped << c.call + QStringLiteral (" gia' lavorato"); continue;}
        auto const dr = st.dropped.constFind (c.call);
        if (dr != st.dropped.cend () && ctx.now - dr.value () < wantedDropMs)
          {skipped << c.call + QStringLiteral (" lasciato da poco"); continue;}
        QString no;
        if (!wantedCqForMe (c.modifier, ctx.myContinent, c.continent, &no)) {skipped << c.call + ": " + no; continue;}
        if (d.index < 0 || c.snr > cqs[d.index].snr) d.index = i;
      }
    if (d.index >= 0)
      return why (WantedAction::Call, QStringLiteral ("CQ di un Ricercato (%1 dB)").arg (cqs[d.index].snr));
    d.index = -1;
    return why (WantedAction::None, skipped.join (", "));
  }
}

class TestNbmWantedCall final
  : public QObject
{
  Q_OBJECT

  // stazione italiana che fa CQ con Abilita TX acceso, opzione accesa
  static WantedCallContext cqing ()
  {
    WantedCallContext c;
    c.enabled = true;
    c.modeOk = true;
    c.txEnabled = true;
    c.callingCq = true;
    c.myCall = "IC8TEM";
    c.myContinent = "EU";
    c.now = 1000000000;
    return c;
  }

  static WantedCq cq (QString const& message, QString const& entity, QString const& continent, int snr = -10)
  {
    auto const w = message.split (' ', Qt::SkipEmptyParts);
    WantedCq c;
    c.call = w.size () >= 4 ? w[2] : w.value (1);   // «CQ DX K1ABC FN42» o «CQ K1ABC FN42»
    auto const last = w.last ();
    c.grid = last != c.call && CallList::isGrid (last) ? last : QString {};
    c.modifier = wantedCqModifier (message, c.call);
    c.entity = entity;
    c.continent = continent;
    c.snr = snr;
    return c;
  }

  static CallList list (QStringList const& e) {CallList l; l.entries = e; return l;}

private slots:
  // voce 89: la decisione divisa (guardie senza CQ, poi CQ) e' identica a quella della 1.7.0 in tutti i casi, e
  // quando le guardie decidono i CQ non contano (nbmWantedComplete puo' non classificarli)
  void sameDecisionAsBefore ()
  {
    QList<QVector<WantedCq>> const cqSets {
      {},
      {cq ("CQ K1ABC FN42", "United States", "NA", -5)},
      {cq ("CQ W9XYZ EN37", "United States", "NA", -2), cq ("CQ DX K1ABC FN42", "United States", "NA", -12),
       cq ("CQ JA1ZZZ PM95", "Japan", "AS", 3)}};
    QList<CallList> const lists {list ({}), list ({"K1ABC"}), list ({"K*", "JA1ZZZ"})};
    int n = 0, decidedEarly = 0;
    for (int bits = 0; bits < (1 << 9); ++bits)
      for (QString const his : {"", "K1ABC", "W9XYZ"})
        for (QString const target : {"", "K1ABC"})
          for (bool busy : {false, true})
            for (int tries : {0, 9})
              {
                auto c = cqing ();
                c.enabled = bits & 1; c.modeOk = bits & 2; c.txEnabled = bits & 4; c.huntOn = bits & 8;
                c.maOn = bits & 16; c.qsoInProgress = bits & 32; c.sendingFinal = bits & 64; c.callingCq = bits & 128;
                c.finalPass = bits & 256; c.hisCall = his;
                WantedCallState st;
                st.target = target;
                st.targetBusy = busy;
                st.tries = tries;
                if (tries) st.dropped.insert ("W9XYZ", c.now - 1000);
                for (auto const& l : lists)
                  {
                    WantedDecision early;
                    bool const decided = decideWantedWithoutCqs (c, st, l, early);
                    decidedEarly += decided;
                    for (auto const& cqs : cqSets)
                      {
                        auto const a = decideWantedCallOld (c, st, cqs, l);
                        auto const b = decideWantedCall (c, st, cqs, l);
                        QCOMPARE (int (b.action), int (a.action));
                        QCOMPARE (b.index, a.index);
                        QCOMPARE (b.drop, a.drop);
                        QCOMPARE (b.reason, a.reason);
                        if (decided)
                          {
                            QCOMPARE (int (early.action), int (a.action));
                            QCOMPARE (early.reason, a.reason);
                            QCOMPARE (early.drop, a.drop);
                            QCOMPARE (early.index, a.index);
                          }
                        ++n;
                      }
                  }
              }
    qInfo ("casi confrontati %d; decisi senza guardare i CQ %d su %d", n, decidedEarly, n / 3);
    QVERIFY (decidedEarly > 0 && decidedEarly < n / 3);
  }

  void modifier ()
  {
    QCOMPARE (wantedCqModifier ("CQ DX K1ABC FN42", "K1ABC"), QString {"DX"});
    QCOMPARE (wantedCqModifier ("CQ K1ABC FN42", "K1ABC"), QString {});
    QCOMPARE (wantedCqModifier ("CQ NA 3Y0J JD15", "3Y0J"), QString {"NA"});
    QCOMPARE (wantedCqModifier ("CQ POTA W1AW FN31", "W1AW"), QString {"POTA"});
  }

  // CQ di un Ricercato: per nominativo, per entita' DXCC tra virgolette, per locatore
  void callsWantedByCall ()
  {
    QVector<WantedCq> cqs {cq ("CQ LA1XX JP50", "Norway", "EU"), cq ("CQ K1ABC FN42", "United States", "NA", -15)};
    auto const d = decideWantedCall (cqing (), {}, cqs, list ({"K1ABC"}));
    QCOMPARE (d.action, WantedAction::Call);
    QCOMPARE (d.index, 1);
  }

  void callsWantedByEntity ()
  {
    QVector<WantedCq> cqs {cq ("CQ 3Y0J JD15", "Bouvet", "AF")};
    auto const d = decideWantedCall (cqing (), {}, cqs, list ({"\"Bouvet\""}));
    QCOMPARE (d.action, WantedAction::Call);
    QCOMPARE (d.index, 0);
  }

  void callsWantedByGrid ()
  {
    QVector<WantedCq> cqs {cq ("CQ LA1XX JP50", "Norway", "EU"), cq ("CQ LA9ZZ JP99", "Norway", "EU", -20)};
    auto const d = decideWantedCall (cqing (), {}, cqs, list ({"JP99"}));
    QCOMPARE (d.action, WantedAction::Call);
    QCOMPARE (d.index, 1);
  }

  void strongestWanted ()
  {
    QVector<WantedCq> cqs {cq ("CQ K1ABC FN42", "United States", "NA", -18), cq ("CQ K2XYZ FN31", "United States", "NA", -5)};
    auto const d = decideWantedCall (cqing (), {}, cqs, list ({"K*"}));
    QCOMPARE (d.index, 1);
  }

  void notWantedNotCalled ()
  {
    QVector<WantedCq> cqs {cq ("CQ LA1XX JP50", "Norway", "EU")};
    QCOMPARE (decideWantedCall (cqing (), {}, cqs, list ({"K1ABC"})).action, WantedAction::None);
  }

  // CQ diretto: DX solo da un altro continente, continente solo se e' il mio, contest e frequenze no
  void directedCq ()
  {
    auto const l = list ({"K1ABC", "LA1XX", "3Y0J"});
    QCOMPARE (decideWantedCall (cqing (), {}, {cq ("CQ DX K1ABC FN42", "United States", "NA")}, l).action, WantedAction::Call);
    QCOMPARE (decideWantedCall (cqing (), {}, {cq ("CQ DX LA1XX JP50", "Norway", "EU")}, l).action, WantedAction::None);
    QCOMPARE (decideWantedCall (cqing (), {}, {cq ("CQ NA K1ABC FN42", "United States", "NA")}, l).action, WantedAction::None);
    QCOMPARE (decideWantedCall (cqing (), {}, {cq ("CQ EU K1ABC FN42", "United States", "NA")}, l).action, WantedAction::Call);
    QCOMPARE (decideWantedCall (cqing (), {}, {cq ("CQ POTA K1ABC FN42", "United States", "NA")}, l).action, WantedAction::Call);
    QCOMPARE (decideWantedCall (cqing (), {}, {cq ("CQ TEST K1ABC FN42", "United States", "NA")}, l).action, WantedAction::None);
    QCOMPARE (decideWantedCall (cqing (), {}, {cq ("CQ 290 K1ABC FN42", "United States", "NA")}, l).action, WantedAction::None);
    QString why;
    QVERIFY (!wantedCqForMe ("NA", "EU", "NA", &why));
    QVERIFY (why.contains ("NA"));
  }

  // QSO gia' in corso, o l'operatore chiama qualcun altro, o RR73 in aria: niente
  void qsoInProgress ()
  {
    QVector<WantedCq> cqs {cq ("CQ K1ABC FN42", "United States", "NA")};
    auto const l = list ({"K1ABC"});
    auto c = cqing ();
    c.qsoInProgress = true;
    c.hisCall = "OH2BH";
    c.callingCq = false;
    QCOMPARE (decideWantedCall (c, {}, cqs, l).action, WantedAction::None);
    c = cqing ();
    c.callingCq = false;
    c.hisCall = "OH2BH";   // l'operatore sta chiamando un altro (REPLYING)
    QCOMPARE (decideWantedCall (c, {}, cqs, l).action, WantedAction::None);
    c = cqing ();
    c.sendingFinal = true;
    QCOMPARE (decideWantedCall (c, {}, cqs, l).action, WantedAction::None);
    c = cqing ();
    c.callingCq = false;   // TX accesa senza nessun DX (dopo un QSO, nominativo pulito): si chiama
    QCOMPARE (decideWantedCall (c, {}, cqs, l).action, WantedAction::Call);
  }

  // Ricercato gia' lavorato su questa banda (prefisso con * che resta nell'elenco): niente
  void alreadyWorked ()
  {
    auto w = cq ("CQ 3Y0J JD15", "Bouvet", "AF");
    w.workedOnBand = true;
    QCOMPARE (decideWantedCall (cqing (), {}, {w}, list ({"3Y*"})).action, WantedAction::None);
  }

  // opzione spenta, TX spenta, Caccia o MA accese, modo non FT8/FT4, elenco vuoto
  void guards ()
  {
    QVector<WantedCq> cqs {cq ("CQ K1ABC FN42", "United States", "NA")};
    auto const l = list ({"K1ABC"});
    auto c = cqing ();
    c.enabled = false;
    QCOMPARE (decideWantedCall (c, {}, cqs, l).action, WantedAction::None);
    c = cqing ();
    c.txEnabled = false;
    QCOMPARE (decideWantedCall (c, {}, cqs, l).action, WantedAction::None);
    c = cqing ();
    c.huntOn = true;
    QCOMPARE (decideWantedCall (c, {}, cqs, l).action, WantedAction::None);
    c = cqing ();
    c.maOn = true;
    QCOMPARE (decideWantedCall (c, {}, cqs, l).action, WantedAction::None);
    c = cqing ();
    c.modeOk = false;
    QCOMPARE (decideWantedCall (c, {}, cqs, l).action, WantedAction::None);
    QCOMPARE (decideWantedCall (cqing (), {}, cqs, list ({})).action, WantedAction::None);
    auto low = cqs;
    low[0].lowConfidence = true;
    QCOMPARE (decideWantedCall (cqing (), {}, low, l).action, WantedAction::None);
    QVector<WantedCq> mine {cq ("CQ IC8TEM JN70", "Italy", "EU")};
    QCOMPARE (decideWantedCall (cqing (), {}, mine, list ({"IC8TEM"})).action, WantedAction::None);
  }

  // non insistere: chi non risponde o risponde a un altro si lascia e non si richiama per 10 minuti
  void doNotInsist ()
  {
    QVector<WantedCq> cqs {cq ("CQ K1ABC FN42", "United States", "NA")};
    auto const l = list ({"K1ABC"});
    WantedCallState st;
    st.target = "K1ABC";
    auto c = cqing ();
    c.callingCq = false;
    c.hisCall = "K1ABC";
    st.tries = 1;
    QCOMPARE (decideWantedCall (c, st, cqs, l).action, WantedAction::Keep);
    st.tries = 3;
    c.finalPass = false;
    QCOMPARE (decideWantedCall (c, st, cqs, l).action, WantedAction::Keep);
    c.finalPass = true;
    auto d = decideWantedCall (c, st, cqs, l);
    QCOMPARE (d.action, WantedAction::GiveUp);
    QVERIFY (d.drop);
    st.tries = 1;
    st.targetBusy = true;
    QCOMPARE (decideWantedCall (c, st, cqs, l).action, WantedAction::GiveUp);
    QVERIFY (wantedTargetBusy ("OH2BH K1ABC -12", "K1ABC", "IC8TEM"));
    QVERIFY (wantedTargetBusy ("<OH2BH> K1ABC RR73", "K1ABC", "IC8TEM"));
    QVERIFY (!wantedTargetBusy ("IC8TEM K1ABC -12", "K1ABC", "IC8TEM"));
    QVERIFY (!wantedTargetBusy ("CQ K1ABC FN42", "K1ABC", "IC8TEM"));
    QVERIFY (!wantedTargetBusy ("K1ABC OH2BH JN70", "K1ABC", "IC8TEM"));
    // la risposta porta il QSO avanti: si continua
    st.targetBusy = false;
    c.qsoInProgress = true;
    QCOMPARE (decideWantedCall (c, st, cqs, l).action, WantedAction::Keep);
    // watchdog o Halt: si dimentica senza toccare la TX
    c.qsoInProgress = false;
    c.txEnabled = false;
    d = decideWantedCall (c, st, cqs, l);
    QCOMPARE (d.action, WantedAction::Forget);
    QVERIFY (d.drop);
    // l'operatore torna al CQ: si dimentica
    c = cqing ();
    QCOMPARE (decideWantedCall (c, st, cqs, l).action, WantedAction::Forget);
    // lasciato da 5 minuti: non si richiama; dopo 11 si'
    WantedCallState fresh;
    fresh.dropped.insert ("K1ABC", c.now - 5 * 60000);
    QCOMPARE (decideWantedCall (c, fresh, cqs, l).action, WantedAction::None);
    fresh.dropped.insert ("K1ABC", c.now - 11 * 60000);
    QCOMPARE (decideWantedCall (c, fresh, cqs, l).action, WantedAction::Call);
  }

  // opzione spenta a meta' chiamata: il bersaglio si dimentica
  void optionOffWhileCalling ()
  {
    WantedCallState st;
    st.target = "K1ABC";
    auto c = cqing ();
    c.callingCq = false;
    c.hisCall = "K1ABC";
    c.enabled = false;
    QCOMPARE (decideWantedCall (c, st, {}, list ({"K1ABC"})).action, WantedAction::Forget);
  }
};

QTEST_GUILESS_MAIN (TestNbmWantedCall)

#include "test_nbm_wanted_call.moc"
