// NBMODES-IC8TEM - i profili completi (radio, audio e tutte le impostazioni) su NBMODES vero (GPLv3)
// IC8TEM-Claude (22/12, voce 650, chiesta da Luca IZ5MMT, Maurizio IU1MJS e Carmelo IT9RWB): la prova avvia il programma senza
// finestre a video (offscreen, --test-mode: impostazioni e registri suoi, mai una TX) con le schede finte di ../audio_card e con
// radio finte, che stanno qui dentro e rispondono come rigctld. Il profilo si cambia dal menu del pulsante, come fa l'operatore.
//  - switchRadioAndAudio: andata e ritorno fra due profili con radio e scheda diverse. C'e' sempre una radio sola collegata e una
//    scheda sola in ascolto, e nel .ini non si perde niente.
//  - refusedWhileEnableTx: con Abilita TX acceso non si cambia; una finestra dice perche', radio e audio restano come sono.
//  - decodesStay: le righe di Attivita' di banda e di Frequenza RX restano, in ordine e una volta sola, anche dopo due cambi.
//  - frequencyStaysOnTheSameRadio: stessa radio e stesso modo, la frequenza non si muove; con un'altra radio vale la sua.
//  - frequencyWithoutCat: senza CAT la radio e' la stessa se la scheda audio e' la stessa; con un'altra scheda vale la frequenza del profilo.
//  - oldConfigurationsFound: le Configurazioni di una versione vecchia sono tutte nel menu e restano intere nel .ini.
//  - startWithConfig: --config insieme a --rig-name, anche con altre maiuscole; se il nome non c'e' si apre il profilo di prima.
//  - qsoToLogIsKept: con la finestra Log QSO aperta non si cambia; il QSO confermato e' nel log, una volta sola, e poi si cambia.
//  - everyView: in ogni vista ☰ › Profili ha i profili completi, e su un portatile 1366x768 li ha anche un pulsante o la tendina a video.
//  - newRenameDelete: la finestra «Nuovo, rinomina, elimina…» come la usa l'operatore, e che cosa resta nel .ini dopo ogni passo.
//  - ic9700AndFtdx10 (voce 825, DK5EW): il profilo per una seconda radio come lo crea l'operatore, a radio spente (porte che non ci
//    sono): copia, scelta della radio nelle Impostazioni, andata e ritorno, riavvio. Niente passa da una radio all'altra.
//  - plusLeadsToTheRadioProfile (voce 825): «+» crea solo nominativo e locatore; per un'altra radio porta al profilo completo.
//  - lightTurnsIntoRadioProfile (voce 845, DK5EW): due profili leggeri coi nomi delle radio diventano profili completi, senza perdere niente.
//  - settingsTellAboutTheRadio (voce 845): con due leggeri, la seconda radio messa nelle Impostazioni fa uscire l'avviso; da li' nasce il
//    suo profilo, e quello di prima riprende radio, porta e scheda. La radio finta di prima risponde di nuovo quando si torna.
//  - settingsTellOnlyOnce (voce 845): con «No» non cambia niente e l'avviso non esce piu'.
//  - tenSwitches: dieci cambi di fila, con la durata e la memoria di ognuno; niente radio, schede o decoder lasciati aperti.
//  - blockedRadioRestarts e stuckCloseRestarts: la chiusura del cambio si ferma (radio che non risponde piu', o altro oltre i 60 s
//    della voce 652). NBMODES esce e riparte da solo, una volta sola, col profilo scelto e senza perdere niente. Solo su Windows.
// NBM_AUDIO_PROGRAM, NBM_AUDIO_PLUGIN, NBM_AUDIO_APP e NBM_AUDIO_KEEP: come in test_nbm_audio_card
#include <QColor>
#include <QtTest>

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QMap>
#include <QMutex>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSemaphore>
#include <QSettings>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QThread>
#include <QVariantMap>
#include <QVector>

#include <functional>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <tlhelp32.h>
#endif

namespace
{
  // le schede, col numero che hanno nel file del plugin. La prima e' quella di serie del PC: nessun profilo la vuole
  QString const kOtherCard = QStringLiteral ("NBM Prova altra scheda");
  QString const kCardA = QStringLiteral ("NBM Prova scheda A");
  QString const kCardB = QStringLiteral ("NBM Prova scheda B");
  QString const kInputA = QStringLiteral ("1 ") + kCardA;
  QString const kInputB = QStringLiteral ("2 ") + kCardB;
  QString const kListening = QStringLiteral ("RX AUDIO ");   // dal plugin: arrivano i dati di questa scheda

  QString const kHome = QStringLiteral ("Casa");         // il profilo in uso all'avvio
  QString const kSecond = QStringLiteral ("Radio due");
  QString const kFull = QStringLiteral ("PROFILO COMPLETO: ");   // nel registro verboso

  // un'impostazione che nessuna parte del programma conosce: anche lei segue il suo profilo
  QString const kUnknown = QStringLiteral ("NBM/ProvaProfili");

  // rigctld, protocollo 0: da 150 kHz a 1500 MHz, nessun livello e nessuna funzione da leggere (widgets/NbmRigServer.cpp)
  char const * const kDumpState =
    "0\n2\n2\n"
    "150000.000000 1500000000.000000 0x1ff -1 -1 0x10000003 0x3\n0 0 0 0 0 0 0\n"
    "150000.000000 1500000000.000000 0x1ff 5000 100000 0x10000003 0x3\n0 0 0 0 0 0 0\n"
    "0x1ff 1\n0x1ff 0\n0 0\n"
    "0x1e 2400\n0x2 500\n0x1 8000\n0x1 2400\n0x20 15000\n0x20 8000\n0x40 230000\n0 0\n"
    "9990\n9990\n10000\n0\n10\n10 20 30\n"
    "0x0\n0x0\n0x0\n0x0\n0x0\n0x0\n";

  // una radio finta in rete («Hamlib NET rigctl»). Sta in un thread suo: la prova aspetta il programma senza far girare gli eventi
  class FakeRig final
    : public QThread
  {
  public:
    explicit FakeRig (quint64 hz)
      : hz_ {hz}
    {
      start ();
      listening_.acquire ();
    }
    ~FakeRig () override
    {
      quit ();
      wait ();
    }

    quint16 port () const {return port_;}   // 0 = non c'e' una porta libera
    int opened () const {QMutexLocker lock {&mutex_}; return opened_;}   // collegamenti dall'inizio
    int open () const {QMutexLocker lock {&mutex_}; return open_;}       // collegamenti aperti adesso
    int ptt () const {QMutexLocker lock {&mutex_}; return ptt_;}         // volte che il programma ha acceso il PTT
    int reads () const {QMutexLocker lock {&mutex_}; return reads_;}     // letture della frequenza dall'apertura o dalla manopola
    quint64 hz () const {QMutexLocker lock {&mutex_}; return hz_;}
    QList<quint64> asked () const {QMutexLocker lock {&mutex_}; return asked_;}   // frequenze volute dal programma
    QString story () const {QMutexLocker lock {&mutex_}; return story_.join (QStringLiteral (", "));}

    // da adesso non risponde piu', col collegamento aperto: una radio, o il suo programma, che si blocca
    void mute () {QMutexLocker lock {&mutex_}; mute_ = true; story_ << QStringLiteral ("muta");}

    // l'operatore gira la manopola
    void turn (quint64 hz)
    {
      QMutexLocker lock {&mutex_};
      hz_ = hz;
      reads_ = 0;
      story_ << QStringLiteral ("manopola %1").arg (hz);
    }

  protected:
    void run () override
    {
      QTcpServer server;
      connect (&server, &QTcpServer::newConnection, &server, [this, &server] {
          while (auto * client = server.nextPendingConnection ()) serve (client);
        });
      if (server.listen (QHostAddress::LocalHost)) port_ = server.serverPort ();
      listening_.release ();
      exec ();
    }

  private:
    void serve (QTcpSocket * client)
    {
      {
        QMutexLocker lock {&mutex_};
        ++opened_;
        ++open_;
        reads_ = 0;
        story_ << QStringLiteral ("collegata");
      }
      connect (client, &QTcpSocket::readyRead, client, [this, client] {
          while (client->canReadLine ())
            {
              auto const said = answer (QString::fromLatin1 (client->readLine ()));
              if (!said.isEmpty ()) client->write (said.toLatin1 ());
            }
        });
      connect (client, &QTcpSocket::disconnected, client, [this, client] {
          {
            QMutexLocker lock {&mutex_};
            --open_;
            story_ << QStringLiteral ("chiusa");
          }
          client->deleteLater ();
        });
    }

    QString answer (QString const& line)
    {
      auto const words = line.simplified ().split (QLatin1Char (' '));
      auto const what = words.at (0).startsWith (QLatin1Char ('\\')) ? words.at (0).mid (1) : words.at (0);
      auto const value = words.value (1);
      QMutexLocker lock {&mutex_};
      if (mute_) return {};
      if (QLatin1String ("f") == what)
        {
          ++reads_;
          return QStringLiteral ("%1\n").arg (hz_);
        }
      if (QLatin1String ("m") == what) return mode_ + QStringLiteral ("\n2400\n");
      if (QLatin1String ("t") == what) return tx_ ? QStringLiteral ("1\n") : QStringLiteral ("0\n");
      if (QLatin1String ("v") == what) return QStringLiteral ("VFOA\n");
      if (QLatin1String ("s") == what) return QStringLiteral ("0\nVFOA\n");
      if (QLatin1String ("chk_vfo") == what) return QStringLiteral ("0\n");
      if (QLatin1String ("get_powerstat") == what) return QStringLiteral ("1\n");
      if (QLatin1String ("dump_state") == what) return QString::fromLatin1 (kDumpState);
      if (QLatin1String ("F") == what)
        {
          hz_ = quint64 (value.toDouble () + .5);
          asked_ << hz_;
          story_ << QStringLiteral ("F %1").arg (hz_);
        }
      else if (QLatin1String ("M") == what)
        {
          mode_ = value;
        }
      else if (QLatin1String ("T") == what)
        {
          tx_ = value.toInt ();   // 1, 2 e 3 sono tutti accesi
          if (tx_) ++ptt_;
          if (tx_) story_ << QStringLiteral ("PTT");
        }
      else if (QLatin1String ("V") != what && QLatin1String ("S") != what && QLatin1String ("q") != what)
        {
          return QStringLiteral ("RPRT -11\n");   // questa radio non lo sa fare
        }
      return QStringLiteral ("RPRT 0\n");   // anche a «q»: Hamlib aspetta la risposta e chiude lui
    }

    mutable QMutex mutex_;
    QSemaphore listening_;
    quint16 port_ {0};
    quint64 hz_;
    int opened_ {0};
    int open_ {0};
    int ptt_ {0};
    int reads_ {0};
    int tx_ {0};
    bool mute_ {false};
    QString mode_ {QStringLiteral ("USB")};
    QList<quint64> asked_;
    QStringList story_;
  };

  // un profilo completo, come lo salva il programma, che si apre senza le finestre del primo avvio. Porta 0 = senza radio
  QVariantMap profile (QString const& call, QString const& grid, QString const& card, quint16 port, quint64 hz)
  {
    QVariantMap p;
    auto const set = [&p] (char const * key, QVariant const& value) {p.insert (QLatin1String (key), value);};
    set ("Configuration/MyCall", call);
    set ("Configuration/MyGrid", grid);
    set ("Configuration/Rig", port ? QStringLiteral ("Hamlib NET rigctl") : QStringLiteral ("None"));
    if (port)
      {
        set ("Configuration/CATNetworkPort", QStringLiteral ("127.0.0.1:%1").arg (port));
        set ("Configuration/PTTMethod", QStringLiteral ("PTT_method_CAT"));
        set ("Configuration/Polling", 1);
      }
    set ("Configuration/MonitorOFF", false);
    set ("Configuration/MonitorLastUsed", true);   // la frequenza salvata va alla radio quando si collega
    set ("Configuration/SoundInName", card);
    set ("Configuration/SoundOutName", card);
    set ("Configuration/AudioInputChannel", QStringLiteral ("Mono"));
    set ("Configuration/AudioOutputChannel", QStringLiteral ("Mono"));
    set ("Common/Mode", QStringLiteral ("FT8"));
    set ("Common/DialFreq", QVariant::fromValue<quint64> (hz));   // Radio::Frequency
    set ("NBM/FirstRunDone", true);
    set ("NBM/Defaults/Revision", 1000000);
    set ("NBM/SelfTestVersion", QStringLiteral (NBM_VERSION_STR));
    set ("NBM/OtherAdifAsked", true);
    p.insert (kUnknown, call);
    return p;
  }

  using Profiles = QMap<QString, QVariantMap>;   // i profili non in uso, per nome

  // voce 845: un solo profilo completo e due leggeri col nome di due radio, come DK5EW
  QString const kIcom = QStringLiteral ("IC-9700"), kYaesu = QStringLiteral ("FTDX10");
  QVariantMap twoLights (QVariantMap p, int active)
  {
    QString const group = QStringLiteral ("NBM/SubProfiles/");
    p.insert (group + QStringLiteral ("List/size"), 2);
    p.insert (group + QStringLiteral ("Active"), active);
    for (int i = 0; i < 2; ++i)
      {
        auto const at = group + QStringLiteral ("List/%1/").arg (i + 1);
        p.insert (at + QStringLiteral ("Name"), i ? kYaesu : kIcom);
        p.insert (at + QStringLiteral ("Call"), p.value (QStringLiteral ("Configuration/MyCall")));
        p.insert (at + QStringLiteral ("Grid"), p.value (QStringLiteral ("Configuration/MyGrid")));
      }
    return p;
  }
  QString const kLights = QStringLiteral ("NbmMultiSettingsShared/SubProfiles/List/");

  // ogni testo sta in una riga sola, e nell'ordine in cui e' stato scritto
  bool onceInOrder (QStringList const& rows, QStringList const& texts)
  {
    int last {-1};
    for (auto const& text : texts)
      {
        int times {0}, at {-1};
        for (int i = 0; i < rows.size (); ++i)
          if (rows.at (i).contains (text))
            {
              ++times;
              at = i;
            }
        if (1 != times || at <= last) return false;
        last = at;
      }
    return true;
  }

  // i processi con questo nome avviati da «parent», anche se lui e' gia' finito; {0} = qui non si contano
  QList<quint32> startedBy (qint64 parent, QString const& name)
  {
#ifdef Q_OS_WIN
    HANDLE const all = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
    if (INVALID_HANDLE_VALUE == all) return {0};
    QList<quint32> found;
    PROCESSENTRY32W one {};
    one.dwSize = sizeof one;
    for (BOOL more = Process32FirstW (all, &one); more; more = Process32NextW (all, &one))
      if (one.th32ParentProcessID == DWORD (parent)
          && 0 == QString::fromWCharArray (one.szExeFile).compare (name, Qt::CaseInsensitive)) found << one.th32ProcessID;
    CloseHandle (all);
    return found;
#else
    Q_UNUSED (parent);
    Q_UNUSED (name);
    return {0};
#endif
  }

#ifdef Q_OS_WIN
  // NBMODES ripartito da solo: lo ha avviato il programma di prima, non la prova. Comunque vada, alla fine non resta aperto
  class Restarted
  {
  public:
    Restarted (qint64 parent, QString const& name) : parent_ {parent}, name_ {name} {}
    ~Restarted ()
    {
      count ();
      for (auto const one : open_)
        {
          if (WAIT_OBJECT_0 != WaitForSingleObject (one, 0) && TerminateProcess (one, 1)) WaitForSingleObject (one, 10000);
          CloseHandle (one);
        }
    }
    Restarted (Restarted const&) = delete;
    Restarted& operator= (Restarted const&) = delete;
    // quanti, dall'inizio
    int count ()
    {
      for (auto const pid : startedBy (parent_, name_))
        if (!known_.contains (pid))
          if (HANDLE const one = OpenProcess (SYNCHRONIZE | PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid))
            {
              known_ << pid;   // il numero non si riusa finche' la prova lo tiene aperto
              open_ << one;
            }
      return known_.size ();
    }
    bool running () const {return !open_.isEmpty () && WAIT_OBJECT_0 != WaitForSingleObject (open_.first (), 0);}
    // finito da solo, senza errori
    bool closed (int seconds) const
    {
      DWORD code {1};
      return !open_.isEmpty () && WAIT_OBJECT_0 == WaitForSingleObject (open_.first (), seconds * 1000)
        && GetExitCodeProcess (open_.first (), &code) && !code;
    }
  private:
    qint64 parent_;
    QString name_;
    QList<quint32> known_;
    QList<HANDLE> open_;
  };
#endif

  // il programma, coi suoi file e le sue radio. Da test_nbm_audio_card.cpp
  class Station
  {
  public:
    // col numero del processo: due giri insieme (due cartelle di lavoro) non si cancellano i file
    explicit Station (QString const& name, QList<FakeRig const *> const& rigs = {})
      : name_ {name + QLatin1Char ('-') + QString::number (QCoreApplication::applicationPid ())}
      , app_ {QStringLiteral ("%1 - %2 - test").arg (qEnvironmentVariable ("NBM_AUDIO_APP", QStringLiteral ("NBMODES-IC8TEM")), name_)}
      , rigs_ {rigs} {}
    ~Station ()
    {
      if (QProcess::NotRunning != process_.state () && !close (20))
        {
          process_.kill ();
          process_.waitForFinished (10000);
        }
      if (qEnvironmentVariableIsSet ("NBM_AUDIO_KEEP")) return;
      for (int i = 0; i < 20 && !cleaned (); ++i) QTest::qSleep (250);   // il decoder si chiude un attimo dopo
    }

    // il .ini: in cima il profilo in uso (e quello che e' comune a tutti), gli altri nel gruppo col loro nome
    bool prepare (QVariantMap const& inUse, Profiles const& others)
    {
      if (!dir_.isValid ()) return false;
      QFileInfo const plugin {qEnvironmentVariable ("NBM_AUDIO_PLUGIN")};
      QDir {dir_.path ()}.mkpath (QStringLiteral ("plugins/audio"));
      if (!QFile::copy (plugin.absoluteFilePath (), dir_.filePath (QStringLiteral ("plugins/audio/") + plugin.fileName ()))) return false;

      // --test-mode: impostazioni e registri a parte, mai quelli dell'operatore
      QStandardPaths::setTestModeEnabled (true);
      QCoreApplication::setApplicationName (app_);
      cleaned ();
      QString const config = QStandardPaths::writableLocation (QStandardPaths::ConfigLocation);
      QDir {}.mkpath (config);
      ini_ = QDir {config}.absoluteFilePath (app_ + QStringLiteral (".ini"));
      QSettings s {ini_, QSettings::IniFormat};
      s.setValue (QStringLiteral ("MultiSettings/CurrentName"), kHome);
      s.setValue (QStringLiteral ("MultiSettings/NbmNewsSeenForVersion"), QStringLiteral (NBM_VERSION_STR));
      for (auto i = inUse.cbegin (); i != inUse.cend (); ++i) s.setValue (i.key (), i.value ());
      for (auto p = others.cbegin (); p != others.cend (); ++p)
        for (auto i = p.value ().cbegin (); i != p.value ().cend (); ++i) s.setValue (groupOf (p.key ()) + i.key (), i.value ());
      s.sync ();
      return QSettings::NoError == s.status ();
    }

    bool launch (QStringList const& arguments = {})
    {
      commands_.clear ();   // voce 847: un secondo avvio della stessa stazione non rifa' i comandi del primo
      write (QStringLiteral ("schede"), {QStringLiteral ("in 0 ") + kOtherCard, QStringLiteral ("in ") + kInputA,
                                         QStringLiteral ("in ") + kInputB, QStringLiteral ("out 0 ") + kOtherCard,
                                         QStringLiteral ("out ") + kInputA, QStringLiteral ("out ") + kInputB});
      write (QStringLiteral ("comandi"), {});
      auto environment = QProcessEnvironment::systemEnvironment ();
      environment.insert (QStringLiteral ("QT_QPA_PLATFORM"), QStringLiteral ("offscreen"));
      environment.insert (QStringLiteral ("QT_PLUGIN_PATH"), QDir::toNativeSeparators (dir_.filePath (QStringLiteral ("plugins"))));
      environment.insert (QStringLiteral ("NBM_TEST_GUI"), QStringLiteral ("1"));
      environment.insert (QStringLiteral ("NBM_TEST_NO_TX"), QStringLiteral ("1"));
      environment.insert (QStringLiteral ("NBM_GUI_WATCH_S"), QStringLiteral ("0"));   // il suo avviso e' di Windows: andrebbe a video
      environment.insert (QStringLiteral ("NBM_FAKE_AUDIO"), dir_.filePath (QStringLiteral ("schede")));
      environment.insert (QStringLiteral ("NBM_FAKE_CMD"), dir_.filePath (QStringLiteral ("comandi")));
      environment.insert (QStringLiteral ("NBM_FAKE_LOG"), dir_.filePath (QStringLiteral ("registro")));
      environment.insert (QStringLiteral ("WSJT_QMAP_SHARED_MEMORY_KEY"), QStringLiteral ("mem_qmap-") + name_);
      process_.setProcessEnvironment (environment);
      process_.setStandardOutputFile (QProcess::nullDevice ());
      process_.setStandardErrorFile (QProcess::nullDevice ());
      QFileInfo const program {qEnvironmentVariable ("NBM_AUDIO_PROGRAM")};
      process_.setWorkingDirectory (program.absolutePath ());
      process_.start (program.absoluteFilePath (),
                      QStringList {QStringLiteral ("--test-mode"), QStringLiteral ("--rig-name"), name_} + arguments);
      bool const started = process_.waitForStarted (30000);
      pid_ = process_.processId ();
      return started;
    }

    bool start (QVariantMap const& inUse, Profiles const& others) {return prepare (inUse, others) && launch ();}

    void command (QString const& line)
    {
      commands_ << line;
      write (QStringLiteral ("comandi"), commands_);
    }

    // un comando, e si aspetta che il programma l'abbia fatto
    bool done (QString const& line, int seconds = 90)
    {
      int const from = log ().size ();
      command (line);
      return wait (QStringLiteral ("COMANDO ") + line, seconds, from);
    }

    // il registro del plugin, da quale riga: con l'ora in testa (raw) o senza (log)
    QStringList raw (int from = 0) const
    {
      QFile file {dir_.filePath (QStringLiteral ("registro"))};
      if (!file.open (QIODevice::ReadOnly)) return {};
      return QString::fromUtf8 (file.readAll ()).split (QLatin1Char ('\n'), Qt::SkipEmptyParts).mid (from);
    }
    QStringList log (int from = 0) const
    {
      auto lines = raw (from);
      for (auto& line : lines) line = line.section (QLatin1Char (' '), 1);
      return lines;
    }
    int count (QString const& text, int from = 0) const {return log (from).filter (text).size ();}
    // millisecondi fra due righe del plugin; -1 = ne manca una
    int between (QString const& first, QString const& then, int from) const
    {
      qint64 start {0};
      for (auto const& line : raw (from))
        {
          auto const at = line.section (QLatin1Char (' '), 0, 0).toLongLong ();
          if (!start && line.contains (first)) start = at;
          else if (start && line.contains (then)) return int (at - start);
        }
      return -1;
    }

    // il registro verboso di NBMODES, da un certo punto del file
    QStringList verbose (qint64 from = 0) const
    {
      QFile file {verbosePath ()};
      if (!file.open (QIODevice::ReadOnly) || !file.seek (from)) return {};
      return QString::fromUtf8 (file.readAll ()).split (QLatin1Char ('\n'));
    }
    qint64 verboseEnd () const
    {
      QFile file {verbosePath ()};
      return file.open (QIODevice::ReadOnly) ? file.size () : 0;
    }

    template<typename Condition> bool waitFor (Condition condition, int seconds)
    {
      for (int i = 0; i < seconds * 4; ++i)
        {
          if (condition ()) return true;
          if (process_.waitForFinished (250)) return false;   // chiuso o caduto
        }
      return false;
    }
    bool wait (QString const& text, int seconds, int from = 0) {return waitFor ([&] {return count (text, from) > 0;}, seconds);}
    void listen (int seconds) {process_.waitForFinished (seconds * 1000);}

    // avvio finito: la finestra risponde e per 4 s nessuna scheda si apre e nessun elenco si legge
    bool ready ()
    {
      int const from = log ().size ();   // voce 847: al secondo avvio non vale la risposta del primo
      command (QStringLiteral ("pronta"));
      if (!wait (QStringLiteral ("COMANDO pronta"), 120, from)) return false;
      for (int i = 0; i < 30; ++i)
        {
          int const lines = log ().size ();
          listen (4);
          if (running () && log ().size () == lines) return true;
        }
      return false;
    }

    // la radio e' collegata e a questa frequenza, dopo che il programma l'ha letta piu' volte (una al secondo): appena aperta la
    // porta la sposta di pochi Hz per provarne la risoluzione
    bool settled (FakeRig const& rig, quint64 hz, int reads = 5)
    {
      if (!waitFor ([&] {return 1 == rig.open () && rig.reads () >= reads && hz == rig.hz ();}, 90)) return false;
      listen (2);
      return hz == rig.hz ();
    }

    // un cambio di profilo dal menu, fino alla riga «pronto» della finestra nuova; vuota = non riuscito
    QString switchTo (QString const& name)
    {
      int const from = log ().size ();
      auto const position = verboseEnd ();
      if (!done (QStringLiteral ("profilo ") + name)) return {};
      QString line;
      waitFor ([&] {
          for (auto const& l : verbose (position)) if (l.contains (kFull + name + QStringLiteral (" pronto in "))) line = l.trimmed ();
          return !line.isEmpty () || count (QStringLiteral ("COMANDO non trovato"), from);
        }, 120);
      return line;
    }

    // i profili completi del menu, in ordine alfabetico; «*» = quello in uso
    QStringList profiles ()
    {
      auto names = asked (QStringLiteral ("profili"), QStringLiteral ("PROFILI ")).split (QLatin1Char ('|'), Qt::SkipEmptyParts);
      names.sort ();
      return names;
    }
    // da dove si scelgono adesso i profili completi: nome del pulsante a video (o «menu») e i profili che mostra
    QMap<QString, QStringList> places ()
    {
      QMap<QString, QStringList> all;
      for (auto const& place : asked (QStringLiteral ("posti"), QStringLiteral ("POSTI ")).split (QLatin1Char (';'), Qt::SkipEmptyParts))
        {
          auto names = place.section (QLatin1Char ('='), 1).split (QLatin1Char ('|'), Qt::SkipEmptyParts);
          names.sort ();
          all.insert (place.section (QLatin1Char ('='), 0, 0), names);
        }
      return all;
    }
    // le schede d'ingresso aperte adesso
    QStringList inputs () {return asked (QStringLiteral ("ascolto"), QStringLiteral ("ASCOLTO ")).split (QLatin1Char ('|'), Qt::SkipEmptyParts);}
    // le righe a video di un pannello: «banda» o «rx»
    QStringList rows (QString const& pane)
    {
      return asked (QStringLiteral ("testo ") + pane, QStringLiteral ("TESTO %1 ").arg (pane)).split (QStringLiteral (" / "));
    }

    // doppio clic sulla riga di Attivita' di banda con questo testo: nominativo nel campo DX Call e Abilita TX
    QString doubleClick (QString const& text) {return asked (QStringLiteral ("doppio banda ") + text, QStringLiteral ("DOPPIO "));}

    // programmi con questo nome avviati da NBMODES e ancora aperti; -1 = qui non si contano
    int children (QString const& name) const
    {
      auto const found = startedBy (pid_, name);
      return found.contains (0) ? -1 : found.size ();
    }

    qint64 pid () const {return pid_;}   // anche a programma finito
    // il programma e' finito, da solo
    bool gone (int seconds) {return QProcess::NotRunning == process_.state () || process_.waitForFinished (seconds * 1000);}
    // i comandi gia' dati: un programma nuovo li rifarebbe tutti dall'inizio
    void forget ()
    {
      commands_.clear ();
      write (QStringLiteral ("comandi"), {});
    }

    // mai in aria: nessun PTT alle radio e nessuna scheda di trasmissione aperta
    bool silent () const
    {
      for (auto const * rig : rigs_) if (rig->ptt ()) return false;
      return 0 == count (QStringLiteral ("TX APERTA"));
    }

    bool running () const {return QProcess::Running == process_.state ();}
    bool close (int seconds = 60)
    {
      command (QStringLiteral ("chiudi"));
      return process_.waitForFinished (seconds * 1000) && QProcess::NormalExit == process_.exitStatus () && 0 == process_.exitCode ();
    }

    // un comando e quello che deve comparire a video
    bool shows (QString const& line, QString const& text)
    {
      int const from = log ().size ();
      return done (line) && wait (text, 60, from);
    }

    // il log dei QSO di questa prova
    QString adif () const
    {
      QFile file {QDir {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)}.filePath (QStringLiteral ("nbmodes_log.adi"))};
      return file.open (QIODevice::ReadOnly) ? QString::fromUtf8 (file.readAll ()) : QString {};
    }

    // il .ini: un valore, o un profilo intero fra quelli non in uso
    static QString groupOf (QString const& profile) {return QStringLiteral ("MultiSettings/%1/").arg (profile);}
    QString saved (QString const& key) const
    {
      QSettings const s {ini_, QSettings::IniFormat};
      return s.value (key).toString ();
    }
    // voce 847: l'operatore cambia il tema a programma chiuso. Solo quella riga del file: QSettings, qui, non conosce i tipi del
    // programma (@Variant) e riscrivendo tutto il .ini li perderebbe
    bool saveTheme (QString const& name)
    {
      QFile in {ini_};
      if (!in.open (QIODevice::ReadOnly)) return false;
      auto lines = in.readAll ().split ('\n');
      in.close ();
      int changed = 0;
      bool inGroup = false;
      for (auto& line : lines)
        {
          if (line.startsWith ('[')) inGroup = "[NBM]" == line.trimmed ();
          else if (inGroup && line.startsWith ("Theme=")) {line = "Theme=" + name.toLatin1 () + (line.endsWith ('\r') ? "\r" : ""); ++changed;}
        }
      QSaveFile out {ini_};
      return 1 == changed && out.open (QIODevice::WriteOnly) && out.write (lines.join ('\n')) > 0 && out.commit ();
    }
    // split e PTT sono tipi del programma (@Variant): qui si guarda il testo del file. profile vuoto = quello in uso
    bool savedSplit (QString const& profile, char const * mode) const {return savedType (profile, "SplitMode", mode);}
    bool savedType (QString const& profile, char const * name, char const * mode) const
    {
      QFile file {ini_};
      if (!file.open (QIODevice::ReadOnly)) return false;
      auto const key = (profile.isEmpty () ? QByteArray {} : profile.toLatin1 () + "\\Configuration\\") + name + '=';
      for (auto const& line : file.readAll ().split ('\n'))
        if (line.startsWith (key)) return line.contains (mode);
      return false;
    }
    QVariantMap savedProfile (QString const& name) const
    {
      QSettings const s {ini_, QSettings::IniFormat};
      QVariantMap all;
      for (auto const& key : s.allKeys ())
        if (key.startsWith (groupOf (name))) all.insert (key.mid (groupOf (name).size ()), s.value (key));
      return all;
    }

    // a video tutto quello che serve a capire: il plugin, i profili nel registro verboso, le radio
    void tell () const
    {
      qWarning ("%s", qPrintable (log ().join (QLatin1Char ('\n'))));
      for (auto const& line : verbose ()) if (line.contains (QStringLiteral ("PROFILO"))) qWarning ("%s", qPrintable (line.trimmed ()));
      for (auto const * rig : rigs_)
        qWarning ("radio %d: %d collegamenti, %d aperti, %d letture, %d PTT: %s", int (rig->port ()), rig->opened (), rig->open (),
                  rig->reads (), rig->ptt (), qPrintable (rig->story ()));
    }

  private:
    static QString verbosePath ()
    {
      return QDir {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)}.filePath (QStringLiteral ("NBMODES-verbose.log"));
    }
    // un comando che risponde con una riga: quello che c'e' dopo «head»
    QString asked (QString const& line, QString const& head)
    {
      int const from = log ().size ();
      command (line);
      if (!wait (head, 120, from)) return {};
      return log (from).filter (head).last ().mid (head.size ());
    }
    // vero = non resta niente. Si toglie solo cio' che porta il nome di questa prova: su Linux e Mac la cartella delle
    // impostazioni di prova e' comune a tutti i programmi
    bool cleaned () const
    {
      bool clean = true;
      for (auto const where : {QStandardPaths::ConfigLocation, QStandardPaths::AppLocalDataLocation, QStandardPaths::TempLocation})
        {
          QFileInfo const place {QStandardPaths::writableLocation (where)};
          QDir const parent {place.fileName () == app_ ? place.path () : place.filePath ()};
          for (auto const& entry : parent.entryInfoList ({app_ + QLatin1Char ('*')}, QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot))
            if (!(entry.isDir () ? QDir {entry.filePath ()}.removeRecursively () : QFile::remove (entry.filePath ()))) clean = false;
        }
      return clean;
    }
    void write (QString const& name, QStringList const& lines)
    {
      // sostituito in un colpo solo: il programma lo legge piu' volte al secondo e non deve mai trovarlo a meta' ne' mancante
      for (int i = 0; i < 500; ++i)
        {
          QSaveFile file {dir_.filePath (name)};
          if (file.open (QIODevice::WriteOnly) && file.write (lines.join (QLatin1Char ('\n')).toUtf8 ()) >= 0 && file.commit ()) return;
          QTest::qSleep (10);
        }
      qWarning ("file di prova non riscritto");
    }

    QString name_;
    QString app_;
    QList<FakeRig const *> rigs_;
    QTemporaryDir dir_;
    QString ini_;
    QStringList commands_;
    QProcess process_;
    qint64 pid_ {0};
  };
}

// i registri vanno a video solo se qualcosa non torna
#define CHECK(condition) \
  do {if (!(condition)) {s.tell (); QFAIL (#condition);}} while (false)
#define SAME(actual, expected) \
  do {auto const is_ = (actual); if (!(is_ == (expected))) s.tell (); QCOMPARE (is_, (expected));} while (false)

// voce 845: radio e scheda nuove dalle Impostazioni; told = dopo l'OK esce l'avviso coi nomi dei due profili leggeri, se no niente
static bool setRadio (Station& s, QString const& address, QString const& card, bool told)
{
  int const settings = s.log ().size ();
  s.command (QStringLiteral ("azione actionSettings"));
  if (!s.done (QStringLiteral ("tendina CAT_port_combo_box ") + address) || !s.done (QStringLiteral ("scegli ") + card)) return false;
  int const from = s.log ().size ();
  if (!s.done (QStringLiteral ("ok"))) return false;
  auto const notice = QStringLiteral ("%1, %2").arg (kIcom, kYaesu);
  if (told) return s.wait (notice, 60, from);
  if (!s.wait (QStringLiteral ("FINESTRA chiusa"), 60, settings)) return false;
  s.listen (8);
  return 0 == s.count (notice, from);
}

class TestNbmProfiles : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY2 (QFileInfo::exists (qEnvironmentVariable ("NBM_AUDIO_PROGRAM")), "NBM_AUDIO_PROGRAM");
    QVERIFY2 (QFileInfo::exists (qEnvironmentVariable ("NBM_AUDIO_PLUGIN")), "NBM_AUDIO_PLUGIN");
  }

  void switchRadioAndAudio ()
  {
    FakeRig one {14074000}, two {50313000};
    QVERIFY (one.port () && two.port ());
    auto const a = profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, one.port (), 14074000);
    auto const b = profile (QStringLiteral ("IU8TSU"), QStringLiteral ("JN61"), kCardB, two.port (), 50313000);
    Station s {QStringLiteral ("PROFCAMBIO"), {&one, &two}};
    CHECK (s.start (a, {{kSecond, b}}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    CHECK (s.settled (one, 14074000));
    SAME (two.opened (), 0);

    // andata e ritorno: ogni volta restano aperte solo la radio e la scheda del profilo in uso
    for (bool const second : {true, false})
      {
        auto const& now = second ? two : one;
        auto const& left = second ? one : two;
        auto const input = second ? kInputB : kInputA;
        auto const name = second ? kSecond : kHome;
        int const from = s.log ().size ();
        CHECK (!s.switchTo (name).isEmpty ());
        CHECK (s.wait (kListening + input, 60, from));
        CHECK (s.settled (now, second ? 50313000 : 14074000));
        CHECK (s.waitFor ([&] {return 0 == left.open ();}, 30));
        SAME (s.count (QStringLiteral ("RX APERTA "), from), s.count (QStringLiteral ("RX APERTA ") + input, from));
        SAME (s.inputs (), QStringList {input});
        SAME (s.profiles (), (second ? QStringList {kHome, kSecond + QLatin1Char ('*')} : QStringList {kHome + QLatin1Char ('*'), kSecond}));

        // il .ini: in cima il profilo in uso, nel suo gruppo quello appena lasciato
        SAME (s.saved (QStringLiteral ("MultiSettings/CurrentName")), name);
        for (auto const& key : {QStringLiteral ("Configuration/MyCall"), QStringLiteral ("Configuration/MyGrid"),
                                QStringLiteral ("Configuration/Rig"), QStringLiteral ("Configuration/CATNetworkPort"),
                                QStringLiteral ("Configuration/SoundInName"), QStringLiteral ("Configuration/SoundOutName"), kUnknown})
          {
            SAME (s.saved (key), (second ? b : a).value (key).toString ());
            SAME (s.saved (Station::groupOf (second ? kHome : kSecond) + key), (second ? a : b).value (key).toString ());
          }
      }
    CHECK (s.silent ());
    CHECK (s.close ());
    SAME (s.saved (QStringLiteral ("Configuration/MyCall")), QStringLiteral ("IU8TST"));
    SAME (s.saved (Station::groupOf (kSecond) + QStringLiteral ("Configuration/MyCall")), QStringLiteral ("IU8TSU"));
  }

  void refusedWhileEnableTx ()
  {
    FakeRig one {14074000}, two {50313000};
    QVERIFY (one.port () && two.port ());
    Station s {QStringLiteral ("PROFTX"), {&one, &two}};
    CHECK (s.start (profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, one.port (), 14074000),
                    {{kSecond, profile (QStringLiteral ("IU8TSU"), QStringLiteral ("JN61"), kCardB, two.port (), 50313000)}}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    CHECK (s.settled (one, 14074000));

    int const connections = one.opened ();
    int const from = s.log ().size ();
    auto const position = s.verboseEnd ();
    CHECK (s.done (QStringLiteral ("clic autoButton")));   // Abilita TX
    CHECK (s.done (QStringLiteral ("profilo ") + kSecond));
    CHECK (s.wait (QStringLiteral ("FINESTRA QMessageBox "), 30, from));
    auto const window = s.log (from).filter (QStringLiteral ("FINESTRA QMessageBox ")).first ();
    CHECK (window.section (QStringLiteral (": "), 1).trimmed ().size () > 10);   // dice perche'
    // la causa anche nel registro, per chi legge la segnalazione di un operatore
    QRegularExpression const refused {QRegularExpression::escape (kFull + QStringLiteral ("cambio a ") + kSecond)
                                      + QStringLiteral (" rifiutato: \\S")};
    CHECK (s.waitFor ([&] {return !s.verbose (position).filter (refused).isEmpty ();}, 30));
    CHECK (s.done (QStringLiteral ("rispondi ok")));
    CHECK (s.wait (QStringLiteral ("FINESTRA chiusa"), 30, from));
    s.listen (3);
    // tutto com'era: stessa radio mai scollegata, stessa scheda mai riaperta
    SAME (s.count (QStringLiteral ("RX APERTA"), from), 0);
    SAME (one.opened (), connections);
    SAME (one.open (), 1);
    SAME (two.opened (), 0);
    SAME (s.profiles (), (QStringList {kHome + QLatin1Char ('*'), kSecond}));
    SAME (s.saved (QStringLiteral ("MultiSettings/CurrentName")), kHome);
    CHECK (s.verbose (position).filter (QStringLiteral (" pronto in ")).isEmpty ());

    // spento Abilita TX si cambia
    int const off = s.log ().size ();
    CHECK (s.done (QStringLiteral ("clic autoButton")));
    CHECK (!s.switchTo (kSecond).isEmpty ());
    CHECK (s.wait (kListening + kInputB, 60, off));
    CHECK (s.waitFor ([&] {return 1 == two.open () && 0 == one.open ();}, 60));
    CHECK (s.silent ());
    CHECK (s.close ());
  }

  void decodesStay ()
  {
    QStringList const band {QStringLiteral ("190000  -3  0.2  634 ~  CQ K1ABC FN42"), QStringLiteral ("190000 -12  0.1 1203 ~  CQ DX W9XYZ EN37"),
                            QStringLiteral ("190015 -18  0.3 1760 ~  K1ABC W9XYZ EN37"), QStringLiteral ("190015  -9  0.2  634 ~  W9XYZ K1ABC -09"),
                            QStringLiteral ("190030   2 -0.1 2011 ~  CQ G4ABC IO91")};
    QStringList const rx {QStringLiteral ("190045  -7  0.2 1500 ~  IU8TST K1ABC FN42"), QStringLiteral ("190115  -5  0.2 1500 ~  IU8TST K1ABC R-10"),
                          QStringLiteral ("190145  -6  0.2 1500 ~  IU8TST K1ABC 73")};
    Station s {QStringLiteral ("PROFRIGHE")};
    auto home = profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, 0, 14074000);
    auto second = profile (QStringLiteral ("IU8TSU"), QStringLiteral ("JN61"), kCardB, 0, 14074000);
    // «Cancella le decodifiche al cambio di banda»: la prima frequenza di una finestra nuova non e' un cambio di banda
    for (auto * p : {&home, &second}) p->insert (QStringLiteral ("Configuration/erase_BandActivity"), true);
    CHECK (s.start (home, {{kSecond, second}}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    for (auto const& row : band) CHECK (s.done (QStringLiteral ("riga banda ") + row));
    for (auto const& row : rx) CHECK (s.done (QStringLiteral ("riga rx ") + row));
    CHECK (onceInOrder (s.rows (QStringLiteral ("banda")), band));
    CHECK (onceInOrder (s.rows (QStringLiteral ("rx")), rx));

    for (auto const& name : {kSecond, kHome})
      {
        int const from = s.log ().size ();
        CHECK (!s.switchTo (name).isEmpty ());
        CHECK (s.wait (kListening + (kHome == name ? kInputA : kInputB), 60, from));
        CHECK (onceInOrder (s.rows (QStringLiteral ("banda")), band));
        CHECK (onceInOrder (s.rows (QStringLiteral ("rx")), rx));
      }
    CHECK (s.silent ());
    CHECK (s.close ());
  }

  // una riga del profilo di prima e' di un'altra radio: il doppio clic ne prende il nominativo e basta. Quelle nuove chiamano come sempre
  void oldRowsDoNotCall ()
  {
    FakeRig one {14074000}, two {50313000};
    QVERIFY (one.port () && two.port ());
    Station s {QStringLiteral ("PROFCLIC"), {&one, &two}};
    auto second = profile (QStringLiteral ("IU8TSU"), QStringLiteral ("JN61"), kCardB, two.port (), 50313000);
    second.insert (QStringLiteral ("Configuration/QuickCall"), true);
    second.insert (QStringLiteral ("Configuration/erase_BandActivity"), true);
    CHECK (s.start (profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, one.port (), 14074000), {{kSecond, second}}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    CHECK (s.settled (one, 14074000));
    CHECK (s.done (QStringLiteral ("riga banda 190000  -3  0.2  634 ~  CQ K1ABC FN42")));
    int const from = s.log ().size ();
    CHECK (!s.switchTo (kSecond).isEmpty ());
    CHECK (s.wait (kListening + kInputB, 60, from));
    CHECK (s.settled (two, 50313000));
    CHECK (s.done (QStringLiteral ("riga banda 190030   2 -0.1 2011 ~  CQ G4ABC IO91")));
    SAME (s.doubleClick (QStringLiteral ("K1ABC")), QStringLiteral ("dx=K1ABC tx=spento"));
    SAME (s.doubleClick (QStringLiteral ("G4ABC")), QStringLiteral ("dx=G4ABC tx=acceso"));
    CHECK (s.done (QStringLiteral ("clic autoButton")));
    CHECK (s.silent ());
    CHECK (s.close ());
  }

  void frequencyStaysOnTheSameRadio ()
  {
    QString const contest = QStringLiteral ("Contest"), six = QStringLiteral ("Sei metri");
    FakeRig one {14074000}, two {50100000};
    QVERIFY (one.port () && two.port ());
    Station s {QStringLiteral ("PROFFREQ"), {&one, &two}};
    // Contest: stessa radio e stesso modo, ma l'ultima volta era in 40 m
    CHECK (s.start (profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, one.port (), 14074000),
                    {{contest, profile (QStringLiteral ("IU8TSU"), QStringLiteral ("JN61"), kCardA, one.port (), 7074000)},
                     {six, profile (QStringLiteral ("IU8TSV"), QStringLiteral ("JN62"), kCardB, two.port (), 50313000)}}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    CHECK (s.settled (one, 14074000));
    one.turn (14075500);   // l'operatore gira la manopola e il programma lo vede
    CHECK (s.settled (one, 14075500, 3));

    int const before = one.asked ().size (), connections = one.opened ();
    auto const kept = s.switchTo (contest);
    CHECK (kept.contains (QStringLiteral ("frequenza tenuta 14075500 Hz")));
    CHECK (s.waitFor ([&] {return one.opened () > connections;}, 60));   // la finestra nuova si ricollega
    CHECK (s.settled (one, 14075500));
    // mai un salto in 40 m, nemmeno per un attimo: antenna, accordatore e lineare seguono la radio
    for (auto const hz : one.asked ().mid (before)) SAME (int (hz / 1000000), 14);

    auto const own = s.switchTo (six);
    CHECK (own.contains (QStringLiteral ("frequenza del profilo 50313000 Hz")));
    CHECK (s.settled (two, 50313000));
    SAME (one.hz (), quint64 (14075500));   // la radio lasciata non si tocca
    CHECK (s.silent ());
    CHECK (s.close ());
  }

  // voce 710: avvio normale con la radio in CAT, che intanto e' stata girata altrove. Con «Monitor returns to last used frequency» si
  // torna all'ultima frequenza e ci si resta; con l'opzione spenta, come prima, frequenza standard nella banda della radio
  void startReturnsToLastFrequency ()
  {
    for (bool const back : {true, false})
      {
        FakeRig rig {7080000};
        QVERIFY (rig.port ());
        Station s {back ? QStringLiteral ("PROFAVVIO") : QStringLiteral ("PROFAVVIOSPENTA"), {&rig}};
        auto p = profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, rig.port (), 14075500);
        p.insert (QStringLiteral ("Configuration/MonitorLastUsed"), back);
        CHECK (s.start (p, {}));
        CHECK (s.wait (kListening + kInputA, 120));
        CHECK (s.ready ());
        CHECK (s.settled (rig, back ? 14075500 : 7074000));
        for (auto const hz : rig.asked ()) QVERIFY2 (hz != 14074000, "salto sulla frequenza standard");
        CHECK (s.silent ());
        CHECK (s.close ());
        SAME (s.saved (QStringLiteral ("Common/DialFreq")).toULongLong (), back ? 14075500ull : 7074000ull);
      }
  }

  void frequencyWithoutCat ()
  {
    QString const contest = QStringLiteral ("Contest"), six = QStringLiteral ("Sei metri");
    Station s {QStringLiteral ("PROFNOCAT")};
    CHECK (s.start (profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, 0, 14075500),
                    {{contest, profile (QStringLiteral ("IU8TSU"), QStringLiteral ("JN61"), kCardA, 0, 7074000)},
                     {six, profile (QStringLiteral ("IU8TSV"), QStringLiteral ("JN62"), kCardB, 0, 50315500)}}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    s.listen (8);   // la radio finta di Hamlib parte da 145 MHz e ci mette un attimo
    CHECK (s.switchTo (contest).contains (QStringLiteral ("frequenza tenuta 14075500 Hz")));
    s.listen (8);
    CHECK (s.switchTo (six).contains (QStringLiteral ("frequenza del profilo 50315500 Hz")));
    s.listen (8);
    CHECK (s.silent ());
    CHECK (s.close ());
    // nel .ini la frequenza con cui ogni profilo si e' chiuso
    SAME (s.saved (Station::groupOf (kHome) + QStringLiteral ("Common/DialFreq")).toULongLong (), 14075500ull);
    SAME (s.saved (Station::groupOf (contest) + QStringLiteral ("Common/DialFreq")).toULongLong (), 14075500ull);
    SAME (s.saved (QStringLiteral ("Common/DialFreq")).toULongLong (), 50315500ull);
  }

  void oldConfigurationsFound ()
  {
    QString const portable = QStringLiteral ("Portatile"), satellite = QStringLiteral ("QO-100");
    // il .ini di una versione vecchia: segnaposto di WSJT-X, posizione della finestra, elenco dei profili leggeri di ogni
    // Configurazione, e un gruppo che non e' una Configurazione (voce 570). Le radio dei due profili non si aprono mai
    auto now = profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, 0, 14074000);
    now.insert (QStringLiteral ("MultiSettings/CurrentName"), QStringLiteral ("Default"));
    now.insert (QStringLiteral ("MultiSettings/Splash/OffForVersion"), QStringLiteral ("1.9.0"));
    Profiles old {{portable, profile (QStringLiteral ("IU8TSU/P"), QStringLiteral ("JN61"), kCardA, 1, 7074000)},
                  {satellite, profile (QStringLiteral ("IU8TSV"), QStringLiteral ("JN70FP"), kCardB, 1, 10489540000)}};
    for (auto p = old.begin (); p != old.end (); ++p)
      {
        p->insert (QStringLiteral ("MultiSettingsPlaceHolder"), QVariant {});
        p->insert (QStringLiteral ("MainWindow/geometry"), QByteArray::fromHex ("01d9d0cb0002000000ff"));
        p->insert (QStringLiteral ("WideGraph/BinsPixel"), 4);
        p->insert (QStringLiteral ("NBM/SubProfiles/Active"), 0);
        p->insert (QStringLiteral ("NBM/SubProfiles/List/size"), 1);
        p->insert (QStringLiteral ("NBM/SubProfiles/List/1/Name"), p.key ());
        p->insert (QStringLiteral ("NBM/SubProfiles/List/1/Call"), p->value (QStringLiteral ("Configuration/MyCall")));
        p->insert (QStringLiteral ("NBM/SubProfiles/List/1/Grid"), p->value (QStringLiteral ("Configuration/MyGrid")));
      }
    Station s {QStringLiteral ("PROFVECCHI")};
    CHECK (s.prepare (now, old));
    Profiles before;
    for (auto const& name : {portable, satellite})
      {
        before.insert (name, s.savedProfile (name));
        SAME (before.value (name).size (), old.value (name).size ());
      }
    CHECK (s.launch ());
    CHECK (s.ready ());
    SAME (s.profiles (), (QStringList {QStringLiteral ("Default*"), portable, satellite}));
    CHECK (s.silent ());
    CHECK (s.close ());
    for (auto const& name : {portable, satellite})
      {
        auto const after = s.savedProfile (name);
        auto const& was = before[name];
        for (auto i = was.cbegin (); i != was.cend (); ++i)
          if (!after.contains (i.key ()) || after.value (i.key ()) != i.value ())
            QFAIL (qPrintable (QStringLiteral ("%1: %2 persa o cambiata").arg (name, i.key ())));
      }
    SAME (s.saved (QStringLiteral ("MultiSettings/CurrentName")), QStringLiteral ("Default"));
  }

  void startWithConfig ()
  {
    QString const satellite = QStringLiteral ("QO-100");
    int round {0};
    for (auto const& asked : {satellite, satellite.toLower (), QStringLiteral ("NonCEra")})
      {
        bool const there = round < 2;
        FakeRig one {14074000}, two {50313000};
        QVERIFY (one.port () && two.port ());
        Station s {QStringLiteral ("PROFAVVIO%1").arg (++round), {&one, &two}};
        CHECK (s.prepare (profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, one.port (), 14074000),
                          {{satellite, profile (QStringLiteral ("IU8TSV"), QStringLiteral ("JN62"), kCardB, two.port (), 50313000)}}));
        CHECK (s.launch ({QStringLiteral ("--config=") + asked}));
        CHECK (s.wait (kListening + (there ? kInputB : kInputA), 120));
        CHECK (s.ready ());
        SAME (s.profiles (), (there ? QStringList {kHome, satellite + QLatin1Char ('*')} : QStringList {kHome + QLatin1Char ('*'), satellite}));
        CHECK (s.waitFor ([&] {return 1 == (there ? two : one).open ();}, 60));
        SAME ((there ? one : two).opened (), 0);   // si apre subito quello chiesto, senza passare dall'altro
        // un nome sbagliato nel collegamento sul desktop non resta un mistero
        SAME (s.verbose ().filter (kFull + QStringLiteral ("NonCEra chiesto all'avvio non c'e'")).size (), there ? 0 : 1);
        CHECK (s.silent ());
        CHECK (s.close ());
        SAME (s.saved (QStringLiteral ("MultiSettings/CurrentName")), (there ? satellite : kHome));
        SAME (s.saved (QStringLiteral ("Configuration/MyCall")), (there ? QStringLiteral ("IU8TSV") : QStringLiteral ("IU8TST")));
        SAME (s.saved (Station::groupOf (there ? kHome : satellite) + QStringLiteral ("Configuration/MyCall")),
              (there ? QStringLiteral ("IU8TST") : QStringLiteral ("IU8TSV")));
      }
  }

  void qsoToLogIsKept ()
  {
    Station s {QStringLiteral ("PROFQSO")};
    CHECK (s.start (profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, 0, 14074000),
                    {{kSecond, profile (QStringLiteral ("IU8TSU"), QStringLiteral ("JN61"), kCardB, 0, 14074000)}}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    CHECK (s.done (QStringLiteral ("scrivi dxCallEntry K1ABC")));
    CHECK (s.done (QStringLiteral ("clic logQSOButton")));
    CHECK (s.done (QStringLiteral ("aspetta LogQSO")));

    auto const position = s.verboseEnd ();
    CHECK (s.shows (QStringLiteral ("profilo ") + kSecond, QStringLiteral ("FINESTRA QMessageBox ")));
    CHECK (s.waitFor ([&] {return !s.verbose (position).filter (kFull + QStringLiteral ("cambio a %1 rifiutato: finestra Log QSO aperta").arg (kSecond)).isEmpty ();}, 30));
    CHECK (s.shows (QStringLiteral ("rispondi ok"), QStringLiteral ("FINESTRA chiusa")));
    CHECK (s.done (QStringLiteral ("aspetta LogQSO")));   // e' ancora li'
    CHECK (!s.adif ().contains (QStringLiteral ("K1ABC")));

    CHECK (s.done (QStringLiteral ("conferma LogQSO")));
    CHECK (s.waitFor ([&] {return s.adif ().contains (QStringLiteral ("K1ABC"));}, 30));
    int const from = s.log ().size ();
    CHECK (!s.switchTo (kSecond).isEmpty ());
    CHECK (s.wait (kListening + kInputB, 60, from));
    CHECK (s.silent ());
    CHECK (s.close ());
    SAME (s.adif ().count (QRegularExpression {QStringLiteral ("<call:5>K1ABC"), QRegularExpression::CaseInsensitiveOption}), 1);
  }

  // un profilo per ogni vista, e si passa da uno all'altro: IC8TEM aveva gia' trovato la compatta senza cambio profili (voce 440)
  void everyView ()
  {
    auto const with = [] (QStringList const& views) {
        auto p = profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, 0, 14074000);
        for (auto const& view : views) p.insert (QStringLiteral ("NBM/Layout/") + view, true);
        return p;
      };
    Profiles const others {{QStringLiteral ("1024"), with ({QStringLiteral ("Compact"), QStringLiteral ("View1024")})},
                           {QStringLiteral ("Colonna"), with ({QStringLiteral ("Side")})},
                           {QStringLiteral ("Compatta"), with ({QStringLiteral ("Compact")})},
                           {QStringLiteral ("JTDX"), with ({QStringLiteral ("Jtdx")})},
                           {QStringLiteral ("MSHV"), with ({QStringLiteral ("Mshv")})}};
#ifdef Q_OS_WIN
    // coi caratteri veri: con quelli finti di offscreen le scritte sono piu' larghe e la tendina della MSHV cedeva anche a 1366 punti
    if (!qEnvironmentVariableIsSet ("QT_QPA_FONTDIR")) qputenv ("QT_QPA_FONTDIR", "C:/Windows/Fonts");
#endif
    Station s {QStringLiteral ("PROFVISTE")};
    CHECK (s.start (with ({}), others));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    for (auto const& name : QStringList {kHome} + others.keys ())
      {
        if (kHome != name)
          {
            CHECK (!s.switchTo (name).isEmpty ());
            s.listen (3);   // la vista si dispone a finestra aperta
          }
        QStringList expected;
        for (auto const& one : QStringList {kHome} + others.keys ()) expected << (one == name ? one + QLatin1Char ('*') : one);
        expected.sort ();
        // una finestra a tutto schermo a 1024x768 e una a 1366x768. A 1024 punti la MSHV e la 1024, che non hanno la fascia in basso
        // (voci 440 e 528), possono non avere posto nemmeno per la tendina: resta ☰ › Profili
        for (auto const& size : {QStringLiteral ("1024 705"), QStringLiteral ("1366 705")})
          {
            CHECK (s.done (QStringLiteral ("misura ") + size));
            s.listen (2);   // i pezzi cedono il posto o tornano
            auto const places = s.places ();
            qInfo ("vista %s a %s: %s", qPrintable (name), qPrintable (size), qPrintable (places.keys ().join (QLatin1Char (' '))));
            bool const tight = size.startsWith (QLatin1String ("1024")) && (QStringLiteral ("MSHV") == name || QStringLiteral ("1024") == name);
            CHECK (places.contains (QStringLiteral ("menu")));
            CHECK (tight || places.size () > 1);
            for (auto const& names : places) SAME (names, expected);
          }
      }
    CHECK (s.silent ());
    CHECK (s.close ());
  }

  // IC8TEM-Claude (30/12, voce 847, IK3BNO): «Colore su tutte le righe» acceso di serie e, una volta sola, per chi aggiorna
  // (IC8TEM: «accendila anche per chi aggiorna, come Emiliano»); chi poi la spegne la ritrova spenta, anche cambiando tema
  // o in un profilo completo nuovo. Ogni stazione di prova e' un'istanza a parte (--rig-name) col suo .ini
  void everyLineOnOnce () {everyLine (false);}
  void everyLineClassicTheme () {everyLine (true);}

private:
  void everyLine (bool classicTheme)
  {
    QString const key = QStringLiteral ("NBM/ColorEveryLine"), theme = QStringLiteral ("NBM/Theme");
    QString const classic = QStringLiteral ("WSJT-X classico");
    auto fresh = profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, 0, 14074000);
    fresh.remove (QStringLiteral ("NBM/Defaults/Revision"));   // un'installazione nuova: le impostazioni di serie passano davvero
    auto updated = fresh;   // la 1.17.0: impostazioni di serie gia' passate, opzione spenta
    updated.insert (key, false);
    updated.insert (theme, QStringLiteral ("Chiaro"));
    updated.insert (QStringLiteral ("NBM/DecodeColors"), QStringLiteral ("chiaro-v6"));
    updated.insert (QStringLiteral ("NBM/Defaults/Revision"), 2);
    auto classicOld = fresh;
    classicOld.insert (key, false);
    classicOld.insert (theme, classic);
    auto classicNew = fresh;
    classicNew.insert (theme, classic);
    int round {classicTheme ? 2 : 0};
    for (auto const& ini : (classicTheme ? QList<QVariantMap> {classicOld, classicNew} : QList<QVariantMap> {fresh, updated}))
      {
        Station s {QStringLiteral ("PROFCOLORI%1").arg (++round)};
        CHECK (s.prepare (ini, {}));
        // un avvio: com'e' l'opzione nel registro, poi l'eventuale clic sul menu, e che cosa resta nel .ini
        auto const run = [&] (bool wanted, bool click) {
            int const from = s.log ().size ();
            qint64 const position = s.verboseEnd ();
            if (!s.launch () || !s.wait (kListening + kInputA, 120, from) || !s.ready ())
              {
                qWarning ().noquote () << "non parte:" << s.log (from).join (QLatin1Char ('\n'));
                return false;
              }
            auto const state = [&] {
                auto const lines = s.verbose (position).filter (QStringLiteral ("Colori: tutte le righe "));
                return lines.isEmpty () ? QString {} : lines.last ().section (QStringLiteral ("tutte le righe "), 1).section (QLatin1Char (','), 0, 0);
              };
            if (state () != (wanted ? QStringLiteral ("true") : QStringLiteral ("false")))
              {
                qWarning ().noquote () << "opzione attesa" << wanted << "nel registro:" << s.verbose (position).filter (QStringLiteral ("Colori")).join (QLatin1Char ('\n'));
                return false;
              }
            if (click)
              {
                if (!s.done (QStringLiteral ("azione ") + key)) return false;
                if (!s.waitFor ([&] {return state () == (wanted ? QStringLiteral ("false") : QStringLiteral ("true"));}, 30)) return false;
              }
            bool const closed = s.close ();
            auto const kept = s.saved (key);
            if (closed && kept == (wanted != click ? QStringLiteral ("true") : QStringLiteral ("false"))) return true;
            qWarning ().noquote () << "chiuso" << closed << "opzione nel .ini" << kept;
            return false;
          };
        CHECK (run (true, true));     // accesa; poi l'operatore la spegne
        CHECK (run (false, false));   // al riavvio resta spenta
        // cambio di tema: dal chiaro allo scuro, e dal classico, che non ha ancora avuto le impostazioni di serie
        if (1 != round)
          {
            CHECK (s.saveTheme (2 == round ? QStringLiteral ("Notte") : QStringLiteral ("Chiaro")));
            CHECK (run (false, false));
          }
        if (2 == round)
          {
            CHECK (run (false, true));    // e si riaccende quando vuole
            CHECK (run (true, false));
          }
      }
  }

private Q_SLOTS:
  // un profilo completo nuovo e' una copia: tiene la scelta fatta, e passarci non la cambia
  void everyLineProfiles ()
  {
    QString const key = QStringLiteral ("NBM/ColorEveryLine");
    auto updated = profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, 0, 14074000);
    updated.insert (key, false);
    // voce 850: tema scuro col verde del «gia' lavorato». Nel primo e' quello vecchio di serie, nel secondo lo ha scelto l'operatore
    QString const green = QStringLiteral ("NBM/WorkedColor"), mine = QStringLiteral ("#128034");
    updated.insert (QStringLiteral ("NBM/Theme"), QStringLiteral ("Notte"));
    updated.insert (QStringLiteral ("NBM/DecodeColors"), QStringLiteral ("scuro-v6"));
    updated.insert (green, QStringLiteral ("#00bf00"));
    auto chosen = updated;
    chosen.insert (QStringLiteral ("NBM/ColorEveryLineOnce"), true);
    updated.insert (green, mine);
    auto const renewed = [] (Station const& s) {return s.verbose ().filter (QStringLiteral ("dei temi scuri rinnovato, 1 chiavi (voce 850)")).size ();};
    Station s {QStringLiteral ("PROFCOLORI9")};
    CHECK (s.start (chosen, {{kSecond, updated}}));   // il secondo non e' ancora stato aperto con la 1.18.0
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    SAME (s.saved (key), QStringLiteral ("false"));
    SAME (renewed (s), 1);
    CHECK (s.shows (QStringLiteral ("azione nbmActProfManage"), QStringLiteral ("[nbmFullProfilesDialog]")));
    CHECK (s.shows (QStringLiteral ("clic nbmFullProfNew"), QStringLiteral ("[nbmFullProfName]")));
    CHECK (s.done (QStringLiteral ("scrivi nbmFullProfNameEdit Terzo")));
    CHECK (s.done (QStringLiteral ("clic nbmFullProfNow")));
    CHECK (s.shows (QStringLiteral ("ok"), QStringLiteral ("[nbmFullProfilesDialog]")));
    SAME (s.savedProfile (QStringLiteral ("Terzo")).value (key).toString (), QStringLiteral ("false"));
    CHECK (s.done (QStringLiteral ("clic nbmFullProfClose")));
    CHECK (!s.switchTo (QStringLiteral ("Terzo")).isEmpty ());
    CHECK (!s.switchTo (kSecond).isEmpty ());
    CHECK (s.silent ());
    CHECK (s.close ());
    SAME (s.savedProfile (QStringLiteral ("Terzo")).value (key).toString (), QStringLiteral ("false"));
    SAME (s.savedProfile (kHome).value (key).toString (), QStringLiteral ("false"));
    SAME (s.saved (key), QStringLiteral ("true"));   // il secondo si accende la prima volta che si apre
    SAME (s.saved (green), mine);                    // e il suo colore resta
    SAME (renewed (s), 1);
    SAME (s.savedProfile (kHome).value (green).value<QColor> ().name (), QStringLiteral ("#1a441a"));
  }

  void newRenameDelete ()
  {
    QString const list = QStringLiteral ("[nbmFullProfilesDialog]"), nameWindow = QStringLiteral ("[nbmFullProfName]");
    QString const pick = QStringLiteral ("voce nbmFullProfilesList "), type = QStringLiteral ("scrivi nbmFullProfNameEdit ");
    QString const third = QStringLiteral ("Terzo"), home = QStringLiteral ("Casa nuova");
    QString const renamed = QStringLiteral ("Radio & due"), stored = QStringLiteral ("Radio && due");   // nel .ini, come WSJT-X
    QString const call = QStringLiteral ("Configuration/MyCall"), current = QStringLiteral ("MultiSettings/CurrentName");
    auto const a = profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, 0, 14074000);
    Station s {QStringLiteral ("PROFFINESTRA")};
    CHECK (s.start (a, {}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    SAME (s.profiles (), QStringList {kHome + QLatin1Char ('*')});
    CHECK (s.shows (QStringLiteral ("azione nbmActProfManage"), list));

    // nuovo: una copia di quello in uso; senza la spunta non ci si passa
    auto const create = [&] (QString const& name) {
        return s.shows (QStringLiteral ("clic nbmFullProfNew"), nameWindow) && s.done (type + name)
          && s.done (QStringLiteral ("clic nbmFullProfNow")) && s.shows (QStringLiteral ("ok"), list);
      };
    CHECK (create (kSecond));
    auto const copy = s.savedProfile (kSecond);
    // com'e' adesso, non com'era all'avvio: con una prova compilata altrove NBM/SelfTestVersion e' un'altra e il programma l'aggiorna
    for (auto const& key : a.keys ())
      if (!copy.contains (key) || copy.value (key).toString () != s.saved (key)) QFAIL (qPrintable (key + QStringLiteral (" non copiata")));
    SAME (copy.value (call).toString (), QStringLiteral ("IU8TST"));
    SAME (copy.value (kUnknown).toString (), QStringLiteral ("IU8TST"));
    SAME (s.saved (current), kHome);

    // un nome gia' usato, anche con altre maiuscole, non passa: la finestra resta aperta
    CHECK (s.shows (QStringLiteral ("clic nbmFullProfNew"), nameWindow));
    CHECK (s.done (type + kHome.toUpper ()));
    int const refused = s.log ().size ();
    CHECK (s.done (QStringLiteral ("ok")));
    s.listen (2);
    SAME (s.count (QStringLiteral ("FINESTRA"), refused), 0);
    CHECK (s.shows (QStringLiteral ("annulla"), list));
    CHECK (s.savedProfile (kHome.toUpper ()).isEmpty ());

    // rinomina: le impostazioni ci sono tutte, col nome nuovo
    CHECK (s.done (pick + kSecond));
    CHECK (s.shows (QStringLiteral ("clic nbmFullProfRename"), nameWindow));
    CHECK (s.done (type + renamed));
    CHECK (s.shows (QStringLiteral ("ok"), list));
    CHECK (s.savedProfile (kSecond).isEmpty ());
    SAME (s.savedProfile (stored), copy);

    // elimina: con «No» resta, con «Si'» sparisce solo lui
    CHECK (create (third));
    CHECK (s.shows (QStringLiteral ("clic nbmFullProfDelete"), QStringLiteral ("FINESTRA QMessageBox ")));
    CHECK (s.shows (QStringLiteral ("rispondi no"), list));
    SAME (s.savedProfile (third).value (call).toString (), QStringLiteral ("IU8TST"));
    CHECK (s.shows (QStringLiteral ("clic nbmFullProfDelete"), QStringLiteral ("FINESTRA QMessageBox ")));
    CHECK (s.shows (QStringLiteral ("rispondi si"), list));
    CHECK (s.savedProfile (third).isEmpty ());
    SAME (s.savedProfile (stored), copy);

    // quello in uso non si elimina, ma si rinomina
    CHECK (s.done (pick + kHome));
    int const inUse = s.log ().size ();
    CHECK (s.done (QStringLiteral ("clic nbmFullProfDelete")));
    s.listen (2);
    SAME (s.count (QStringLiteral ("FINESTRA"), inUse), 0);
    CHECK (s.shows (QStringLiteral ("clic nbmFullProfRename"), nameWindow));
    CHECK (s.done (type + home));
    CHECK (s.shows (QStringLiteral ("ok"), list));
    SAME (s.saved (current), home);
    SAME (s.saved (call), QStringLiteral ("IU8TST"));

    // e da qui si passa a un altro
    CHECK (s.done (pick + renamed));
    auto const position = s.verboseEnd ();
    CHECK (s.done (QStringLiteral ("clic nbmFullProfSwitch")));
    CHECK (s.waitFor ([&] {return !s.verbose (position).filter (kFull + renamed + QStringLiteral (" pronto in ")).isEmpty ();}, 120));
    SAME (s.profiles (), (QStringList {home, stored + QLatin1Char ('*')}));
    CHECK (s.silent ());
    CHECK (s.close ());
    SAME (s.saved (current), stored);
    SAME (s.saved (Station::groupOf (home) + call), QStringLiteral ("IU8TST"));
    SAME (s.saved (Station::groupOf (home) + kUnknown), QStringLiteral ("IU8TST"));
  }

  // IC8TEM-Claude (29/12, voce 825, DK5EW: «errori nella creazione profili per ic9700 e ftdx10»)
  void ic9700AndFtdx10 ()
  {
    QString const icom = QStringLiteral ("IC-9700"), yaesu = QStringLiteral ("FTDX-10");
    auto const configuration = [] (char const * key) {return QStringLiteral ("Configuration/") + QLatin1String (key);};
    auto a = profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, 0, 144174000);
    a.insert (QStringLiteral ("MultiSettings/CurrentName"), icom);
    a.insert (configuration ("Rig"), QStringLiteral ("Icom IC-9700"));
    a.insert (configuration ("CATSerialPort"), QStringLiteral ("COM251"));   // non esiste: nessuna porta vera si apre
    a.insert (configuration ("CATSerialRate"), 115200);
    a.insert (configuration ("PTTMethod"), QStringLiteral ("PTT_method_DTR"));   // voce 845: anche il PTT e la sua porta
    a.insert (configuration ("PTTport"), QStringLiteral ("COM253"));
    a.insert (configuration ("SplitMode"), QStringLiteral ("split_mode_emulate"));
    Station s {QStringLiteral ("PROFICOMYAESU")};
    CHECK (s.start (a, {}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());

    // nuovo, con la spunta «passa subito»
    auto const position = s.verboseEnd ();
    CHECK (s.shows (QStringLiteral ("azione nbmActProfManage"), QStringLiteral ("[nbmFullProfilesDialog]")));
    CHECK (s.shows (QStringLiteral ("clic nbmFullProfNew"), QStringLiteral ("[nbmFullProfName]")));
    CHECK (s.done (QStringLiteral ("scrivi nbmFullProfNameEdit ") + yaesu));
    CHECK (s.done (QStringLiteral ("ok")));
    CHECK (s.waitFor ([&] {return !s.verbose (position).filter (kFull + yaesu + QStringLiteral (" pronto in ")).isEmpty ();}, 120));
    SAME (s.profiles (), (QStringList {yaesu + QLatin1Char ('*'), icom}));

    // la sua radio e la sua scheda
    int const settings = s.log ().size ();
    s.command (QStringLiteral ("azione actionSettings"));
    CHECK (s.done (QStringLiteral ("tendina rig_combo_box Yaesu FTDX-10")));
    CHECK (s.done (QStringLiteral ("tendina CAT_port_combo_box COM252")));
    CHECK (s.done (QStringLiteral ("tendina CAT_serial_baud_combo_box 38400")));
    CHECK (s.done (QStringLiteral ("tendina PTT_port_combo_box COM254")));
    CHECK (s.done (QStringLiteral ("clic PTT_RTS_radio_button")));
    CHECK (s.done (QStringLiteral ("clic split_rig_radio_button")));
    CHECK (s.done (QStringLiteral ("scegli ") + kInputB.mid (2)));
    CHECK (s.done (QStringLiteral ("ok")));
    CHECK (s.wait (QStringLiteral ("FINESTRA chiusa"), 60, settings));
    CHECK (s.wait (kListening + kInputB, 60, settings));

    auto const isIcom = [&] (QString const& name) {
        auto const group = name.isEmpty () ? name : Station::groupOf (name);
        return s.saved (group + configuration ("Rig")) == QLatin1String ("Icom IC-9700")
          && s.saved (group + configuration ("CATSerialPort")) == QLatin1String ("COM251")
          && s.saved (group + configuration ("CATSerialRate")) == QLatin1String ("115200")
          && s.savedSplit (name, "split_mode_emulate")
          && s.savedType (name, "PTTMethod", "PTT_method_DTR")
          && s.saved (group + configuration ("PTTport")) == QLatin1String ("COM253")
          && s.saved (group + configuration ("SoundOutName")) == kCardA
          && s.saved (group + configuration ("SoundInName")) == kCardA;
      };
    auto const isYaesu = [&] (QString const& name) {
        auto const group = name.isEmpty () ? name : Station::groupOf (name);
        return s.saved (group + configuration ("Rig")) == QLatin1String ("Yaesu FTDX-10")
          && s.saved (group + configuration ("CATSerialPort")) == QLatin1String ("COM252")
          && s.saved (group + configuration ("CATSerialRate")) == QLatin1String ("38400")
          && s.savedSplit (name, "split_mode_rig")
          && s.savedType (name, "PTTMethod", "PTT_method_RTS")
          && s.saved (group + configuration ("PTTport")) == QLatin1String ("COM254")
          && s.saved (group + configuration ("SoundOutName")) == kCardB
          && s.saved (group + configuration ("SoundInName")) == kCardB;
      };
    CHECK (s.waitFor ([&] {return isYaesu ({});}, 30));
    CHECK (isIcom (icom));

    // andata e ritorno, con le due radio che non rispondono
    CHECK (!s.switchTo (icom).isEmpty ());
    CHECK (isIcom ({}));
    CHECK (isYaesu (yaesu));
    CHECK (!s.switchTo (yaesu).isEmpty ());
    CHECK (isYaesu ({}));
    CHECK (isIcom (icom));
    CHECK (s.silent ());
    CHECK (s.close ());

    // e dopo un riavvio
    s.forget ();
    int const again = s.log ().size ();
    CHECK (s.launch ());
    CHECK (s.wait (kListening + kInputB, 120, again));
    CHECK (s.ready ());
    SAME (s.profiles (), (QStringList {yaesu + QLatin1Char ('*'), icom}));
    CHECK (isYaesu ({}));
    CHECK (isIcom (icom));
    CHECK (s.silent ());
    CHECK (s.close ());
  }

  void plusLeadsToTheRadioProfile ()
  {
    QString const light = QStringLiteral ("[nbmLightProfDialog]"), nameWindow = QStringLiteral ("[nbmFullProfName]");
    QString const yaesu = QStringLiteral ("FTDX-10");
    auto a = profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, 0, 14074000);
    Station s {QStringLiteral ("PROFPIU")};
    CHECK (s.start (a, {}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    QString const size = QStringLiteral ("NbmMultiSettingsShared/SubProfiles/List/size");
    SAME (s.saved (size), QStringLiteral ("1"));

    // solo il nome di una radio: nominativo e locatore sono gia' quelli in uso, e un secondo profilo uguale non cambierebbe niente
    CHECK (s.shows (QStringLiteral ("clic nbmProfHeaderPlus"), light));
    CHECK (s.done (QStringLiteral ("scrivi nbmLightProfName ") + yaesu));
    int const refused = s.log ().size ();
    CHECK (s.done (QStringLiteral ("ok")));
    s.listen (2);
    SAME (s.count (QStringLiteral ("FINESTRA"), refused), 0);
    SAME (s.saved (size), QStringLiteral ("1"));

    // da qui al profilo con la sua radio, col nome gia' scritto
    CHECK (s.shows (QStringLiteral ("clic nbmLightProfRadio"), nameWindow));
    auto const position = s.verboseEnd ();
    CHECK (s.done (QStringLiteral ("ok")));
    CHECK (s.waitFor ([&] {return !s.verbose (position).filter (kFull + yaesu + QStringLiteral (" pronto in ")).isEmpty ();}, 120));
    SAME (s.profiles (), (QStringList {kHome, yaesu + QLatin1Char ('*')}));

    // un nominativo diverso si aggiunge come sempre
    CHECK (s.shows (QStringLiteral ("clic nbmProfHeaderPlus"), light));
    CHECK (s.done (QStringLiteral ("scrivi nbmLightProfName Portatile")));
    CHECK (s.done (QStringLiteral ("scrivi nbmLightProfCall IU8TST/P")));
    int const added = s.log ().size ();
    CHECK (s.done (QStringLiteral ("ok")));
    CHECK (s.wait (QStringLiteral ("FINESTRA chiusa"), 30, added));
    SAME (s.saved (size), QStringLiteral ("2"));
    CHECK (s.silent ());
    CHECK (s.close ());
  }

  // IC8TEM-Claude (30/12, voce 845, DK5EW: «when I switch from Profile 2 to Profile 1, it says IC-9700, but the CAT settings are still set to
  // the FTDX10»)
  void lightTurnsIntoRadioProfile ()
  {
    QString const code = QStringLiteral ("NBM/Upload/Qrz"), account = QStringLiteral ("Configuration/CloudLogKeyAccount");
    auto a = twoLights (profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, 0, 14074000), 0);
    a.insert (account, QStringLiteral ("NBMODES-prova/845"));   // dove sta la password, che resta nel portachiavi
    Station s {QStringLiteral ("PROFTRASFORMA")};
    CHECK (s.start (a, {}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    auto const lights = [&] {return s.saved (kLights + QStringLiteral ("size"));};
    auto const first = [&] {return s.saved (kLights + QStringLiteral ("1/Name"));};
    SAME (lights (), QStringLiteral ("2"));

    // con «Annulla» non cambia niente
    CHECK (s.shows (QStringLiteral ("azione nbmActProfToRadio"), QStringLiteral ("[nbmFullProfName]")));
    int const cancelled = s.log ().size ();
    CHECK (s.done (QStringLiteral ("annulla")));
    CHECK (s.wait (QStringLiteral ("FINESTRA chiusa"), 30, cancelled));
    SAME (lights (), QStringLiteral ("2"));
    SAME (s.profiles (), QStringList {kHome + QLatin1Char ('*')});

    auto const turn = [&] (QString const& name) {
        auto const position = s.verboseEnd ();
        return s.shows (QStringLiteral ("azione nbmActProfToRadio"), QStringLiteral ("[nbmFullProfName]"))
          && s.done (QStringLiteral ("ok"))   // il nome e' gia' scritto
          && s.waitFor ([&] {return !s.verbose (position).filter (kFull + name + QStringLiteral (" pronto in ")).isEmpty ();}, 120);
      };
    CHECK (turn (kIcom));
    SAME (s.profiles (), (QStringList {kHome, kIcom + QLatin1Char ('*')}));
    SAME (lights (), QStringLiteral ("1"));
    SAME (first (), kYaesu);
    for (auto const& key : {account, code, kUnknown, QStringLiteral ("Configuration/MyCall"), QStringLiteral ("Configuration/SoundInName")})
      {
        SAME (s.saved (key), a.value (key).toString ());
        SAME (s.saved (Station::groupOf (kHome) + key), a.value (key).toString ());
      }

    // e l'altro. Il nominativo resta, perche' i profili lo usano ancora
    CHECK (turn (kYaesu));
    SAME (s.profiles (), (QStringList {kHome, kYaesu + QLatin1Char ('*'), kIcom}));
    SAME (lights (), QStringLiteral ("1"));
    SAME (first (), QStringLiteral ("IU8TST"));
    CHECK (!s.switchTo (kIcom).isEmpty ());
    SAME (lights (), QStringLiteral ("1"));
    CHECK (s.silent ());
    CHECK (s.close ());
  }

  void settingsTellAboutTheRadio ()
  {
    FakeRig one {144174000}, two {14074000};
    QVERIFY (one.port () && two.port ());
    auto const address = [] (FakeRig const& rig) {return QStringLiteral ("127.0.0.1:%1").arg (rig.port ());};
    QString const port = QStringLiteral ("Configuration/CATNetworkPort"), in = QStringLiteral ("Configuration/SoundInName")
      , out = QStringLiteral ("Configuration/SoundOutName"), home = Station::groupOf (kHome);
    auto const a = twoLights (profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, one.port (), 144174000), 1);
    Station s {QStringLiteral ("PROFAVVISO"), {&one, &two}};
    CHECK (s.start (a, {}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    CHECK (s.settled (one, 144174000));

    CHECK (setRadio (s, address (two), kCardB, true));
    CHECK (s.shows (QStringLiteral ("rispondi si"), QStringLiteral ("[nbmFullProfName]")));
    // con «Annulla» sul nome la radio di prima non si perde: l'avviso torna
    CHECK (s.shows (QStringLiteral ("annulla"), kIcom + QStringLiteral (", ") + kYaesu));
    CHECK (s.shows (QStringLiteral ("rispondi si"), QStringLiteral ("[nbmFullProfName]")));
    auto const position = s.verboseEnd ();
    int const from = s.log ().size ();
    CHECK (s.done (QStringLiteral ("ok")));
    CHECK (s.waitFor ([&] {return !s.verbose (position).filter (kFull + kYaesu + QStringLiteral (" pronto in ")).isEmpty ();}, 120));
    CHECK (s.wait (kListening + kInputB, 60, from));
    SAME (s.profiles (), (QStringList {kHome, kYaesu + QLatin1Char ('*')}));
    SAME (s.saved (port), address (two));
    SAME (s.saved (in), kCardB);
    SAME (s.saved (out), kCardB);
    // il profilo di prima ha di nuovo la sua radio
    SAME (s.saved (home + port), address (one));
    SAME (s.saved (home + in), kCardA);
    SAME (s.saved (home + out), kCardA);
    SAME (s.saved (home + QStringLiteral ("Common/DialFreq")), QStringLiteral ("144174000"));
    CHECK (s.waitFor ([&] {return 1 == two.open () && 0 == one.open ();}, 60));

    int const back = s.log ().size ();
    CHECK (!s.switchTo (kHome).isEmpty ());
    CHECK (s.wait (kListening + kInputA, 60, back));
    CHECK (s.waitFor ([&] {return 1 == one.open () && 0 == two.open ();}, 60));
    CHECK (s.settled (one, 144174000));   // la sua frequenza, non quella dell'altra radio
    SAME (s.saved (port), address (one));
    SAME (s.saved (Station::groupOf (kYaesu) + port), address (two));
    CHECK (s.silent ());
    CHECK (s.close ());
    SAME (s.saved (port), address (one));
  }

  void settingsTellOnlyOnce ()
  {
    FakeRig one {144174000}, two {14074000};
    QVERIFY (one.port () && two.port ());
    auto const address = [] (FakeRig const& rig) {return QStringLiteral ("127.0.0.1:%1").arg (rig.port ());};
    Station s {QStringLiteral ("PROFAVVISOUNO"), {&one, &two}};
    CHECK (s.start (twoLights (profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, one.port (), 144174000), 1), {}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    CHECK (s.waitFor ([&] {return 1 == one.open ();}, 60));

    CHECK (setRadio (s, address (two), kCardB, true));
    int const answered = s.log ().size ();
    CHECK (s.done (QStringLiteral ("rispondi no")));
    CHECK (s.wait (QStringLiteral ("FINESTRA chiusa"), 30, answered));
    SAME (s.profiles (), QStringList {kHome + QLatin1Char ('*')});
    SAME (s.saved (QStringLiteral ("Configuration/CATNetworkPort")), address (two));
    CHECK (setRadio (s, address (one), kCardA, false));
    CHECK (s.waitFor ([&] {return 1 == one.open () && 0 == two.open ();}, 60));
    CHECK (s.silent ());
    CHECK (s.close ());
  }

  void tenSwitches ()
  {
    FakeRig one {14074000}, two {50313000};
    QVERIFY (one.port () && two.port ());
    Station s {QStringLiteral ("PROFDIECI"), {&one, &two}};
    CHECK (s.start (profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, one.port (), 14074000),
                    {{kSecond, profile (QStringLiteral ("IU8TSU"), QStringLiteral ("JN61"), kCardB, two.port (), 50313000)}}));
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    // i decoder aperti di solito: ogni tanto ce n'e' uno in piu', quello della fase tardiva, che poi finisce
    QString const decoder = QStringLiteral (NBM_DECODER_EXE ".exe");
    int decoders = s.children (decoder);
    s.waitFor ([&] {decoders = qMin (decoders, s.children (decoder)); return false;}, 5);
    decoders = qMax (1, decoders);

    QRegularExpression const measured {QStringLiteral (" pronto in (\\d+) ms.* memoria (\\d+) MB")};
    QVector<int> mb;
    for (int n = 1; n <= 10; ++n)
      {
        bool const second = n % 2;
        auto const& now = second ? two : one;
        auto const& left = second ? one : two;
        auto const input = second ? kInputB : kInputA;
        int const from = s.log ().size ();
        auto const match = measured.match (s.switchTo (second ? kSecond : kHome));
        CHECK (match.hasMatch ());
        CHECK (s.wait (kListening + input, 60, from));
        CHECK (s.waitFor ([&] {return 1 == now.open () && 0 == left.open ();}, 60));
        mb << match.captured (2).toInt ();
        qInfo ("MISURA cambio %d: %d ms, %d MB; di nuovo in ascolto dopo %d ms", n, match.captured (1).toInt (), mb.last (),
               s.between (QStringLiteral ("COMANDO profilo "), kListening + input, from));
      }
    SAME (s.inputs (), QStringList {kInputA});
    s.listen (8);   // l'ultimo decoder e' partito di sicuro
    CHECK (s.waitFor ([&] {return s.children (decoder) <= decoders;}, 40));
    qInfo ("MISURA dal terzo al decimo cambio: %+d MB; decoder aperti: %d prima, %d dopo (-1 = non contati)", mb.at (9) - mb.at (2),
           decoders, s.children (decoder));
    CHECK (mb.at (2) > 0 && mb.at (9) - mb.at (2) < 40);
    CHECK (s.silent ());
    CHECK (s.close ());
  }

  void blockedRadioRestarts () {closeThatStops (true);}
  void stuckCloseRestarts () {closeThatStops (false);}

private:
  // si cambia profilo e la chiusura si ferma: sulla radio di prima, che non risponde piu', o dopo
  void closeThatStops (bool onTheRadio)
  {
#ifdef Q_OS_WIN
    FakeRig one {14074000}, two {50313000};
    QVERIFY (one.port () && two.port ());
    auto const a = profile (QStringLiteral ("IU8TST"), QStringLiteral ("JN70"), kCardA, one.port (), 14074000);
    auto const b = profile (QStringLiteral ("IU8TSU"), QStringLiteral ("JN61"), kCardB, two.port (), 50313000);
    Station s {onTheRadio ? QStringLiteral ("PROFMUTA") : QStringLiteral ("PROFFERMA"), {&one, &two}};
    CHECK (s.start (a, {{kSecond, b}}));
    Restarted restarted {s.pid (), QFileInfo {qEnvironmentVariable ("NBM_AUDIO_PROGRAM")}.fileName ()};
    CHECK (s.wait (kListening + kInputA, 120));
    CHECK (s.ready ());
    CHECK (s.settled (one, 14074000));

    if (onTheRadio) one.mute ();
    else CHECK (s.done (QStringLiteral ("inceppa")));
    int const from = s.log ().size ();
    auto const position = s.verboseEnd ();
    CHECK (s.done (QStringLiteral ("profilo ") + kSecond));
    s.forget ();
    QElapsedTimer clock;
    clock.start ();
    CHECK (s.gone (onTheRadio ? 60 : 100));
    int const out = int (clock.elapsed ());

    // ce n'e' uno nuovo, uno solo, col profilo scelto: la sua radio e la sua scheda
    SAME (restarted.count (), 1);
    auto const until = [&restarted] (std::function<bool ()> const& condition, int seconds) {
        for (int i = 0; i < seconds * 4 && restarted.running (); ++i)
          {
            if (condition ()) return true;
            QTest::qSleep (250);
          }
        return false;
      };
    CHECK (until ([&] {return s.count (kListening + kInputB, from) > 0;}, 120));
    CHECK (until ([&] {return 1 == two.open () && two.reads () >= 5 && 50313000 == two.hz ();}, 90));
    qInfo ("MISURA uscito dopo %d ms, di nuovo in ascolto dopo %d ms", out,
           s.between (QStringLiteral ("COMANDO profilo "), kListening + kInputB, from));
    auto const said = s.verbose (position);
    SAME (said.filter (onTheRadio ? QStringLiteral ("non si e' fermato entro 10 s") : QStringLiteral ("Chiusura: non finita entro")).size (), 1);
    SAME (said.filter (kFull + QStringLiteral ("chiusura bloccata, NBMODES riparte con ") + kSecond).size (), 1);
    SAME (one.open (), 0);
    SAME (restarted.count (), 1);
    // il decoder di prima non resta aperto
    CHECK (until ([&] {return 0 == s.children (QStringLiteral (NBM_DECODER_EXE ".exe"));}, 40));

    // si chiude come sempre, e nel .ini ognuno ha le sue impostazioni
    s.command (QStringLiteral ("chiudi"));
    CHECK (restarted.closed (60));
    CHECK (s.silent ());
    SAME (s.saved (QStringLiteral ("MultiSettings/CurrentName")), kSecond);
    for (auto const& key : {QStringLiteral ("Configuration/MyCall"), QStringLiteral ("Configuration/MyGrid"),
                            QStringLiteral ("Configuration/CATNetworkPort"), QStringLiteral ("Configuration/SoundInName"), kUnknown})
      {
        SAME (s.saved (key), b.value (key).toString ());
        SAME (s.saved (Station::groupOf (kHome) + key), a.value (key).toString ());
      }
#else
    Q_UNUSED (onTheRadio);
    QSKIP ("solo su Windows");
#endif
  }
};

QTEST_GUILESS_MAIN (TestNbmProfiles)

#include "test_nbm_profiles.moc"
