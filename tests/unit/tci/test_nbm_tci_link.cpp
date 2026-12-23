// IC8TEM-Claude (9/12, voce 36): prove della logica pura del collegamento TCI (Transceiver/NbmTciLink.hpp):
// comandi spezzati in piu' messaggi, tempi della riconnessione ogni 5 s, TX ferma dopo una caduta in TX.

#include <QtTest>
#include <QFile>
#include "Transceiver/NbmTciLink.hpp"

namespace
{
  bool known (QString const& head)
  {
    static QStringList const names {"vfo", "trx", "ready", "start", "stop", "protocol", "device",
                                    "modulation", "split_enable", "audio_start", "rx_enable"};
    return names.contains (head);
  }
}

class TestNbmTciLink : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void complete_messages_pass_at_once ()
  {
    nbm::TciMessageBuffer b;
    QCOMPARE (b.feed ("vfo:0,0,14074000;trx:0,false;", known),
              (QStringList {"vfo:0,0,14074000", "trx:0,false"}));
    QVERIFY (!b.hasPending ());
  }

  Q_SLOT void split_command_is_joined ()
  {
    nbm::TciMessageBuffer b;
    QCOMPARE (b.feed ("trx:0,false;vfo:0,0,14", known), (QStringList {"trx:0,false"}));
    QVERIFY (b.hasPending ());
    QCOMPARE (b.feed ("074000;", known), (QStringList {"vfo:0,0,14074000"}));
    QVERIFY (!b.hasPending ());
    // spezzato a meta' del nome
    QCOMPARE (b.feed ("vf", known), QStringList {});
    QCOMPARE (b.feed ("o:0,1,7074000;ready;", known), (QStringList {"vfo:0,1,7074000", "ready"}));
  }

  Q_SLOT void unterminated_message_followed_by_new_command ()
  {
    nbm::TciMessageBuffer b;
    // server che non mette il «;» finale: il pezzo passa appena arriva il comando dopo
    QCOMPARE (b.feed ("split_enable:0,false", known), QStringList {});
    QCOMPARE (b.feed ("ready", known), (QStringList {"split_enable:0,false"}));
    QCOMPARE (b.flush (), (QStringList {"ready"}));
    QCOMPARE (b.flush (), QStringList {});
  }

  Q_SLOT void head_of_command ()
  {
    QCOMPARE (nbm::TciMessageBuffer::head ("VFO:0,0,1;"), QString {"vfo"});
    QCOMPARE (nbm::TciMessageBuffer::head ("ready;"), QString {"ready"});
    QCOMPARE (nbm::TciMessageBuffer::head ("074000;"), QString {"074000"});
  }

  Q_SLOT void reconnect_every_five_seconds ()
  {
    nbm::TciReconnect r;
    QVERIFY (!r.retrying ());
    r.lost (1000, false);
    QVERIFY (r.retrying ());
    QVERIFY (!r.due (5999));
    QCOMPARE (r.secondsToNext (1000), 5);
    QVERIFY (r.due (6000));
    QCOMPARE (r.attempt (6000), 1);
    QVERIFY (!r.due (10999));
    r.lost (8000, false);                 // nuove cadute durante la serie non rimandano il tentativo
    QVERIFY (r.due (11000));
    QCOMPARE (r.attempt (11000), 2);
    QVERIFY (r.restored (12500));
    QCOMPARE (r.lastDownMs (), qint64 {11500});
    QVERIFY (!r.restored (13000));
    QVERIFY (!r.due (99999));
  }

  Q_SLOT void never_during_transmission ()
  {
    nbm::TciReconnect r;
    r.lost (0, false);
    QVERIFY (!r.due (6000, true));
    QVERIFY (r.due (6000, false));
  }

  Q_SLOT void loss_in_tx_is_reported_once ()
  {
    nbm::TciReconnect r;
    r.lost (0, true);
    QVERIFY (r.takeTxStopped ());
    QVERIFY (!r.takeTxStopped ());
    r.reset ();
    QVERIFY (!r.retrying ());
  }

  Q_SLOT void log_first_five_then_every_minute ()
  {
    QVERIFY (nbm::TciReconnect::shouldLog (1));
    QVERIFY (nbm::TciReconnect::shouldLog (5));
    QVERIFY (!nbm::TciReconnect::shouldLog (6));
    QVERIFY (nbm::TciReconnect::shouldLog (12));
    QVERIFY (!nbm::TciReconnect::shouldLog (13));
    QVERIFY (nbm::TciReconnect::shouldLog (24));
  }

  // IC8TEM-Claude (17/12, voce 485, IW2DNI con ExpertSDR3): collegamento TCI aperto ma server fermo
  using Live = nbm::TciLiveness;
  using Act = nbm::TciLiveness::Action;

  // un giro ogni 500 ms (come do_poll) da from+500 a to: la prima azione diversa da None, con l'ora (revisione: i giri
  // radi ora sono un buco da standby e non si giudicano, quindi le prove girano fitte come il programma)
  struct Ev {qint64 t; nbm::TciLiveness::Action a;};
  static Ev next (nbm::TciLiveness& l, qint64 from, qint64 to, bool audio)
  {
    for (qint64 t = from + 500; t <= to; t += 500)
      {
        auto const a = l.tick (t, true, audio, false);
        if (a != nbm::TciLiveness::Action::None) return {t, a};
      }
    return {to, nbm::TciLiveness::Action::None};
  }

  Q_SLOT void liveness_probes_at_once_then_pings_after_five_quiet_seconds ()
  {
    Live l;
    l.connected (1000);
    QCOMPARE (l.tick (1500, true, false, false), Act::Ping);       // prova subito: il server risponde ai ping?
    auto e = next (l, 1500, 30000, false);
    QCOMPARE (e.t, qint64 {6000});                                  // 5 s di silenzio
    QCOMPARE (e.a, Act::Ping);
    e = next (l, 6000, 30000, false);
    QCOMPARE (e.t, qint64 {11000});                                 // un ping ogni 5 s, non a ogni giro
    QCOMPARE (e.a, Act::Ping);
    l.heard (11200);                                                // un messaggio qualunque azzera il silenzio
    e = next (l, 11000, 30000, false);
    QCOMPARE (e.t, qint64 {16500});
    QCOMPARE (e.a, Act::Ping);
  }

  Q_SLOT void liveness_stale_after_twenty_seconds_when_server_answers_pings ()
  {
    Live l;
    l.connected (0);
    QCOMPARE (l.tick (500, true, false, false), Act::Ping);
    l.pong (510);
    QVERIFY (l.answersPing ());
    // poi ExpertSDR si ferma: piu' niente, nemmeno i pong
    qint64 const pings[] {6000, 11000, 16000};
    qint64 t = 500;
    for (auto p : pings)
      {
        auto const e = next (l, t, 30000, false);
        QCOMPARE (e.t, p);
        QCOMPARE (e.a, Act::Ping);
        t = e.t;
      }
    auto const e = next (l, t, 30000, false);
    QCOMPARE (e.t, qint64 {21000});
    QCOMPARE (e.a, Act::Stale);
    QCOMPARE (l.quietMs (21000), qint64 {20490});
    // detto una volta sola: chi chiama chiude il collegamento e alla ripresa chiama connected()
    QVERIFY (l.tick (21500, true, false, false) != Act::Stale);
    l.connected (40000);
    QVERIFY (!l.answersPing ());
    QCOMPARE (l.tick (40500, true, false, false), Act::Ping);      // nuovo collegamento: nuova prova
    for (qint64 u = 41000; u <= 70000; u += 500)                    // non ha risposto: mai Stale
      QVERIFY (l.tick (u, true, false, false) != Act::Stale);
  }

  Q_SLOT void liveness_chatty_server_that_answers_the_probe_is_watched ()
  {
    // revisione: ExpertSDR3 con i sensori RX manda un messaggio ogni 500 ms e non resta mai 5 s in silenzio; la prova
    // iniziale basta a sapere che risponde ai ping, e quando si ferma lo si scopre anche senza audio TCI
    Live l;
    l.connected (0);
    QCOMPARE (l.tick (500, true, false, false), Act::Ping);
    l.pong (520);
    for (qint64 t = 1000; t <= 60000; t += 500)
      {
        l.heard (t);
        QCOMPARE (l.tick (t, true, false, false), Act::None);
      }
    qint64 const at[] {65000, 70000, 75000, 80000};
    qint64 t = 60000;
    for (auto w : at)
      {
        auto const e = next (l, t, 100000, false);
        QCOMPARE (e.t, w);
        QCOMPARE (e.a, w == 80000 ? Act::Stale : Act::Ping);
        t = e.t;
      }
  }

  Q_SLOT void liveness_never_stale_for_a_server_that_ignores_pings ()
  {
    // un server che non risponde ai ping e non manda audio (solo CAT, senza sensori) resta come prima
    Live l;
    l.connected (0);
    for (qint64 t = 500; t <= 120000; t += 500)
      QVERIFY (l.tick (t, true, false, false) != Act::Stale);
  }

  Q_SLOT void liveness_audio_stream_is_proof_of_life ()
  {
    // niente pong, ma l'audio TCI arrivava: quando si ferma si richiede audio_start; se nemmeno a quello risponde in
    // 5 s, e il silenzio dura da 20 s, il collegamento e' appeso
    Live l;
    l.connected (0);
    QCOMPARE (l.tick (500, true, true, false), Act::Ping);
    for (qint64 t = 1000; t <= 3000; t += 500)
      {
        l.audio (t);
        QCOMPARE (l.tick (t, true, true, false), Act::None);
      }
    QVERIFY (l.audioSeen ());
    struct W {qint64 t; Act a;};
    W const want[] {{8000, Act::Ping}, {13000, Act::Ping}, {13500, Act::RestartAudio}, {18000, Act::Ping},
                    {23000, Act::Stale}};
    qint64 t = 3000;
    for (auto const& w : want)
      {
        auto const e = next (l, t, 60000, true);
        QCOMPARE (e.t, w.t);
        QCOMPARE (e.a, w.a);
        t = e.t;
      }
    // stesso caso, ma con l'audio non piu' chiesto: niente Stale
    Live m;
    m.connected (0);
    m.audio (100);
    for (qint64 u = 500; u <= 60000; u += 500)
      QVERIFY (m.tick (u, true, false, false) != Act::Stale);
  }

  Q_SLOT void liveness_server_without_pongs_that_answers_audio_start_stays ()
  {
    // revisione: server senza pong (l'audio e' il suo solo traffico); l'audio si ferma per un motivo suo (un altro
    // client manda audio_stop) ma «audio_start» ha risposta: il collegamento e' vivo, non si stacca
    Live l;
    l.connected (0);
    QCOMPARE (l.tick (500, true, true, false), Act::Ping);
    for (qint64 t = 1000; t <= 3000; t += 500)
      {
        l.audio (t);
        QCOMPARE (l.tick (t, true, true, false), Act::None);
      }
    auto e = next (l, 3000, 60000, true);
    QCOMPARE (e.t, qint64 {8000});
    e = next (l, e.t, 60000, true);
    QCOMPARE (e.t, qint64 {13000});
    e = next (l, e.t, 60000, true);
    QCOMPARE (e.t, qint64 {13500});
    QCOMPARE (e.a, Act::RestartAudio);                              // senza pong si chiede l'audio anche nel silenzio
    l.heard (13600);                                                // «audio_start:0»: risponde, l'audio non riparte
    do
      {
        e = next (l, e.t, 60000, true);
        QVERIFY (e.a != Act::Stale);
      }
    while (e.a == Act::Ping);
    QCOMPARE (e.a, Act::RestartAudio);                              // nuova richiesta dopo 30 s
    QCOMPARE (e.t, qint64 {43500});
    QCOMPARE (l.audioRequests (), 2);
    // questa volta niente risposta: dopo 5 s il collegamento e' appeso
    e = next (l, e.t, 60000, true);
    QCOMPARE (e.t, qint64 {44000});
    QCOMPARE (e.a, Act::Ping);
    e = next (l, e.t, 60000, true);
    QCOMPARE (e.t, qint64 {48500});
    QCOMPARE (e.a, Act::Stale);
  }

  Q_SLOT void liveness_restarts_audio_when_link_alive_but_audio_stops ()
  {
    Live l;
    l.connected (0);
    QCOMPARE (l.tick (500, true, true, false), Act::Ping);
    l.audio (1000);
    // il server manda ancora i sensori (collegamento vivo), l'audio no
    for (qint64 t = 1500; t < 11000; t += 500)
      {
        l.heard (t);
        QCOMPARE (l.tick (t, true, true, false), Act::None);
      }
    l.heard (11000);
    QCOMPARE (l.tick (11000, true, true, false), Act::RestartAudio);
    QCOMPARE (l.audioQuietMs (11000), qint64 {10000});
    QCOMPARE (l.audioRequests (), 1);
    // al piu' una richiesta ogni 30 s
    for (qint64 t = 11500; t < 41000; t += 500)
      {
        l.heard (t);
        QCOMPARE (l.tick (t, true, true, false), Act::None);
      }
    l.heard (41000);
    QCOMPARE (l.tick (41000, true, true, false), Act::RestartAudio);
    QCOMPARE (l.audioRequests (), 2);
    // l'audio riparte: niente piu' richieste
    for (qint64 t = 41500; t < 120000; t += 500)
      {
        l.audio (t);
        QCOMPARE (l.tick (t, true, true, false), Act::None);
      }
  }

  Q_SLOT void liveness_waits_while_transmitting_or_not_ready ()
  {
    Live l;
    l.connected (0);
    l.audio (200);
    // TX lunga (WSPR, JT65): nessun giudizio (nemmeno la prova), e alla fine gli orologi ripartono da li'
    for (qint64 t = 500; t <= 120000; t += 500)
      QCOMPARE (l.tick (t, true, true, true), Act::None);
    QCOMPARE (l.tick (120500, true, true, false), Act::Ping);      // la prova rimandata
    auto const e = next (l, 120500, 200000, true);
    QCOMPARE (e.t, qint64 {125000});
    QCOMPARE (e.a, Act::Ping);
    // collegamento non pronto (riconnessione in corso): niente
    for (qint64 t = 125500; t <= 200000; t += 500)
      QCOMPARE (l.tick (t, false, true, false), Act::None);
  }

  Q_SLOT void liveness_audio_counts_from_when_it_is_expected ()
  {
    Live l;
    l.connected (0);
    QCOMPARE (l.tick (250, true, false, false), Act::Ping);
    for (qint64 t = 500; t <= 60000; t += 500)
      {
        l.heard (t);
        QCOMPARE (l.tick (t, true, false, false), Act::None);
      }
    // l'audio torna a essere chiesto: si conta da qui (60500), non dall'ultimo tick senza audio
    QCOMPARE (l.tick (60500, true, true, false), Act::None);
    for (qint64 t = 61000; t <= 70000; t += 500)
      {
        l.heard (t);
        QCOMPARE (l.tick (t, true, true, false), Act::None);
      }
    l.heard (70500);
    QCOMPARE (l.tick (70500, true, true, false), Act::RestartAudio);
  }

  // revisione: PC in standby o thread della radio fermo (piu' di 3 s fra due giri): al risveglio non si giudica, gli
  // orologi ripartono; un giro saltato per un comando in corso non e' un buco
  Q_SLOT void liveness_gap_after_standby_is_not_a_stale_link ()
  {
    Live l;
    l.connected (0);
    QCOMPARE (l.tick (500, true, false, false), Act::Ping);
    l.pong (510);
    QCOMPARE (l.tick (600000, true, false, false), Act::None);     // 10 minuti dopo: buco, niente Stale
    QCOMPARE (l.quietMs (600000), qint64 {0});
    auto e = next (l, 600000, 700000, false);
    QCOMPARE (e.t, qint64 {605000});
    QCOMPARE (e.a, Act::Ping);
    // giri saltati per i comandi (skipped) fra un tick e l'altro: niente buco, il silenzio si conta
    Live m;
    m.connected (0);
    QCOMPARE (m.tick (500, true, false, false), Act::Ping);
    m.pong (510);
    qint64 t = 500;
    Act last = Act::None;
    while (last != Act::Stale && t < 60000)
      {
        for (int k = 0; k < 9; ++k) m.skipped (t += 500);           // 4,5 s di comandi in corso
        last = m.tick (t += 500, true, false, false);
        QVERIFY (last == Act::None || last == Act::Ping || last == Act::Stale);
      }
    QCOMPARE (last, Act::Stale);
    QVERIFY (m.quietMs (t) >= 20000);
    QVERIFY (t <= 25510);
  }

  // IC8TEM-Claude (17/12, voce 485, decisione di IC8TEM): «Riconnette da solo», avviso, niente TX finche' non torna
  Q_SLOT void link_status_blocks_tx_until_back ()
  {
    nbm::TciLinkStatus s;
    QVERIFY (!s.isDown ());
    QVERIFY (!s.blocksTx ());
    QVERIFY (s.down (1000, true));
    QVERIFY (s.blocksTx ());
    QVERIFY (s.stale ());
    QVERIFY (!s.down (3000, false));      // gia' giu': niente avviso nuovo, resta il motivo della prima caduta
    QVERIFY (s.stale ());
    QCOMPARE (s.downMs (6000), qint64 {5000});
    QVERIFY (s.up (21000));
    QVERIFY (!s.blocksTx ());
    QCOMPARE (s.lastDownMs (), qint64 {20000});
    QCOMPARE (s.downMs (22000), qint64 {0});
    QVERIFY (!s.up (22000));              // tornato una volta sola
  }

  Q_SLOT void link_status_reset_when_the_radio_is_closed ()
  {
    nbm::TciLinkStatus s;
    QVERIFY (s.down (0, false));
    QVERIFY (!s.stale ());
    s.reset ();                           // radio chiusa: i tentativi del TCI sono finiti, la TX la governa il resto
    QVERIFY (!s.blocksTx ());
    QVERIFY (!s.up (5000));               // niente «tornato» per un collegamento che non si stava piu' riprovando
    QVERIFY (s.down (6000, false));       // una nuova caduta si dice di nuovo
  }

  // IC8TEM-Claude (23/12, voce 728, da WSJT-X 326666b3d): fuori dalle bande l'audio TCI, il periodo e il tono partono
  // lo stesso, senza il guasto «frequency is OOB». MainWindow non si costruisce qui: si legge il sorgente
  Q_SLOT void no_out_of_band_refusals ()
  {
    for (auto name : {"widgets/mainwindow.cpp", "widgets/mainwindow_band.cpp"})
      {
        QFile f {QStringLiteral (NBM_SOURCE_DIR "/") + QLatin1String (name)};
        QVERIFY2 (f.open (QIODevice::ReadOnly), name);
        QString const text = QString::fromUtf8 (f.readAll ()).remove (QLatin1Char ('\r'));
        QVERIFY2 (!text.contains ("frequency is OOB"), name);
        for (auto const& line : text.split (QLatin1Char ('\n')))
          if (line.contains ("transceiver_audio") || line.contains ("transceiver_trfrequency") || line.contains ("tci"))
            QVERIFY2 (!line.contains ("!operatingBand ().isEmpty ()"), qPrintable (line.trimmed ()));
      }
  }
};

QTEST_GUILESS_MAIN (TestNbmTciLink)
#include "test_nbm_tci_link.moc"
