#include "WSJTXLogging.hpp"

#include <string>
#include <exception>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

#include <boost/version.hpp>
#include <boost/log/core.hpp>
#include <boost/log/attributes/value_extraction.hpp>
#include <boost/log/utility/exception_handler.hpp>
#include <boost/log/trivial.hpp>
#include <boost/log/utility/setup/from_settings.hpp>
#include <boost/log/utility/setup/settings.hpp>
#include <boost/container/flat_map.hpp>

#include <QtGlobal>
#ifdef Q_OS_WIN
#include <boost/log/sinks/text_file_backend.hpp>
#include <boost/log/sinks/async_frontend.hpp>
#include <boost/log/sinks/sync_frontend.hpp>
#include <boost/log/expressions.hpp>
#include <boost/log/expressions/formatters/date_time.hpp>
#include <boost/log/expressions/predicates/channel_severity_filter.hpp>
#include <boost/log/support/date_time.hpp>
#include <boost/date_time/posix_time/posix_time.hpp>
#include <boost/date_time/gregorian/greg_day.hpp>
#endif
#include <QDir>
#include <QFile>
#include <QLockFile>
#include <QThread>
#include <QTextStream>
#include <QString>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QMessageLogContext>
#include <QApplication>

#include "Logger.hpp"
#include "qt_helpers.hpp"
#include "NbmVerboseRest.hpp"

namespace logging = boost::log;
namespace trivial = logging::trivial;
namespace container = boost::container;
#ifdef Q_OS_WIN
namespace keywords = logging::keywords;
namespace expr = logging::expressions;
namespace sinks = logging::sinks;
namespace posix_time = boost::posix_time;
namespace gregorian = boost::gregorian;

BOOST_LOG_ATTRIBUTE_KEYWORD(severity, "Severity", trivial::severity_level)
BOOST_LOG_ATTRIBUTE_KEYWORD(channel, "Channel", std::string)
#endif

namespace
{
  // Top level exception handler that gets exceptions from filters and
  // formatters.
  struct exception_handler
  {
    typedef void result;

    void operator () (std::runtime_error const& e) const
    {
      std::cout << "std::runtime_error: " << e.what () << std::endl;
    }
    void operator () (std::logic_error const& e) const
    {
      std::cout << "std::logic_error: " << e.what () << std::endl;
      throw;
    }
  };

  // Reroute Qt messages to the system logger
  void qt_log_handler (QtMsgType type, QMessageLogContext const& context, QString const& msg)
  {
    // Convert Qt message types to logger severities
    auto severity = trivial::trace;
    switch (type)
      {
      case QtDebugMsg: severity = trivial::debug; break;
      case QtInfoMsg: severity = trivial::info; break;
      case QtWarningMsg: severity = trivial::warning; break;
      case QtCriticalMsg: severity = trivial::error; break;
      case QtFatalMsg: severity = trivial::fatal; break;
      }
    // Map non-default Qt categories to logger channels, Qt logger
    // context is mapped to the appropriate logger attributes.
    auto log = sys::get ();
    std::string file;
    std::string function;
    if (context.file)
      {
        file = context.file;
      }
    if (context.function)
      {
        function = context.function;
      }
    if (!context.category || !qstrcmp (context.category, "default"))
      {
        BOOST_LOG_SEV (log, severity)
          << boost::log::add_value ("Line", context.line)
          << boost::log::add_value ("File", file)
          << boost::log::add_value ("Function", function)
          << msg.toStdString ();
      }
    else
      {
        BOOST_LOG_SEV (log, severity)
          << boost::log::add_value ("Line", context.line)
          << boost::log::add_value ("File", file)
          << boost::log::add_value ("Function", function)
          << context.category << ": " << msg.toStdString ();
      }
  }

#ifdef Q_OS_WIN
  std::wstring log_string (QString const& value) { return value.toStdWString (); }
#else
  using log_settings = logging::settings;
  std::string log_string (QString const& value) { return value.toUtf8 ().toStdString (); }
#endif

#ifdef Q_OS_WIN
  void add_nbm_verbose_sink (QDir const& app_data);

#ifdef NBM_VERBOSE_LOG
  // IC8TEM-Claude (30/12, voce 885, IC8TEM: registro dettagliato «a gruppi ogni 2 s, errori e avvisi subito»): prima ogni
  // riga andava su disco da sola, circa 125 scritture per periodo FT8. Il thread dorme finche' non arriva una riga, poi dopo
  // 2 s scrive tutto quello che si e' accumulato: funziona anche con la finestra ferma, che e' quando il registro serve
  class verbose_flusher final
  {
  public:
    explicit verbose_flusher (std::function<void ()> flush)
      : flush_ {std::move (flush)}
      , thread_ {[this] {run ();}}
    {
    }

    ~verbose_flusher ()
    {
      {
        std::lock_guard<std::mutex> lock {mutex_};
        stop_ = true;
      }
      changed_.notify_one ();
      thread_.join ();
    }

    void line_written ()   // da ogni thread che scrive nel registro
    {
      if (pending_.exchange (true)) return;
      {std::lock_guard<std::mutex> lock {mutex_};}
      changed_.notify_one ();
    }

  private:
    void run ()
    {
      std::unique_lock<std::mutex> lock {mutex_};
      while (!stop_)
        {
          changed_.wait (lock, [this] {return stop_ || pending_;});
          changed_.wait_for (lock, std::chrono::seconds {2}, [this] {return stop_;});
          pending_ = false;
          lock.unlock ();
          flush_ ();
          lock.lock ();
        }
    }

    std::function<void ()> flush_;
    std::mutex mutex_;
    std::condition_variable changed_;
    std::atomic<bool> pending_ {false};
    bool stop_ {false};
    std::thread thread_;   // per ultimo: parte quando il resto e' pronto
  };

  std::unique_ptr<verbose_flusher> flusher;

  class verbose_backend final
    : public sinks::text_file_backend
  {
  public:
    using sinks::text_file_backend::text_file_backend;

    void consume (logging::record_view const& record, string_type const& line)
    {
      sinks::text_file_backend::consume (record, line);
      auto const level = record[severity];
      if (level && level.get () >= trivial::warning) flush ();   // e con lei tutte le righe di prima
      else if (flusher) flusher->line_written ();
    }
  };

  boost::shared_ptr<sinks::synchronous_sink<verbose_backend>> verbose_sink;

  // le righe degli altri threads passano da consume () col blocco del registro: il thread si stacca con lo stesso blocco
  void stop_verbose_flusher ()
  {
    if (!verbose_sink) return;
    std::unique_ptr<verbose_flusher> last;
    {
      auto const backend = verbose_sink->locked_backend ();
      last = std::move (flusher);
    }
    last.reset ();   // scrive quello che manca e finisce
    verbose_sink.reset ();
  }
#endif

  void default_log_config (QDir const& app_data)
  {
    auto core = logging::core::get ();

    //
    // Define sinks, filters, and formatters using expression
    // templates for efficiency.
    //

    Logger::init ();          // Basic setup of attributes

    //
    // Sink intended for general use that passes everything above
    // selected severity levels per channel. Log file is appended
    // between sessions and rotated to limit storage space usage.
    //
    auto sys_sink = boost::make_shared<sinks::asynchronous_sink<sinks::text_file_backend>>
      (
       keywords::auto_flush = false
#if BOOST_VERSION / 100 >= 1070
       , keywords::file_name = app_data.absoluteFilePath ("wsjtx_syslog.log").toStdWString ()
       , keywords::target_file_name =
#else
       , keywords::file_name =
#endif
       app_data.absoluteFilePath ("logs/wsjtx_syslog_%Y-%m.log").toStdWString ()
       , keywords::time_based_rotation = sinks::file::rotation_at_time_point (gregorian::greg_day (1), 0, 0, 0)
       , keywords::open_mode = std::ios_base::out | std::ios_base::app
#if BOOST_VERSION / 100 >= 1063
       , keywords::enable_final_rotation = false
#endif
       );

    sys_sink->locked_backend ()->set_file_collector
      (
       sinks::file::make_collector
       (
        keywords::max_size = 5 * 1024 * 1024
        , keywords::min_free_space = 1024 * 1024 * 1024
        , keywords::max_files = 12
        , keywords::target = app_data.absoluteFilePath ("logs").toStdWString ()
        )
       );
    sys_sink->locked_backend ()->scan_for_files ();

    sys_sink->set_filter (WSJTXLogging::default_filter ());
    // IC8TEM-Claude (22/12, voce 551): questo registro lo scrive un suo thread: senza un gestore l'errore di un file che non
    // si apre (disco pieno, permessi) usciva da li' e chiudeva il programma. Si perde la riga e basta
    sys_sink->set_exception_handler (logging::make_exception_suppressor ());

    sys_sink->set_formatter
      (
       expr::stream
       << "[" << channel
       << "][" << expr::format_date_time<posix_time::ptime> ("TimeStamp", "%Y-%m-%d %H:%M:%S.%f")
       << "][" << expr::format_date_time<posix_time::time_duration> ("Uptime", "%O:%M:%S.%f")
       << "][" << trivial::severity
       << "] " << expr::message
       );

    core->add_sink (sys_sink);
    add_nbm_verbose_sink (app_data);

    // Indicate start of logging
    LOG_INFO ("Log Start - NBMODES-IC8TEM " NBM_VERSION_STR " (WSJT-X 3.3.0-beta8 base)");
  }

  // log verboso NBMODES (collaudo e build normali), nella cartella dei dati
  void add_nbm_verbose_sink (QDir const& app_data)
  {
#ifndef NBM_VERBOSE_LOG
    (void) app_data;
#else
    auto core = logging::core::get ();
    // NBMODES-IC8TEM (collaudo): log verboso di tutto (tutti i canali, da
    // trace in su) in NBMODES-verbose.log, scritto su disco ogni 2 s, errori e
    // avvisi subito (voce 885; prima ogni riga subito).
    // IC8TEM 3/12: FILE UNICO, SENZA limite di peso e sempre in append, cosi'
    // non si ferma mai. Tolti rotation_size / target_file_name / collector /
    // scan_for_files: erano la causa dello stop (il 2/12 il file si e' fermato
    // a 5,25 MB con chiusura pulita e i run successivi non riprendevano piu' a
    // scrivere su NBMODES-verbose.log; eventuali errori di init del sink
    // venivano inoltre inghiottiti dall'exception handler -> stop silenzioso).
    auto nbm_sink = boost::make_shared<sinks::synchronous_sink<verbose_backend>>
      (
       keywords::file_name = app_data.absoluteFilePath ("NBMODES-verbose.log").toStdWString ()
       , keywords::auto_flush = false
       , keywords::open_mode = std::ios_base::out | std::ios_base::app
       );
    nbm_sink->set_formatter
      (
       expr::stream
       << "[" << channel
       << "][" << expr::format_date_time<posix_time::ptime> ("TimeStamp", "%Y-%m-%d %H:%M:%S.%f")
       << "][" << trivial::severity
       << "] " << expr::message
       );
    // Hamlib: il polling a livello debug era il 92% del registro (1 MB ogni 3 minuti, registro del 1/12):
    // si tiene da info in su; NBM_RIG_DEBUG=1 rimette il debug per chi deve studiare il CAT.
    // IC8TEM-Claude (8/12): o dal menu File › Log verboso › «CAT della radio in dettaglio» (NBMODES-verbose.cfg)
    if (qEnvironmentVariableIsSet ("NBM_RIG_DEBUG") || nbm::readVerboseOptions (app_data).rigDebug)
      nbm_sink->set_filter (!(channel == "RIGCTRL" && severity < trivial::debug));
    else
      nbm_sink->set_filter (!(channel == "RIGCTRL" && severity < trivial::info));
    verbose_sink = nbm_sink;
    flusher.reset (new verbose_flusher {[nbm_sink] {
        try {nbm_sink->flush ();} catch (std::exception const&) {}   // disco pieno: si riprova al giro dopo
      }});
    core->add_sink (nbm_sink);
#endif
  }
#else
  void default_log_config (QDir const& app_data)
  {
    Logger::init ();

    // Let the loaded Boost library own its version-specific queue and file backend.
    log_settings settings;
    auto sink_setting = [&settings] (char const * name, QString const& value) {
      settings["Sinks"]["SYSLOG"][name] = log_string (value);
    };
    sink_setting ("Destination", "TextFile");
    // IC8TEM-Claude (22/12, voce 551, IC8TEM: «sembra che più programmi aperti sul mac mandino in crisi nbmodes, e non va
    // bene»): questo registro lo scriveva un suo thread. Col disco pieno (sul Mac la memoria virtuale degli altri
    // programmi sta sullo stesso disco) Boost non riesce a riaprire il file, e da quel thread usciva un errore che nessuno
    // prendeva: il programma si chiudeva (test_logging_lifecycle; mai visto nel registro di un utente). Scritto da chi
    // registra, l'errore lo prende il gestore messo in WSJTXLogging::WSJTXLogging. Qui arrivano solo errori: poche righe
    sink_setting ("Asynchronous", "false");
    sink_setting ("AutoFlush", "false");
#if BOOST_VERSION / 100 >= 1070
    sink_setting ("FileName", app_data.absoluteFilePath ("wsjtx_syslog.log"));
    sink_setting ("TargetFileName",
#else
    sink_setting ("FileName",
#endif
      app_data.absoluteFilePath ("logs/wsjtx_syslog_%Y-%m.log"));
    sink_setting ("RotationTimePoint", "01 00:00:00");
    sink_setting ("Append", "true");
#if BOOST_VERSION / 100 >= 1063
    sink_setting ("EnableFinalRotation", "false");
#endif
    sink_setting ("Target", app_data.absoluteFilePath ("logs"));
    sink_setting ("MaxSize", "5242880");
    sink_setting ("MinFreeSpace", "1073741824");
    sink_setting ("MaxFiles", "12");
    sink_setting ("ScanForFiles", "Matching");
    sink_setting ("Filter", R"((%Channel% = "SYSLOG" & %Severity% >= error) |
      (%Channel% = "RIGCTRL" & %Severity% >= warning) |
      (%Channel% = "DATALOG" & %Severity% >= error) |
      (%Channel% = "DECODER" & %Severity% >= warning) | %Severity% >= fatal)");
    sink_setting ("Format", R"([%Channel%][%TimeStamp(format="%Y-%m-%d %H:%M:%S.%f")%])"
      R"([%Uptime(format="%O:%M:%S.%f")%][%Severity%] %Message%)");
#ifdef NBM_VERBOSE_LOG
    // NBMODES-IC8TEM (collaudo): log verboso di tutto in NBMODES-verbose.log.
    auto verbose_setting = [&settings] (char const * name, QString const& value) {
      settings["Sinks"]["NBMVERBOSE"][name] = log_string (value);
    };
    // IC8TEM 3/12: file unico NBMODES-verbose.log, SENZA limite di peso e sempre
    // in append; niente TargetFileName/RotationSize/Target/MaxFiles/ScanForFiles
    // (erano la causa dello stop della scrittura, vedi nota nel ramo Windows).
    verbose_setting ("Destination", "TextFile");
    verbose_setting ("Asynchronous", "false");
    verbose_setting ("AutoFlush", "true");
    verbose_setting ("FileName", app_data.absoluteFilePath ("NBMODES-verbose.log"));
    verbose_setting ("Append", "true");
    // IC8TEM-Claude (22/12, voce 549, IK0LYL): stesso filtro di Windows, prima il debug della radio si scriveva sempre
    verbose_setting ("Filter", nbm::verboseFilter (qEnvironmentVariableIsSet ("NBM_RIG_DEBUG")
                                                   || nbm::readVerboseOptions (app_data).rigDebug));
    verbose_setting ("Format", R"([%Channel%][%TimeStamp(format="%Y-%m-%d %H:%M:%S.%f")%][%Severity%] %Message%)");
#endif
    logging::init_from_settings (settings);
    LOG_INFO ("Log Start - NBMODES-IC8TEM " NBM_VERSION_STR " (WSJT-X 3.3.0-beta8 base)");
  }
#endif
}

namespace
{
  std::unique_ptr<QLockFile> rest_lock;   // il registro verboso e' di questa istanza: vedi il costruttore
}

// IC8TEM-Claude (4/12, IC8TEM: «non deve creare la cartella logs sul desktop, ma sempre e solo il verbose dove
// c'e' il log»): NBMODES non legge piu' wsjtx_log_config.ini (la "modalita' diagnostica" di WSJT-X lo creava con i
// file in Desktop/logs e toglieva NBMODES-verbose.log): sempre la configurazione predefinita, nella cartella dei dati.
// Il costruttore con il percorso resta per le prove automatiche.
WSJTXLogging::WSJTXLogging ()
  : WSJTXLogging {QString {},
                 QDir {QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation)}}
{
}

WSJTXLogging::WSJTXLogging (QString const& configuration_file, QDir const& app_data)
{
  // IC8TEM-Claude (8/12, IC8TEM: «tronca il log verboso a 1 giorno quello attuale, e gli altri li metti a riposo»): prima
  // che il registro apra il file; il riepilogo si scrive appena il registro e' pronto
  // IC8TEM-Claude (22/12, voce 549): solo se il registro non e' di un'altra istanza. Questo punto viene prima del blocco
  // dell'istanza: un secondo avvio (doppio clic mentre il primo sembra fermo) riscriveva il registro del primo. Il blocco
  // resta per tutta la sessione; quello lasciato da un crash si toglie, removeStaleLockFile ci riesce solo se nessuno lo
  // tiene
  rest_lock.reset (new QLockFile {app_data.absoluteFilePath (QStringLiteral ("NBMODES-verbose.lock"))});
  rest_lock->setStaleLockTime (0);
  bool mine = rest_lock->tryLock (0) || rest_lock->error () != QLockFile::LockFailedError;
  if (!mine && rest_lock->removeStaleLockFile ()) mine = rest_lock->tryLock (0);
  QString restSummary;
  if (mine) restSummary = nbm::restVerboseLog (app_data, nbm::readVerboseOptions (app_data), QDateTime::currentDateTime ());
  // l'altra istanza forse sta ancora archiviando: su Mac e Linux cambierebbe il registro sotto a questa, che l'avesse gia'
  // aperto. I suoi file di lavoro nascono dopo la lettura del primo MB: almeno 0,3 s si aspettano comunque
  auto const log = app_data.absoluteFilePath (QStringLiteral ("NBMODES-verbose.log"));
  for (int i = 0; !mine && (i < 6 || (i < 60 && nbm::verboserest::working (log))); ++i) QThread::msleep (50);
  auto core = logging::core::get ();
  // Catch relevant exceptions from logging.
  core->set_exception_handler
    (
     logging::make_exception_handler<std::runtime_error, std::logic_error> (exception_handler {})
     );
 
  // Check for a user-defined logging configuration settings file.
  QFile log_config {configuration_file};
  if (log_config.exists () && log_config.open (QFile::ReadOnly) && log_config.isReadable ())
    {
      QTextStream ts {&log_config};
      auto config = ts.readAll ();

      // Substitution variables.
      container::flat_map<QString, QString> replacements =
        {
         {"DesktopLocation", QStandardPaths::writableLocation (QStandardPaths::DesktopLocation)},
         {"DocumentsLocation", QStandardPaths::writableLocation (QStandardPaths::DocumentsLocation)},
         {"TempLocation", QStandardPaths::writableLocation (QStandardPaths::TempLocation)},
         {"HomeLocation", QStandardPaths::writableLocation (QStandardPaths::HomeLocation)},
         {"CacheLocation", QStandardPaths::writableLocation (QStandardPaths::CacheLocation)},
         {"GenericCacheLocation", QStandardPaths::writableLocation (QStandardPaths::GenericCacheLocation)},
         {"GenericDataLocation", QStandardPaths::writableLocation (QStandardPaths::GenericDataLocation)},
         {"AppDataLocation", QStandardPaths::writableLocation (QStandardPaths::AppDataLocation)},
         {"AppLocalDataLocation", app_data.absolutePath ()},
        };
      // Parse the configration settings substituting the variable if found.
      QString new_config;
      int pos {0};
      QRegularExpression subst_vars {R"(\${([^}]+)})"};
      auto iter = subst_vars.globalMatch (config);
      while (iter.hasNext ())
        {
          auto match = iter.next ();
          auto const& name = match.captured (1);
          auto repl_iter = replacements.find (name);
          auto repl = repl_iter != replacements.end () ? repl_iter->second : "${" + name + "}";
          new_config += config.mid (pos, match.capturedStart (1) - 2 - pos) + repl;
          pos = match.capturedEnd (0);
        }
      new_config += config.mid (pos);
#ifdef Q_OS_WIN
      std::wistringstream stream {log_string (new_config)};
#else
      std::istringstream stream {log_string (new_config)};
#endif
      try
        {
          Logger::init_from_config (stream);
          LOG_INFO ("Read logging configuration file: " << log_config.fileName ());
        }
      catch (std::exception const& e)
        {
          default_log_config (app_data);
          LOG_ERROR ("Reading logging configuration file: " << log_config.fileName () << " - " << e.what ());
          LOG_INFO ("Reverting to default logging configuration");
        }
    }
  else                          // Default setup
    {
      default_log_config (app_data);
    }
  if (!restSummary.isEmpty ()) LOG_INFO (restSummary.toStdString ());

  QFile f(QApplication::applicationDirPath() + "/qdebug");
  if(!f.exists()) {
    ::qInstallMessageHandler (&qt_log_handler);
  }
}

WSJTXLogging::~WSJTXLogging ()
{
  LOG_INFO ("Log Finish");
#if defined (Q_OS_WIN) && defined (NBM_VERBOSE_LOG)
  stop_verbose_flusher ();
#endif
  auto core = logging::core::get ();
  core->flush ();
  core->remove_all_sinks ();
  rest_lock.reset ();
}
