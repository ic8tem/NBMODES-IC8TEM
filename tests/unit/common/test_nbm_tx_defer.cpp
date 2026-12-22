// IC8TEM-Claude (22/12, voce 521): TX rimandata da un doppio clic tardivo (NbmTxDefer.hpp, NbmWaitButton.hpp) e audio dal TCI con
// il TCI giu' (NbmTciAudioNote.hpp)
#include <QtTest>
#include "widgets/NbmTciAudioNote.hpp"
#include "widgets/NbmTxDefer.hpp"
#include "widgets/NbmWaitButton.hpp"

using namespace nbm::txdefer;
using nbm::tciaudio::Show;
using nbm::txswitch::Start;
using nbm::txswitch::latencyS;
using nbm::txswitch::startDecision;

namespace
{
  QString const kLine {"123045 -12  0.2 1500 ~  CQ IK0NHT JN61"};
  QString const kOther {"123045 -03  0.1  900 ~  CQ IW2DNI JN45"};
  qint64 const kOdd = 101, kEven = 102;   // periodi: il 102 e' «1°»

  // FT4, trasmetto nei periodi dispari, DX appena cliccato
  Context ft4 ()
  {
    Context c;
    c.autoTx = true;
    c.mode = "FT4";
    c.band = "20m";
    c.dx = "IK0NHT";
    return c;
  }

  Pending waiting ()
  {
    Pending p;
    p.click (kLine, 0, ft4 (), kOdd);
    p.defer (kOdd);
    return p;
  }

  nbm::tciaudio::Inputs tciDown ()
  {
    nbm::tciaudio::Inputs in;
    in.stalled = in.tciAudio = in.faultKnown = in.faultShown = true;
    return in;
  }
}

class TestNbmTxDefer : public QObject
{
  Q_OBJECT
private slots:
  void seconds ()
  {
    // FT4, 7,5 s: a 2,5 s dall'inizio del mio periodo 0 il prossimo e' il 2, a 15 s
    QCOMPARE (secondsToStart (2500, 7500, true), 13);
    QCOMPARE (secondsToStart (14900, 7500, true), 1);
    QCOMPARE (secondsToStart (15000, 7500, true), 15);    // inizio esatto: conta quello dopo
    QCOMPARE (secondsToStart (8000, 7500, false), 15);    // 22,5 - 8 = 14,5
    // FT8 a 12 s: 18 s; con l'altra parita' 3 s
    QCOMPARE (secondsToStart (12000, 15000, true), 18);
    QCOMPARE (secondsToStart (12000, 15000, false), 3);
    // ultimo periodo del giorno, dispari: riparte dopo mezzanotte
    QCOMPARE (secondsToStart (86400000 - 3000, 15000, true), 3);
    QCOMPARE (secondsToStart (86400000 - 3000, 15000, false), 18);
    QCOMPARE (secondsToStart (1000, 0, true), 0);
  }

  // quando la TX e' davvero rimandata, con la regola della voce 555
  void whenDeferred ()
  {
    double const sw = 0.2 + latencyS ();
    QVERIFY (!deferred (true, startDecision ("FT8", 8.0, 4.5, true, sw)));    // parte subito: niente attesa
    QVERIFY (deferred (true, startDecision ("FT8", 12.0, 4.5, true, sw)));
    QVERIFY (deferred (true, startDecision ("FT4", 2.5, 1.8, true, sw)));
    QVERIFY (deferred (true, startDecision ("FT4", 6.5, 1.8, true, sw)));     // guiUpdate qui non lo vedrebbe piu'
    QVERIFY (!deferred (true, startDecision ("FT4", 1.0, 1.8, true, sw)));
    QVERIFY (!deferred (false, startDecision ("FT4", 6.5, 1.8, true, sw)));   // periodo del DX: parte al prossimo, come sempre
  }

  void onlyAfterAClick ()
  {
    Pending p;
    QVERIFY (!p.defer (kOdd));   // partenza automatica rimandata: niente conto
    p.click (kLine, 0, ft4 (), kOdd);
    QVERIFY (!p.waiting ());
    QVERIFY (!p.defer (kOdd + 2));   // il clic era di un altro periodo
    QVERIFY (p.defer (kOdd));
    QVERIFY (p.waiting ());
    QVERIFY (!p.defer (kOdd));   // guiUpdate lo ripete ogni 100 ms

    for (auto const set : {+[] (Context& c) {c.autoTx = false;}, +[] (Context& c) {c.transmitting = true;},
                           +[] (Context& c) {c.tune = true;}, +[] (Context& c) {c.multiAnswer = true;}})
      {
        auto c = ft4 ();
        set (c);
        Pending q;
        q.click (kLine, 0, c, kOdd);
        QVERIFY (!q.defer (kOdd));
      }
  }

  void repeatedClick ()
  {
    auto p = waiting ();
    QVERIFY (p.repeated (kLine, 0, ft4 (), kOdd));
    QVERIFY (p.repeated (kLine, 0, ft4 (), kEven));   // anche nel periodo del DX, in mezzo
    QVERIFY (p.repeated (QStringLiteral ("  ") + QChar {0x25CF} + kLine + QStringLiteral (" "), 0, ft4 (), kOdd));
    QVERIFY (!p.repeated (kOther, 0, ft4 (), kOdd));
    QVERIFY (!p.repeated (kLine, int (Qt::AltModifier), ft4 (), kOdd));   // Alt spegne la TX, deve funzionare
    QVERIFY (!Pending {}.repeated (kLine, 0, ft4 (), kOdd));

    auto c = ft4 ();
    c.txFirst = true;   // periodo cambiato a mano: il doppio clic lo rimette
    QVERIFY (!p.repeated (kLine, 0, c, kOdd));

    p.operatorChose ();   // Tx1-Tx6 premuto: il conto resta, la riga torna a valere
    QVERIFY (p.waiting ());
    QVERIFY (!p.repeated (kLine, 0, ft4 (), kOdd));

    // un'altra riga prende il posto della prima
    p.click (kOther, 0, ft4 (), kOdd);
    QVERIFY (!p.waiting ());
    p.defer (kOdd);
    QVERIFY (p.repeated (kOther, 0, ft4 (), kOdd));
    QVERIFY (!p.repeated (kLine, 0, ft4 (), kOdd));
  }

  void ends ()
  {
    auto const p = waiting ();
    QCOMPARE (p.check (ft4 (), kOdd), End::None);
    QCOMPARE (p.check (ft4 (), kEven), End::None);
    QCOMPARE (p.check (ft4 (), kOdd + 2), End::PeriodReached);
    auto const ended = [&p] (End want, void (*set) (Context&)) {
        auto c = ft4 ();
        set (c);
        return p.check (c, kOdd) == want && !p.repeated (kLine, 0, c, kOdd);
      };
    QVERIFY (ended (End::TxOff, [] (Context& c) {c.autoTx = false;}));   // Halt, Alt+H, Abilita TX
    QVERIFY (ended (End::Started, [] (Context& c) {c.transmitting = true;}));
    QVERIFY (ended (End::Tune, [] (Context& c) {c.tune = true;}));
    QVERIFY (ended (End::MultiAnswer, [] (Context& c) {c.multiAnswer = true;}));
    QVERIFY (ended (End::Hunt, [] (Context& c) {c.hunt = true;}));
    QVERIFY (ended (End::Mode, [] (Context& c) {c.mode = "FT8";}));
    QVERIFY (ended (End::Band, [] (Context& c) {c.band = "40m";}));
    QVERIFY (ended (End::Dx, [] (Context& c) {c.dx = "IW2DNI";}));

    // con la Caccia gia' accesa al clic conta solo se cambia il DX
    auto c = ft4 ();
    c.hunt = true;
    Pending q;
    q.click (kLine, 0, c, kOdd);
    q.defer (kOdd);
    QCOMPARE (q.check (c, kOdd), End::None);

    auto r = waiting ();
    r.clear ();
    QVERIFY (!r.waiting ());
    QVERIFY (!r.defer (kOdd));
  }

  void button ()
  {
    nbm::WaitButton b;
    b.setText ("Enable TX");
    b.resize (3000, 24);   // largo: nelle prove offscreen il carattere puo' mancare e le lettere sono quadrati
    auto const hint = b.sizeHint ();
    b.setWaitText ("TX in 13 s and a much longer text", "TX 13 s");
    QCOMPARE (b.text (), QString {"TX in 13 s and a much longer text"});
    QCOMPARE (b.sizeHint (), hint);
    QCOMPARE (b.minimumSizeHint (), hint);
    QCOMPARE (b.normalText (), QString {"Enable TX"});
    b.resize (20, 24);
    b.setWaitText ("TX in 12 s", "TX 12 s");
    QCOMPARE (b.text (), QString {"TX 12 s"});
    b.clearWaitText ();
    QCOMPARE (b.text (), QString {"Enable TX"});
    QCOMPARE (b.sizeHint (), hint);
    b.clearWaitText ();
    QCOMPARE (b.text (), QString {"Enable TX"});
  }

  void tciAudioShow ()
  {
    using nbm::tciaudio::show;
    auto in = tciDown ();
    QCOMPARE (show (in), Show::Note);
    in.faultShown = false;                      // avviso non ancora in elenco: niente «nessun audio» al suo posto
    QCOMPARE (show (in), Show::Note);
    in.faultKnown = false;                      // radio non collegata e nessuno l'ha detto: come prima
    QCOMPARE (show (in), Show::Warning);
    in.faultShown = true;
    QCOMPARE (show (in), Show::Note);
    in.rigOnline = true;                        // TCI vivo, audio fermo: come prima
    QCOMPARE (show (in), Show::Warning);
    in = tciDown ();
    in.tciAudio = false;                        // scheda audio col CAT giu' (voce 572): come prima
    QCOMPARE (show (in), Show::Warning);
    in = tciDown ();
    in.stalled = false;
    QCOMPARE (show (in), Show::Nothing);
  }

  // con l'elenco degli avvisi della voce 594
  void tciAudioNote ()
  {
    using namespace nbm::tciaudio;
    using nbm::alerts::Kind;
    using nbm::alerts::Rank;
    auto const alert = [] (char const * key, Rank rank, Kind kind) {
      nbm::alerts::Alert a;
      a.key = QString::fromLatin1 (key);
      a.rank = rank;
      a.kind = kind;
      a.title = a.key;
      a.text = "text";
      return a;
    };
    nbm::alerts::List list;
    list.raise (alert ("audio", Rank::NoAudio, Kind::State), 1000);
    list.raise (alert ("txforeign", Rank::Cat, Kind::State), 1000);   // radio in TX da sola (voce 509): non e' un guasto
    QVERIFY (!faultListed (list));
    list.clear ("txforeign");
    for (auto const * key : {"cat", "catstuck", "tci"})
      {
        list.raise (alert (key, Rank::Cat, Kind::State), 2000);
        QVERIFY2 (faultListed (list), key);
        auto const * a = list.show (2000);
        QVERIFY (a);
        QCOMPARE (withNote (a->key, a->text, "back"), QString {"text\nback"});
        QCOMPARE (withNote (a->key, a->text, {}), QString {"text"});
        list.close (key, 2000);                 // chiuso dall'operatore: il guasto c'e' ancora
        QVERIFY2 (faultListed (list), key);
        list.clear (key);
        QVERIFY (!faultListed (list));
      }
    auto const * a = list.show (3000);
    QVERIFY (a);
    QCOMPARE (withNote (a->key, a->text, "back"), QString {"text"});

    // «Trasmissione fermata» aspetta dietro il guasto e si legge quando finisce, o se il guasto e' chiuso a mano
    list.clear ("audio");
    list.raise (alert ("tci", Rank::Cat, Kind::State), 4000);
    list.raise (alert ("txaudio", Rank::Info, Kind::Once), 4000);
    QCOMPARE (list.show (30000)->key, QString {"txaudio"});   // «tci» chiuso a mano da meno di un minuto (sopra)
    QCOMPARE (list.show (70000)->key, QString {"tci"});
    list.close ("tci", 70000);
    QCOMPARE (list.show (70000)->key, QString {"txaudio"});
    list.clear ("tci");
    QCOMPARE (list.show (80000)->key, QString {"txaudio"});
  }
};

QTEST_MAIN (TestNbmTxDefer)
#include "test_nbm_tx_defer.moc"
