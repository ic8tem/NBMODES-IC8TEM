// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (22/12, voce 506; IW2DNI: DM4X accetta il collegamento, tace e chiude dopo 135 s, sempre «tentativo 1»):
// decisioni pure (NbmClusterRetry.hpp) e client DX cluster contro server finti su 127.0.0.1. Un «minuto» dura 250 ms (1,5 s dove conta la rapidita').
// Nominativi inventati, nessuna rete vera.
#include <QtTest>

#include <QElapsedTimer>
#include <QPointer>
#include <QTcpServer>
#include <QTcpSocket>

#include "widgets/NbmCluster.hpp"
#include "widgets/NbmClusterRetry.hpp"
#include "widgets/NbmSideService.hpp"

using namespace nbm;
using namespace nbm::clusterretry;

namespace
{
  constexpr int kMinute = 250;
  constexpr int kLongMinute = 1500;   // dove conta «chiuso subito» (un terzo di minuto): un PC carico non deve superarlo

  // almeno n minuti; i QTimer possono scattare fino al 5 % prima
  bool atLeast (qint64 ms, double minutes, int minute = kMinute) {return ms >= minutes * minute * 0.9;}

  // cluster finto: come si comporta quando arriva un collegamento
  struct Fake : QObject
  {
    enum Mode {Mute, CloseNow, KickAfterCall, MuteAfterCall, SpotsOnly, Banned, AskPassword, Good, GoodThenDeaf};
    QTcpServer srv;
    Mode mode;
    QPointer<QTcpSocket> peer;
    QList<qint64> at;        // istanti dei collegamenti
    QElapsedTimer clock;
    QByteArray got;          // tutto quello che ha ricevuto
    int logins {0};
    int blanks {0};          // righe vuote ricevute dopo il nominativo
    int closeAfterMs {0};    // chiude lui dopo un po' (0 = mai)

    explicit Fake (Mode m) : mode {m}
    {
      clock.start ();
      srv.listen (QHostAddress::LocalHost);
      connect (&srv, &QTcpServer::newConnection, this, [this] {
          auto * p = srv.nextPendingConnection ();
          peer = p;
          at << clock.elapsed ();
          connect (p, &QTcpSocket::disconnected, p, &QObject::deleteLater);
          if (mode == CloseNow) {p->disconnectFromHost (); return;}
          if (closeAfterMs) QTimer::singleShot (closeAfterMs, p, [p] {p->disconnectFromHost ();});
          if (mode == Mute) return;
          if (mode == SpotsOnly) {p->write ("DX de IK7XXX:    144174.0  SP9ABC       KN09 FT8 -12 dB               1331Z\r\n"); return;}
          connect (p, &QTcpSocket::readyRead, this, [this, p] {
              auto const got = p->readAll ();
              this->got += got;
              if (got.startsWith ("IZ0TST"))
                {
                  ++logins;
                  if (mode == MuteAfterCall) return;
                  if (mode == AskPassword) {p->write ("password: "); return;}
                  if (mode == Banned) {p->write ("logging in too quickly, banned for 900 secs\r\n"); p->disconnectFromHost (); return;}
                  if (mode == KickAfterCall) {p->write ("Reconnected elsewhere\r\n"); p->disconnectFromHost ();}
                  else p->write ("Hello IZ0TST\r\n");
                }
              else if (got == "\r\n")
                {
                  ++blanks;
                  if (mode == Good) p->write ("IZ0TST de DB0TST >\r\n");
                }
            });
          p->write ("login: ");
        });
    }
    QString address () const {return QStringLiteral ("127.0.0.1:%1").arg (srv.serverPort ());}
  };

  ClusterSettings settingsFor (Fake const& main, Fake const * backup = nullptr, QString const& call = QStringLiteral ("IZ0TST"), int minute = kMinute)
  {
    ClusterSettings s;
    s.server = main.address ();
    if (backup) {s.backup = backup->address (); s.useBackup = true;}
    s.callsign = call;
    s.minuteMs = minute;
    return s;
  }
}

class TestNbmClusterRetry final : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  // ---------- decisioni pure ----------
  void waits ()
  {
    QList<qint64> got;
    for (int n = 0; n <= 7; ++n) got << waitMs (n, 60000) / 60000;
    QCOMPARE (got, (QList<qint64> {1, 1, 2, 4, 8, 15, 15, 15}));
  }

  void nextServer ()
  {
    auto is = [] (Next n, bool backup, qint64 ms) {return n.backup == backup && n.waitMs == ms;};
    qint64 const m = 60000;
    // senza riserva: sempre il principale
    QVERIFY (is (next (false, false, false, 1, m), false, m));
    QVERIFY (is (next (false, false, false, 9, m), false, 15 * m));
    // con la riserva: due tentativi sul principale, poi subito la riserva
    QVERIFY (is (next (true, false, false, 1, m), false, m));
    QVERIFY (is (next (true, false, false, 2, m), true, 5000));
    // riserva che non va: di nuovo il principale con la sua attesa, e la riserva subito dopo (principale ogni 15 minuti)
    QVERIFY (is (next (true, true, false, 2, m), false, 2 * m));
    QVERIFY (is (next (true, true, false, 7, m), false, 15 * m));
    QVERIFY (is (next (true, false, false, 7, m), true, 5000));
    // riserva che lavorava ed e' caduta: si riprende quella
    QVERIFY (is (next (true, true, true, 2, m), true, m));
  }

  void causes ()
  {
    // collegato, silenzio scaduto, ha risposto, nominativo inviato, byte, chiuso subito
    QCOMPARE (classify (false, false, false, false, 0, true), End::NotReached);
    QCOMPARE (classify (true, false, false, false, 0, true), End::Refused);      // 9A0DXC: 72 chiusure in meno di 0,5 s
    QCOMPARE (classify (true, false, false, false, 0, false), End::Mute);        // DM4X: 135 s e 0 byte
    QCOMPARE (classify (true, true, false, false, 0, false), End::Mute);
    QCOMPARE (classify (true, true, false, true, 7, false), End::Mute);          // invito, poi silenzio
    QCOMPARE (classify (true, false, false, false, 40, false), End::Refused);    // «troppi utenti» senza invito
    QCOMPARE (classify (true, false, true, true, 900, true), End::Dropped);
    QCOMPARE (classify (true, false, true, false, 900, false), End::Dropped);    // spot senza login, poi chiuso
    QCOMPARE (classify (true, true, true, true, 900, false), End::Dead);
  }

  void answersAndSsid ()
  {
    QVERIFY (answers (QStringLiteral ("Hello"), QStringLiteral ("IZ0TST")));
    QVERIFY (!answers (QStringLiteral ("  "), QStringLiteral ("IZ0TST")));
    QVERIFY (!answers (QStringLiteral ("iz0tst\r"), QStringLiteral ("IZ0TST")));   // eco del nominativo
    QCOMPARE (suggestSsid (QStringLiteral ("IZ0TST")), QStringLiteral ("IZ0TST-2"));
    QCOMPARE (suggestSsid (QStringLiteral ("IZ0TST-2")), QStringLiteral ("IZ0TST-3"));
    QCOMPARE (suggestSsid (QStringLiteral ("IZ0TST-99")), QStringLiteral ("IZ0TST-2"));
    QCOMPARE (suggestSsid (QStringLiteral ("IZ0TST/P-7")), QStringLiteral ("IZ0TST/P-8"));
  }

  void backupChoice ()
  {
    auto is = [] (Backup b, QString const& s, bool on) {return b.server == s && b.on == on;};
    QVERIFY (backupFor ({}, false, false, QStringLiteral ("b:1")).factory);          // qui la password salvata non va
    QVERIFY (!backupFor (QStringLiteral ("a:1"), true, true, QStringLiteral ("b:1")).factory);
    QString const f {QStringLiteral ("dx.example.invalid:7300")};
    QVERIFY (is (backupFor ({}, false, false, f), f, true));                         // mai scelto: quella di serie
    QVERIFY (is (backupFor ({}, false, false, {}), {}, false));                      // nessuna di serie: come prima
    QVERIFY (is (backupFor ({}, false, true, f), {}, false));                        // tolta dall'operatore: resta tolta
    QVERIFY (is (backupFor (QStringLiteral ("a:1"), false, false, f), QStringLiteral ("a:1"), false));
    QVERIFY (is (backupFor (QStringLiteral ("a:1"), true, false, f), QStringLiteral ("a:1"), true));
    // «OK» nella finestra con la riserva di serie gia' scritta: usata, ma ancora senza password
    QVERIFY (is (backupFor (f, true, true, f), f, true));
    QVERIFY (backupFor (f.toUpper (), true, true, f).factory);
    QVERIFY (!backupFor ({}, false, true, {}).factory);
    QCOMPARE (defaultBackup (), QStringLiteral ("dxmaps.com:7300"));                 // scelta da IC8TEM; qui non ci si collega
  }

  // la riserva uguale al principale, scritta con o senza la porta 7300, non e' una riserva. Porte chiuse di questo PC
  void sameServerIsNoBackup_data ()
  {
    QTest::addColumn<QString> ("backup");
    QTest::addColumn<bool> ("used");
    QTest::newRow ("altra porta") << QStringLiteral ("127.0.0.1:1") << true;
    QTest::newRow ("stesso server") << QStringLiteral ("127.0.0.1:7300") << false;
  }
  void sameServerIsNoBackup ()
  {
    QFETCH (QString, backup);
    QFETCH (bool, used);
    ClusterClient c;
    ClusterSettings s;
    s.server = QStringLiteral ("127.0.0.1");
    s.backup = backup;
    s.useBackup = true;
    s.callsign = QStringLiteral ("IZ0TST");
    s.minuteMs = 60;
    c.setSettings (s);
    QSignalSpy bad {&c, &ClusterClient::problem};
    c.connectToCluster ();
    // la riserva entra dopo due tentativi falliti: al quarto si sarebbe gia' vista
    bool seen {false};
    QVERIFY (QTest::qWaitFor ([&] {seen = seen || c.currentServer () == backup; return seen || bad.size () >= 4;}, 30000));
    c.disconnectFromCluster ();
    QCOMPARE (seen, used);
  }

  void colours ()
  {
    QString const red {QStringLiteral ("#d93025")}, orange {QStringLiteral ("#e8820c")};
    for (auto const * s : {"DX cluster", "PSK Reporter", "UDP 127.0.0.1:2237", "TCI 127.0.0.1:41001", "rigctld 127.0.0.1:4532"})
      QCOMPARE (rowColour (QString::fromLatin1 (s), false), red);
    for (auto const * s : {"DM4X", "POTA", "Wavelog", "N1MM"})
      QCOMPARE (rowColour (QString::fromLatin1 (s), false), orange);
    QCOMPARE (rowColour (QStringLiteral ("DX cluster"), true), orange);              // lavora la riserva
  }

  // ---------- voce 807: avvisi di DM4X (IK0LYL) ----------
  void sideServiceInfoOrProblem ()
  {
    using N = nbm::SideService::Notice;
    qint64 const hour = nbm::SideService::kQuietMs;
    nbm::SideService s;
    // cadute brevi: torna al primo tentativo, mai un avviso
    for (int i = 0; i < 5; ++i) {QCOMPARE (s.failed (false, i * 1000), N::None); s.healthy ();}
    // guasto lungo: un'informazione sola, anche se dura ore
    QCOMPARE (s.failed (false, 10000), N::None);
    QCOMPARE (s.failed (false, 20000), N::Info);
    for (int i = 1; i < 20; ++i) QCOMPARE (s.failed (false, 20000 + i * hour), N::None);
    // serve l'operatore: rosso subito, anche dentro lo stesso guasto e dopo l'informazione
    QCOMPARE (s.failed (true, 20000 + 20 * hour), N::Problem);
    QCOMPARE (s.failed (true, 20001 + 20 * hour), N::None);
    // torna e ricade ogni pochi minuti: non si ripete prima di un'ora
    s.healthy ();
    QCOMPARE (s.failed (true, 20000 + 20 * hour + hour / 2), N::None);
    s.healthy ();
    QCOMPARE (s.failed (true, 20000 + 21 * hour), N::Problem);
    // un problema non consuma l'informazione, e viceversa
    s.healthy ();
    s.failed (false, 20001 + 21 * hour);
    QCOMPARE (s.failed (false, 20002 + 21 * hour), N::Info);
  }

  // il client vero contro i server finti: quali avvisi escono, e quando il servizio torna
  void sideServiceWithTheClient_data ()
  {
    QTest::addColumn<int> ("mode");
    QTest::addColumn<int> ("closeAfter");
    QTest::addColumn<int> ("infos");
    QTest::addColumn<int> ("problems");
    QTest::newRow ("mute") << int (Fake::Mute) << 0 << 1 << 0;
    QTest::newRow ("short drops") << int (Fake::Good) << kLongMinute << 0 << 0;
    QTest::newRow ("refused") << int (Fake::CloseNow) << 0 << 1 << 0;
    QTest::newRow ("banned") << int (Fake::Banned) << 0 << 0 << 0;
    QTest::newRow ("same callsign elsewhere") << int (Fake::KickAfterCall) << 0 << 0 << 1;
  }
  void sideServiceWithTheClient ()
  {
    QFETCH (int, mode);
    QFETCH (int, closeAfter);
    Fake f {Fake::Mode (mode)};
    f.closeAfterMs = closeAfter;
    ClusterClient c;
    c.setSettings (settingsFor (f, nullptr, QStringLiteral ("IZ0TST"), kLongMinute));
    nbm::SideService s;
    int infos = 0, problems = 0, fails = 0;
    bool down = false;
    connect (&c, &ClusterClient::problem, &c, [&] {
        if (c.isConnected ()) return;   // come in nbmSetupCluster: il blocco annunciato non conta due volte
        ++fails;
        down = true;
        auto const n = s.failed (c.nameClash (), fails);
        infos += n == nbm::SideService::Notice::Info;
        problems += n == nbm::SideService::Notice::Problem;
      });
    connect (&c, &ClusterClient::healthy, &c, [&] {s.healthy (); down = false;});
    c.connectToCluster ();
    int const enough = mode == Fake::Banned ? 1 : 3;   // dopo un blocco si aspetta la sua fine
    QTRY_VERIFY_WITH_TIMEOUT (fails >= enough, 30000);
    if (mode == Fake::Good) QTRY_VERIFY (!down);       // tornato da solo: riga Rete tolta
    c.disconnectFromCluster ();
    QVERIFY (!down);
    QTEST (infos, "infos");
    QTEST (problems, "problems");
  }

  // ---------- server finti ----------
  // accetta e tace: ogni volta si aspetta di piu'
  void muteServerWaitsLonger ()
  {
    Fake f {Fake::Mute};
    ClusterClient c;
    c.setSettings (settingsFor (f));
    QSignalSpy bad {&c, &ClusterClient::problem}, good {&c, &ClusterClient::healthy};
    c.connectToCluster ();
    QTRY_VERIFY_WITH_TIMEOUT (f.at.size () >= 4, 20000);
    c.disconnectFromCluster ();
    // muto 2 minuti + attesa 1, 2, 4
    QVERIFY2 (atLeast (f.at[1] - f.at[0], 3), qPrintable (QString::number (f.at[1] - f.at[0])));
    QVERIFY (f.at[2] - f.at[1] >= 4 * kMinute * 0.9);
    QVERIFY (f.at[3] - f.at[2] >= 6 * kMinute * 0.9);
    QCOMPARE (bad.count (), 3);
    QVERIFY (bad.first ().first ().toString ().startsWith ("not answering"));
    QCOMPARE (good.count (), 1);   // solo quello di disconnectFromCluster
  }

  // il caso DM4X: chiude lui, da muto, dopo un bel po'
  void muteServerThatClosesWaitsLonger ()
  {
    Fake f {Fake::Mute};
    f.closeAfterMs = kMinute;
    ClusterClient c;
    c.setSettings (settingsFor (f));
    QSignalSpy bad {&c, &ClusterClient::problem};
    c.connectToCluster ();
    QTRY_VERIFY_WITH_TIMEOUT (f.at.size () >= 4, 20000);
    c.disconnectFromCluster ();
    QVERIFY (f.at[2] - f.at[1] >= 3 * kMinute * 0.9);
    QVERIFY (f.at[3] - f.at[2] >= 5 * kMinute * 0.9);
    QVERIFY (bad.first ().first ().toString ().startsWith ("not answering"));
  }

  // manda l'invito e poi piu' niente: vale come muto, mai verde
  void muteAfterTheCallsign ()
  {
    Fake f {Fake::MuteAfterCall};
    ClusterClient c;
    c.setSettings (settingsFor (f));
    QSignalSpy bad {&c, &ClusterClient::problem}, good {&c, &ClusterClient::healthy};
    c.connectToCluster ();
    QTRY_VERIFY_WITH_TIMEOUT (f.at.size () >= 3, 20000);
    QCOMPARE (good.count (), 0);
    QVERIFY (bad.first ().first ().toString ().startsWith ("not answering"));
    QVERIFY (f.at[2] - f.at[1] >= 4 * kMinute * 0.9);
    c.disconnectFromCluster ();
  }

  // un server che manda gli spot senza chiedere il nominativo lavora
  void spotsWithoutLoginAreHealthy ()
  {
    Fake f {Fake::SpotsOnly};
    ClusterClient c;
    c.setSettings (settingsFor (f));
    QSignalSpy bad {&c, &ClusterClient::problem}, good {&c, &ClusterClient::healthy};
    c.connectToCluster ();
    QTRY_COMPARE_WITH_TIMEOUT (good.count (), 1, 20000);
    QTest::qWait (4 * kMinute);
    QCOMPARE (bad.count (), 0);
    c.disconnectFromCluster ();
  }

  void refusedAtOnce ()
  {
    Fake f {Fake::CloseNow};
    ClusterClient c;
    c.setSettings (settingsFor (f, nullptr, QStringLiteral ("IZ0TST"), kLongMinute));
    QSignalSpy bad {&c, &ClusterClient::problem};
    c.connectToCluster ();
    QTRY_COMPARE_WITH_TIMEOUT (bad.count (), 3, 20000);
    c.disconnectFromCluster ();
    QVERIFY (f.at[2] - f.at[1] >= 2 * kLongMinute * 0.9);
    for (auto const& b : bad) QVERIFY (b.first ().toString ().contains ("refuses the connection"));
  }

  // chiude a meta', dopo aver lavorato: si riparte sempre dall'attesa piu' corta e la riga torna verde da sola
  void droppedInTheMiddleStartsOver ()
  {
    Fake f {Fake::Good};
    f.closeAfterMs = kMinute;
    ClusterClient c;
    c.setSettings (settingsFor (f));
    QSignalSpy bad {&c, &ClusterClient::problem}, good {&c, &ClusterClient::healthy};
    c.connectToCluster ();
    QTRY_VERIFY_WITH_TIMEOUT (f.at.size () >= 5, 20000);
    QTRY_VERIFY (good.count () >= 5);
    QVERIFY (bad.count () >= 4);
    for (int i = 1; i < 5; ++i)
      QVERIFY2 (f.at[i] - f.at[i - 1] < 8 * kMinute, qPrintable (QString::number (f.at[i] - f.at[i - 1])));   // 1 + 1 minuti
    c.disconnectFromCluster ();
  }

  // il server saluta e butta fuori: l'attesa cresce lo stesso, e il consiglio parte dall'SSID che c'e'
  void kickedAdvisesNextSsid ()
  {
    Fake f {Fake::KickAfterCall};
    ClusterClient c;
    c.setSettings (settingsFor (f, nullptr, QStringLiteral ("IZ0TST-2"), kLongMinute));
    QSignalSpy bad {&c, &ClusterClient::problem};
    c.connectToCluster ();
    QTRY_COMPARE_WITH_TIMEOUT (bad.count (), 3, 20000);
    c.disconnectFromCluster ();
    QCOMPARE (bad[0].first ().toString (), QStringLiteral ("closed by the server"));
    QVERIFY (bad[1].first ().toString ().contains ("IZ0TST-3"));
    QVERIFY (!bad[1].first ().toString ().contains ("IZ0TST-2-2"));
    QVERIFY (f.at[2] - f.at[1] >= 2 * kLongMinute * 0.9);
  }

  // collegamento morto dal lato del PC: riga vuota dopo 10 minuti, chiusura dopo altri 2, nuovo tentativo
  void deadLinkIsClosed ()
  {
    Fake f {Fake::GoodThenDeaf};
    ClusterClient c;
    c.setSettings (settingsFor (f));
    QSignalSpy bad {&c, &ClusterClient::problem};
    c.connectToCluster ();
    QTRY_COMPARE_WITH_TIMEOUT (f.blanks, 1, 20000);
    QVERIFY (f.clock.elapsed () - f.at[0] >= 10 * kMinute * 0.9);
    QCOMPARE (bad.count (), 0);
    QTRY_COMPARE_WITH_TIMEOUT (bad.count (), 1, 20000);
    QVERIFY (bad.first ().first ().toString ().contains ("connection lost"));
    QTRY_VERIFY_WITH_TIMEOUT (f.at.size () >= 2, 20000);
    c.disconnectFromCluster ();
  }

  // server tranquillo ma vivo: risponde alla riga vuota e il collegamento resta
  void quietLinkStays ()
  {
    Fake f {Fake::Good};
    ClusterClient c;
    c.setSettings (settingsFor (f));
    QSignalSpy bad {&c, &ClusterClient::problem};
    c.connectToCluster ();
    QTRY_COMPARE_WITH_TIMEOUT (f.blanks, 2, 20000);
    QTest::qWait (3 * kMinute);
    QCOMPARE (bad.count (), 0);
    QCOMPARE (f.at.size (), 1);
    QVERIFY (c.isServing ());
    c.disconnectFromCluster ();
  }

  // principale muto: riserva; ogni 15 minuti si guarda il principale senza lasciare la riserva, mai in TX; quando
  // risponde si torna
  void backupAndBack ()
  {
    Fake main {Fake::Mute}, backup {Fake::Good};
    ClusterClient c;
    c.setSettings (settingsFor (main, &backup));
    bool tx = false;
    c.setBusy ([&tx] {return tx;});
    QSignalSpy inUse {&c, &ClusterClient::backupInUse}, good {&c, &ClusterClient::healthy};
    c.connectToCluster ();
    QTRY_COMPARE_WITH_TIMEOUT (inUse.count (), 1, 20000);
    QCOMPARE (main.at.size (), 2);
    QCOMPARE (c.currentServer (), backup.address ());
    QVERIFY (inUse.first ().first ().toString ().contains (backup.address ()));
    // principale ancora muto: lo si prova, la riserva non cade
    QTRY_COMPARE_WITH_TIMEOUT (main.at.size (), 3, 20000);
    QVERIFY (main.at[2] - main.at[1] >= 15 * kMinute * 0.9);
    QTest::qWait (3 * kMinute);
    QCOMPARE (c.currentServer (), backup.address ());
    QVERIFY (c.isServing ());
    QCOMPARE (backup.at.size (), 1);
    QCOMPARE (good.count (), 0);
    // in trasmissione niente
    tx = true;
    main.mode = Fake::Good;
    QTest::qWait (18 * kMinute);
    QCOMPARE (main.at.size (), 3);
    QVERIFY (c.isServing ());
    // TX finita: principale di nuovo buono
    tx = false;
    QTRY_COMPARE_WITH_TIMEOUT (good.count (), 1, 20000);
    QCOMPARE (c.currentServer (), main.address ());
    QCOMPARE (main.logins, 1);
    c.disconnectFromCluster ();
  }

  // principale che chiede il nominativo e poi tace: l'invito da solo non fa lasciare la riserva
  void mainMuteAfterCallKeepsBackup ()
  {
    Fake main {Fake::MuteAfterCall}, backup {Fake::Good};
    ClusterClient c;
    c.setSettings (settingsFor (main, &backup));
    QSignalSpy inUse {&c, &ClusterClient::backupInUse}, good {&c, &ClusterClient::healthy};
    c.connectToCluster ();
    QTRY_COMPARE_WITH_TIMEOUT (inUse.count (), 1, 20000);
    QTRY_COMPARE_WITH_TIMEOUT (main.logins, 3, 20000);      // la prova arriva fino al nominativo
    QTest::qWait (3 * kMinute);
    QVERIFY (c.isServing ());
    QCOMPARE (backup.at.size (), 1);
    main.mode = Fake::Good;
    QTRY_COMPARE_WITH_TIMEOUT (good.count (), 1, 20000);
    QCOMPARE (c.currentServer (), main.address ());
    c.disconnectFromCluster ();
  }

  // riserva che saluta e butta fuori: non la si richiama ogni minuto, si torna a provare il principale
  void backupThatKicksIsNotHammered ()
  {
    Fake main {Fake::CloseNow}, backup {Fake::KickAfterCall};
    ClusterClient c;
    c.setSettings (settingsFor (main, &backup, QStringLiteral ("IZ0TST"), kLongMinute));
    c.connectToCluster ();
    QTRY_COMPARE_WITH_TIMEOUT (main.at.size (), 3, 20000);
    QCOMPARE (backup.at.size (), 1);
    QVERIFY (atLeast (main.at[2] - main.at[1], 2, kLongMinute));
    c.disconnectFromCluster ();
  }

  // riserva scritta male: vale come nessuna riserva
  void malformedBackupIsIgnored ()
  {
    Fake main {Fake::CloseNow};
    ClusterClient c;
    auto s = settingsFor (main);
    s.useBackup = true;
    s.backup = QStringLiteral ("127.0.0.1:abc");
    c.setSettings (s);
    c.connectToCluster ();
    QTRY_VERIFY_WITH_TIMEOUT (main.at.size () >= 4, 20000);
    c.disconnectFromCluster ();
  }

  // principale che blocca per 900 s: subito la riserva, senza aspettare la fine del blocco
  void bannedMainGoesToBackup ()
  {
    Fake main {Fake::Banned}, backup {Fake::Good};
    ClusterClient c;
    c.setSettings (settingsFor (main, &backup, QStringLiteral ("IZ0TST"), kLongMinute));
    QSignalSpy inUse {&c, &ClusterClient::backupInUse};
    c.connectToCluster ();
    QTRY_COMPARE_WITH_TIMEOUT (inUse.count (), 1, 20000);
    QCOMPARE (main.at.size (), 1);
    c.disconnectFromCluster ();
  }

  // la password salvata e' del principale: alla riserva di serie non va, a quella scelta dall'operatore si'
  void passwordOnlyWhereItBelongs ()
  {
    for (bool const chosen : {false, true})
      {
        Fake main {Fake::CloseNow}, backup {Fake::AskPassword};
        ClusterClient c;
        auto s = settingsFor (main, &backup);
        s.password = QStringLiteral ("salvataprova");
        s.backupGetsPassword = chosen;
        c.setSettings (s);
        c.connectToCluster ();
        c.sendCommand (QStringLiteral ("set/password altraprova"));   // in coda, per il principale
        QTRY_COMPARE_WITH_TIMEOUT (backup.logins, 1, 20000);
        if (chosen) QTRY_VERIFY (backup.got.contains ("salvataprova"));
        else QTest::qWait (100);
        QCOMPARE (backup.got.contains ("salvataprova"), chosen);
        QVERIFY (!backup.got.contains ("altraprova"));
        c.disconnectFromCluster ();
      }
  }

  // nessun tentativo mentre si trasmette
  void noRetryWhileTransmitting ()
  {
    Fake f {Fake::CloseNow};
    ClusterClient c;
    c.setSettings (settingsFor (f));
    bool tx = false;
    c.setBusy ([&tx] {return tx;});
    QSignalSpy bad {&c, &ClusterClient::problem};
    c.connectToCluster ();
    QTRY_COMPARE_WITH_TIMEOUT (bad.count (), 1, 20000);
    tx = true;
    QTest::qWait (4 * kMinute);
    QCOMPARE (f.at.size (), 1);
    tx = false;
    QTRY_COMPARE_WITH_TIMEOUT (f.at.size (), 2, 20000);
    c.disconnectFromCluster ();
  }

  // «Riconnetti» su un collegamento aperto: non e' un tentativo fallito
  void reconnectByHandIsNotAFailure ()
  {
    Fake f {Fake::Mute};
    ClusterClient c;
    c.setSettings (settingsFor (f));
    QSignalSpy bad {&c, &ClusterClient::problem};
    c.connectToCluster ();
    QTRY_VERIFY (c.isConnected ());
    QVERIFY (!c.isServing ());
    f.mode = Fake::Good;
    c.reconnect ();
    QTRY_VERIFY (c.isServing ());
    c.reconnect ();                 // il server risponde: non si tocca
    QTest::qWait (2 * kMinute);
    QCOMPARE (bad.count (), 0);
    QCOMPARE (f.at.size (), 2);
    c.disconnectFromCluster ();
  }
};

QTEST_GUILESS_MAIN (TestNbmClusterRetry)
#include "test_nbm_cluster_retry.moc"
