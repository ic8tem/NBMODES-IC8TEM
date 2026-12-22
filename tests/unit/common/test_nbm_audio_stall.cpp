// IC8TEM-Claude (18/12, voce 495, IC8TEM: «Avviso dopo 5 s e riprova»): audio di ricezione fermo
#include <QtTest>
#include <QFile>
#include <QRegularExpression>
#include <QVector>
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

  // voce 593: la scheda manca (radio spenta) e si cerca ogni 5 s; l'elenco, che su Windows pesa, si legge solo quando serve
  void missingCardIsReadOnlyWhenNeeded ()
  {
    QString const codec {"USB Audio CODEC"};
    QString const off {"|Line In|Webcam|"}, back {"|Line In|USB Audio CODEC|Webcam|"};   // numeri delle schede per Windows
    nbm::audiostall::MissingCard m;
    // un tentativo ogni 5 s: quante volte si legge l'elenco, e quando
    auto const run = [&] (qint64 from, qint64 to, QString const& cards, QString const& name) {
        QList<qint64> read;
        for (qint64 t = from; t < to; t += 5000)
          if (m.lookNow (name, cards, t))
            {
              m.listed (name, false, cards, t);
              read << t;
            }
        return read;
      };
    // la prima volta subito, poi finche' il driver si assesta, poi ogni 30 s
    QCOMPARE (run (100000, 180000, off, codec), (QList<qint64> {100000, 105000, 110000, 140000, 170000}));
    // radio spenta tutto il giorno: due letture al minuto invece di dodici
    QVERIFY (run (180000, 180000 + 86400000, off, codec).size () <= 2880);
    // la radio si accende: i numeri cambiano e si guarda al primo tentativo, poi ancora per 15 s
    qint64 const on = 90000000;
    QCOMPARE (run (on, on + 25000, back, codec), (QList<qint64> {on, on + 5000, on + 10000}));
    // cambia la scheda scelta: si guarda subito
    QVERIFY (m.lookNow ("Line In", back, on + 25000));
    // trovata: da qui si legge a ogni apertura, come sempre
    m.listed (codec, true, back, on + 30000);
    QVERIFY (m.lookNow (codec, back, on + 30001));
    // sparita di nuovo: il conto riparte
    m.listed (codec, false, off, on + 40000);
    QCOMPARE (run (on + 45000, on + 65000, off, codec), (QList<qint64> {on + 45000, on + 50000}));
    // senza i numeri (Mac e Linux) si legge sempre
    nbm::audiostall::MissingCard n;
    for (qint64 t = 0; t < 600000; t += 5000)
      {
        QVERIFY (n.lookNow (codec, {}, t));
        n.listed (codec, false, {}, t);
      }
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

  // IC8TEM-Claude (22/12, voce 574, dal registro di IK0NHT): blocchi che arrivano ma non portano nessun suono
  void blockWithoutSound ()
  {
    QVector<short> b (3456, 0);
    auto const sound = [&b] {return hasSound (b.constData (), b.size ());};
    QVERIFY (!sound ());                                  // tutti zeri
    b.fill (-37);
    QVERIFY (!sound ());                                  // valore fisso: ingresso muto con la sua continua
    b.fill (0);
    for (int i = 0; i < b.size (); ++i) b[i] = short (i % 3 - 1);
    QVERIFY (!sound ());                                  // -1, 0, +1: arrotondamento, nel registro «picco 0»
    b[b.size () - 1] = 2;
    QVERIFY (sound ());                                   // basta l'ultimo campione
    b.fill (0);
    b[0] = -32768;
    b[1] = 32767;
    QVERIFY (sound ());
    QVERIFY (!hasSound (b.constData (), 0));
    QVERIFY (!hasSound (nullptr, 100));
  }

  void silenceWaitsAWholePeriod ()
  {
    QCOMPARE (silentAfterMs (7.5), qint64 {20000});
    QCOMPARE (silentAfterMs (15.), qint64 {20000});
    QCOMPARE (silentAfterMs (60.), qint64 {65000});
    QCOMPARE (silentAfterMs (0.), qint64 {20000});
  }

  void silenceIsReportedOnce ()
  {
    Silence s;
    int warned = 0;
    qint64 at = 0;
    for (qint64 t = 1000; t <= 120000; t += 500)
      if (s.check (t, 0, 0, true, 15.) == Silence::Event::Silent) {++warned; at = t;}
    QCOMPARE (warned, 1);
    QCOMPARE (at, qint64 {21000});                        // 20 s dopo il primo controllo
    QVERIFY (s.warned ());
    QCOMPARE (s.silentMs (), qint64 {119000});
    // torna un suono: una volta sola «tornato», con la durata; poi si riparte da zero
    QVERIFY (s.check (120500, 120400, 120400, true, 15.) == Silence::Event::Back);
    QCOMPARE (s.lastSilentMs (), qint64 {119000});
    QCOMPARE (s.silentMs (), qint64 {0});
    QVERIFY (s.check (121000, 120900, 120900, true, 15.) == Silence::Event::None);
    // il silenzio seguente avvisa di nuovo, dopo altri 20 s
    warned = 0;
    for (qint64 t = 121500; t <= 150000; t += 500)
      if (s.check (t, 120900, 120900, true, 15.) == Silence::Event::Silent) {++warned; at = t;}
    QCOMPARE (warned, 1);
    QCOMPARE (at, qint64 {141000});
  }

  void soundKeepsTheCountAtZero ()
  {
    Silence s;
    for (qint64 t = 1000; t <= 600000; t += 500)
      // un blocco su quaranta ha un suono: ogni 20 s, mai 20 s interi di silenzio
      QVERIFY (s.check (t, t - t % 20000 + 1, t - t % 20000 + 1, true, 15.) == Silence::Event::None);
    QVERIFY (!s.warned ());
  }

  // chiamando CQ in FT8 si ascolta 15 s alla volta: la TX ferma il conto, non lo azzera
  void transmissionPausesTheCount ()
  {
    Silence s;
    qint64 t = 1000, at = 0;
    for (int period = 0; period < 6 && !at; ++period)
      {
        for (qint64 const end = t + 15000; t < end; t += 500)
          if (s.check (t, 0, 0, true, 15.) == Silence::Event::Silent) at = t;
        for (qint64 const end = t + 15000; t < end; t += 500) s.pause ();
      }
    QCOMPARE (at, qint64 {1000 + 15000 + 15000 + 5500});  // nel secondo periodo di ascolto
  }

  void onlyListenedTimeCounts ()
  {
    Silence s;
    // i blocchi non arrivano proprio: lo dice l'avviso della voce 495, qui non si conta
    for (qint64 t = 1000; t <= 60000; t += 500) QVERIFY (s.check (t, 0, 0, false, 15.) == Silence::Event::None);
    QCOMPARE (s.silentMs (), qint64 {0});
    // standby di un'ora fra due controlli: non e' un'ora di silenzio
    QVERIFY (s.check (3660000, 0, 0, true, 15.) == Silence::Event::None);
    QCOMPARE (s.silentMs (), qint64 {0});
    // Monitor spento: si riparte, e si sa se il riquadro era a video
    for (qint64 t = 3660500; t <= 3690000; t += 500) s.check (t, 0, 0, true, 15.);
    QVERIFY (s.warned ());
    QVERIFY (s.reset ());
    QVERIFY (!s.warned ());
    QVERIFY (!s.reset ());
    QVERIFY (s.check (3700000, 0, 0, true, 15.) == Silence::Event::None);
  }

  // revisione: una TX di 3 s sta sotto il passo massimo di 5 s: senza pause () veniva contata come silenzio
  void shortTransmissionIsNotSilence ()
  {
    Silence s;
    s.check (1000, 0, 0, true, 15.);
    s.check (3000, 0, 0, true, 15.);
    QCOMPARE (s.silentMs (), qint64 {2000});
    s.pause ();
    s.check (6000, 0, 0, true, 15.);
    QCOMPARE (s.silentMs (), qint64 {2000});
    s.check (8000, 0, 0, true, 15.);
    QCOMPARE (s.silentMs (), qint64 {4000});
    // Monitor spento e riacceso: il conto riparte da zero, non dall'avviso di prima
    s.reset ();
    s.check (10000, 0, 0, true, 15.);
    QCOMPARE (s.silentMs (), qint64 {0});
  }

  // revisione: radio spenta e scheda col suo rumore: blocchi da ±1 e da ±3 mescolati. Ad avviso dato il riquadro resta;
  // lo toglie solo un suono piu' forte
  void noiseOfTheCardDoesNotToggle ()
  {
    QVector<short> b (3456, 0);
    b[100] = 3; b[200] = -3;
    QVERIFY (hasSound (b.constData (), b.size ()));
    QVERIFY (!hasSound (b.constData (), b.size (), kLoudSpan));
    b[300] = 4;
    QVERIFY (hasSound (b.constData (), b.size (), kLoudSpan));

    Silence s;
    qint64 t = 1000;
    for (; t <= 21000; t += 2000) s.check (t, 0, 0, true, 15.);
    QVERIFY (s.warned ());
    for (; t <= 120000; t += 2000) QVERIFY (s.check (t, t - 100, 0, true, 15.) == Silence::Event::None);
    QVERIFY (s.warned ());
    QVERIFY (s.check (t, t - 100, t - 100, true, 15.) == Silence::Event::Back);
    // finito l'avviso basta di nuovo il suono piu' piccolo per azzerare il conto
    for (qint64 const end = t + 100000; t < end; t += 2000) QVERIFY (s.check (t, t - 100, 0, true, 15.) == Silence::Event::None);
    QVERIFY (!s.warned ());
  }

  // revisione: muto, poi blocchi fermi (cavo, TCI: ha il suo avviso), poi blocchi ancora muti: si avvisa di nuovo
  void silentAgainAfterAStop ()
  {
    Silence s;
    qint64 t = 1000;
    int warned = 0;
    for (; t <= 41000; t += 2000) if (s.check (t, 0, 0, true, 15.) == Silence::Event::Silent) ++warned;
    QCOMPARE (warned, 1);
    QVERIFY (s.check (t, 0, 0, false, 15.) == Silence::Event::Stopped);   // il riquadro «muto» lascia il posto
    QVERIFY (!s.wanted ());
    for (qint64 const end = t + 14000; t < end;) QVERIFY (s.check (t += 2000, 0, 0, false, 15.) == Silence::Event::None);
    QCOMPARE (s.silentMs (), qint64 {0});
    qint64 const restart = t;
    qint64 at = 0;
    for (qint64 const end = t + 60000; t < end;) if (s.check (t += 2000, 0, 0, true, 15.) == Silence::Event::Silent) {++warned; at = t;}
    QCOMPARE (warned, 2);
    QCOMPARE (at - restart, qint64 {20000});
  }

  // revisione: un altro errore nello stesso riquadro lo copriva per sempre. L'avviso resta voluto finche' dura il silenzio;
  // chiuso dall'operatore non torna, ma il silenzio seguente avvisa di nuovo
  void wantedUntilClosedOrOver ()
  {
    Silence s;
    s.closed ();                                           // nessun avviso: non conta
    qint64 t = 1000;
    for (; t < 21000; t += 2000) {s.check (t, 0, 0, true, 15.); QVERIFY (!s.wanted ());}
    for (; t <= 61000; t += 2000) {s.check (t, 0, 0, true, 15.); QVERIFY (s.wanted ());}
    s.closed ();
    for (; t <= 91000; t += 2000) {s.check (t, 0, 0, true, 15.); QVERIFY (!s.wanted ());}
    QVERIFY (s.warned ());
    QVERIFY (s.check (t, t - 100, t - 100, true, 15.) == Silence::Event::Back);
    QVERIFY (!s.wanted ());
    qint64 const sound = t - 100;
    for (qint64 const end = t + 30000; t < end;) s.check (t += 2000, sound, sound, true, 15.);
    QVERIFY (s.wanted ());
  }

  // IC8TEM-Claude (22/12, dalla revisione della voce 574): JTTY riceve per una strada sua (JttyReceiveMailbox) e l'audio che
  // arrivava di li' non lo segnava nessuno: «nessun audio» dopo 5 s, TX fermata, scheda riaperta ogni 5 s. Tutte e due le
  // strade devono passare da nbmRxAudioSeen, l'unica che segna l'ora (il risveglio dallo standby la mette ad adesso)
  void everyReceivePathIsNoted ()
  {
    auto const body = [] (char const * file, QString const& from, QString const& to) {
      QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/") + QLatin1String (file)};
      if (!f.open (QIODevice::ReadOnly | QIODevice::Text)) return QString {};
      auto text = QString::fromUtf8 (f.readAll ());
      text.remove (QRegularExpression {QStringLiteral ("//[^\\n]*")});   // un richiamo commentato non conta
      int const at = text.indexOf (from);
      return at < 0 ? QString {} : text.mid (at, text.indexOf (to, at) - at);
    };
    auto const timed = body ("mainwindow.cpp", QStringLiteral ("live_data_sink = [this]"), QStringLiteral ("dataSink (frames);"));
    QVERIFY2 (timed.contains (QStringLiteral ("nbmRxAudioSeen (block->samples.data ()")), qPrintable (timed.left (200)));
    auto const jtty = body ("mainwindow_jtty_receive.cpp", QStringLiteral ("void MainWindow::pumpJttyReceive()"), QStringLiteral ("\n}\n"));
    QVERIFY2 (jtty.contains (QStringLiteral ("nbmRxAudioSeen (event.samples.data ()")), qPrintable (jtty.left (200)));
  }

  // revisione: scelta un'altra scheda, muta anche lei: l'avviso di prima (col nome vecchio) va via e si riconta
  void anotherCardStartsAgain ()
  {
    Silence s;
    QVERIFY (!s.source (QStringLiteral ("Microfono (USB Audio CODEC)")));
    qint64 t = 1000;
    for (; t <= 31000; t += 2000)
      {
        QVERIFY (!s.source (QStringLiteral ("Microfono (USB Audio CODEC)")));
        s.check (t, 0, 0, true, 15.);
      }
    QVERIFY (s.warned ());
    QVERIFY (s.source (QStringLiteral ("Line In (Realtek)")));
    QVERIFY (!s.warned ());
    QVERIFY (!s.source (QStringLiteral ("Line In (Realtek)")));
    qint64 const from = t;
    qint64 at = 0;
    for (; t <= 80000; t += 2000) if (s.check (t, 0, 0, true, 15.) == Silence::Event::Silent) at = t;
    QCOMPARE (at - from, qint64 {20000});
  }
};

QTEST_GUILESS_MAIN (TestNbmAudioStall)
#include "test_nbm_audio_stall.moc"
