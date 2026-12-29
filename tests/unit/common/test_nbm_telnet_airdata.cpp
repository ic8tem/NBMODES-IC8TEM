// IC8TEM-Claude (16/12, voce 409): finestre «Telnet cluster» e «Dati aerei». Dati inventati (nominativi, aerei,
// segreti finti), cluster finto su 127.0.0.1: niente rete vera, niente portachiavi.
#include <QtTest>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QFontMetricsF>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>

#include "widgets/NbmAirData.hpp"
#include "widgets/NbmAirDataWindow.hpp"
#include "widgets/NbmAircraft.hpp"
#include "widgets/NbmCluster.hpp"
#include "widgets/NbmTelnet.hpp"
#include "widgets/NbmTelnetWindow.hpp"

using namespace nbm;

namespace
{
  QDateTime const kNow {QDate {2026, 12, 16}, QTime {14, 0, 0}, Qt::UTC};
  QString const kHidden {QStringLiteral ("«nascosto»")};

  // adsb.fi: 1 usato, 1 a terra, 1 senza posizione, 1 basso, 1 lento, 1 senza quota
  QByteArray const kAirplanes = "{\"ac\":[ {\"hex\":\"4ca123\",\"flight\":\"TST101  \",\"t\":\"A333\",\"lat\":41.5,\"lon\":14.25,\"alt_baro\":37000,\"gs\":450,\"track\":310,\"seen_pos\":2.4}, {\"hex\":\"4ca124\",\"flight\":\"TST102\",\"lat\":41.6,\"lon\":14.3,\"alt_baro\":\"ground\",\"gs\":0,\"track\":0}, {\"hex\":\"4ca125\",\"flight\":\"TST103\",\"alt_baro\":30000,\"gs\":400}, {\"hex\":\"4ca126\",\"flight\":\"TST104\",\"lat\":41.7,\"lon\":14.4,\"alt_baro\":3200,\"gs\":210,\"track\":120,\"seen_pos\":0.6}, {\"hex\":\"4ca127\",\"flight\":\"TST105\",\"lat\":41.8,\"lon\":14.5,\"alt_baro\":12000,\"gs\":40,\"track\":90}, {\"hex\":\"4ca128\",\"lat\":41.9,\"lon\":14.6,\"gs\":300} ],\"now\":1797429600000}";

  // OpenSky /api/states/all: [icao24, callsign, paese, time_position, last_contact, lon, lat, baro_alt m, on_ground, m/s, track]
  QByteArray const kOpenSky = "{\"time\":1797429600,\"states\":[ [\"3c65a1\",\"TST201  \",\"X\",1797429590,1797429599,14.1,41.2,10000.0,false,230.0,95.0], [\"3c65a2\",\"TST202\",\"X\",null,1797429599,null,null,null,false,null,null], [\"3c65a3\",\"TST203\",\"X\",1797429595,1797429599,14.2,41.3,0.0,true,5.0,10.0], [\"3c65a4\",\"TST204\",\"X\",1797429600,1797429600,14.3,41.4,null,false,200.0,180.0], [\"short\"] ]}";

  // Virtual Radar Server: GAlt preferita con UseGeoAlt, Gnd, posizione mancante
  QByteArray const kVrs = "{\"stm\":1797429600000,\"lastDv\":\"123\",\"totalAc\":4,\"acList\":[ {\"Icao\":\"4B1801\",\"Call\":\"TST301\",\"Type\":\"B738\",\"Lat\":42.0,\"Long\":13.0,\"Alt\":35000,\"GAlt\":35600,\"Spd\":440,\"Trak\":270,\"PosTime\":1797429597000}, {\"Icao\":\"4B1802\",\"Call\":\"TST302\",\"Lat\":42.1,\"Long\":13.1,\"Alt\":0,\"Gnd\":true,\"Spd\":12,\"Trak\":10}, {\"Icao\":\"4B1803\",\"Call\":\"TST303\",\"Alt\":30000,\"Spd\":400}, {\"Icao\":\"4B1804\",\"Call\":\"TST304\",\"Lat\":42.2,\"Long\":13.2,\"GAlt\":4000,\"Alt\":4500,\"Spd\":200,\"Trak\":45} ]}";

  QByteArray const kFeed = "<?xml version=\"1.0\" encoding=\"utf-8\"?> <VRSWebServerServerSettings xmlns:xsd=\"http://www.w3.org/2001/XMLSchema\"> <URL>http://vrs.example.invalid:8080/VirtualRadar/AircraftList.json?ldv=%LASTDV%&amp;stm=</URL> <Username>utenteprova</Username> <Password>Segreto+Finto/123</Password> <URL2>http://vrs.example.invalid:8080/VirtualRadar/AircraftList.json?ldv=%LASTDV%&amp;stm=</URL2> <UseGeoAlt>false</UseGeoAlt> </VRSWebServerServerSettings>";
}

class TestNbmTelnetAirData : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // ---------- telnet: parti pure ----------
  void cleanText ()
  {
    // IAC WILL ECHO, IAC SB ... IAC SE, colori ANSI, campanello, ritorno carrello; resta il testo semplice
    QString in;
    in += QChar {0xFF}; in += QChar {0xFB}; in += QChar {0x01};
    in += QStringLiteral ("DX de ");
    in += QChar {0xFF}; in += QChar {0xFA}; in += QStringLiteral ("xx"); in += QChar {0xFF}; in += QChar {0xF0};
    in += QStringLiteral ("\x1b[1;31mI4XYZ\x1b[0m:\a <b>ciao</b>\r");
    QCOMPARE (telnet::clean (in), QStringLiteral ("DX de I4XYZ: <b>ciao</b>"));
    QCOMPARE (telnet::clean (QStringLiteral ("a\tb")), QStringLiteral ("a\tb"));
    QCOMPARE (telnet::clean (QString {}), QString {});
  }

  void passwords ()
  {
    QVERIFY (telnet::carriesPassword ("set/password vecchia nuova"));
    QVERIFY (telnet::carriesPassword ("SET/PASS x"));
    QVERIFY (telnet::carriesPassword ("password"));
    QVERIFY (!telnet::carriesPassword ("sh/dx 20"));
    QCOMPARE (telnet::shown ("set/password vecchia nuova", false, kHidden), QStringLiteral ("set/password «nascosto»"));
    QCOMPARE (telnet::shown ("sh/dx 20", false, kHidden), QStringLiteral ("sh/dx 20"));
    QCOMPARE (telnet::shown ("qualsiasi", true, kHidden), kHidden);
    QVERIFY (telnet::asksPassword ("Enter old password: "));
    QVERIFY (telnet::asksPassword ("Password?"));
    QVERIFY (!telnet::asksPassword ("DX de I4XYZ: 144174.0 SP9ABC password ok 1331Z"));
    QVERIFY (telnet::looksLikePrompt ("IC8TEM de DB0XYZ >"));
    QVERIFY (telnet::looksLikePrompt ("login: "));
    QVERIFY (!telnet::looksLikePrompt ("DX de I4XYZ: 144174.0 SP9AB"));
  }

  void history ()
  {
    telnet::History h {3};
    for (auto const& c : {"a", "b", "b", "set/password x", "c", "d"}) h.add (c);
    QCOMPARE (h.size (), 3);   // «b» doppio e la password non entrano; tetto 3
    QCOMPARE (h.older ("bozza"), QStringLiteral ("d"));
    QCOMPARE (h.older ("d"), QStringLiteral ("c"));
    QCOMPARE (h.older ("c"), QStringLiteral ("b"));
    QCOMPARE (h.older ("b"), QStringLiteral ("b"));   // fermo alla piu' vecchia
    QCOMPARE (h.newer ("b"), QStringLiteral ("c"));
    QCOMPARE (h.newer ("c"), QStringLiteral ("d"));
    QCOMPARE (h.newer ("d"), QStringLiteral ("bozza"));
    QCOMPARE (h.newer ("scritto"), QStringLiteral ("scritto"));
  }

  // ---------- telnet: finestra con un cluster finto ----------
  void telnetWindowFakeCluster ()
  {
    QTcpServer server;
    QVERIFY (server.listen (QHostAddress::LocalHost));
    QTcpSocket * peer = nullptr;
    QByteArray got;
    connect (&server, &QTcpServer::newConnection, this, [&] {
        peer = server.nextPendingConnection ();
        connect (peer, &QTcpSocket::readyRead, this, [&] {got += peer->readAll ();});
        peer->write ("Benvenuto nel cluster di prova\r\nlogin: ");
      });
    ClusterClient client;
    ClusterSettings s;
    s.server = QStringLiteral ("127.0.0.1:%1").arg (server.serverPort ());
    s.callsign = QStringLiteral ("IZ0TST");
    s.autoReconnect = false;
    client.setSettings (s);
    QTemporaryDir dir;
    QSettings settings {dir.filePath ("prova.ini"), QSettings::IniFormat};
    TelnetWindow w {&client, &settings, nullptr};
    w.setAttribute (Qt::WA_DeleteOnClose, false);
    client.connectToCluster ();
    QTRY_VERIFY_WITH_TIMEOUT (got.contains ("IZ0TST\r\n"), 5000);
    // testo prima dell'accesso e nominativo inviato
    QTRY_VERIFY (w.shownLines ().join ('\n').contains ("Benvenuto nel cluster di prova"));
    QVERIFY (w.shownLines ().contains (QStringLiteral ("> IZ0TST")));
    // righe normali, spot, invito senza a capo poi completato
    peer->write ("DX de I4XYZ:     144174.0  SP9ABC       KN09 FT8 -12 dB               1331Z\r\n");
    peer->write ("IZ0TST de DB0TST >");
    QTRY_VERIFY (w.shownLines ().contains (QStringLiteral ("  IZ0TST de DB0TST >")));
    peer->write (" 14:00\r\n");
    QTRY_VERIFY (w.shownLines ().contains (QStringLiteral ("  IZ0TST de DB0TST > 14:00")));
    QVERIFY (!w.shownLines ().contains (QStringLiteral ("  IZ0TST de DB0TST >")));   // sostituito, non ripetuto

    // comando con password: al server va com'e', a schermo e negli appunti mai
    QTest::qWait (1600);   // i comandi in coda del client partono 1,5 s dopo l'accesso
    auto * line = w.findChild<QLineEdit *> ("nbmTelnetCommand");
    QVERIFY (line);
    line->setText ("set/password vecchiaprova nuovaprova");
    QTest::keyClick (line, Qt::Key_Return);
    QTRY_VERIFY (got.contains ("set/password vecchiaprova nuovaprova\r\n"));
    // il server chiede una password: la riga dopo e' coperta e non va nella storia
    peer->write ("Enter old password: ");
    QTRY_COMPARE (line->echoMode (), QLineEdit::Password);
    line->setText ("altrasegreta");
    QTest::keyClick (line, Qt::Key_Return);
    QTRY_VERIFY (got.contains ("altrasegreta\r\n"));
    QCOMPARE (line->echoMode (), QLineEdit::Normal);
    QTest::keyClick (line, Qt::Key_Up);
    QVERIFY (line->text () != QStringLiteral ("altrasegreta"));
    auto const all = w.shownLines ().join ('\n');
    QVERIFY (!all.contains ("vecchiaprova"));
    QVERIFY (!all.contains ("altrasegreta"));
    QVERIFY (all.contains ("set/password (hidden)"));
    for (auto * b : w.findChildren<QPushButton *> ()) if (b->text () == QStringLiteral ("Copy")) b->click ();
    QVERIFY (QApplication::clipboard ()->text ().contains ("set/password (hidden)"));   // la copia e' avvenuta
    QVERIFY (!QApplication::clipboard ()->text ().contains ("altrasegreta"));

    // tetto: mai oltre 1000 righe
    QByteArray many;
    for (int i = 0; i < 1500; ++i) many += "riga " + QByteArray::number (i) + "\r\n";
    peer->write (many);
    QTRY_VERIFY (w.shownLines ().join ('\n').contains ("riga 1499"));
    QVERIFY (w.shownLines ().size () <= TelnetWindow::kMaxLines);
    client.disconnectFromCluster ();
  }

  // IC8TEM-Claude (29/12, voce 839, IC8FAX: «un carattere diverso, più vicino a courier new o simili, ma modificabile»): le
  // colonne restano allineate anche col foglio di stile del programma, che impone a tutti il carattere dell'interfaccia
  void telnetFont ()
  {
    auto const before = qApp->styleSheet ();
    qApp->setStyleSheet (QStringLiteral ("* {font-family: Arial; font-size: 9pt;}"));
    QTemporaryDir dir;
    QSettings settings {dir.filePath ("prova.ini"), QSettings::IniFormat};
    auto aligned = [] (TelnetWindow& w) {
        auto * view = w.findChild<QPlainTextEdit *> ("nbmTelnetView");
        view->ensurePolished ();
        QFontMetricsF const m {view->font ()};
        return qAbs (m.horizontalAdvance (QStringLiteral ("iiii1144")) - m.horizontalAdvance (QStringLiteral ("WWWWMM  "))) < .5
          && view->document ()->defaultFont ().family () == view->font ().family ();
      };
    {
      ClusterClient client;
      TelnetWindow w {&client, &settings, nullptr};
      w.setAttribute (Qt::WA_DeleteOnClose, false);
      w.show ();
      auto * view = w.findChild<QPlainTextEdit *> ("nbmTelnetView");
      QVERIFY2 (aligned (w), qPrintable (view->font ().family ()));
      QCOMPARE (view->font ().family (), TelnetWindow::defaultFont ().family ());
      auto bigger = TelnetWindow::defaultFont ();
      bigger.setPointSize (15);
      w.setTextFont (bigger);
      QCOMPARE (view->font ().pointSize (), 15);
      QVERIFY (aligned (w));
      settings.setValue ("NBM/Telnet/Font", bigger.toString ());
    }
    {
      ClusterClient client;                                // ricordato alla riapertura
      TelnetWindow w {&client, &settings, nullptr};
      w.setAttribute (Qt::WA_DeleteOnClose, false);
      QCOMPARE (w.findChild<QPlainTextEdit *> ("nbmTelnetView")->font ().pointSize (), 15);
    }
    QFont missing {QStringLiteral ("CarattereCheNonEsiste"), 12};
    settings.setValue ("NBM/Telnet/Font", missing.toString ());
    QCOMPARE (TelnetWindow::savedFont (&settings).family (), TelnetWindow::defaultFont ().family ());
    QCOMPARE (TelnetWindow::savedFont (&settings).pointSize (), 12);
    settings.setValue ("NBM/Telnet/Font", QStringLiteral ("rotto"));
    QCOMPARE (TelnetWindow::savedFont (&settings).family (), TelnetWindow::defaultFont ().family ());
    qApp->setStyleSheet (before);
  }

  // voce 839 (IC8FAX): «unisci la finestra di impostazioni del cluster a quella del telnet visibile». Valori gia' salvati letti,
  // scritti con le stesse chiavi, una copia sola
  void telnetSettingsPanel ()
  {
    QTemporaryDir dir;
    QSettings settings {dir.filePath ("prova.ini"), QSettings::IniFormat};
    settings.setValue ("NBM/Cluster/Server", "127.0.0.1:7300");
    settings.setValue ("NBM/Cluster/Servers", QStringList {"127.0.0.1:7300", "127.0.0.1:8000"});
    settings.setValue ("NBM/Cluster/Ssid", "2");
    settings.setValue ("NBM/Cluster/Startup", "set/ft8\nsh/dx 30");
    settings.setValue ("NBM/Cluster/StartupCall", "IZ0TST");
    settings.setValue ("NBM/Cluster/AutoReconnect", false);
    settings.setValue ("NBM/Cluster/UseBackup", true);
    settings.setValue ("NBM/Cluster/Backup", "127.0.0.1:9000");
    settings.setValue ("NBM/Cluster/BackupChosen", true);
    settings.setValue ("NBM/DxSummit/Enabled", true);
    auto snapshot = [&settings] {
        QVariantMap m;
        for (auto const& k : settings.allKeys ()) if (!k.startsWith ("NBM/Telnet/")) m[k] = settings.value (k);
        return m;
      };
    auto const before = snapshot ();
    ClusterClient client;
    TelnetWindow w {&client, &settings, nullptr};
    w.setAttribute (Qt::WA_DeleteOnClose, false);
    QString call = QStringLiteral ("IZ0TST");
    w.setMyCall ([&call] {return call;});
    w.show ();
    int const narrow = w.width ();
    QVERIFY (!w.findChild<QWidget *> ("nbmClusterSettingsPanel"));   // non costa niente finche' non si apre
    auto * button = w.findChild<QPushButton *> ("nbmTelnetSettings");
    button->click ();
    auto * panel = w.findChild<QWidget *> ("nbmClusterSettingsPanel");
    QVERIFY (panel && panel->isVisible () && button->isChecked ());
    QVERIFY (w.findChild<QPlainTextEdit *> ("nbmTelnetView")->isVisible ());   // il testo del cluster resta in vista
    auto * server = panel->findChild<QComboBox *> ("nbmClusterServer");
    auto * startup = panel->findChild<QPlainTextEdit *> ("nbmClusterStartup");
    auto * ssid = panel->findChild<QLineEdit *> ("nbmClusterSsid");
    auto box = [panel] (char const * name) {return panel->findChild<QCheckBox *> (name);};
    QCOMPARE (server->currentText (), QStringLiteral ("127.0.0.1:7300"));
    QCOMPARE (server->count (), 2);
    QCOMPARE (ssid->text (), QStringLiteral ("2"));
    QCOMPARE (startup->toPlainText (), QStringLiteral ("set/ft8\nsh/dx 30"));
    QVERIFY (!box ("nbmClusterReconnect")->isChecked () && box ("nbmClusterUseBackup")->isChecked () && box ("nbmClusterDxSummit")->isChecked ());
    QCOMPARE (panel->findChild<QLineEdit *> ("nbmClusterBackup")->text (), QStringLiteral ("127.0.0.1:9000"));
    QVERIFY (!box ("nbmClusterAutoSpot")->isChecked ());             // voce 838: spento di serie

    // Annulla: niente scritto, e alla riapertura tornano i valori salvati
    auto * save = panel->findChild<QPushButton *> ("nbmClusterSave");
    auto * cancel = panel->findChild<QPushButton *> ("nbmClusterCancel");
    QSignalSpy spy {&w, &TelnetWindow::settingsSaved};
    server->setCurrentText ("127.0.0.1:1111");
    box ("nbmClusterAutoSpot")->setChecked (true);
    cancel->click ();
    QVERIFY (!panel->isVisible () && !button->isChecked ());
    QCOMPARE (w.width (), narrow);
    QCOMPARE (snapshot (), before);
    QCOMPARE (spy.size (), 0);
    w.showSettings (true);
    QCOMPARE (server->currentText (), QStringLiteral ("127.0.0.1:7300"));
    QVERIFY (!box ("nbmClusterAutoSpot")->isChecked ());

    // Salva senza toccare niente: gli stessi valori di prima (in piu' solo lo spot automatico, spento)
    save->click ();
    QCOMPARE (spy.size (), 1);
    auto same = snapshot ();
    QCOMPARE (same.take ("NBM/Cluster/AutoSpot").toBool (), false);
    for (auto const& k : before.keys ()) QCOMPARE (same.value (k).toString () + same.value (k).toStringList ().join (','),
                                                   before.value (k).toString () + before.value (k).toStringList ().join (','));
    QCOMPARE (same.size (), before.size ());

    // Salva con le modifiche
    w.showSettings (true);
    server->setCurrentText ("127.0.0.1:1111");
    box ("nbmClusterAutoSpot")->setChecked (true);
    save->click ();
    QCOMPARE (settings.value ("NBM/Cluster/Server").toString (), QStringLiteral ("127.0.0.1:1111"));
    QVERIFY (settings.value ("NBM/Cluster/AutoSpot").toBool ());

    // profilo cambiato mentre si scrive: niente salvato a nome di un altro
    w.showSettings (true);
    ssid->setText ("7");
    call = QStringLiteral ("IZ0ALT");
    save->click ();
    QCOMPARE (settings.value ("NBM/Cluster/Ssid").toString (), QStringLiteral ("2"));
    QCOMPARE (ssid->text (), QStringLiteral ("2"));
    w.close ();
    QVERIFY (!panel->isVisible ());
  }

  // revisione: password salvata e comandi d'avvio; la password salvata risponde solo al primo «password:», poi
  // risponde chi scrive; invito colorato con IAC dopo: la riga dopo e' comunque segreta
  void telnetSavedPassword ()
  {
    QTcpServer server;
    QVERIFY (server.listen (QHostAddress::LocalHost));
    QTcpSocket * peer = nullptr;
    QByteArray got;
    connect (&server, &QTcpServer::newConnection, this, [&] {
        peer = server.nextPendingConnection ();
        connect (peer, &QTcpSocket::readyRead, this, [&] {
            got += peer->readAll ();
            if (got.endsWith ("IZ0TST-2\r\n")) peer->write ("password: ");
          });
        peer->write ("login: ");
      });
    ClusterClient client;
    ClusterSettings s;
    s.server = QStringLiteral ("127.0.0.1:%1").arg (server.serverPort ());
    s.callsign = QStringLiteral ("IZ0TST-2");
    s.password = QStringLiteral ("salvataprova");
    s.startup = QStringList {"set/page 0"};
    s.autoReconnect = false;
    client.setSettings (s);
    QTemporaryDir dir;
    QSettings settings {dir.filePath ("prova.ini"), QSettings::IniFormat};
    TelnetWindow w {&client, &settings, nullptr};
    w.setAttribute (Qt::WA_DeleteOnClose, false);
    client.connectToCluster ();
    QTRY_VERIFY_WITH_TIMEOUT (got.contains ("salvataprova\r\n"), 5000);
    QTRY_VERIFY_WITH_TIMEOUT (got.contains ("set/page 0\r\n"), 5000);
    QVERIFY (!client.expectsSecret ());   // il comando d'avvio non e' una password
    // voce 460 (revisione): dopo la password salvata il campo della finestra torna al testo normale
    QTRY_COMPARE (w.findChild<QLineEdit *> ("nbmTelnetCommand")->echoMode (), QLineEdit::Normal);
    // «set/password»: la password salvata NON parte una seconda volta
    peer->write ("\r\nEnter old password:\x1b[0m");
    peer->write (QByteArray {"\xff\xfb\x01", 3});
    QTRY_VERIFY (client.expectsSecret ());
    QCOMPARE (got.count ("salvataprova"), 1);
    auto * line = w.findChild<QLineEdit *> ("nbmTelnetCommand");
    QTRY_COMPARE (line->echoMode (), QLineEdit::Password);
    line->setText ("vecchiaprova");
    QTest::keyClick (line, Qt::Key_Return);
    QTRY_VERIFY (got.contains ("vecchiaprova\r\n"));
    QVERIFY (!client.expectsSecret ());
    auto const all = w.shownLines ().join ('\n');
    QVERIFY (!all.contains ("salvataprova"));
    QVERIFY (!all.contains ("vecchiaprova"));
    QVERIFY (all.contains ("> set/page 0"));
    // una riga segreta col collegamento caduto non resta in coda
    client.disconnectFromCluster ();
    QTRY_VERIFY (!client.isConnected ());
    client.sendCommand ("segretainattesa", true);
    QVERIFY (!w.shownLines ().join ('\n').contains ("segretainattesa"));
    // voce 460 (verifica 451 R5-11): la finestra dice che la riga non e' partita, non che aspetta
    QVERIFY (w.shownLines ().join ('\n').contains ("(hidden) (not sent: not connected)"));
    QTest::qWait (300);
    QVERIFY (!client.isConnected ());                 // nessuna riconnessione per la riga buttata
    QVERIFY (!w.shownLines ().join ('\n').contains ("(hidden) (waiting for the connection)"));
    client.disconnectFromCluster ();
  }

  // voce 460 (verifica 451 R5-12): la password salvata risponde solo a un invito che finisce con «password:»; una
  // riga che la nomina in mezzo non la fa partire, e lo spot arrivato nello stesso pezzo non si perde
  void telnetSavedPasswordOnlyOnPrompt ()
  {
    QTcpServer server;
    QVERIFY (server.listen (QHostAddress::LocalHost));
    QTcpSocket * peer = nullptr;
    QByteArray got;
    connect (&server, &QTcpServer::newConnection, this, [&] {
        peer = server.nextPendingConnection ();
        connect (peer, &QTcpSocket::readyRead, this, [&] {
            got += peer->readAll ();
            if (got.endsWith ("IZ0TST-3\r\n"))
              peer->write ("Talk: the password: is on the web site ok\r\n"
                           "DX de I4XYZ:     144174.0  SP9ABC       KN09 FT8 -12 dB               1331Z\r\n");
          });
        peer->write ("login: ");
      });
    ClusterClient client;
    ClusterSettings s;
    s.server = QStringLiteral ("127.0.0.1:%1").arg (server.serverPort ());
    s.callsign = QStringLiteral ("IZ0TST-3");
    s.password = QStringLiteral ("salvatadue");
    s.autoReconnect = false;
    client.setSettings (s);
    QStringList spots;
    connect (&client, &ClusterClient::spot, this, [&] (ClusterSpot const& sp) {spots << sp.dx;});
    client.connectToCluster ();
    QTRY_VERIFY_WITH_TIMEOUT (spots.contains ("SP9ABC"), 5000);
    // una riga intera che finisce con «password?» ma non e' l'invito (MOTD, talk): niente password
    peer->write ("To change it, what is your password?\r\n");
    QTest::qWait (300);
    QVERIFY (!got.contains ("salvatadue"));          // il talk non e' un invito
    // spot e invito nello stesso pezzo: lo spot arriva, poi parte la password
    peer->write ("DX de I4XYZ:     144175.0  OK1ABC       JN79 FT8 -10 dB               1332Z\r\nPassword: ");
    QTRY_VERIFY (got.contains ("salvatadue\r\n"));
    QVERIFY (spots.contains ("OK1ABC"));
    QVERIFY (!client.expectsSecret ());
    // una seconda richiesta non la rimanda
    peer->write ("\r\nPassword: ");
    QTRY_VERIFY (client.expectsSecret ());
    QCOMPARE (got.count ("salvatadue"), 1);
    client.disconnectFromCluster ();
  }

  // voce 460 (revisione): l'invito come riga intera corta («Password:» con a capo) fa partire la password salvata
  void telnetSavedPasswordLinePrompt ()
  {
    QTcpServer server;
    QVERIFY (server.listen (QHostAddress::LocalHost));
    QTcpSocket * peer = nullptr;
    QByteArray got;
    connect (&server, &QTcpServer::newConnection, this, [&] {
        peer = server.nextPendingConnection ();
        connect (peer, &QTcpSocket::readyRead, this, [&] {
            got += peer->readAll ();
            if (got.endsWith ("IZ0TST-4\r\n")) peer->write ("Enter your password:\r\n");
          });
        peer->write ("login: ");
      });
    ClusterClient client;
    ClusterSettings s;
    s.server = QStringLiteral ("127.0.0.1:%1").arg (server.serverPort ());
    s.callsign = QStringLiteral ("IZ0TST-4");
    s.password = QStringLiteral ("salvatatre");
    s.autoReconnect = false;
    client.setSettings (s);
    client.connectToCluster ();
    QTRY_VERIFY_WITH_TIMEOUT (got.contains ("salvatatre\r\n"), 5000);
    QVERIFY (!client.expectsSecret ());
    client.disconnectFromCluster ();
  }

  // ---------- tabella di controllo ----------
  void adsbFiTable ()
  {
    auto const t = airdata::controlTable (airdata::Service::AdsbFi, kAirplanes, kNow);
    QVERIFY (t.error.isEmpty ());
    QCOMPARE (t.total, 6);
    QCOMPARE (t.used, 1);
    QCOMPARE (t.rows.first ().hex, QStringLiteral ("4ca123"));
    QCOMPARE (t.rows.first ().flight, QStringLiteral ("TST101"));
    QCOMPARE (t.rows.first ().ageS, 2);
    QHash<QString, airdata::Reason> by;
    for (auto const& r : t.rows) by.insert (r.hex, r.reason);
    QCOMPARE (by.value ("4ca124"), airdata::Reason::OnGround);
    QCOMPARE (by.value ("4ca125"), airdata::Reason::NoPosition);
    QCOMPARE (by.value ("4ca126"), airdata::Reason::LowAltitude);
    QCOMPARE (by.value ("4ca127"), airdata::Reason::Slow);
    QCOMPARE (by.value ("4ca128"), airdata::Reason::NoAltitude);
    // stesse regole del calcolo: letti = usati + bassi + lenti
    QCOMPARE (aircraft::parseAdsbFi (kAirplanes).size (), 3);
  }

  void openSkyTable ()
  {
    auto const t = airdata::controlTable (airdata::Service::OpenSky, kOpenSky, kNow);
    QVERIFY (t.error.isEmpty ());
    QCOMPARE (t.total, 5);
    QCOMPARE (t.used, 1);
    auto const& r = t.rows.first ();
    QCOMPARE (r.hex, QStringLiteral ("3c65a1"));
    QCOMPARE (r.ageS, 10);
    QCOMPARE (qRound (r.altFt), 32808);
    QCOMPARE (qRound (r.gsKt), 447);
    QCOMPARE (aircraft::parseOpenSky (kOpenSky).size (), 1);
    QHash<QString, airdata::Reason> by;
    for (auto const& x : t.rows) by.insert (x.hex, x.reason);
    QCOMPARE (by.value ("3c65a2"), airdata::Reason::NoPosition);
    QCOMPARE (by.value ("3c65a3"), airdata::Reason::OnGround);
    QCOMPARE (by.value ("3c65a4"), airdata::Reason::NoAltitude);
    QCOMPARE (by.value ("short"), airdata::Reason::NoPosition);
  }

  void vrsTable ()
  {
    auto const t = airdata::controlTable (airdata::Service::Vrs, kVrs, kNow, true);
    QCOMPARE (t.total, 4);
    QCOMPARE (t.used, 1);
    QCOMPARE (t.rows.first ().altFt, 35600.0);   // GAlt con UseGeoAlt
    QCOMPARE (t.rows.first ().ageS, 3);
    auto const planes = aircraft::parseVrs (kVrs, true);
    QCOMPARE (planes.size (), 2);   // usato + quello a 4000 ft (scartato dopo, dal primo filtro del calcolo)
    QCOMPARE (planes.first ().hex, QStringLiteral ("4b1801"));
    QCOMPARE (planes.first ().altFt, 35600.0);
    QCOMPARE (aircraft::parseVrs (kVrs, false).first ().altFt, 35000.0);
    QHash<QString, airdata::Reason> by;
    for (auto const& x : t.rows) by.insert (x.hex, x.reason);
    QCOMPARE (by.value ("4B1802"), airdata::Reason::OnGround);
    QCOMPARE (by.value ("4B1803"), airdata::Reason::NoPosition);
    QCOMPARE (by.value ("4B1804"), airdata::Reason::LowAltitude);
  }

  void brokenAnswers ()
  {
    for (auto const s : {airdata::Service::AdsbFi, airdata::Service::OpenSky, airdata::Service::Vrs})
      {
        QCOMPARE (airdata::controlTable (s, {}, kNow).error, QStringLiteral ("empty"));
        QCOMPARE (airdata::controlTable (s, "   ", kNow).error, QStringLiteral ("empty"));
        QVERIFY (!airdata::controlTable (s, "{\"ac\":[{\"hex\":", kNow).error.isEmpty ());
        QVERIFY (!airdata::controlTable (s, "<html>429 Too Many Requests</html>", kNow).error.isEmpty ());
        QVERIFY (!airdata::controlTable (s, "[1,2]", kNow).error.isEmpty ());
        auto const empty = airdata::controlTable (s, "{}", kNow);
        QVERIFY (empty.error.isEmpty ());
        QCOMPARE (empty.total, 0);
      }
    QCOMPARE (aircraft::parseVrs ("<html>", true).size (), 0);
    QCOMPARE (aircraft::parseVrs ("{\"acList\":[1,\"x\",null]}", true).size (), 0);
  }

  void rowCap ()
  {
    QByteArray big = "{\"ac\":[";
    for (int i = 0; i < 1200; ++i)
      big += QByteArray {i ? "," : ""} + "{\"hex\":\"" + QByteArray::number (i, 16) + "\",\"lat\":41,\"lon\":14,\"alt_baro\":"
        + (i % 2 ? "30000" : "1000") + ",\"gs\":400}";
    big += "]}";
    auto const t = airdata::controlTable (airdata::Service::AdsbFi, big, kNow, true, 500);
    QCOMPARE (t.total, 1200);
    QCOMPARE (t.used, 600);
    QCOMPARE (t.rows.size (), 500);
    QCOMPARE (t.rows.last ().reason, airdata::Reason::Used);   // prima gli usati
  }

  // ---------- segreti ----------
  void secrets ()
  {
    auto const json = airdata::hideJsonSecrets ("{\"access_token\":\"eyJabc.def\\\"x\",\"expires_in\":1800,\"Refresh_Token\":\"r1\"}", kHidden);
    QVERIFY (!json.contains ("eyJabc"));
    QVERIFY (!json.contains ("r1\""));
    QVERIFY (json.contains ("\"expires_in\":1800"));
    QVERIFY (json.contains (QStringLiteral ("\"access_token\":\"«nascosto»\"")));
    auto const form = airdata::hideFormSecrets ("grant_type=client_credentials&client_id=mio-id&client_secret=s%2Bx", kHidden);
    QCOMPARE (form, QStringLiteral ("grant_type=client_credentials&client_id=«nascosto»&client_secret=«nascosto»"));
    QCOMPARE (airdata::headerLine ("Authorization", "Bearer abc", kHidden), QStringLiteral ("Authorization: «nascosto»"));
    QCOMPARE (airdata::headerLine ("User-Agent", "NBMODES", kHidden), QStringLiteral ("User-Agent: NBMODES"));
    auto const t = airdata::hide ("x Segreto+Finto/123 Segreto%2BFinto%2F123 " + QString::fromLatin1 (QByteArray {"Segreto+Finto/123"}.toBase64 ()),
                                  {"Segreto+Finto/123", "ab"}, kHidden);
    QVERIFY (!t.contains ("Segreto"));
    QVERIFY (!t.contains (QString::fromLatin1 (QByteArray {"Segreto+Finto/123"}.toBase64 ())));
    QCOMPARE (airdata::rateLimit ({{"X-Rate-Limit-Remaining", "397"}}), QStringLiteral ("397"));
    QCOMPARE (airdata::rateLimit ({{"X-Rate-Limit-Retry-After-Seconds", "120"}}), QStringLiteral ("0 (120 s)"));
    QCOMPARE (airdata::rateLimit ({{"Content-Type", "json"}}), QString {});
  }

  void displayCap ()
  {
    bool cut = true;
    QCOMPARE (airdata::displayText ("{\"a\":1}", 1000, &cut), QStringLiteral ("{\n    \"a\": 1\n}\n"));
    QVERIFY (!cut);
    QCOMPARE (airdata::displayText ("<b>non json</b>", 1000, &cut), QStringLiteral ("<b>non json</b>"));
    auto const big = airdata::displayText (QByteArray (300000, 'x'), 256 * 1024, &cut);
    QVERIFY (cut);
    QCOMPARE (big.size (), 256 * 1024);
  }

  // ---------- file .feed ----------
  void feedFile ()
  {
    auto const f = airdata::parseVrsFeed (kFeed);
    QVERIFY2 (f.ok (), qPrintable (f.error));
    QCOMPARE (f.user, QStringLiteral ("utenteprova"));
    QCOMPARE (f.password, QStringLiteral ("Segreto+Finto/123"));
    QVERIFY (!f.geoAlt);
    auto const u = airdata::vrsRequestUrl (f.url, 40.0, 12.0, 43.0, 16.0);
    QCOMPARE (u.host (), QStringLiteral ("vrs.example.invalid"));
    QCOMPARE (u.port (), 8080);
    QCOMPARE (u.path (), QStringLiteral ("/VirtualRadar/AircraftList.json"));
    QVERIFY (!u.toString ().contains ("ldv"));
    QVERIFY (u.toString ().contains ("fNBnd=43.000"));
    QVERIFY (u.toString ().contains ("fWBnd=12.000"));
    QVERIFY (airdata::vrsRequestUrl ("http://h.invalid/VirtualRadar/AircraftList.json?feed=2&ldv=%LASTDV%&stm=", 1, 2, 3, 4).toString ().contains ("feed=2"));
    QCOMPARE (airdata::basicAuth ("a", "b"), QByteArray {"Basic YTpi"});
    QVERIFY (!airdata::parseVrsFeed ("<altro/>").ok ());
    QVERIFY (!airdata::parseVrsFeed ("").ok ());
    QVERIFY (!airdata::parseVrsFeed ("<VRSWebServerServerSettings><URL>ftp://x/y</URL></VRSWebServerServerSettings>").ok ());
    QVERIFY (!airdata::parseVrsFeed ("<VRSWebServerServerSettings><URL>").ok ());
  }

  // ---------- finestra Dati aerei ----------
  void airDataWindow ()
  {
    QTemporaryDir dir;
    QSettings settings {dir.filePath ("prova.ini"), QSettings::IniFormat};
    AirDataWindow w {&settings, nullptr};
    w.setAttribute (Qt::WA_DeleteOnClose, false);
    AirExchange x;
    x.utc = kNow;
    x.service = airdata::Service::AdsbFi;
    x.request = "GET https://opendata.adsb.fi/api/v3/lat/41.0/lon/14.0/dist/200";
    x.http = 200;
    x.body = kAirplanes;
    w.add (x);
    QCOMPARE (w.exchanges (), 1);
    QCOMPARE (w.cell (0, 0), QStringLiteral ("4CA123"));
    QCOMPARE (w.cell (0, 8), QStringLiteral ("used"));
    QCOMPARE (w.cell (0, 7), QStringLiteral ("2 s"));
    w.setWindows ({{"4CA123", kNow.addSecs (75)}});
    QCOMPARE (w.cell (0, 8), QStringLiteral ("used: window at 14:01:15"));
    QVERIFY (w.rawText ().contains ("\"flight\": \"TST101  \""));

    // risposta del token: niente segreti a schermo, la tabella resta quella di prima
    AirExchange tok;
    tok.utc = kNow;
    tok.service = airdata::Service::OpenSkyToken;
    tok.request = "POST https://auth.example.invalid/token";
    tok.headers << airdata::headerLine ("Authorization", "Bearer tokfinto", "(hidden)");
    tok.sentBody = airdata::hideFormSecrets ("grant_type=client_credentials&client_id=idfinto&client_secret=secfinto", "(hidden)");
    tok.body = airdata::hideJsonSecrets ("{\"access_token\":\"tokfinto\",\"expires_in\":1800}", "(hidden)").toUtf8 ();
    w.add (tok);
    QCOMPARE (w.exchanges (), 2);
    for (auto const& t : {w.rawText (), w.requestText ()})
      for (auto const* s : {"tokfinto", "idfinto", "secfinto"}) QVERIFY2 (!t.contains (s), s);
    QCOMPARE (w.cell (0, 0), QStringLiteral ("4CA123"));

    // risposta rotta e tetto degli scambi
    AirExchange bad = x;
    bad.http = 429;
    bad.body = "<html>Too Many Requests</html>";
    bad.error = "Error transferring - server replied: Too Many Requests";
    for (int i = 0; i < AirDataWindow::kMaxExchanges + 20; ++i) w.add (bad);
    QCOMPARE (w.exchanges (), AirDataWindow::kMaxExchanges);
    QCOMPARE (w.cell (0, 0), QString {});
    QVERIFY (w.rawText ().contains ("Too Many Requests"));
  }

  void vrsAccessFromSettings ()
  {
    QTemporaryDir dir;
    QSettings settings {dir.filePath ("prova.ini"), QSettings::IniFormat};
    QVERIFY (!airdata::vrsAccess (&settings).ready ());
    settings.setValue ("NBM/AS/VrsUrl", "http://vrs.example.invalid:8080/VirtualRadar/AircraftList.json");
    settings.setValue ("NBM/AS/VrsGeoAlt", false);
    qApp->setProperty ("nbmVrsUser", "utenteprova");
    qApp->setProperty ("nbmVrsPassword", "Segreto+Finto/123");
    auto const a = airdata::vrsAccess (&settings);
    QVERIFY (a.ready ());
    QVERIFY (!a.geoAlt);
    QCOMPARE (a.password, QStringLiteral ("Segreto+Finto/123"));
    qApp->setProperty ("nbmVrsUser", QVariant {});
    qApp->setProperty ("nbmVrsPassword", QVariant {});
    // niente segreti nelle impostazioni
    settings.sync ();
    QFile ini {dir.filePath ("prova.ini")};
    QVERIFY (ini.open (QIODevice::ReadOnly));
    QVERIFY (!ini.readAll ().contains ("Segreto"));
  }

  // IC8TEM-Claude (16/12, voce 447 A4/A5): misura, solo con NBM_MISURE=1. Finestra aperta sulla tabella, 500 aerei per
  // scambio: add () e setWindows () come Airscatter ogni 30 s, poi il giro degli eventi
  void misura447 ()
  {
    if (!qEnvironmentVariableIsSet ("NBM_MISURE")) QSKIP ("solo con NBM_MISURE");
    QTemporaryDir dir;
    QSettings settings {dir.filePath ("prova.ini"), QSettings::IniFormat};
    AirDataWindow w {&settings, nullptr};
    w.setAttribute (Qt::WA_DeleteOnClose, false);
    w.show ();
    QTest::qWait (50);
    QByteArray body = "{\"ac\":[";
    QHash<QString, QDateTime> windows;
    for (int i = 0; i < 500; ++i)
      {
        auto const hex = QByteArray::number (0x4ca000 + i, 16);
        body += (i ? "," : "") + QByteArray {"{\"hex\":\""} + hex + "\",\"flight\":\"TST" + QByteArray::number (i) + "  \",\"t\":\"A333\","
                "\"lat\":" + QByteArray::number (40 + i % 30 * 0.1) + ",\"lon\":" + QByteArray::number (13 + i % 40 * 0.1)
                + ",\"alt_baro\":" + QByteArray::number (20000 + i * 30) + ",\"gs\":450,\"track\":310,\"seen_pos\":2.4}";
        if (i % 10 == 0) windows.insert (hex, kNow.addSecs (60));
      }
    body += "],\"now\":1797429600000}";
    QList<qint64> ms;
    for (int round = 0; round < 7; ++round)
      {
        AirExchange x;
        x.utc = kNow;
        x.service = airdata::Service::AdsbFi;
        x.request = "GET https://opendata.adsb.fi/api/v3/lat/41.0/lon/14.0/dist/200";
        x.http = 200;
        x.body = body;
        QElapsedTimer t;
        t.start ();
        w.add (x);
        w.setWindows (windows);
        QCoreApplication::processEvents ();
        ms << t.elapsed ();
      }
    std::sort (ms.begin (), ms.end ());
    qInfo ("misura447 aerei: scambio con 500 aerei, mediana %lld ms (min %lld, max %lld)", ms[3], ms.first (), ms.last ());
    QVERIFY (!w.cell (0, 0).isEmpty ());
  }
};

QTEST_MAIN (TestNbmTelnetAirData)
#include "test_nbm_telnet_airdata.moc"
