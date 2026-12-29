// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (11/12, voce 13, IC8TEM: «Banda larga + TCI sullo stesso canale, con rete che osserva e corregge»).
// La sorgente SDR vera (nbm::SdrAudioInput) come la usa la finestra principale con l'audio di ricezione dal TCI:
// la sorgente audio non parte (niente start), solo la banda larga accesa -> startSecondOnly. Finto server TCI con un
// tono: i canali larghi devono arrivare, ripartire da soli dopo la caduta del server e chiudersi (iq_stop) quando la
// finestra a banda larga si chiude. Mai TX: il server non deve ricevere altro che comandi I/Q.
#include "Audio/NbmSdrInput.hpp"
#include "Audio/NbmTciIq.hpp"
#include "nbm_fake_tci.hpp"

#include <QDateTime>
#include <QWebSocket>
#include <QWebSocketServer>
#include <QtTest>
#include <cmath>

class TestNbmTciWide : public QObject
{
  Q_OBJECT

private:
  // potenza (dB) a f Hz in x a 12 kHz, finestra di Hann
  static double dbAt (QVector<short> const& x, double f)
  {
    double const pi = 3.14159265358979323846;
    double re = 0, im = 0, wsum = 0;
    int const n = x.size ();
    for (int k = 0; k < n; ++k)
      {
        double const w = 0.5 - 0.5 * std::cos (2 * pi * k / (n - 1));
        re += w * x[k] * std::cos (2 * pi * f * k / 12000.0);
        im -= w * x[k] * std::sin (2 * pi * f * k / 12000.0);
        wsum += w;
      }
    return 10 * std::log10 ((re * re + im * im) / (wsum * wsum) + 1e-30);
  }

private Q_SLOTS:
  // IC8TEM-Claude (13/12, voce 380): anche a 96000 S/s (la frequenza della voce 380), oltre ai 48000 di prima
  void wideOnlyWithTciAudio_data ()
  {
    QTest::addColumn<int> ("rate");
    QTest::addColumn<int> ("serverRate");
    QTest::newRow ("48000") << 48000 << 48000;
    QTest::newRow ("96000") << 96000 << 96000;
    // voce 380, punto 3: il server manda a un'altra frequenza: canali rifatti, i blocchi in coda alla vecchia scartati
    QTest::newRow ("96000, server a 48000") << 96000 << 48000;
  }

  void wideOnlyWithTciAudio ()
  {
    QFETCH (int, rate);
    QFETCH (int, serverRate);
    FakeTciServer server {quint32 (serverRate), 15500.0};   // centro 14,060 MHz + 15,5 kHz = 14,0755 MHz: 1500 Hz nel canale 14,074
    QVERIFY (server.listen ());
    nbm::SdrAudioInput sdr;
    qint64 samples = 0;
    double energy = 0;
    QVector<short> audio;                        // voce 380: i primi 3 s, per guardare il tono a 1500 Hz
    qint64 lastStamp = 0;
    bool stampsOk = true;
    QObject::connect (&sdr, &nbm::SdrAudioInput::wideChannel, this, [&] (int, QVector<short> x, qint64 ms) {
        samples += x.size ();
        for (short s : x) energy += double (s) * s;
        if (audio.size () < 36000) audio += x;
        // voce 380, punto 5: l'ora e' quella d'arrivo del blocco, mai nel futuro e mai all'indietro
        if (ms > QDateTime::currentMSecsSinceEpoch () || ms < lastStamp) stampsOk = false;
        lastStamp = ms;
      });
    QList<int> health;
    QObject::connect (&sdr, &nbm::SdrAudioInput::streamHealth, this, [&] (int code, int) {health << code;});

    QVariantMap c;
    c["enabled"] = false;                       // con l'audio TCI la sorgente audio dell'SDR non parte comunque
    c["backend"] = "tci";
    c["device"] = "";                           // vuoto: stesso server e ricevitore del controllo TCI
    c["tciControl"] = server.address ();
    c["tciControlRx"] = 0;
    c["rate"] = rate;
    c["centerHz"] = 14060000.0;
    c["wideDials"] = QVariantList {14074000.0};
    c["tciTickMs"] = 100;
    c["tciStallMs"] = 1500;
    c["tciRetryMinMs"] = 300;
    c["tciRetryMaxMs"] = 1200;
    sdr.setConfig (c);
    // come MainWindow::nbmApplySdrConfig: audio TCI + sola banda larga (prima qui non partiva niente)
    QVERIFY (nbm::tciiq::startIqBeside (true, c["ch2Enabled"].toBool (), true));
    sdr.startSecondOnly ();
    QTRY_VERIFY_WITH_TIMEOUT (samples > 12000, 8000);           // oltre 1 s di audio a 12 kHz
    QVERIFY (sdr.sideRunning ());                                // voce 380, punto 3: canali larghi nel thread loro
    QVERIFY (energy > 0);
    QVERIFY (server.commands.contains ("iq_start:0"));
    QVERIFY (server.commands.contains (QStringLiteral ("iq_samplerate:%1").arg (rate)));
    QTRY_VERIFY_WITH_TIMEOUT (audio.size () >= 36000, 8000);
    // voce 380, punto 1: il canale esce gia' a 12 kHz (filtrato) col tono a 1500 Hz, pulito
    QVector<short> const tail = audio.mid (6000);   // senza il primo mezzo secondo (filtri che si riempiono)
    double const p1500 = dbAt (tail, 1500), p1000 = dbAt (tail, 1000), p4000 = dbAt (tail, 4000);
    QVERIFY2 (p1500 > p1000 + 40 && p1500 > p4000 + 40, qPrintable (QString {"%1 %2 %3"}.arg (p1500).arg (p1000).arg (p4000)));
    QVERIFY (stampsOk);

    // il server cade: il flusso riparte da solo e i canali larghi riprendono
    server.dropClient ();
    QTRY_COMPARE_WITH_TIMEOUT (server.accepted, 2, 5000);
    qint64 const before = samples;
    QTRY_VERIFY_WITH_TIMEOUT (samples > before + 12000, 8000);
    QVERIFY (health.contains (1));                               // «non collegato» mostrato nella finestra
    QTRY_COMPARE_WITH_TIMEOUT (health.value (health.size () - 1, -1), 0, 3000);

    // stessi parametri: nessuna riconnessione inutile
    sdr.setConfig (c);
    QTest::qWait (300);
    QCOMPARE (server.accepted, 2);

    // finestra a banda larga chiusa: niente canali -> iq_stop e connessione chiusa
    c.remove ("wideDials");
    sdr.setConfig (c);
    QTRY_VERIFY_WITH_TIMEOUT (server.commands.contains ("iq_stop:0"), 3000);
    QTRY_VERIFY_WITH_TIMEOUT (!server.connectedClient (), 5000);
    QVERIFY (!sdr.sideRunning ());                               // chiuso con l'SDR
    QVERIFY (server.onlyReceiveCommands ());
  }

  // voce 830: un KiwiSDR (finto) che rifiuta non si riprova quando NBMODES rifa' la configurazione da solo, solo quando
  // l'operatore conferma la sorgente
  void kiwiRefusedWaitsForOperator ()
  {
    QWebSocketServer server {QStringLiteral ("finto KiwiSDR"), QWebSocketServer::NonSecureMode};
    int accepted = 0;
    connect (&server, &QWebSocketServer::newConnection, this, [&] {
        while (auto * s = server.nextPendingConnection ())
          {
            ++accepted;
            s->setParent (&server);
            connect (s, &QWebSocket::textMessageReceived, s, [s] (QString const& t) {
                if (t.startsWith ("SET auth")) s->sendBinaryMessage ("MSG ip_limit=30%2C1.2.3.4");
              });
          }
      });
    QVERIFY (server.listen (QHostAddress::LocalHost, 0));
    for (auto const * backend : {"kiwisdr", "kiwisdr-audio"})
      {
        accepted = 0;
        nbm::SdrAudioInput sdr;
        QStringList warnings;
        connect (&sdr, &nbm::SdrAudioInput::sdrWarning, this, [&] (QString t) {warnings << t;});
        QVariantMap c;
        c["enabled"] = false;
        c["backend"] = backend;
        c["device"] = QStringLiteral ("ws://127.0.0.1:%1").arg (server.serverPort ());
        c["rate"] = 12000;
        c["centerHz"] = 14076500.0;
        c["ch2Enabled"] = true;
        c["ch2DialHz"] = 14074000.0;
        c["operatorRetry"] = true;
        sdr.setConfig (c);
        sdr.startSecondOnly ();
        QTRY_COMPARE_WITH_TIMEOUT (warnings.size (), 1, 5000);
        QVERIFY2 (warnings[0].contains ("30 min"), qPrintable (warnings[0]));

        c.remove ("operatorRetry");
        sdr.setConfig (c);                       // la stessa
        sdr.startSecondOnly ();
        QTest::qWait (300);
        QCOMPARE (warnings.size (), 1);          // il motore resta quello, fermo
        c["ch2DialHz"] = 7074000.0;
        sdr.setConfig (c);
        c["wideDials"] = QVariantList {14074000.0};   // qui il motore si riapre
        sdr.setConfig (c);
        c.remove ("wideDials");
        sdr.setConfig (c);
        sdr.startSecondOnly ();
        QTest::qWait (1000);
        QCOMPARE (accepted, 1);

        c["operatorRetry"] = true;
        sdr.setConfig (c);
        sdr.startSecondOnly ();
        QTRY_COMPARE_WITH_TIMEOUT (accepted, 2, 5000);
        QTest::qWait (300);
        QCOMPARE (accepted, 2);
      }
  }

  // IC8TEM-Claude (16/12, voce 380, punto 4): decimazione comune prima dei canali larghi. A 192 kHz con 5 canali entro
  // +-30 kHz dal DDS si decima una volta (96 kHz, banda utile +-36,8 kHz) e il tono resta pulito; un canale vicino al
  // limite non la riaccende (2 kHz di margine), uno oltre la spegne; con 3 canali non conviene
  void wideCommonDecimation ()
  {
    FakeTciServer server {192000, 15500.0};      // dds 14,060 MHz: tono a 1500 Hz nel canale 14,074
    QVERIFY (server.listen ());
    nbm::SdrAudioInput sdr;
    QVector<short> audio;
    QObject::connect (&sdr, &nbm::SdrAudioInput::wideChannel, this, [&] (int ch, QVector<short> x, qint64) {
        if (ch == 0) audio += x;
      });
    QVariantMap c;
    c["enabled"] = false;
    c["backend"] = "tci";
    c["device"] = "";
    c["tciControl"] = server.address ();
    c["tciControlRx"] = 0;
    c["rate"] = 192000;
    c["centerHz"] = 14060000.0;
    c["wideDials"] = QVariantList {14074000.0, 14040000.0, 14050000.0, 14060000.0, 14080000.0};
    c["tciTickMs"] = 100;
    sdr.setConfig (c);
    QVERIFY (nbm::tciiq::startIqBeside (true, false, true));
    sdr.startSecondOnly ();
    QTRY_VERIFY_WITH_TIMEOUT (audio.size () >= 36000, 10000);
    QCOMPARE (sdr.wideDecimation (), 1);
    QVector<short> const tail = audio.mid (audio.size () - 24000);
    double const p1500 = dbAt (tail, 1500), p1000 = dbAt (tail, 1000), p4000 = dbAt (tail, 4000);
    QVERIFY2 (p1500 > p1000 + 40 && p1500 > p4000 + 40, qPrintable (QString {"%1 %2 %3"}.arg (p1500).arg (p1000).arg (p4000)));
    // bordo del canale 1000 Hz dentro la banda utile, ma senza i 2 kHz di margine: canali rifatti a piena frequenza
    c["wideDials"] = QVariantList {14074000.0, 14040000.0, 14050000.0, 14060000.0, 14060000.0 + 36766.0 - 1000.0 - 4950.0};
    sdr.setConfig (c);
    QTRY_COMPARE_WITH_TIMEOUT (sdr.wideDecimation (), 0, 3000);
    // oltre la banda utile: spenta
    c["wideDials"] = QVariantList {14074000.0, 14040000.0, 14050000.0, 14060000.0, 14100000.0};
    sdr.setConfig (c);
    QTest::qWait (300);
    QCOMPARE (sdr.wideDecimation (), 0);
    // 3 canali: la decimazione comune costerebbe piu' di quanto fa risparmiare
    c["wideDials"] = QVariantList {14074000.0, 14050000.0, 14060000.0};
    sdr.setConfig (c);
    QTest::qWait (300);
    QCOMPARE (sdr.wideDecimation (), 0);
    // di nuovo i 5 canali di prima: riaccesa e l'audio continua
    c["wideDials"] = QVariantList {14074000.0, 14040000.0, 14050000.0, 14060000.0, 14080000.0};
    sdr.setConfig (c);
    QTRY_COMPARE_WITH_TIMEOUT (sdr.wideDecimation (), 1, 3000);
    audio.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (audio.size () >= 24000, 8000);
    QVERIFY2 (dbAt (audio.mid (6000), 1500) > dbAt (audio.mid (6000), 1000) + 40, "tono pulito dopo la riaccensione");
    c.remove ("wideDials");
    sdr.setConfig (c);
    QTRY_VERIFY_WITH_TIMEOUT (!server.connectedClient (), 5000);
    QVERIFY (server.onlyReceiveCommands ());
  }

  // IC8TEM-Claude (29/12, voce 829, IK0NHT): la banda larga ha il suo oscillatore. Transverter da 144 a 14 MHz (130 MHz): il tono
  // e' a 144,0755; quello scritto per la ricezione non conta. Passando all'altra linguetta lo stesso I/Q vale 14 MHz
  void wideOwnOscillator ()
  {
    FakeTciServer server {192000, 15500.0};      // dds 14,060 MHz
    QVERIFY (server.listen ());
    nbm::SdrAudioInput sdr;
    QVector<short> audio;
    QList<int> out {-1};
    double low = 0;
    int gen = -1;
    connect (&sdr, &nbm::SdrAudioInput::wideChannel, this, [&] (int, QVector<short> x, qint64) {audio += x;});
    connect (&sdr, &nbm::SdrAudioInput::wideBand, this, [&] (QList<int> o, double lo, double, int g) {out = o; low = lo; gen = g;});
    QVariantMap c;
    c["enabled"] = false;
    c["backend"] = "tci";
    c["tciControl"] = server.address ();
    c["tciControlRx"] = 0;
    c["rate"] = 192000;
    c["centerHz"] = 14060000.0;
    c["loOffsetHz"] = 9750000000.0;
    c["wideDials"] = QVariantList {144074000.0};
    c["wideLoHz"] = 130000000.0;
    sdr.setConfig (c);
    sdr.startSecondOnly ();
    QTRY_VERIFY_WITH_TIMEOUT (audio.size () >= 30000, 10000);
    QVERIFY (dbAt (audio.mid (6000), 1500) > dbAt (audio.mid (6000), 1000) + 40);
    QVERIFY (out.isEmpty ());
    QCOMPARE (low, 143964000.0);
    // stesso canale, transverter tolto: non si sente piu', e si dice
    c["wideLoHz"] = 0.0;
    sdr.setConfig (c);
    QCOMPARE (out, QList<int> {0});
    QCOMPARE (low, 13964000.0);
    c["wideDials"] = QVariantList {14074000.0};
    sdr.setConfig (c);
    QVERIFY (out.isEmpty ());
    QTest::qWait (300);
    audio.clear ();
    QTRY_VERIFY_WITH_TIMEOUT (audio.size () >= 24000, 8000);
    QVERIFY (dbAt (audio.mid (6000), 1500) > dbAt (audio.mid (6000), 1000) + 40);
    // stesso elenco con un numero nuovo (HF, VHF e di nuovo HF durante la TX): la conferma torna lo stesso
    out = {-1};
    c["wideGen"] = 7;
    sdr.setConfig (c);
    QVERIFY (out.isEmpty ());
    QCOMPARE (gen, 7);
    QCOMPARE (server.accepted, 1);               // il ricevitore non si e' mai riaperto
  }
};

QTEST_GUILESS_MAIN (TestNbmTciWide)
#include "test_nbm_tci_wide.moc"
