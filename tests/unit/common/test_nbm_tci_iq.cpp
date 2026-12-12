// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 13): flusso I/Q TCI che si corregge da solo, senza radio.
// Parti pure: indirizzo e ricevitore (stesso canale del controllo), comandi di sola ricezione, avvio dell'I/Q con
// l'audio TCI e la sola banda larga (difetto del 5/12), pacchetti I/Q, la «rete» Observer con orologio finto.
// Client vero contro il finto server TCI (nbm_fake_tci.hpp): flusso del ricevitore del controllo, flusso fermo ->
// iq_start di nuovo, server che cade -> riconnessione con iq_start (difetto: prima non ripartiva), server spento e
// riacceso, resa dopo il limite di tentativi, cambio sorgente, frequenza del server adottata, iq_stop alla chiusura.
// In ogni prova il server non deve mai ricevere altro che iq_samplerate/iq_start/iq_stop (niente TX).
#include "Audio/NbmTciIq.hpp"
#include "nbm_fake_tci.hpp"

#include <QtTest>

using namespace nbm;
using tciiq::Action;
using tciiq::Cause;

namespace
{
  tciiq::Limits fast ()
  {
    tciiq::Limits l;
    // tempi corti ma con margine per un PC lento e carico (antivirus, ctest in parallelo: revisione 11/12)
    l.tickMs = 100;
    l.stallMs = 1500;
    l.retryMinMs = 300;
    l.retryMaxMs = 1200;
    l.maxReconnects = 3;
    l.silentMs = 3000;
    l.slowMs = 3000;
    return l;
  }

  // client con contatori, pronto per le prove
  struct Probe
  {
    TciIqClient client;
    qint64 pairs {0};
    QList<double> rates;
    QList<int> causes;
    QStringList log;
    explicit Probe ()
    {
      client.onSamples = [this] (std::complex<float> const *, int n) {pairs += n;};
      client.onRate = [this] (double fs) {rates << fs;};
      client.onHealth = [this] (Cause c, int) {causes << int (c);};
      client.onLog = [this] (QString const& l, bool) {log << l;};
    }
    void start (tciiq::Choice const& c, int rate = 48000, int maxReconnects = 3)
    {
      TciIqClient::Options o;
      o.main = c.main;
      o.alt = c.alt;
      o.rate = rate;
      o.limits = fast ();
      o.limits.maxReconnects = maxReconnects;
      client.start (o);
    }
  };

  quint16 freePort ()
  {
    QWebSocketServer s {"porta", QWebSocketServer::NonSecureMode};
    s.listen (QHostAddress::LocalHost, 0);
    auto const p = s.serverPort ();
    s.close ();
    return p;
  }
}

class TestNbmTciIq : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void parseAddress ()
  {
    auto a = tciiq::parseAddress ("localhost:40001#2");
    QVERIFY (a.ok);
    QCOMPARE (a.receiver, 1);
    QCOMPARE (a.hostPort, QStringLiteral ("127.0.0.1:40001"));
    QVERIFY (a.url.startsWith ("ws://localhost:40001"));
    a = tciiq::parseAddress (":50001");
    QVERIFY (a.ok);
    QCOMPARE (a.hostPort, QStringLiteral ("127.0.0.1:50001"));
    QCOMPARE (a.receiver, -1);
    a = tciiq::parseAddress ("192.168.1.5");
    QVERIFY (a.ok);
    QCOMPARE (a.hostPort, QStringLiteral ("192.168.1.5:40001"));
    QVERIFY (!tciiq::parseAddress ("").ok);
    QVERIFY (!tciiq::parseAddress ("#2").ok);
  }

  // «stesso canale»: senza indirizzo proprio, o sullo stesso server, l'I/Q usa il ricevitore del controllo
  void choosesControlReceiver ()
  {
    auto c = tciiq::choose ("", "localhost:40001", 1);           // TCI-client2
    QVERIFY (c.main.ok);
    QCOMPARE (c.main.receiver, 1);
    QVERIFY (!c.alt.ok);
    c = tciiq::choose ("127.0.0.1:40001", "localhost:40001#2", 0);
    QCOMPARE (c.main.receiver, 1);
    QVERIFY (!c.alt.ok);
    c = tciiq::choose ("127.0.0.1:40001#3", "localhost:40001#2", 0); // #N scritto vince
    QCOMPARE (c.main.receiver, 2);
    c = tciiq::choose ("10.0.0.9:40001", "localhost:40001", 0);    // altro server: ricevitore 1, controllo di riserva
    QCOMPARE (c.main.receiver, 0);
    QVERIFY (c.alt.ok);
    QCOMPARE (c.alt.hostPort, QStringLiteral ("127.0.0.1:40001"));
    c = tciiq::choose ("", "", 0);                                 // radio non TCI, campo vuoto: come prima
    QVERIFY (c.main.ok);
    QCOMPARE (c.main.hostPort, QStringLiteral ("127.0.0.1:40001"));
    QCOMPARE (c.main.receiver, 0);
    QVERIFY (!tciiq::choose ("ws://", "", 0).main.ok);
  }

  void receiveOnlyCommands ()
  {
    QVERIFY (tciiq::isReceiveOnlyCommand ("iq_start:0;"));
    QVERIFY (tciiq::isReceiveOnlyCommand ("IQ_STOP:1;"));
    QVERIFY (tciiq::isReceiveOnlyCommand ("iq_samplerate:192000;"));
    QVERIFY (!tciiq::isReceiveOnlyCommand ("iq_start:0"));
    QVERIFY (!tciiq::isReceiveOnlyCommand ("trx:0,true;"));
    QVERIFY (!tciiq::isReceiveOnlyCommand ("tune:0,true;"));
    QVERIFY (!tciiq::isReceiveOnlyCommand ("drive:50;"));
    QVERIFY (!tciiq::isReceiveOnlyCommand ("vfo:0,0,14074000;"));
    QVERIFY (!tciiq::isReceiveOnlyCommand ("iq_start:0;trx:0,true;"));
  }

  // difetto del 5/12: con l'audio TCI e la sola banda larga l'I/Q non partiva
  void startsIqBesideTciAudio ()
  {
    QVERIFY (tciiq::startIqBeside (true, false, true));
    QVERIFY (tciiq::startIqBeside (true, true, false));
    QVERIFY (!tciiq::startIqBeside (true, false, false));
    QVERIFY (!tciiq::startIqBeside (false, true, true));   // scheda audio: parte da SdrAudioInput::start
  }

  void frames ()
  {
    std::vector<std::complex<float>> in {{0.5f, -0.25f}, {0.f, 0.f}, {-1.f, 1.f}}, out;
    auto const data = tciiq::makeFrame (1, 96000, in.data (), 3);
    auto f = tciiq::decodeFrame (data, 1, out);
    QVERIFY (f.iq);
    QCOMPARE (f.pairs, 3);
    QCOMPARE (f.sampleRate, 96000u);
    QVERIFY (!f.allZero);
    QCOMPARE (out[0], in[0]);
    QCOMPARE (out[2], in[2]);
    f = tciiq::decodeFrame (data, 0, out);          // altro ricevitore
    QVERIFY (f.iq);
    QCOMPARE (f.receiver, 1);
    QCOMPARE (f.pairs, 0);
    std::vector<std::complex<float>> z (4);
    QVERIFY (tciiq::decodeFrame (tciiq::makeFrame (0, 48000, z.data (), 4), 0, out).allZero);
    QVERIFY (!tciiq::decodeFrame (QByteArray (10, '\0'), 0, out).iq);
  }

  // la «rete»: senza I/Q prima si rimanda iq_start, poi si riconnette con attese crescenti, poi ci si arrende
  void observerStallRestartReconnectGiveUp ()
  {
    tciiq::Limits l;     // di serie: 5 s, 2-30 s, 8 tentativi
    tciiq::Observer o {l};
    o.start (0, false);
    o.connected (100);
    o.samples (200, false);
    QCOMPARE (o.cause (1000), Cause::Ok);
    QCOMPARE (o.decide (5100), Action::None);
    QCOMPARE (o.decide (5200), Action::RestartStream);
    QCOMPARE (o.cause (5300), Cause::NoIq);
    QCOMPARE (o.decide (5300), Action::None);
    QCOMPARE (o.decide (10200), Action::Reconnect);
    QVERIFY (!o.isConnected ());
    QCOMPARE (o.reconnects (), 1);
    QCOMPARE (o.retryDelay (), qint64 (4000));
    qint64 t = 10200;
    QList<qint64> waits;
    for (int i = 0; i < 20 && !o.gaveUp (); ++i)
      {
        qint64 const d = o.retryDelay ();
        QCOMPARE (o.decide (t + d - 1), Action::None);
        auto const a = o.decide (t + d);
        QVERIFY (a == Action::Reconnect || a == Action::GiveUp);
        waits << d;
        t += d;
      }
    QVERIFY (o.gaveUp ());
    QCOMPARE (waits, (QList<qint64> {4000, 8000, 16000, 30000, 30000, 30000, 30000, 30000}));
    QCOMPARE (o.cause (t), Cause::GaveUp);
    QCOMPARE (o.decide (t + 1000000), Action::None);        // dopo la resa niente piu' tentativi
    QCOMPARE (o.corrections (), 1 + 8 + 1);
  }

  void observerSwitchesSourceOnceThenGivesUp ()
  {
    tciiq::Limits l;
    l.maxReconnects = 2;
    tciiq::Observer o {l};
    o.start (0, true);
    qint64 t = 0;
    QList<Action> seen;
    for (int i = 0; i < 20 && !o.gaveUp (); ++i)
      {
        t += o.retryDelay ();
        auto const a = o.decide (t);
        if (a != Action::None) seen << a;
      }
    QCOMPARE (seen, (QList<Action> {Action::Reconnect, Action::Reconnect, Action::SwitchSource,
                                     Action::Reconnect, Action::Reconnect, Action::GiveUp}));
    QVERIFY (o.switched ());
  }

  void observerDataResetsAttempts ()
  {
    tciiq::Observer o;
    o.start (0, false);
    QCOMPARE (o.decide (2000), Action::Reconnect);
    QCOMPARE (o.decide (6000), Action::Reconnect);
    QCOMPARE (o.reconnects (), 2);
    o.connected (6500);
    o.samples (6600, false);
    QCOMPARE (o.reconnects (), 0);
    o.disconnected (9000);
    QCOMPARE (o.cause (9000), Cause::NotConnected);
    QCOMPARE (o.decide (10999), Action::None);
    QCOMPARE (o.decide (11000), Action::Reconnect);          // primo tentativo 2 s dopo la caduta
  }

  void observerSilentAndOtherReceiver ()
  {
    tciiq::Limits l;
    tciiq::Observer o {l};
    o.start (0, false);
    o.connected (0);
    for (qint64 t = 0; t <= 12000; t += 500) o.samples (t, true);
    QCOMPARE (o.cause (12000), Cause::Silent);
    QCOMPARE (o.decide (12000), Action::RestartStream);
    for (qint64 t = 12500; t <= 30000; t += 500) {o.samples (t, true); QCOMPARE (o.decide (t), Action::None);}   // una volta sola
    o.samples (30500, false);
    QCOMPARE (o.cause (30500), Cause::Ok);
    tciiq::Observer p {l};
    p.start (0, false);
    p.connected (0);
    p.otherReceiver (4000, 0);
    QCOMPARE (p.cause (4000), Cause::Ok);                     // appena collegato: si aspetta ancora
    p.otherReceiver (6000, 0);
    QCOMPARE (p.cause (6000), Cause::OtherReceiver);
    QCOMPARE (p.lastOtherRx (), 0);
  }

  // server vivo ma senza I/Q (SDR fermato in ExpertSDR, revisione 11/12): niente resa, si resta collegati e si
  // rimanda iq_start ogni slowMs; una caduta del server in quel momento ridà un giro di tentativi
  void observerLiveServerWithoutIqGoesSlow ()
  {
    tciiq::Limits l;
    l.maxReconnects = 2;
    tciiq::Observer o {l};
    o.start (0, false);
    o.connected (0);
    QCOMPARE (o.decide (5000), Action::RestartStream);
    QCOMPARE (o.decide (10000), Action::Reconnect);
    o.connected (10100);
    QCOMPARE (o.decide (15100), Action::RestartStream);
    QCOMPARE (o.decide (20100), Action::Reconnect);
    o.connected (20200);
    QCOMPARE (o.decide (25200), Action::RestartStream);
    QCOMPARE (o.decide (30200), Action::RestartStream);          // limite raggiunto, server vivo: modo lento
    QVERIFY (o.slow ());
    QVERIFY (!o.gaveUp ());
    QCOMPARE (o.decide (90199), Action::None);
    QCOMPARE (o.decide (90200), Action::RestartStream);
    QCOMPARE (o.decide (150200), Action::RestartStream);
    QVERIFY (o.isConnected ());
    o.disconnected (151000);
    QVERIFY (!o.slow ());
    QCOMPARE (o.reconnects (), 0);
    QCOMPARE (o.decide (153000), Action::Reconnect);
    o.connected (153100);
    o.samples (153200, false);
    QCOMPARE (o.cause (153300), Cause::Ok);
  }

  // in trasmissione l'I/Q puo' fermarsi (SunSDR): nessuna correzione, si riparte a contare alla fine della TX
  void observerPausesDuringTransmit ()
  {
    tciiq::Observer o;
    o.start (0, false);
    o.connected (0);
    o.samples (100, false);
    o.setTransmitting (true, 1000);
    QCOMPARE (o.decide (20000), Action::None);
    QCOMPARE (o.cause (20000), Cause::Ok);
    o.setTransmitting (false, 20000);
    QCOMPARE (o.decide (24999), Action::None);
    QCOMPARE (o.decide (25000), Action::RestartStream);
    QCOMPARE (o.corrections (), 1);
  }

  // client vero: flusso del ricevitore del controllo (TCI-client2), centro dal dds del server, la frequenza
  // annunciata a parole dal server (192000) non sposta quella chiesta finche' i pacchetti dicono la stessa
  void clientStreamsControlReceiver ()
  {
    FakeTciServer server {48000};
    QVERIFY (server.listen ());
    Probe p;
    p.start (tciiq::choose ("", server.address (), 1));
    QTRY_VERIFY_WITH_TIMEOUT (p.pairs > 4800, 5000);
    QVERIFY (server.commands.contains ("iq_start:1"));
    QVERIFY (server.commands.contains ("iq_samplerate:48000"));
    QCOMPARE (p.client.center (), 7100000.0);
    QCOMPARE (p.client.rate (), 48000.0);
    QVERIFY (p.rates.isEmpty ());
    QVERIFY (server.onlyReceiveCommands ());
    p.client.stop ();
    QTRY_VERIFY_WITH_TIMEOUT (server.commands.contains ("iq_stop:1"), 3000);
    QVERIFY (server.onlyReceiveCommands ());
  }

  void clientRestartsStalledStream ()
  {
    FakeTciServer server;
    QVERIFY (server.listen ());
    Probe p;
    p.start (tciiq::choose (server.address (), "", 0));
    QTRY_VERIFY_WITH_TIMEOUT (p.pairs > 0, 5000);
    int const starts = server.iqStarts;
    server.setPaused (true);
    QTRY_VERIFY_WITH_TIMEOUT (server.iqStarts > starts, 5000);   // la «rete» rimanda iq_start
    qint64 const before = p.pairs;
    QTRY_VERIFY_WITH_TIMEOUT (p.pairs > before + 2000, 5000);
    QCOMPARE (server.accepted, 1);                                 // senza riconnettersi
    QVERIFY (p.log.join ('\n').contains ("riavvio del flusso"));
    QVERIFY (server.onlyReceiveCommands ());
  }

  // difetto 1 della voce 13: dopo una caduta il flusso non ripartiva (iq_start mandato solo alla prima connessione)
  void clientReconnectsAfterDrop ()
  {
    FakeTciServer server;
    QVERIFY (server.listen ());
    Probe p;
    p.start (tciiq::choose ("", server.address (2), 0));
    QTRY_VERIFY_WITH_TIMEOUT (p.pairs > 0, 5000);
    server.dropClient ();
    QTRY_COMPARE_WITH_TIMEOUT (server.accepted, 2, 5000);
    qint64 const before = p.pairs;
    QTRY_VERIFY_WITH_TIMEOUT (p.pairs > before + 2000, 5000);
    QVERIFY (server.commands.count ("iq_start:1") >= 2);         // almeno una volta per connessione
    QVERIFY (server.commands.count ("iq_samplerate:48000") >= 2);
    QTRY_COMPARE_WITH_TIMEOUT (p.causes.value (p.causes.size () - 1, -1), int (Cause::Ok), 3000);
    QVERIFY (p.causes.contains (int (Cause::NotConnected)));
    QVERIFY (server.onlyReceiveCommands ());
  }

  void clientReconnectsWhenServerComesBack ()
  {
    FakeTciServer server;
    QVERIFY (server.listen ());
    auto const port = server.port ();
    Probe p;
    p.start (tciiq::choose (server.address (), "", 0), 48000, 8);
    QTRY_VERIFY_WITH_TIMEOUT (p.pairs > 0, 5000);
    server.closeServer ();
    server.dropClient ();
    QTest::qWait (1500);                                           // un paio di tentativi a vuoto
    QVERIFY (!p.client.observer ().gaveUp ());
    QVERIFY (server.listen (port));
    qint64 const before = p.pairs;
    QTRY_VERIFY_WITH_TIMEOUT (p.pairs > before + 2000, 8000);
    QVERIFY (server.onlyReceiveCommands ());
  }

  void clientPausesDuringTransmit ()
  {
    FakeTciServer server;
    QVERIFY (server.listen ());
    Probe p;
    p.start (tciiq::choose (server.address (), "", 0));
    QTRY_VERIFY_WITH_TIMEOUT (p.pairs > 0, 5000);
    int const starts = server.iqStarts;
    p.client.setTransmitting (true);
    server.setPaused (true);
    server.resumeOnStart = false;
    QTest::qWait (4000);                                           // oltre due volte il limite di vuoto
    QCOMPARE (server.iqStarts, starts);                            // nessuna correzione in TX
    QCOMPARE (server.accepted, 1);
    server.resumeOnStart = true;
    p.client.setTransmitting (false);
    QTRY_VERIFY_WITH_TIMEOUT (server.iqStarts > starts, 5000);     // finita la TX il vuoto si corregge
    qint64 const before = p.pairs;
    QTRY_VERIFY_WITH_TIMEOUT (p.pairs > before + 2000, 5000);
    QVERIFY (server.onlyReceiveCommands ());
  }

  void clientGivesUpAfterLimit ()
  {
    Probe p;
    p.start (tciiq::choose (QStringLiteral ("127.0.0.1:%1").arg (freePort ()), "", 0));
    QTRY_VERIFY_WITH_TIMEOUT (p.client.observer ().gaveUp (), 15000);
    QCOMPARE (p.causes.value (p.causes.size () - 1), int (Cause::GaveUp));
    int const n = p.client.observer ().corrections ();
    QCOMPARE (n, 3 + 1);
    QTest::qWait (1500);
    QCOMPARE (p.client.observer ().corrections (), n);             // niente piu' tentativi
    QVERIFY (p.log.join ('\n').contains ("resa"));
  }

  // cambio sorgente: l'indirizzo scritto non risponde, l'I/Q arriva dal server del controllo TCI
  void clientSwitchesToControlServer ()
  {
    FakeTciServer server;
    QVERIFY (server.listen ());
    Probe p;
    p.start (tciiq::choose (QStringLiteral ("127.0.0.1:%1").arg (freePort ()), server.address (2), 0));
    QTRY_VERIFY_WITH_TIMEOUT (p.pairs > 2000, 15000);
    QVERIFY (p.client.observer ().switched ());
    QVERIFY (p.client.url ().contains (QString::number (server.port ())));
    QCOMPARE (p.client.receiver (), 1);
    QVERIFY (server.commands.contains ("iq_start:1"));
    QVERIFY (p.log.join ('\n').contains ("cambio sorgente"));
    QVERIFY (server.onlyReceiveCommands ());
  }

  void clientAdoptsServerRate ()
  {
    FakeTciServer server;
    server.headerRate = 96000;
    QVERIFY (server.listen ());
    Probe p;
    p.start (tciiq::choose (server.address (), "", 0));
    QTRY_VERIFY_WITH_TIMEOUT (!p.rates.isEmpty (), 5000);
    QCOMPARE (p.rates.first (), 96000.0);
    QCOMPARE (p.client.rate (), 96000.0);
    QCOMPARE (p.rates.size (), 1);
    // IC8TEM-Claude (13/12, voce 380, punto 2): il server rifiuta i 48000 per oltre 2 s: sulla stessa connessione il
    // riavvio del flusso chiede i suoi 96000 (prima di nuovo i 48000: il server poteva cambiare a meta' flusso)
    QCOMPARE (server.commands.count ("iq_samplerate:96000"), 0);
    QTRY_VERIFY_WITH_TIMEOUT (p.log.join (QStringLiteral (" | ")).contains ("non accetta 48000 S/s"), 5000);
    int const asked48 = server.commands.count ("iq_samplerate:48000");
    QVERIFY (asked48 >= 1);
    server.setPaused (true);                                        // flusso fermo -> riavvio sulla stessa connessione
    QTRY_VERIFY_WITH_TIMEOUT (server.commands.contains ("iq_samplerate:96000"), 5000);
    QCOMPARE (server.accepted, 1);
    QCOMPARE (server.commands.count ("iq_samplerate:48000"), asked48);
    // connessione nuova: si torna a chiedere quella scelta (un altro programma TCI potrebbe aver smesso di imporla)
    server.dropClient ();
    QTRY_COMPARE_WITH_TIMEOUT (server.accepted, 2, 5000);
    QTRY_COMPARE_WITH_TIMEOUT (server.commands.count ("iq_samplerate:48000"), asked48 + 1, 5000);
    QCOMPARE (p.rates.size (), 1);                                  // gia' adottata: nessun cambio in piu'
    QVERIFY (server.onlyReceiveCommands ());
    // start() nuovo (impostazioni riaperte): si torna a chiedere quella scelta
    p.start (tciiq::choose (server.address (), "", 0), 192000);
    QCOMPARE (p.client.rate (), 192000.0);
    QTRY_VERIFY_WITH_TIMEOUT (server.commands.contains ("iq_samplerate:192000"), 5000);
  }

  // voce 380 (revisione): il server che sta cambiando manda i primi pacchetti alla frequenza vecchia (192000) e poi
  // quella chiesta (96000): la vecchia si adotta e si lascia, ma non si chiede mai (prima della revisione si chiedeva
  // a ogni riavvio e la sessione restava a 192000, con il doppio della CPU)
  void clientIgnoresTransientRate ()
  {
    FakeTciServer server {96000};
    server.firstRate = 192000;
    server.firstPackets = 5;
    QVERIFY (server.listen ());
    Probe p;
    p.start (tciiq::choose (server.address (), "", 0), 96000);
    QTRY_COMPARE_WITH_TIMEOUT (p.rates.size (), 2, 5000);
    QCOMPARE (p.rates.value (0), 192000.0);
    QCOMPARE (p.rates.value (1), 96000.0);
    QTest::qWait (2500);
    server.dropClient ();
    QTRY_COMPARE_WITH_TIMEOUT (server.accepted, 2, 5000);
    QTRY_VERIFY_WITH_TIMEOUT (server.commands.count ("iq_samplerate:96000") >= 2, 5000);
    QCOMPARE (server.commands.count ("iq_samplerate:192000"), 0);
    QVERIFY (!p.log.join (QStringLiteral (" | ")).contains ("non accetta"));
    QVERIFY (server.onlyReceiveCommands ());
  }

  // voce 380, punto 2: le frequenze del TCI I/Q (la tendina ne offre anche altre, per gli altri SDR)
  void roundsToTciRates ()
  {
    QCOMPARE (tciiq::roundRate (48000), 48000);
    QCOMPARE (tciiq::roundRate (64000), 96000);
    QCOMPARE (tciiq::roundRate (96000), 96000);
    QCOMPARE (tciiq::roundRate (192000), 192000);
    QCOMPARE (tciiq::roundRate (384000), 384000);
    QCOMPARE (tciiq::roundRate (768000), 384000);
    QCOMPARE (tciiq::roundRate (2000000), 384000);
    QCOMPARE (tciiq::roundRate (2048000), 384000);
  }

  void clientReportsOtherReceiver ()
  {
    FakeTciServer server;
    server.forceReceiver = 0;
    QVERIFY (server.listen ());
    Probe p;
    p.start (tciiq::choose (server.address (2), "", 0));
    QTRY_VERIFY_WITH_TIMEOUT (p.causes.contains (int (Cause::OtherReceiver)), 5000);
    QCOMPARE (p.pairs, qint64 (0));                                 // l'I/Q dell'altro ricevitore non passa
    QVERIFY (server.onlyReceiveCommands ());
  }
};

QTEST_GUILESS_MAIN (TestNbmTciIq)
#include "test_nbm_tci_iq.moc"
