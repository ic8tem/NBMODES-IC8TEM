// IC8TEM-Claude (17/12, voce 487): cane da guardia della finestra, decisioni pure (widgets/NbmGuiWatch.hpp)
#include <QtTest>

#include "widgets/NbmGuiWatch.hpp"

using nbm::guiwatch::Tracker;
using nbm::guiwatch::Verdict;

class TestNbmGuiWatch : public QObject
{
  Q_OBJECT

private:
  // un passo al secondo; la finestra batte finche' beating e' vero
  static Verdict run (Tracker& t, qint64& now, quint64& beat, int seconds, bool beating, qint64 threshold)
  {
    Verdict last = Verdict::Ok;
    for (int i = 0; i < seconds; ++i)
      {
        now += 1000;
        if (beating) ++beat;
        auto const v = t.step (now, beat, threshold);
        if (v != Verdict::Ok) last = v;
      }
    return last;
  }

private Q_SLOTS:
  void soglie ()
  {
    // IC8TEM: «60 s» su tutti i PC
    QCOMPARE (nbm::guiwatch::thresholdMs (8, -1), qint64 {60000});
    QCOMPARE (nbm::guiwatch::thresholdMs (4, -1), qint64 {60000});
    QCOMPARE (nbm::guiwatch::thresholdMs (2, -1), qint64 {60000});
    QCOMPARE (nbm::guiwatch::thresholdMs (1, -1), qint64 {60000});
    QCOMPARE (nbm::guiwatch::thresholdMs (0, -1), qint64 {60000});
    QCOMPARE (nbm::guiwatch::thresholdMs (8, 0), qint64 {0});        // spento
    QCOMPARE (nbm::guiwatch::thresholdMs (8, 3), qint64 {10000});    // minimo 10 s
    QCOMPARE (nbm::guiwatch::thresholdMs (2, 20), qint64 {20000});
    QCOMPARE (nbm::guiwatch::thresholdMs (8, 5000), qint64 {600000}); // massimo 10 minuti
    QCOMPARE (nbm::guiwatch::nextAskMs (30000, 30000), qint64 {90000});
    QCOMPARE (nbm::guiwatch::nextAskMs (45000, 120000), qint64 {165000});
  }

  void primaDelPrimoBattitoNonGuarda ()
  {
    Tracker t;
    qint64 now = 0;
    quint64 beat = 0;
    // avvio lento: 2 minuti senza ciclo degli eventi, nessun allarme
    QCOMPARE (run (t, now, beat, 120, false, 30000), Verdict::Idle);
    QVERIFY (!t.alarmed ());
  }

  void spentoConSogliaZero ()
  {
    Tracker t;
    qint64 now = 0;
    quint64 beat = 0;
    QCOMPARE (run (t, now, beat, 10, true, 0), Verdict::Idle);
    QCOMPARE (run (t, now, beat, 100, false, 0), Verdict::Idle);
  }

  void bloccoERipresa ()
  {
    Tracker t;
    qint64 now = 0;
    quint64 beat = 0;
    QCOMPARE (run (t, now, beat, 10, true, 30000), Verdict::Ok);
    // 29 s fermo: ancora niente
    QCOMPARE (run (t, now, beat, 29, false, 30000), Verdict::Ok);
    QVERIFY (!t.alarmed ());
    // al 30esimo secondo: bloccata
    QCOMPARE (run (t, now, beat, 1, false, 30000), Verdict::Hung);
    QVERIFY (t.alarmed ());
    QCOMPARE (t.stallMs (), qint64 {30000});
    // ancora ferma: nessuna seconda domanda prima di 30 + 60 s
    QCOMPARE (run (t, now, beat, 59, false, 30000), Verdict::Ok);
    QCOMPARE (run (t, now, beat, 1, false, 30000), Verdict::Hung);
    QCOMPARE (t.stallMs (), qint64 {90000});
    // riparte: Recovered una volta sola, con quanto e' stata ferma
    QCOMPARE (run (t, now, beat, 1, true, 30000), Verdict::Recovered);
    QCOMPARE (t.stallMs (), qint64 {91000});
    QVERIFY (!t.alarmed ());
    QCOMPARE (run (t, now, beat, 5, true, 30000), Verdict::Ok);
    // un nuovo blocco riparte dalla soglia, non dalla seconda domanda
    QCOMPARE (run (t, now, beat, 30, false, 30000), Verdict::Hung);
  }

  void sospensioneDelPc ()
  {
    Tracker t;
    qint64 now = 0;
    quint64 beat = 0;
    run (t, now, beat, 10, true, 30000);
    // il PC dorme 2 ore: il thread di guardia stesso non gira. Al risveglio la finestra non ha ancora battuto
    now += 2 * 3600 * 1000;
    QCOMPARE (t.step (now, beat, 30000), Verdict::Suspended);
    QVERIFY (!t.alarmed ());
    // il conto riparte dal risveglio
    QCOMPARE (run (t, now, beat, 29, false, 30000), Verdict::Ok);
    QCOMPARE (run (t, now, beat, 1, false, 30000), Verdict::Hung);
  }

  void messaggioApertoAlungo ()
  {
    Tracker t;
    qint64 now = 0;
    quint64 beat = 0;
    run (t, now, beat, 10, true, 30000);
    QCOMPARE (run (t, now, beat, 30, false, 30000), Verdict::Hung);
    // il messaggio resta aperto 5 minuti (il thread di guardia aspetta l'utente), poi «Aspetta»
    now += 5 * 60 * 1000;
    t.resumed (now, 30000);
    // non e' una sospensione e non si richiede subito: la domanda dopo ancora 60 s
    QCOMPARE (run (t, now, beat, 59, false, 30000), Verdict::Ok);
    QCOMPARE (run (t, now, beat, 1, false, 30000), Verdict::Hung);
  }

  void sogliaDiSerie60s ()
  {
    Tracker t;
    qint64 now = 0;
    quint64 beat = 0;
    run (t, now, beat, 5, true, 60000);
    QCOMPARE (run (t, now, beat, 59, false, 60000), Verdict::Ok);
    QCOMPARE (run (t, now, beat, 1, false, 60000), Verdict::Hung);
  }

  // avvio, Impostazioni, import ADIF e dialog modali: soglia piu' alta, non spenta
  void avvioEPause ()
  {
    using nbm::guiwatch::effectiveThresholdMs;
    QCOMPARE (effectiveThresholdMs (60000, 0, false), qint64 {180000});        // appena avviato
    QCOMPARE (effectiveThresholdMs (60000, 179999, false), qint64 {180000});
    QCOMPARE (effectiveThresholdMs (60000, 180000, false), qint64 {60000});    // dopo 3 minuti
    QCOMPARE (effectiveThresholdMs (60000, 3600000, true), qint64 {600000});   // pausa (Impostazioni, import ADIF)
    QCOMPARE (effectiveThresholdMs (60000, 0, true), qint64 {600000});
    QCOMPARE (effectiveThresholdMs (60000, 3600000, false, true), qint64 {180000});   // dialog modale aperto
    QCOMPARE (effectiveThresholdMs (60000, 3600000, true, true), qint64 {600000});
    QCOMPARE (effectiveThresholdMs (0, 3600000, true), qint64 {0});            // spento resta spento
    QCOMPARE (effectiveThresholdMs (600000, 3600000, false), qint64 {600000});
    QCOMPARE (nbm::guiwatch::board ().paused.load (), 0);
    {
      nbm::guiwatch::Pause const a;
      {
        nbm::guiwatch::Pause const b;
        QCOMPARE (nbm::guiwatch::board ().paused.load (), 2);
      }
      QCOMPARE (nbm::guiwatch::board ().paused.load (), 1);
    }
    QCOMPARE (nbm::guiwatch::board ().paused.load (), 0);
    // la soglia puo' cambiare a blocco gia' in corso: una pausa finita lascia scattare l'allarme subito
    Tracker t;
    qint64 now = 0;
    quint64 beat = 0;
    run (t, now, beat, 5, true, 60000);
    QCOMPARE (run (t, now, beat, 120, false, 600000), Verdict::Ok);
    QCOMPARE (run (t, now, beat, 1, false, 60000), Verdict::Hung);
  }

  void tabellone ()
  {
    nbm::guiwatch::setTxRequested (true);
    QVERIFY (nbm::guiwatch::board ().txRequested.load ());
    nbm::guiwatch::setTxRequested (false);
    QVERIFY (!nbm::guiwatch::board ().txRequested.load ());
    bool called = false;
    nbm::guiwatch::setRigStop ([&called] (std::function<void ()> done) {called = true; done ();});
    bool done = false;
    nbm::guiwatch::board ().rigStop ([&done] {done = true;});
    QVERIFY (called && done);
    nbm::guiwatch::setRigStop ({});
    QVERIFY (!nbm::guiwatch::board ().rigStop);
  }

  // IC8TEM-Claude (18/12, voce 494, IC8TEM: «Ferma la TX dopo 15 s»): quando fermare la TX con la finestra ferma
  void txFermaDopo15s ()
  {
    using namespace nbm::guiwatch;
    QCOMPARE (kTxStopMs, qint64 {15000});
    QCOMPARE (txStopAfterMs (60000), qint64 {15000});    // di serie: 15 s, l'avviso resta a 60 s
    QCOMPARE (txStopAfterMs (600000), qint64 {15000});
    QCOMPARE (txStopAfterMs (10000), qint64 {10000});    // soglia di prova piu' bassa: la TX si ferma prima del messaggio
    QCOMPARE (txStopAfterMs (0), qint64 {0});            // cane da guardia spento
    QVERIFY (!shouldStopTx (14999, true, false, 15000));
    QVERIFY (shouldStopTx (15000, true, false, 15000));
    QVERIFY (shouldStopTx (40000, true, false, 15000));
    QVERIFY (!shouldStopTx (40000, false, false, 15000));   // niente PTT ne' Tune chiesti: niente da fermare
    QVERIFY (!shouldStopTx (40000, true, true, 15000));     // gia' fermata in questo blocco: una volta sola
    QVERIFY (!shouldStopTx (40000, true, false, 0));        // spento
    QCOMPARE (txStopOutcome (true, true, true, true), TxStop::Done);
    QCOMPARE (txStopOutcome (true, true, false, false), TxStop::Done);        // radio senza audio registrato
    QCOMPARE (txStopOutcome (false, false, true, true), TxStop::Done);        // nessuna radio (VOX): basta l'audio
    QCOMPARE (txStopOutcome (true, false, true, true), TxStop::Unconfirmed);  // thread della radio fermo
    QCOMPARE (txStopOutcome (true, true, true, false), TxStop::Unconfirmed);
    QCOMPARE (txStopOutcome (false, false, false, false), TxStop::Unconfirmed);   // niente da chiamare
  }

  // il percorso del thread di guardia, simulato: finestra ferma in TX, un passo al secondo, con l'avviso a 60 s
  void txFermaSimulazione ()
  {
    using namespace nbm::guiwatch;
    auto& b = board ();
    b.txHeld.store (false);
    setTxRequested (true);
    int audioCalls = 0, rigCalls = 0;
    setAudioStop ([&audioCalls] (std::function<void ()> done) {++audioCalls; done ();});
    // come Configuration + TransceiverBase::release_ptt: esito vero nel tabellone, poi il segno di fine
    setRigRelease ([&rigCalls, &b] (std::function<void ()> done) {++rigCalls; b.rigReleaseResult.store (1); done ();});
    Tracker t;
    qint64 now = 0;
    quint64 beat = 0;
    run (t, now, beat, 5, true, 60000);
    qint64 stoppedAt = -1;
    bool hung = false;
    for (int s = 1; s <= 70; ++s)
      {
        now += 1000;
        auto const v = t.step (now, beat, 60000);
        if (v != Verdict::Idle && v != Verdict::Suspended
            && shouldStopTx (t.txStalledMs (now), b.txRequested.load (), b.txHeld.load (), txStopAfterMs (60000)))
          {
            b.txHeld.store (true);   // come stopTx in NbmGuiWatch.cpp: prima di tutto il resto
            b.rigReleaseResult.store (0);
            std::lock_guard<std::mutex> lock {b.mutex};
            b.audioStop ([] {});
            b.rigRelease ([] {});
            stoppedAt = t.txStalledMs (now);
          }
        if (v == Verdict::Hung) {hung = true; QCOMPARE (t.stallMs (), qint64 {60000});}
      }
    QCOMPARE (stoppedAt, qint64 {15000});   // a 15 s, una volta sola, anche se la finestra resta ferma 70 s
    QCOMPARE (audioCalls, 1);
    QCOMPARE (rigCalls, 1);
    QCOMPARE (b.rigReleaseResult.load (), 1);
    QCOMPARE (txStopOutcome (true, b.rigReleaseResult.load () == 1, true, true), TxStop::Done);
    QVERIFY (hung);                         // l'avviso a 60 s c'e' ancora
    QVERIFY (txHeld ());
    // la finestra riparte: vede l'arresto una volta sola (spegne «Abilita TX») e il blocco successivo e' nuovo
    QCOMPARE (run (t, now, beat, 1, true, 60000), Verdict::Recovered);
    QVERIFY (takeTxHeld ());
    QVERIFY (!takeTxHeld ());
    QVERIFY (!txHeld ());
    // finestra ferma 20 s senza TX: niente da fermare
    setTxRequested (false);
    for (int s = 1; s <= 20; ++s)
      {
        now += 1000;
        auto const v = t.step (now, beat, 60000);
        QVERIFY (!(v != Verdict::Idle && shouldStopTx (t.stalledMs (now), b.txRequested.load (), b.txHeld.load (), txStopAfterMs (60000))));
      }
    QCOMPARE (t.stalledMs (now), qint64 {20000});
    // ripresa e sospensione: il conto da cui si misura i 15 s riparte da zero
    run (t, now, beat, 1, true, 60000);
    QCOMPARE (t.stalledMs (now), qint64 {0});
    run (t, now, beat, 10, false, 60000);
    now += 3600 * 1000;
    QCOMPARE (t.step (now, beat, 60000), Verdict::Suspended);
    QCOMPARE (t.stalledMs (now), qint64 {0});
    // revisione avversaria: per la TX la sospensione non azzera (txStalledMs): PC che lavora sul file di paging,
    // thread di guardia fermo anche lui. 10 s + 1 h senza battiti; al passo dopo la sospensione la TX si ferma
    QCOMPARE (t.txStalledMs (now), qint64 {10000 + 3600 * 1000});
    now += 1000;
    QCOMPARE (t.step (now, beat, 60000), Verdict::Ok);
    QVERIFY (shouldStopTx (t.txStalledMs (now), true, false, txStopAfterMs (60000)));
    // sospensione vera del PC: la finestra batte appena il PC si sveglia, niente arresto a vuoto
    run (t, now, beat, 1, true, 60000);
    now += 3600 * 1000;
    QCOMPARE (t.step (now, beat, 60000), Verdict::Suspended);
    now += 1000;
    ++beat;
    t.step (now, beat, 60000);
    QCOMPARE (t.txStalledMs (now), qint64 {0});
    QVERIFY (!shouldStopTx (t.txStalledMs (now), true, false, txStopAfterMs (60000)));
    QCOMPARE (Tracker {}.stalledMs (123456), qint64 {0});   // non armato: mai
    QCOMPARE (Tracker {}.txStalledMs (123456), qint64 {0});
    setAudioStop ({});
    setRigRelease ({});
    QVERIFY (!b.audioStop && !b.rigRelease);
    setTxRequested (false);
  }
};

QTEST_GUILESS_MAIN (TestNbmGuiWatch)
#include "test_nbm_gui_watch.moc"
