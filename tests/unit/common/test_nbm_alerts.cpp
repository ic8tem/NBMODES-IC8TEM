// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 594): riquadro rosso degli avvisi, precedenze e ritorno di quello coperto (NbmAlerts.hpp).
// I casi hanno il numero del controllo incrociato (594.1-594.9)
#include <QtTest>
#include "widgets/NbmAlerts.hpp"
#include "widgets/NbmCqNone.hpp"

using namespace nbm::alerts;

namespace
{
  Alert state (char const * key, Rank rank)
  {
    Alert a;
    a.key = a.title = QString::fromLatin1 (key); a.rank = rank; a.kind = Kind::State;
    return a;
  }
  Alert cat () {auto a = state ("cat", Rank::Cat); a.catLinks = true; return a;}
  Alert noAudio () {return state ("audio", Rank::NoAudio);}
  Alert silent () {return state ("silent", Rank::Silent);}
  Alert sdr () {return state ("sdr", Rank::Sdr);}
  Alert adif () {auto a = state ("adif", Rank::Info); a.kind = Kind::Once; return a;}
  Alert reply (char const * key)
  {
    auto a = state (key, Rank::Info); a.kind = Kind::Reply; a.frontMs = kFrontMs;
    return a;
  }
  QString shown (List& l, qint64 now) {auto const * a = l.show (now); return a ? a->key : QString {};}
}

class TestNbmAlerts final : public QObject
{
  Q_OBJECT
private slots:
  // 594.1-594.5: radio spenta all'avvio, dopo 20 s l'audio e' muto: resta il guasto del CAT coi collegamenti
  void silentDoesNotCoverCat ()
  {
    List l;
    l.raise (cat (), 1000);
    l.raise (silent (), 21000);
    QCOMPARE (shown (l, 21000), QStringLiteral ("cat"));
    QVERIFY (l.show (21000)->catLinks);
    QCOMPARE (l.waiting (21000), QStringList {QStringLiteral ("silent")});
    l.clear ("cat");                                        // la radio risponde, l'audio e' ancora muto
    QCOMPARE (shown (l, 30000), QStringLiteral ("silent"));
    l.clear ("silent");
    QVERIFY (!l.show (31000));
  }

  // e se torna prima il suono il guasto del CAT resta a video
  void soundBackKeepsCat ()
  {
    List l;
    l.raise (cat (), 1000);
    l.raise (silent (), 21000);
    QVERIFY (l.clear ("silent"));
    QCOMPARE (shown (l, 22000), QStringLiteral ("cat"));
    QVERIFY (!l.clear ("silent"));
  }

  // 594.6: il CAT cade con «audio muto» o l'ADIF a video: tornano tutti e due
  void catCoversAndTheyComeBack ()
  {
    List l;
    l.raise (adif (), 500);
    l.raise (silent (), 1000);
    QCOMPARE (shown (l, 1000), QStringLiteral ("silent"));
    l.raise (cat (), 2000);
    QCOMPARE (shown (l, 2000), QStringLiteral ("cat"));
    l.clear ("cat");
    QCOMPARE (shown (l, 3000), QStringLiteral ("silent"));
    l.clear ("silent");
    QCOMPARE (shown (l, 4000), QStringLiteral ("adif"));
    l.close (QStringLiteral ("adif"), 5000);
    QVERIFY (!l.show (5000));
  }

  // 594.7: porta sparita, nessun audio, porta tornata (testo nuovo), CAT collegato: «nessun audio» e' ancora li'
  void portBackKeepsNoAudio ()
  {
    List l;
    l.raise (cat (), 1000);
    l.raise (noAudio (), 6000);
    auto back = cat (); back.text = QStringLiteral ("back"); back.catLinks = false;
    l.raise (back, 20000);
    QCOMPARE (l.show (20000)->text, QStringLiteral ("back"));
    l.clear ("cat");
    QCOMPARE (shown (l, 22000), QStringLiteral ("audio"));
  }

  // 594.8: errore dell'SDR e ADIF non coprono il guasto del CAT, in nessun ordine
  void fullOrder ()
  {
    QList<Alert> const all {cat (), noAudio (), silent (), sdr (), adif ()};
    QList<int> order {0, 1, 2, 3, 4};
    do
      {
        List l;
        qint64 now = 1000;
        for (int i : order) l.raise (all.at (i), now += 100);
        for (auto const& a : all)
          {
            QCOMPARE (shown (l, now), a.key);
            l.clear (a.key);
          }
        QVERIFY (!l.show (now));
      }
    while (std::next_permutation (order.begin (), order.end ()));
  }

  // 594.9: muto, poi la scheda si ferma, poi i blocchi tornano ancora a zero
  void silentAfterAudioHole ()
  {
    List l;
    l.raise (silent (), 1000);
    l.raise (noAudio (), 9000);
    QCOMPARE (shown (l, 9000), QStringLiteral ("audio"));
    l.clear ("audio");
    QCOMPARE (shown (l, 12000), QStringLiteral ("silent"));
  }

  void closedByHandStaysClosed ()
  {
    List l;
    l.raise (cat (), 1000);
    l.raise (silent (), 2000);
    l.close (QStringLiteral ("cat"), 3000);                                         // chiuso il CAT: si vede quello dopo
    QCOMPARE (shown (l, 3000), QStringLiteral ("silent"));
    l.close (QStringLiteral ("silent"), 4000);
    QVERIFY (!l.show (4000));
    l.raise (cat (), 5000);                                 // stessa serie, stesso motivo
    QVERIFY (!l.show (500000));
    auto other = silent (); other.text = QStringLiteral ("another reason");
    l.raise (other, 6000);                                  // motivo diverso: si rivede, ma non subito
    QVERIFY (!l.show (6000));
    QCOMPARE (shown (l, 4000 + kQuietMs), QStringLiteral ("silent"));
    l.clear ("silent");
    // la condizione finisce e ricomincia: non subito, ma dopo un minuto dalla chiusura si'
    l.clear ("cat");
    l.raise (cat (), 10000);
    QVERIFY (!l.show (10000));
    QVERIFY (!l.show (3000 + kQuietMs - 1));
    QCOMPARE (shown (l, 3000 + kQuietMs), QStringLiteral ("cat"));
    // un guasto nuovo molto dopo si vede subito
    l.close (QStringLiteral ("cat"), 100000);
    l.clear ("cat");
    l.raise (cat (), 900000);
    QCOMPARE (shown (l, 900000), QStringLiteral ("cat"));
  }

  // la risposta a un gesto si legge anche col CAT guasto, poi torna il guasto e lei decade
  void replyGoesFirstThenLapses ()
  {
    List l;
    l.raise (cat (), 1000);
    l.raise (reply ("tx"), 50000);
    QCOMPARE (shown (l, 50000), QStringLiteral ("tx"));
    QCOMPARE (shown (l, 50000 + kFrontMs - 1), QStringLiteral ("tx"));
    QCOMPARE (shown (l, 50000 + kFrontMs), QStringLiteral ("cat"));
    QVERIFY (!l.has ("tx"));
    // un altro clic, anche subito dopo, ha di nuovo la sua risposta
    l.raise (reply ("tx"), 50000 + kFrontMs + 1000);
    QCOMPARE (shown (l, 50000 + kFrontMs + 1000), QStringLiteral ("tx"));
    l.close (QStringLiteral ("tx"), 50000 + kFrontMs + 2000);
    QCOMPARE (shown (l, 50000 + kFrontMs + 2000), QStringLiteral ("cat"));
  }

  // senza altri avvisi una risposta resta finche' non si chiude, come prima; ripetuta dopo la chiusura si rivede
  void replyAloneStays ()
  {
    List l;
    l.raise (reply ("port"), 1000);
    QCOMPARE (shown (l, 3600000), QStringLiteral ("port"));
    l.close (QStringLiteral ("port"), 3600000);
    QVERIFY (!l.show (3600000));
    l.raise (reply ("port"), 3601000);
    QCOMPARE (shown (l, 3601000), QStringLiteral ("port"));
    l.raise (reply ("map"), 3602000);
    QCOMPARE (shown (l, 3602000), QStringLiteral ("map"));  // la piu' recente
  }

  // «chiudi» vale per l'avviso che si leggeva, anche se intanto il suo tempo davanti e' scaduto
  void closeTheOneOnScreen ()
  {
    List l;
    l.raise (cat (), 1000);
    l.raise (reply ("tx"), 2000);
    l.close (QStringLiteral ("tx"), 2000 + kFrontMs + 200);
    QCOMPARE (shown (l, 2000 + kFrontMs + 200), QStringLiteral ("cat"));
  }

  // errore dell'SDR chiuso a mano, poi l'operatore riprova: lo stesso errore si rivede subito
  void retryShowsAgain ()
  {
    List l;
    l.raise (sdr (), 1000);
    l.close (QStringLiteral ("sdr"), 2000);
    l.forget (QStringLiteral ("sdr"));
    l.clear ("sdr");
    l.raise (sdr (), 3000);
    QCOMPARE (shown (l, 3000), QStringLiteral ("sdr"));
  }

  // voce 874: piu' avvisi insieme si danno il cambio, e si sa quale si legge
  void alertsTakeTurns ()
  {
    List l;
    l.raise (cat (), 1000);
    QCOMPARE (shown (l, 1000), QStringLiteral ("cat"));
    QCOMPARE (shown (l, 1000 + 5 * kTurnMs), QStringLiteral ("cat"));   // da solo resta
    QCOMPARE (l.count (1000), 1);
    qint64 const t = 1000 + 5 * kTurnMs;
    l.raise (silent (), t + 100);
    QCOMPARE (shown (l, t + 100), QStringLiteral ("cat"));
    QCOMPARE (l.position (t + 100), 1);
    QCOMPARE (l.count (t + 100), 2);
    QCOMPARE (shown (l, t + kTurnMs - 1), QStringLiteral ("cat"));
    QCOMPARE (shown (l, t + kTurnMs), QStringLiteral ("silent"));
    QCOMPARE (l.position (t + kTurnMs), 2);
    QCOMPARE (l.waiting (t + kTurnMs), QStringList {QStringLiteral ("cat")});
    l.show (t + 3 * kTurnMs, true);                                     // il mouse e' sopra: fermo
    QCOMPARE (l.position (t + 3 * kTurnMs), 2);
    QCOMPARE (shown (l, t + 3 * kTurnMs), QStringLiteral ("cat"));
    l.raise (silent (), t + 3 * kTurnMs + 100);                         // ripetuto: non ruba il turno
    QCOMPARE (shown (l, t + 3 * kTurnMs + 100), QStringLiteral ("cat"));
    QCOMPARE (shown (l, t + 4 * kTurnMs), QStringLiteral ("silent"));
    l.raise (noAudio (), t + 4 * kTurnMs + 100);                        // nuovo e piu' importante di quello a video: subito
    QCOMPARE (l.count (t + 4 * kTurnMs + 100), 3);
    l.clear ("cat");
    QCOMPARE (shown (l, t + 4 * kTurnMs + 100), QStringLiteral ("audio"));
  }

  // voce 874: due risposte insieme, si leggono tutte e due
  void twoRepliesAreBothRead ()
  {
    List l;
    l.raise (cat (), 1000);
    l.raise (reply ("a"), 2000);
    QCOMPARE (shown (l, 2000), QStringLiteral ("a"));
    l.raise (reply ("b"), 5000);
    QCOMPARE (shown (l, 5000), QStringLiteral ("b"));
    QCOMPARE (shown (l, 5000 + kFrontMs), QStringLiteral ("a"));
    QCOMPARE (shown (l, 2000 + 2 * kFrontMs), QStringLiteral ("cat"));
    QVERIFY (!l.has ("a") && !l.has ("b"));
  }

  // voce 921: chi mi chiama con «CQ: nessuno»
  void cqNoneCallers ()
  {
    nbm::cqnone::Callers c;
    qint64 const w = nbm::cqnone::windowMs (15.);
    c.heard (QStringLiteral ("JG1INC"), 0);
    c.heard (QStringLiteral ("JA1XYZ"), 1000);
    c.heard (QStringLiteral ("JG1INC"), 30000);                         // ripete: stesso testo
    QCOMPARE (c.text (), QStringLiteral ("JG1INC (+1)"));
    c.expire (31000, w);
    QCOMPARE (c.text (), QStringLiteral ("JG1INC (+1)"));
    c.expire (47000, w);
    QCOMPARE (c.text (), QStringLiteral ("JG1INC"));
    c.expire (76000, w);
    QVERIFY (c.empty () && c.text ().isEmpty ());
  }

  // a pari importanza si vede l'ultimo: scheda in errore, poi nessun audio
  void sameRankLatestWins ()
  {
    List l;
    l.raise (state ("soundin", Rank::NoAudio), 1000);
    l.raise (noAudio (), 6000);
    QCOMPARE (shown (l, 6000), QStringLiteral ("audio"));
    QCOMPARE (l.raisedMs ("soundin"), qint64 (1000));
    QCOMPARE (l.raisedMs ("sdr"), qint64 (-1));
    l.clear ("audio");
    QCOMPARE (shown (l, 7000), QStringLiteral ("soundin"));
    l.clearAll ();
    QVERIFY (!l.show (8000));
  }
};

QTEST_GUILESS_MAIN (TestNbmAlerts)
#include "test_nbm_alerts.moc"
