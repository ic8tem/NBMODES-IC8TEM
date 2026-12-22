// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Avviso dopo 5 s e riprova»): audio di ricezione fermo
#include <QtTest>
#include "widgets/NbmAudioStall.hpp"
#include "widgets/NbmReconnect.hpp"

using namespace nbm::audiostall;

class TestNbmAudioStall : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  // IC8TEM-Claude (20/12, voce 551; 22/12, voce 571): dopo un errore la scheda resta scelta e la riapertura la ritrova per
  // nome anche con un numero nuovo; se non c'e' non se ne apre un'altra
  void cardIsFoundAgainByName ()
  {
    QString const codec = QStringLiteral ("USB Audio CODEC ");
    QCOMPARE (pickByName ({QStringLiteral ("Microphone"), codec}, codec, -1), 1);
    QCOMPARE (pickByName ({QStringLiteral ("Microphone")}, codec, -1), -1);
    QCOMPARE (pickByName ({}, codec, -1), -1);   // audio di Windows che riparte: per un momento non c'e' nessuna scheda
  }

  // IC8TEM-Claude (22/12, voce 571, registro di IK0NHT del 14/12): 35 minuti senza audio dopo un errore solo, perche' la
  // serie di riavvii si spegneva. Gli stessi passi di MainWindow::showSoundInError e nbmReconnectTick, con la scheda che non
  // si apre per 35 minuti: un tentativo ogni 5 s fino alla fine, un riquadro solo, poi l'audio torna
  void errorsKeepTheSeriesGoing ()
  {
    nbm::Reconnect r;
    int attempts = 0, banners = 0, logged = 0;
    auto const error = [&] (qint64 now) {
      int const n = r.attempts ();
      auto const notice = noticeForInputError (true, r.retrying (), n, nbm::Reconnect::shouldLog (n));
      if (Notice::LogOnly == notice) ++logged;
      if (Notice::Banner != notice) return;
      ++banners;
      r.failed (now);
    };
    qint64 const end = 35 * 60 * 1000;
    error (1000);
    for (qint64 now = 1250; now < end; now += 250)
      if (r.due (now))
        {
          r.attempt (now);
          ++attempts;
          error (now + 20);
        }
    QCOMPARE (banners, 1);
    QCOMPARE (attempts, 420);         // 12 al minuto
    QCOMPARE (logged, 5 + 35);        // i primi 5, poi uno al minuto
    QVERIFY (r.retrying ());
    QVERIFY (r.due (end + 5000));
    r.attempt (end + 5000);
    QVERIFY (!r.dataAfterAttempt (end + 4000));   // blocco rimasto da prima
    QVERIFY (r.dataAfterAttempt (end + 5100));
    QVERIFY (r.restored (end + 5100));
    error (end + 60000);              // un guasto nuovo si dice di nuovo
    QCOMPARE (banners, 2);
  }

  // IC8TEM-Claude (22/12, voce 551, seconda revisione): la scheda resta scelta, la serie di riavvii continua, e il riquadro
  // rosso tornava ogni 5 s, anche dopo «chiudi»
  void inputErrorIsShownOncePerSeries ()
  {
    QVERIFY (noticeForInputError (true, false, 0, false) == Notice::Banner);      // primo errore
    QVERIFY (noticeForInputError (true, true, 0, false) == Notice::Banner);       // serie appena partita, nessun tentativo
    QVERIFY (noticeForInputError (true, true, 1, true) == Notice::LogOnly);       // tentativo non riuscito: solo registro
    QVERIFY (noticeForInputError (true, true, 7, false) == Notice::Quiet);        // e non a ogni tentativo
    QVERIFY (noticeForInputError (true, false, 4, false) == Notice::Banner);      // serie finita, guasto nuovo
    QVERIFY (noticeForInputError (false, false, 0, false) == Notice::LogOnly);    // Monitor spento: niente promesse
    QVERIFY (noticeForInputError (false, true, 3, true) == Notice::LogOnly);
  }

  // IC8TEM-Claude (22/12, voce 551, seconda revisione): sul Mac fermare una scheda sparita aspettava per sempre
  void lostCardIsNotWaitedFor ()
  {
#ifdef Q_OS_MACOS
    QVERIFY (stopWaitsForCard ());
#else
    QVERIFY (!stopWaitsForCard ());   // Windows e Linux: stop () come prima, senza guardare niente
#endif
    int slept = 0;
    qint64 delivered = 1000;
    // scheda viva, un blocco ogni 85 ms (4096 campioni a 48 kHz): si vede al primo blocco
    QVERIFY (cardAnswers ([&] {return delivered;}, [&] (int ms) {if ((slept += ms) >= 85) delivered = 86333;}));
    QCOMPARE (slept, 85);
    // il conto riparte da zero (scheda riavviata nel frattempo): e' viva anche quella
    slept = 0;
    QVERIFY (cardAnswers ([&] {return delivered;}, [&] (int ms) {slept += ms; delivered = 0;}));
    QCOMPARE (slept, kCardProbeStepMs);
    // scheda sparita: il conto non si muove piu', la prova finisce al limite
    slept = 0;
    QVERIFY (!cardAnswers ([&] {return delivered;}, [&] (int ms) {slept += ms;}));
    QCOMPARE (slept, kCardProbeMs);
  }

  // terza revisione: anello di Qt pieno (4 periodi) perche' il thread dell'audio e' in ritardo: la scheda viva non riesce a
  // scrivere e il conto e' fermo. Si risponde subito, senza tenere fermo mezzo secondo l'inizio della TX
  void fullRingIsNotWatched ()
  {
    QVERIFY (ringIsFull (4 * 4096, 4096));
    QVERIFY (!ringIsFull (4 * 4096 - 4, 4096));   // c'e' ancora posto: il prossimo blocco muove il conto
    QVERIFY (!ringIsFull (0, 4096));
    QVERIFY (!ringIsFull (0, 0));                 // stream mai aperto
    int slept = 0;
    QVERIFY (!cardAnswers ([] {return qint64 (0);}, [&] (int ms) {slept += ms;}, true));
    QCOMPARE (slept, 0);
  }

  void fiveSecondsThreshold ()
  {
    QCOMPARE (kStallMs, qint64 {5000});
    auto d = decide (10000, 5000, true, false);   // 5 s esatti: ancora no
    QVERIFY (!d.stalled);
    QVERIFY (!d.warnNow);
    QVERIFY (!d.restartSoundcard);
    d = decide (10001, 5000, true, false);        // oltre 5 s: riquadro e scheda riaperta
    QVERIFY (d.stalled);
    QVERIFY (d.warnNow);
    QVERIFY (d.restartSoundcard);
  }

  void warnsOnlyOncePerGap ()
  {
    auto d = decide (20000, 1000, true, true);    // riquadro gia' mostrato: niente seconda riga, si riprova
    QVERIFY (d.stalled);
    QVERIFY (!d.warnNow);
    QVERIFY (d.restartSoundcard);
  }

  void tciAndSdrAreNotReopenedHere ()
  {
    // TCI (voce 485) e SDR hanno le loro regole: riquadro e TX ferma si', riapertura della scheda no
    auto const d = decide (20000, 1000, false, false);
    QVERIFY (d.stalled);
    QVERIFY (d.warnNow);
    QVERIFY (!d.restartSoundcard);
  }

  void audioFlowingIsNeverStalled ()
  {
    QVERIFY (!decide (1000, 1000, true, true).stalled);
    QVERIFY (!decide (1000, 2000, true, false).stalled);   // blocco piu' recente di «adesso» (orologi diversi)
  }

  void standbyGapIsNotLostAudio ()
  {
    QVERIFY (!checkGap (10000, 0));        // primo controllo
    QVERIFY (!checkGap (12000, 10000));    // giro normale (2 s)
    QVERIFY (!checkGap (15000, 10000));
    QVERIFY (checkGap (3600000, 10000));   // un'ora di standby fra due controlli
  }

  // IC8TEM-Claude (18/12, voce 495, generale): la voce 476 sposta l'ora di Windows. I tempi del controllo vengono dal
  // tempo dall'avvio del PC (nbm::power::uptimeMs): l'audio che arriva ogni 1 s resta «audio che arriva» anche se nel
  // frattempo l'ora salta avanti di 30 s. Con l'ora di Windows (com'era) lo stesso giro dava audio fermo e TX spenta.
  void clockJumpIsNotLostAudio ()
  {
    qint64 const uptimeAudio = 100000;           // ultimo blocco audio, tempo dall'avvio
    qint64 const uptimeCheck = 101000;           // controllo 1 s dopo
    qint64 const wallAudio = 1700000000000;      // gli stessi due momenti con l'ora di Windows...
    qint64 const wallCheck = wallAudio + 1000 + 30000;   // ...corretta in avanti di 30 s nel mezzo
    QVERIFY (decide (wallCheck, wallAudio, true, false).stalled);       // quello che succedeva prima
    QVERIFY (!decide (uptimeCheck, uptimeAudio, true, false).stalled);  // ora
    QVERIFY (!checkGap (uptimeCheck, uptimeCheck - 2000));              // e non e' nemmeno un buco da standby
  }

  void sameCardFoundByName ()
  {
    QStringList const now {QStringLiteral ("Microfono (Realtek)"), QStringLiteral ("Microfono (USB Audio CODEC)")};
    // la scheda salvata c'e' ancora identica: quella
    QCOMPARE (pickByName (now, QStringLiteral ("Microfono (USB Audio CODEC)"), 1), 1);
    // cavo USB riattaccato: numero cambiato (non piu' identica), si ritrova per nome
    QCOMPARE (pickByName (now, QStringLiteral ("Microfono (USB Audio CODEC)"), -1), 1);
    // il numero vecchio ora e' di un'altra scheda: conta il nome
    QCOMPARE (pickByName (now, QStringLiteral ("Microfono (USB Audio CODEC)"), 0), 1);
    // grafia cambiata dal driver
    QCOMPARE (pickByName (now, QStringLiteral ("microfono (usb audio codec)"), -1), 1);
    // staccata: nessuna
    QCOMPARE (pickByName ({QStringLiteral ("Microfono (Realtek)")}, QStringLiteral ("Microfono (USB Audio CODEC)"), -1), -1);
    QCOMPARE (pickByName (now, QString {}, -1), -1);
  }
};

QTEST_GUILESS_MAIN (TestNbmAudioStall)
#include "test_nbm_audio_stall.moc"
