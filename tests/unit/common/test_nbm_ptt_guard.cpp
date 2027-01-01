// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (1/1/2027, voce 926, IC8TEM: «Sì, nella 1.19»): guardiano del PTT (Transceiver/ptt-guard/nbm-ptt-guard.cpp).
// La prova rilancia se' stessa come finto NBMODES («--padre»): apre con la fabbrica vera una radio FINTA su 127.0.0.1, va in TX e
// viene ucciso. Nessuna porta COM, nessuna radio vera, nessuna finestra.
#include <QtTest>

#include <cstdio>
#include <memory>

#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QWebSocket>
#include <QWebSocketServer>

#include <boost/log/core.hpp>

#include "Transceiver/HRDMessage.hpp"
#include "Transceiver/NbmPttGuard.hpp"
#include "Transceiver/TransceiverBase.hpp"
#include "Transceiver/TransceiverFactory.hpp"
#include "widgets/NbmCrashReport.hpp"

#include <windows.h>
#include <tlhelp32.h>

// Simboli che TCITransceiver.cpp prende dal programma: qui bastano finti, come nelle prove in tests/unit/tci
int volatile itone[250] {};
int volatile icw[250] {};
float gran () { return 0.f; }

namespace guard = nbm::pttguard;

namespace
{
  void say (char const * text)
  {
    std::printf ("%s\n", text);
    std::fflush (stdout);
  }

  // finto NBMODES: --padre <radio> <indirizzo> <cosa fa> <guardiano> <registro>
  int parent (QCoreApplication& app, QStringList const& args)
  {
    boost::log::core::get ()->set_logging_enabled (false);
    QStandardPaths::setTestModeEnabled (true);
    QDir {}.mkpath (QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation));   // ci scrive HRD
    auto keeper = guard::makeKeeper (args[5], args[6]);
    guard::keeper () = keeper.get ();
    TransceiverFactory factory;
    TransceiverFactory::ParameterPack p {};
    p.rig_name = args[2];
    if (args[2].startsWith ("TCI")) p.tci_port = args[3];
    else p.network_port = args[3];
    p.ptt_type = TransceiverFactory::PTT_method_CAT;
    p.split_mode = TransceiverFactory::split_mode_none;
    auto const what = args[4];
    if (what.endsWith ("vox")) p.ptt_type = TransceiverFactory::PTT_method_VOX;
    auto rig = factory.create (p, nullptr);
    QString failure;
    QObject::connect (rig.get (), &Transceiver::failure, [&] (QString const& reason) {
      failure = reason;
      say (("GUASTO " + reason).toLocal8Bit ().constData ());
    });
    rig->start (1);
    if (!failure.isEmpty ()) return 5;
    Transceiver::TransceiverState state;
    state.online (true);
    auto const ptt = [&] (bool on) {
      state.ptt (on);
      static unsigned n = 1;
      rig->set (state, ++n);
    };
    if (what != "mai" && what != "vox") ptt (true);
    if (what == "rx") ptt (false);
    if (!failure.isEmpty ()) return 5;
    if (what == "chiudi")            // chiusura normale: radio fermata, poi via il guardiano
      {
        say ("PRONTO");
        std::getchar ();
        rig->stop ();
        guard::keeper () = nullptr;
        keeper.reset ();
        return 0;
      }
    if (what == "chiudi-acceso")     // chiusura normale col PTT-off mai riuscito: comunque chiusura normale
      {
        say ("PRONTO");
        std::getchar ();
        keeper.reset ();
        TerminateProcess (GetCurrentProcess (), 0);
      }
    if (what.startsWith ("crash"))
      {
        // al posto di Windows, dopo il gestore di NBMODES: dice se la finestra di errore sarebbe comparsa, senza farla comparire
        SetErrorMode (0);
        SetUnhandledExceptionFilter ([] (EXCEPTION_POINTERS *) -> LONG {
          TerminateProcess (GetCurrentProcess (), GetErrorMode () & SEM_NOGPFAULTERRORBOX ? 42 : 43);
          return EXCEPTION_EXECUTE_HANDLER;
        });
        nbm::crash::install (QFileInfo {args[6]}.absolutePath (), "prova");
        if (what == "crash-rx") ptt (false);
        say ("PRONTO");
        std::getchar ();
        *static_cast<int volatile *> (nullptr) = 1;
      }
    say ("PRONTO");
    return app.exec ();
  }

  // il guardiano avviato da questo processo
  HANDLE guard_of (qint64 parent_pid, bool kill = false)
  {
    HANDLE result {nullptr};
    auto const all = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W e;
    e.dwSize = sizeof e;
    for (BOOL ok = Process32FirstW (all, &e); ok; ok = Process32NextW (all, &e))
      if (e.th32ParentProcessID == DWORD (parent_pid) && !_wcsicmp (e.szExeFile, L"nbm-ptt-guard.exe"))
        result = OpenProcess (SYNCHRONIZE | PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | (kill ? PROCESS_TERMINATE : 0), FALSE, e.th32ProcessID);
    CloseHandle (all);
    return result;
  }

  // --- programmi della radio finti ---
  struct FakeRadio
  {
    virtual ~FakeRadio () {}
    virtual QString address () const = 0;
    virtual bool ptt () = 0;
    int connections {0};
    int offs {0};
    int ons {0};
  };

  // HRD v5 (cornici binarie) e v4 (testo con a capo), DX Lab Commander
  class FakeProgram final : public QObject, public FakeRadio
  {
  public:
    enum class Kind {hrd5, hrd4, commander};
    explicit FakeProgram (Kind kind) : kind_ {kind}
    {
      server_.listen (QHostAddress::LocalHost);
      connect (&server_, &QTcpServer::newConnection, this, [this] {
        while (auto const s = server_.nextPendingConnection ())
          {
            ++connections;
            auto const input = std::make_shared<QByteArray> ();
            connect (s, &QTcpSocket::readyRead, this, [this, s, input] {*input += s->readAll (); serve (s, *input);});
            connect (s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
          }
      });
    }
    QString address () const override {return QStringLiteral ("127.0.0.1:%1").arg (server_.serverPort ());}
    bool ptt () override {return ptt_;}

  private:
    void key (bool on) {ptt_ = on; ++(on ? ons : offs);}

    void serve (QTcpSocket * s, QByteArray& in)
    {
      if (Kind::commander == kind_)
        {
          static QRegularExpression const command {"^<command:\\d+>(\\w+)<parameters:(\\d+)>"};
          for (;;)
            {
              auto const m = command.match (QString::fromLatin1 (in));
              if (!m.hasMatch () || in.size () < m.capturedLength () + m.captured (2).toInt ()) return;
              in.remove (0, m.capturedLength () + m.captured (2).toInt ());
              auto const verb = m.captured (1);
              if (verb == "CmdTX") key (true);
              else if (verb == "CmdRX") key (false);
              else if (verb == "CmdSendTx") s->write (ptt_ ? "<CmdTX:2>ON" : "<CmdTX:3>OFF");
              else if (verb == "CmdGetFreq") s->write ("<CmdFreq:1>0");
              else if (verb == "CmdSendSplit") s->write ("<CmdSplit:3>OFF");
              else if (verb == "CmdSendMode") s->write ("<CmdMode:3>USB");
            }
        }
      if (Kind::hrd4 == kind_)
        {
          if (in.contains ('\0')) {s->abort (); return;}     // non capisce la v5
          for (int end; (end = in.indexOf ('\r')) >= 0; in.remove (0, end + 1))
            s->write (answer (QString::fromLatin1 (in.left (end))).toLatin1 () + '\r');
          return;
        }
      for (;;)
        {
          auto const m = HRDMessage::parse (in);
          if (!m.valid || !m.complete) return;
          in.remove (0, m.required_size);
          s->write (HRDMessage::make (answer (m.payload)));
        }
    }

    QString answer (QString c)
    {
      bool const addressed = c.startsWith ("[7] ");
      if (addressed) c = c.mid (4);
      if (c == "get context") return "OK";
      if (c == "get radios") return "7:FINTA";
      if (c == "get radio") return "FINTA";
      if (c == "get vfo-count") return "1";
      if (c == "get buttons") return "TX";
      if (c == "get dropdowns") return "Mode";
      if (c == "get dropdown-list {Mode}") return "LSB,USB";
      if (c == "get dropdown-text {Mode}") return "Mode: USB";
      if (c == "get frequency") return "14074000";
      if (c.startsWith ("get frequencies")) return "14074000-14074000";
      if (c.startsWith ("get button-select")) return ptt_ ? "1" : "0";
      if (addressed && c == "set button-select TX 1") key (true);
      if (addressed && c == "set button-select TX 0") key (false);
      return "OK";
    }

    Kind kind_;
    QTcpServer server_;
    bool ptt_ {false};
  };

  class FakeTci final : public QObject, public FakeRadio
  {
  public:
    // releases: il server toglie la TX da se' quando il client cade
    explicit FakeTci (bool releases = false) : server_ {"finta", QWebSocketServer::NonSecureMode}
    {
      server_.listen (QHostAddress::LocalHost);
      connect (&server_, &QWebSocketServer::newConnection, this, [this, releases] {
        while (auto const s = server_.nextPendingConnection ())
          {
            ++connections;
            clients_ << s;
            connect (s, &QWebSocket::textMessageReceived, this, [this] (QString const& text) {
              for (auto const& c : text.split (';', Qt::SkipEmptyParts)) command (c);
            });
            connect (s, &QWebSocket::disconnected, this, [this, s, releases] {
              clients_.removeAll (s);
              s->deleteLater ();
              if (releases) ptt_ = false;
            });
            for (auto const& line : {QStringLiteral ("protocol:Thetis,1.6"), QStringLiteral ("device:FINTA"), QStringLiteral ("trx_count:2")
                   , QStringLiteral ("vfo:0,0,14074000"), QStringLiteral ("vfo:0,1,14074000"), QStringLiteral ("modulation:0,digu")
                   , QStringLiteral ("split_enable:0,false"), QStringLiteral ("trx:1,false"), state (), QStringLiteral ("start"), QStringLiteral ("ready")})
              s->sendTextMessage (line + ';');
          }
      });
    }
    // distruggendo server_ cadono i collegamenti aperti: «disconnected» arrivava con clients_ gia' distrutta (1/1)
    ~FakeTci () {for (auto const s : clients_) s->disconnect (this);}
    QString address () const override {return QStringLiteral ("127.0.0.1:%1").arg (server_.serverPort ());}
    bool ptt () override {return ptt_;}

  private:
    QString state () const {return QStringLiteral ("trx:0,") + (ptt_ ? "true" : "false");}
    void command (QString const& c)
    {
      auto reply = c;
      if (c.startsWith ("trx:0,"))
        {
          ptt_ = c.startsWith ("trx:0,true");
          ++(ptt_ ? ons : offs);
          reply = state ();
        }
      for (auto const s : clients_) s->sendTextMessage (reply + ';');
    }
    QWebSocketServer server_;
    QList<QWebSocket *> clients_;
    bool ptt_ {false};
  };

  // rigctld vero con la radio finta di Hamlib (modello 1)
  class FakeRigctld final : public FakeRadio
  {
  public:
    FakeRigctld ()
    {
      QTcpServer probe;
      probe.listen (QHostAddress::LocalHost);
      port_ = probe.serverPort ();
      probe.close ();
      process_.start (QStringLiteral (NBM_RIGCTLD_EXE), {"-m", "1", "-T", "127.0.0.1", "-t", QString::number (port_)});
      process_.waitForStarted ();
      for (int i = 0; i < 50 && ask ("t\n").isEmpty (); ++i) QThread::msleep (100);
    }
    ~FakeRigctld () {stop ();}
    void stop () {process_.kill (); process_.waitForFinished ();}
    QString address () const override {return QStringLiteral ("127.0.0.1:%1").arg (port_);}
    bool ptt () override {return ask ("t\n").startsWith ('1');}

  private:
    QByteArray ask (char const * command)
    {
      QTcpSocket s;
      s.connectToHost (QHostAddress::LocalHost, port_);
      if (!s.waitForConnected (500)) return {};
      s.write (command);
      s.waitForReadyRead (1000);
      return s.readAll ();
    }
    quint16 port_;
    QProcess process_;
  };

  // radio di TransceiverBase, per l'ordine fra guardiano e PTT
  QStringList story;
  struct Recorder final : guard::Keeper
  {
    unsigned opening (char const * radio) override {story << QStringLiteral ("apro ") + radio; return 1;}
    void opened (bool covered) override {story << (covered ? "coperta" : "scoperta");}
    void closed (unsigned) override {story << "chiusa";}
    void keying (guard::Plan const& plan) override {story << QStringLiteral ("armo ") + plan.radio;}
    void released () override {story << "disarmo";}
  };
  struct PlainRig final : TransceiverBase
  {
    PlainRig (logger_type * l) : TransceiverBase {l, nullptr} {}
    int do_start () override {return 0;}
    void do_stop () override {}
    void do_frequency (Frequency, MODE, bool) override {}
    void do_tx_frequency (Frequency, MODE, bool) override {}
    void do_mode (MODE) override {}
    void do_ptt (bool on) override
    {
      story << (on ? "PTT acceso" : "PTT spento");
      if (on ? fail_on : fail_off) throw error {"finto guasto"};
      if (on || !ignore_off) update_PTT (on);
    }
    bool ptt_guard_plan (guard::Plan& plan) const override
    {
      plan.route = guard::Route::tcp;
      return true;
    }
    bool ptt_off_delivered () const override {return delivered;}
    bool fail_on {false}, fail_off {false}, ignore_off {false}, delivered {true};
  };
}

class TestNbmPttGuard final : public QObject
{
  Q_OBJECT

private slots:
  void keys ();
  void order ();
  void killed_in_tx_data ();
  void killed_in_tx ();
  void crash_data ();
  void crash ();
  void guard_killed_every_time ();
  void not_in_tx_data ();
  void not_in_tx ();
  void server_already_released ();
  void uncovered_ptt_has_no_guard_data ();
  void uncovered_ptt_has_no_guard ();
  void rigctld_keys_even_with_vox ();
  void other_instance_has_the_radio ();
  void new_instance_waits ();
  void radio_program_gone ();
  void busy_port ();
  void killed_while_guard_starts ();
  void footprint ();

private:
  std::unique_ptr<FakeRadio> radio (QString const& kind);
  struct Parent
  {
    std::unique_ptr<QProcess> process;
    HANDLE guard {nullptr};
    ~Parent ()
    {
      if (process && process->state () != QProcess::NotRunning) {process->kill (); process->waitForFinished ();}
      if (guard) CloseHandle (guard);
    }
  };
  void launch (Parent&, QString const& rig, QString const& address, QString const& what);
  bool ready (Parent&);
  static bool ended (HANDLE, int ms);
  QString log () const
  {
    QFile f {log_};
    return f.open (QIODevice::ReadOnly) ? QString::fromLatin1 (f.readAll ()) : QString {};
  }
  void fresh_log () {log_ = folder_.filePath (QStringLiteral ("registro-%1.log").arg (++count_));}
  static QString rig_name (QString const& kind);

  QTemporaryDir folder_;
  QString log_;
  int count_ {0};
};

QString TestNbmPttGuard::rig_name (QString const& kind)
{
  if (kind.startsWith ("hrd")) return "Ham Radio Deluxe";
  if (kind == "commander") return "DX Lab Suite Commander";
  if (kind == "tci") return "TCI-client1";
  return "Hamlib NET rigctl";
}

std::unique_ptr<FakeRadio> TestNbmPttGuard::radio (QString const& kind)
{
  if (kind == "tci") return std::make_unique<FakeTci> ();
  if (kind == "hrd5") return std::make_unique<FakeProgram> (FakeProgram::Kind::hrd5);
  if (kind == "hrd4") return std::make_unique<FakeProgram> (FakeProgram::Kind::hrd4);
  if (kind == "commander") return std::make_unique<FakeProgram> (FakeProgram::Kind::commander);
  return std::make_unique<FakeRigctld> ();
}

void TestNbmPttGuard::launch (Parent& p, QString const& rig, QString const& address, QString const& what)
{
  p.process = std::make_unique<QProcess> ();
  p.process->start (QCoreApplication::applicationFilePath (),
                    {"--padre", rig, address, what, QStringLiteral (NBM_PTT_GUARD_EXE), log_});
}

bool TestNbmPttGuard::ready (Parent& p)
{
  QByteArray out;
  bool const ok = QTest::qWaitFor ([&] {
    out += p.process->readAllStandardOutput ();
    return out.contains ("PRONTO") || p.process->state () == QProcess::NotRunning;
  }, 20000) && out.contains ("PRONTO");
  if (!ok) qWarning () << "finto NBMODES:" << out << p.process->readAllStandardError ();
  p.guard = guard_of (p.process->processId ());
  return ok;
}

bool TestNbmPttGuard::ended (HANDLE process, int ms)
{
  return process && QTest::qWaitFor ([process] {return WAIT_OBJECT_0 == WaitForSingleObject (process, 0);}, ms);
}

void TestNbmPttGuard::keys ()
{
  auto const net = [] (char const * address) {return guard::radioKey ("Hamlib NET rigctl", false, {}, false, {}, true, address);};
  QCOMPARE (net ("127.0.0.1:4532"), net (" LOCALHOST:4532"));
  QCOMPARE (net (":4532"), net ("localhost:4532"));
  QVERIFY (net ("127.0.0.1:4532") != net ("127.0.0.1:4533"));
  QVERIFY (!net ("").isEmpty ());
  QCOMPARE (guard::radioKey ("x", false, {}, true, "COM4", false, {}), QStringLiteral ("cat-com4"));
  QVERIFY (guard::radioKey ("None", false, {}, false, {}, false, {}).isEmpty ());
}

// armato prima dell'accensione, disarmato solo dopo uno spegnimento riuscito
void TestNbmPttGuard::order ()
{
  Recorder recorder;
  guard::keeper () = &recorder;
  Transceiver::logger_type logger;
  Transceiver::TransceiverState on, off;
  on.online (true);
  on.ptt (true);
  off.online (true);
  {
    PlainRig rig {&logger};
    rig.guard_key ("finta");
    story.clear ();
    rig.start (1);
    rig.set (on, 2);
    rig.set (off, 3);
    QCOMPARE (story, (QStringList {"apro finta", "coperta", "armo finta", "PTT acceso", "PTT spento", "disarmo"}));
    story.clear ();
    rig.set (on, 4);
    rig.fail_off = true;
    rig.set (off, 5);              // errore: la radio puo' essere ancora in TX
    QVERIFY (story.contains ("armo finta") && story.contains ("PTT spento"));
    QVERIFY (!story.contains ("disarmo"));
  }
  {
    PlainRig rig {&logger};
    rig.guard_key ("finta");
    rig.start (1);
    rig.set (on, 2);
    story.clear ();
    rig.delivered = false;         // collegamento caduto: lo spento non e' arrivato
    rig.set (off, 3);
    QCOMPARE (story, QStringList {"PTT spento"});
  }
  {
    PlainRig rig {&logger};
    rig.guard_key ("finta");
    rig.start (1);
    rig.fail_on = true;
    story.clear ();
    rig.set (on, 2);               // accensione fallita, poi la chiusura manda lo spento e disarma
    QCOMPARE (story, (QStringList {"armo finta", "PTT acceso", "PTT spento", "disarmo", "chiusa"}));
  }
  {
    PlainRig rig {&logger};        // radio avvolta o senza chiave: niente guardiano
    story.clear ();
    rig.start (1);
    rig.set (on, 2);
    rig.set (off, 3);
    QCOMPARE (story, (QStringList {"disarmo", "scoperta", "PTT acceso", "PTT spento"}));
  }
  {
    PlainRig rig {&logger};        // riaperta dopo uno spento non riuscito: si rimanda e si disarma
    rig.guard_key ("finta");
    guard::armed () = true;
    story.clear ();
    rig.start (1);
    guard::armed () = false;
    QCOMPARE (story, (QStringList {"apro finta", "PTT spento", "disarmo", "coperta"}));
  }
  guard::keeper () = nullptr;
}

void TestNbmPttGuard::killed_in_tx_data ()
{
  QTest::addColumn<QString> ("kind");
  for (auto const kind : {"rigctld", "tci", "hrd5", "hrd4", "commander"}) QTest::newRow (kind) << QString {kind};
}

void TestNbmPttGuard::killed_in_tx ()
{
  QFETCH (QString, kind);
  fresh_log ();
  auto const r = radio (kind);
  Parent p;
  launch (p, rig_name (kind), r->address (), "tx");
  QVERIFY (ready (p));
  QVERIFY (r->ptt ());
  QVERIFY (p.guard);
  int const ons = r->ons;
  p.process->kill ();
  QVERIFY (ended (p.guard, 16000));
  QVERIFY2 (!r->ptt (), qPrintable (log ()));
  QCOMPARE (r->ons, ons);          // il guardiano non accende mai
  QVERIFY2 (log ().contains ("fatto"), qPrintable (log ()));
}

void TestNbmPttGuard::crash_data ()
{
  QTest::addColumn<QString> ("what");
  QTest::addColumn<int> ("code");
  QTest::newRow ("in TX: nessuna finestra, il guardiano spegne") << "crash-tx" << 42;
  QTest::newRow ("in RX: la finestra di Windows resta") << "crash-rx" << 43;
}

// accesso vietato vero, col gestore dei crash di NBMODES
void TestNbmPttGuard::crash ()
{
  QFETCH (QString, what);
  QFETCH (int, code);
  fresh_log ();
  FakeTci r;
  Parent p;
  launch (p, rig_name ("tci"), r.address (), what);
  QVERIFY (ready (p));
  QVERIFY (p.guard);
  int const offs = r.offs;
  p.process->write ("\n");
  QVERIFY (ended (p.guard, 40000));
  QTRY_COMPARE (p.process->state (), QProcess::NotRunning);
  QCOMPARE (p.process->exitCode (), code);
  QVERIFY2 (!r.ptt (), qPrintable (log ()));
  QCOMPARE (r.offs, offs + (42 == code ? 1 : 0));
}

// antivirus che chiude il guardiano appena parte: dopo tre volte NBMODES non lo riavvia piu'
void TestNbmPttGuard::guard_killed_every_time ()
{
  fresh_log ();
  auto const keeper = guard::makeKeeper (NBM_PTT_GUARD_EXE, log_);
  guard::Plan plan {};
  guard::put (plan.radio, sizeof plan.radio, "prova", 5);
  for (int i = 0; i < 3; ++i)
    {
      keeper->keying (plan);
      QVERIFY (guard::armed ());
      auto const h = guard_of (QCoreApplication::applicationPid (), true);
      QVERIFY (h);
      TerminateProcess (h, 1);
      WaitForSingleObject (h, 5000);
      CloseHandle (h);
    }
  keeper->keying (plan);
  QVERIFY (!guard::armed ());
  QVERIFY (!guard_of (QCoreApplication::applicationPid ()));
}

void TestNbmPttGuard::not_in_tx_data ()
{
  QTest::addColumn<QString> ("kind");
  QTest::addColumn<QString> ("what");
  QTest::addColumn<bool> ("kill");
  QTest::newRow ("ucciso in RX dopo una TX") << "tci" << "rx" << true;
  QTest::newRow ("ucciso senza TX") << "tci" << "mai" << true;
  QTest::newRow ("chiusura normale") << "tci" << "chiudi" << false;
  QTest::newRow ("chiusura normale, spento mai riuscito") << "commander" << "chiudi-acceso" << false;
}

void TestNbmPttGuard::not_in_tx ()
{
  QFETCH (QString, kind);
  QFETCH (QString, what);
  QFETCH (bool, kill);
  fresh_log ();
  auto const r = radio (kind);
  Parent p;
  launch (p, rig_name (kind), r->address (), what);
  QVERIFY (ready (p));
  QVERIFY (p.guard);
  QVERIFY (!ended (p.guard, 300));    // aspetta NBMODES
  if (kill) p.process->kill ();
  else p.process->write ("\n");
  QVERIFY (ended (p.guard, 5000));
  QTest::qWait (300);
  QCOMPARE (r->connections, 1);       // il guardiano non si e' mai collegato
  QVERIFY2 (log ().isEmpty (), qPrintable (log ()));
}

// il server TCI ha gia' tolto la TX da se': niente comandi, potrebbero fermare un altro programma
void TestNbmPttGuard::server_already_released ()
{
  fresh_log ();
  FakeTci r {true};
  Parent p;
  launch (p, rig_name ("tci"), r.address (), "tx");
  QVERIFY (ready (p));
  QVERIFY (r.ptt ());
  int const offs = r.offs;
  p.process->kill ();
  QVERIFY (ended (p.guard, 16000));
  QVERIFY (!r.ptt ());
  QCOMPARE (r.offs, offs);
  QVERIFY2 (log ().contains ("gia' in ricezione"), qPrintable (log ()));
}

void TestNbmPttGuard::uncovered_ptt_has_no_guard_data ()
{
  QTest::addColumn<QString> ("kind");
  for (auto const kind : {"tci", "hrd5", "commander"}) QTest::newRow (kind) << QString {kind};
}

void TestNbmPttGuard::uncovered_ptt_has_no_guard ()
{
  QFETCH (QString, kind);
  fresh_log ();
  auto const r = radio (kind);
  Parent p;
  launch (p, rig_name (kind), r->address (), "vox");
  QVERIFY (ready (p));
  QVERIFY (!p.guard);
}

// Con rigctld il tipo di PTT lo decide il server (Hamlib, netrigctl.c): anche col VOX scelto in NBMODES il PTT parte via CAT,
// quindi il guardiano serve
void TestNbmPttGuard::rigctld_keys_even_with_vox ()
{
  fresh_log ();
  FakeRigctld r;
  Parent p;
  launch (p, rig_name ("rigctld"), r.address (), "tx-vox");
  QVERIFY (ready (p));
  QVERIFY (r.ptt ());
  QVERIFY (p.guard);
  p.process->kill ();
  QVERIFY (ended (p.guard, 16000));
  QVERIFY2 (!r.ptt (), qPrintable (log ()));
}

void TestNbmPttGuard::other_instance_has_the_radio ()
{
  fresh_log ();
  FakeRigctld r;
  Parent a, b;
  launch (a, rig_name ("rigctld"), r.address (), "tx");
  QVERIFY (ready (a));
  launch (b, rig_name ("rigctld"), r.address (), "mai");
  QVERIFY (ready (b));
  a.process->kill ();
  QVERIFY (ended (a.guard, 16000));
  QVERIFY2 (log ().contains ("un'altra copia"), qPrintable (log ()));
  QVERIFY (!log ().contains ("fatto"));
  QVERIFY (r.ptt ());
  QCOMPARE (b.process->state (), QProcess::Running);
}

// un guardiano al lavoro su questa radio: la copia nuova aspetta che finisca prima di aprirla
void TestNbmPttGuard::new_instance_waits ()
{
  fresh_log ();
  FakeTci r;
  auto const key = guard::radioKey (rig_name ("tci"), true, r.address (), false, {}, false, {});
  auto const name = QString::fromWCharArray (guard::kActingPrefix) + key;
  auto const turn = CreateMutexW (nullptr, TRUE, reinterpret_cast<wchar_t const *> (name.utf16 ()));
  QVERIFY (turn);
  Parent p;
  launch (p, rig_name ("tci"), r.address (), "mai");
  QTest::qWait (2500);
  QCOMPARE (r.connections, 0);
  ReleaseMutex (turn);
  CloseHandle (turn);
  QVERIFY (ready (p));
  QCOMPARE (r.connections, 1);
}

// programma della radio chiuso insieme a NBMODES: il guardiano ci prova, lo scrive e finisce
void TestNbmPttGuard::radio_program_gone ()
{
  fresh_log ();
  FakeRigctld r;
  Parent p;
  launch (p, rig_name ("rigctld"), r.address (), "tx");
  QVERIFY (ready (p));
  r.stop ();
  p.process->kill ();
  QVERIFY (ended (p.guard, guard::kActionLimitMs + 3000));
  QVERIFY2 (log ().contains ("NON riuscito") || log ().contains ("tempo scaduto"), qPrintable (log ()));
}

// porta della radio tenuta da un altro programma. Al posto di una COM una pipe con un solo posto, gia' preso
void TestNbmPttGuard::busy_port ()
{
  fresh_log ();
  auto const pipe_name = QStringLiteral ("pipe\\nbm926-%1").arg (QCoreApplication::applicationPid ());
  auto const path = QStringLiteral ("\\\\.\\") + pipe_name;
  auto const wide = reinterpret_cast<wchar_t const *> (path.utf16 ());
  auto const pipe = CreateNamedPipeW (wide, PIPE_ACCESS_DUPLEX, PIPE_TYPE_BYTE, 1, 256, 256, 0, nullptr);
  QVERIFY (INVALID_HANDLE_VALUE != pipe);
  auto const holder = CreateFileW (wide, GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  QVERIFY (INVALID_HANDLE_VALUE != holder);
  Parent p;
  p.process = std::make_unique<QProcess> ();
  p.process->start (QCoreApplication::applicationFilePath (), {"--piano", pipe_name, QStringLiteral (NBM_PTT_GUARD_EXE), log_});
  QVERIFY (ready (p));
  p.process->kill ();
  QVERIFY (ended (p.guard, 12000));
  QVERIFY2 (log ().contains ("non si apre") && log ().contains ("NON riuscito"), qPrintable (log ()));
  CloseHandle (holder);
  CloseHandle (pipe);
}

// NBMODES sparisce nell'istante dopo l'avvio del guardiano, che non ha ancora aperto niente: deve accorgersene lo stesso
void TestNbmPttGuard::killed_while_guard_starts ()
{
  for (int i = 0; i < 3; ++i)
    {
      fresh_log ();
      QCOMPARE (QProcess::execute (QCoreApplication::applicationFilePath (),
                                   {"--piano", "nbm926-che-non-esiste", QStringLiteral (NBM_PTT_GUARD_EXE), log_, "subito"}), 9);
      QVERIFY2 (QTest::qWaitFor ([this] {return log ().contains ("NON riuscito");}, 12000), qPrintable (log ()));
      QVERIFY2 (log ().contains ("non si apre"), qPrintable (log ()));
    }
}

// PC vecchi: in attesa non usa CPU e tiene poca memoria
void TestNbmPttGuard::footprint ()
{
  fresh_log ();
  FakeTci r;
  Parent p;
  launch (p, rig_name ("tci"), r.address (), "mai");
  QVERIFY (ready (p));
  QVERIFY (p.guard);
  QTest::qWait (500);
  auto const cpu = [&] {
    FILETIME c, e, k, u;
    GetProcessTimes (p.guard, &c, &e, &k, &u);
    return (quint64 (k.dwHighDateTime) << 32 | k.dwLowDateTime) + (quint64 (u.dwHighDateTime) << 32 | u.dwLowDateTime);
  };
  auto const before = cpu ();
  QTest::qWait (2000);
  QCOMPARE (cpu (), before);
  struct {DWORD cb, faults; SIZE_T peak, working, a, b, c, d, pagefile, peakPagefile;} m {};
  m.cb = sizeof m;
  using Query = BOOL (WINAPI *) (HANDLE, void *, DWORD);
  auto const query = reinterpret_cast<Query> (reinterpret_cast<void *> (GetProcAddress (GetModuleHandleW (L"kernel32.dll"), "K32GetProcessMemoryInfo")));
  QVERIFY (query && query (p.guard, &m, sizeof m));
  qInfo ("guardiano in attesa: memoria privata %u KB, in RAM %u KB", unsigned (m.pagefile / 1024), unsigned (m.working / 1024));
  QVERIFY (m.pagefile < 4u * 1024 * 1024);
}

int main (int argc, char * argv[])
{
  QCoreApplication app {argc, argv};
  auto const args = app.arguments ();
  if (args.size () == 7 && args[1] == "--padre") return parent (app, args);
  if (args.size () >= 5 && args[1] == "--piano")   // finto NBMODES in TX su una porta seriale
    {
      boost::log::core::get ()->set_logging_enabled (false);
      auto const keeper = guard::makeKeeper (args[3], args[4]);
      guard::Plan plan {};
      plan.route = guard::Route::serial;
      auto const port = args[2].toLatin1 ();
      guard::put (plan.port, sizeof plan.port, port.constData (), port.size ());
      guard::put (plan.radio, sizeof plan.radio, "prova-porta", 11);
      guard::addStep (plan, "RX;", 3, nullptr, 0, 200, false);
      keeper->keying (plan);
      if (args.size () > 5) TerminateProcess (GetCurrentProcess (), 9);   // sparisce col guardiano ancora in avvio
      say ("PRONTO");
      return app.exec ();
    }
  TestNbmPttGuard test;
  return QTest::qExec (&test, argc, argv);
}

#include "test_nbm_ptt_guard.moc"
