// NBMODES-IC8TEM - controllo della stazione (GPLv3)
// IC8TEM-Claude (10/12, voce 211, IC8TEM: «si procedi»): raccolta (sola lettura) e finestra del «Controllo della
// stazione» e di «Cosa è cambiato?». Idea da Shack-Doctor di KF0OZX (github.com/BlueKF0OZX/Shack-Doctor): del
// progetto si e' presa solo l'idea, il codice e' scritto da zero.
//
// Cosa legge, e come, senza cambiare niente e senza API di Windows 8 o successive:
//  - il .ini dell'istanza con QSettings, solo le chiavi di fingerprintKeys (mai password ne' chiavi);
//  - le porte COM con QSerialPortInfo::availablePorts (elenco di Windows, nessuna porta aperta);
//  - le schede audio con QAudioDeviceInfo::availableDevices;
//  - i processi con CreateToolhelp32Snapshot (Windows XP e seguenti): solo il nome, nessun programma chiuso;
//  - le altre istanze NBMODES dai loro file .lock (QLockFile::getLockInfo legge e basta) e dai loro .ini;
//  - il servizio «Ora di Windows» con QueryServiceStatus (diritto di sola interrogazione, basta un utente normale)
//    e il tipo di sincronizzazione da HKLM\SYSTEM\...\W32Time\Parameters\Type (lettura). L'ora dell'ultima
//    sincronizzazione su Windows 7 non si legge senza amministratore: si usa lo scarto NTP misurato da NBMODES.
#include "NbmStationCheck.hpp"

#include <QApplication>
#include <QAudioDeviceInfo>
#include <QClipboard>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QLockFile>
#include <QMetaEnum>
#include <QMetaType>
#include <QPointer>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QTextBrowser>
#include <QTimer>
#include <QFile>
#include <QVBoxLayout>

#include "NbmInstance.hpp"

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>
#endif

namespace nbm
{
  namespace station
  {
    namespace
    {
      // valore del .ini in testo: le enumerazioni salvate come @Variant (PTTMethod, SplitMode...) col loro nome
      QString toText (QVariant const& v)
      {
        if (!v.isValid ()) return {};
        if (v.userType () == QMetaType::QStringList) return v.toStringList ().join (QLatin1Char {','});
        if (v.userType () >= QMetaType::User && (QMetaType::typeFlags (v.userType ()) & QMetaType::IsEnumeration))
          {
            if (auto const * mo = QMetaType::metaObjectForType (v.userType ()))
              {
                auto const type = QString::fromLatin1 (QMetaType::typeName (v.userType ())).section (QStringLiteral ("::"), -1);
                int const i = mo->indexOfEnumerator (type.toLatin1 ().constData ());
                if (i >= 0)
                  if (auto const * key = mo->enumerator (i).valueToKey (*static_cast<int const *> (v.constData ())))
                    return QString::fromLatin1 (key);
              }
            auto const s = v.toString ();
            return s.isEmpty () ? QString::number (v.toInt ()) : s;
          }
        if (v.userType () == QMetaType::Bool) return v.toBool () ? QStringLiteral ("true") : QStringLiteral ("false");
        return v.toString ();
      }

      QString dataDirOf (Context const& ctx)
      {
        return ctx.dataDir.isEmpty () ? QStandardPaths::writableLocation (QStandardPaths::AppLocalDataLocation) : ctx.dataDir;
      }

      struct Procs
      {
        bool known {false};
        QStringList names;     // minuscoli, senza questo processo
        QHash<qint64, QString> pids;   // PID -> nome dell'eseguibile (minuscolo)
      };

      Procs processes ()
      {
        Procs p;
#ifdef Q_OS_WIN
        HANDLE snap = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return p;
        PROCESSENTRY32W pe;
        pe.dwSize = sizeof pe;
        DWORD const self = GetCurrentProcessId ();
        if (Process32FirstW (snap, &pe))
          {
            p.known = true;
            do
              {
                auto const exe = QString::fromWCharArray (pe.szExeFile).toLower ();
                p.pids.insert (qint64 (pe.th32ProcessID), exe);
                if (pe.th32ProcessID != self) p.names << exe;
              }
            while (Process32NextW (snap, &pe));
          }
        CloseHandle (snap);
#endif
        return p;
      }

      // servizio «Ora di Windows»: 1 attivo, 0 fermo, -1 non letto. Solo SERVICE_QUERY_STATUS.
      int timeServiceState ()
      {
#ifdef Q_OS_WIN
        int state = -1;
        if (SC_HANDLE scm = OpenSCManagerW (nullptr, nullptr, SC_MANAGER_CONNECT))
          {
            if (SC_HANDLE svc = OpenServiceW (scm, L"W32Time", SERVICE_QUERY_STATUS))
              {
                SERVICE_STATUS st {};
                if (QueryServiceStatus (svc, &st)) state = st.dwCurrentState == SERVICE_RUNNING ? 1 : 0;
                CloseServiceHandle (svc);
              }
            CloseServiceHandle (scm);
          }
        return state;
#else
        return -1;
#endif
      }

      // tipo di sincronizzazione (NTP, NT5DS, AllSync, NoSync); "" se non si legge. Solo KEY_QUERY_VALUE.
      QString timeSyncType ()
      {
#ifdef Q_OS_WIN
        HKEY key = nullptr;
        QString out;
        if (RegOpenKeyExW (HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Services\\W32Time\\Parameters", 0,
                           KEY_QUERY_VALUE | KEY_WOW64_64KEY, &key) == ERROR_SUCCESS)
          {
            wchar_t buf[64] {};
            DWORD size = sizeof buf - sizeof (wchar_t), type = 0;
            if (RegQueryValueExW (key, L"Type", nullptr, &type, reinterpret_cast<LPBYTE> (buf), &size) == ERROR_SUCCESS
                && type == REG_SZ)
              out = QString::fromWCharArray (buf).trimmed ();
            RegCloseKey (key);
          }
        return out;
#else
        return {};
#endif
      }

      // il .ini di un'altra istanza: la ConfigLocation di Windows contiene gia' il nome dell'applicazione
      // (…\AppData\Local\<nome>), quindi quella di un'altra istanza e' la cartella sorella
      QString iniOfOther (QString const& myApp, QString const& otherApp)
      {
        QDir dir {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)};
        if (dir.dirName () == myApp)
          return QDir {dir.absoluteFilePath (QStringLiteral ("../") + otherApp)}.absoluteFilePath (otherApp + QStringLiteral (".ini"));
        return dir.absoluteFilePath (otherApp + QStringLiteral (".ini"));
      }

      QString colorOf (Level l)
      {
        switch (l)
          {
          case Level::Ok: return QStringLiteral ("#139650");
          case Level::Warn: return QStringLiteral ("#d08a00");
          case Level::Bad: return QStringLiteral ("#d93025");
          default: return QStringLiteral ("#808080");
          }
      }

      QString tagOf (Level l)
      {
        switch (l)
          {
          case Level::Ok: return QStringLiteral ("OK");
          case Level::Warn: return QStringLiteral ("ATTENZIONE");
          case Level::Bad: return QStringLiteral ("ERRORE");
          default: return QStringLiteral ("INFO");
          }
      }

      QString areaName (Area a)
      {
        switch (a)
          {
          case Area::Radio: return tr ("Radio and ports");
          case Area::Audio: return tr ("Sound cards");
          case Area::Programs: return tr ("Other radio programs");
          case Area::Clock: return tr ("Clock");
          case Area::Udp: return tr ("UDP to the log programs");
          case Area::Changes: return tr ("What changed?");
          }
        return {};
      }

      class Window : public QDialog
      {
      public:
        Window (QWidget * parent, Context const& ctx)
          : QDialog {parent}
          , ctx_ {ctx}
        {
          setObjectName (QStringLiteral ("nbmStationCheckWindow"));
          auto const inst = nbm::instance::nameFromAppName (ctx.appName);
          setWindowTitle (inst.isEmpty () ? station::tr ("Station check") : station::tr ("Station check — %1").arg (inst));
          auto * lay = new QVBoxLayout {this};
          auto * note = new QLabel {station::tr ("This check only reads: it changes no setting, opens no port, closes no program.")};
          note->setWordWrap (true);
          lay->addWidget (note);
          view_ = new QTextBrowser;
          view_->setOpenLinks (false);
          lay->addWidget (view_, 1);
          summary_ = new QLabel;
          lay->addWidget (summary_);
          auto * buttons = new QDialogButtonBox;
          auto * again = buttons->addButton (station::tr ("Check again"), QDialogButtonBox::ActionRole);
          auto * ref = buttons->addButton (station::tr ("Use the current settings as reference"), QDialogButtonBox::ActionRole);
          ref->setToolTip (station::tr ("Saves radio, ports, audio and UDP settings (never passwords) as the reference for «What changed?»"));
          auto * copy = buttons->addButton (station::tr ("Copy the report"), QDialogButtonBox::ActionRole);
          buttons->addButton (QDialogButtonBox::Close);
          lay->addWidget (buttons);
          connect (buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
          connect (again, &QPushButton::clicked, this, [this] {run ();});
          connect (ref, &QPushButton::clicked, this, [this] {
              bool found = false;
              auto const f = currentFields (ctx_, &found);
              if (found && saveReference (ctx_, f))
                {
                  if (ctx_.log) ctx_.log (QStringLiteral ("CONTROLLO STAZIONE: impronta di riferimento salvata dall'operatore (%1 voci)").arg (f.size ()));
                  run ();
                }
            });
          connect (copy, &QPushButton::clicked, this, [this] {QApplication::clipboard ()->setText (text_);});
          resize (760, 560);
          run ();
          // prova a vista, solo --test-mode: NBM_TEST_STATION_GRAB=<png> salva la foto della finestra e la chiude
          if (QStandardPaths::isTestModeEnabled () && qEnvironmentVariableIsSet ("NBM_TEST_STATION_GRAB"))
            QTimer::singleShot (2500, this, [this] {
                grab ().save (qEnvironmentVariable ("NBM_TEST_STATION_GRAB"));
                QFile f {qEnvironmentVariable ("NBM_TEST_STATION_GRAB") + QStringLiteral (".txt")};
                if (f.open (QIODevice::WriteOnly | QIODevice::Truncate)) f.write (text_.toUtf8 ());
                close ();
              });
        }

      private:
        void run ()
        {
          // IC8TEM-Claude (11/12, revisione voce 211): l'elenco delle porte (SetupAPI) e delle schede audio puo'
          // fermare l'interfaccia per qualche secondo sui PC vecchi: mai durante una TX (inizio, fine e PTT in ritardo)
          if (ctx_.busy && ctx_.busy ())
            {
              text_ = station::tr ("Transmitting: the check waits for the end of the transmission. Press «Check again» then.");
              view_->setHtml (QStringLiteral ("<p>%1</p>").arg (text_.toHtmlEscaped ()));
              summary_->clear ();
              return;
            }
          QApplication::setOverrideCursor (Qt::WaitCursor);
          auto const in = collect (ctx_);
          auto items = evaluate (in);
          Fields saved;
          QString when;
          bool const haveSaved = loadReference (ctx_, in.cfg.value (QStringLiteral ("MultiSettings/CurrentName")), &saved, &when);
          auto const changes = in.cfgFound ? changeItems (haveSaved, when, compare (saved, in.cfg)) : QVector<Item> {};
          items += changes;
          QApplication::restoreOverrideCursor ();

          QString html;
          QStringList plain;
          plain << windowTitle () << QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("yyyy-MM-dd hh:mm 'UTC'"));
          for (auto area : {Area::Radio, Area::Audio, Area::Programs, Area::Clock, Area::Udp, Area::Changes})
            {
              bool first = true;
              for (auto const& i : items)
                {
                  if (i.area != area) continue;
                  if (first)
                    {
                      html += QStringLiteral ("<h3 style='margin-bottom:2px'>%1</h3><table cellspacing='0' cellpadding='2'>").arg (areaName (area).toHtmlEscaped ());
                      plain << QString {} << QStringLiteral ("== %1").arg (areaName (area));
                      first = false;
                    }
                  html += QStringLiteral ("<tr><td valign='top' style='color:%1;font-size:large'>&#9679;</td><td>%2%3</td></tr>")
                    .arg (colorOf (i.level), i.text.toHtmlEscaped (),
                          i.remedy.isEmpty () ? QString {} : QStringLiteral ("<br><span style='color:#555'>&#8594; %1</span>").arg (i.remedy.toHtmlEscaped ()));
                  plain << QStringLiteral ("[%1] %2").arg (tagOf (i.level), i.text);
                  if (!i.remedy.isEmpty ()) plain << QStringLiteral ("      -> %1").arg (i.remedy);
                }
              if (!first) html += QStringLiteral ("</table>");
            }
          view_->setHtml (html);
          int const g = count (items, Level::Ok), y = count (items, Level::Warn), r = count (items, Level::Bad);
          summary_->setText (station::tr ("%1 green, %2 yellow, %3 red.").arg (g).arg (y).arg (r));
          plain << QString {} << summary_->text ();
          text_ = plain.join (QLatin1Char {'\n'});
          if (ctx_.log)
            {
              ctx_.log (QStringLiteral ("CONTROLLO STAZIONE: %1 verdi, %2 gialli, %3 rossi").arg (g).arg (y).arg (r));
              for (auto const& i : items)
                if (i.level == Level::Warn || i.level == Level::Bad)
                  ctx_.log (QStringLiteral ("CONTROLLO STAZIONE [%1] %2").arg (tagOf (i.level), i.text));
            }
        }

        Context ctx_;
        QTextBrowser * view_ {nullptr};
        QLabel * summary_ {nullptr};
        QString text_;
      };
    }

    QString iniPathFor (QString const& appName)
    {
      QDir const cfgDir {QStandardPaths::writableLocation (QStandardPaths::ConfigLocation)};
      return cfgDir.absoluteFilePath (appName + QStringLiteral (".ini"));
    }

    Fields readFields (QString const& iniPath, bool * found)
    {
      Fields f;
      bool const exists = QFileInfo::exists (iniPath);
      if (found) *found = exists;
      if (!exists) return f;
      QSettings const st {iniPath, QSettings::IniFormat};   // const: nessun setValue (solo --check e altre istanze)
      return readFields (st);
    }

    Fields readFields (QSettings const& st)
    {
      Fields f;
      for (auto const& k : fingerprintKeys ())
        if (allowed (k) && st.contains (k)) f.insert (k, toText (st.value (k)).trimmed ());
      return onlyAllowed (f);
    }

    // IC8TEM-Claude (11/12, revisione voce 211): col programma aperto le impostazioni si leggono dal suo QSettings.
    // Un secondo QSettings sullo stesso file condivide in Qt la stessa copia in memoria e, nel costruttore, scrive su
    // disco le modifiche ancora pendenti del programma: il controllo non deve mai scrivere il .ini.
    Fields currentFields (Context const& ctx, bool * found)
    {
      if (ctx.settings)
        {
          if (found) *found = true;
          return readFields (*ctx.settings);
        }
      return readFields (ctx.iniPath.isEmpty () ? iniPathFor (ctx.appName) : ctx.iniPath, found);
    }

    Inputs collect (Context const& ctx)
    {
      Inputs in;
      in.cfg = currentFields (ctx, &in.cfgFound);
      in.catPortType = ctx.catPortType;

      for (auto const& p : QSerialPortInfo::availablePorts ()) in.ports << p.portName ();
      in.ports.sort ();
      in.portsKnown = true;

      for (auto const& d : QAudioDeviceInfo::availableDevices (QAudio::AudioInput)) in.audioIn << d.deviceName ();
      for (auto const& d : QAudioDeviceInfo::availableDevices (QAudio::AudioOutput)) in.audioOut << d.deviceName ();
      in.audioIn.removeDuplicates ();
      in.audioOut.removeDuplicates ();
      in.audioKnown = true;

      auto const procs = processes ();
      in.processesKnown = procs.known;
      in.processes = procs.names;

      // altre istanze aperte: file <programma>*.lock nella cartella temporanea, col PID di un processo vivo
      if (procs.known)
        {
          QDir const temp {QStandardPaths::writableLocation (QStandardPaths::TempLocation)};
          auto const base = ctx.appName.section (QStringLiteral (" - "), 0, 0);
          qint64 const self = QCoreApplication::applicationPid ();
          auto const myExe = QFileInfo {QCoreApplication::applicationFilePath ()}.fileName ().toLower ();
          // IC8TEM-Claude (11/12, revisione voce 211): anche le altre build (collaudo e normale insieme sulla stessa
          // COM); e il PID del .lock deve essere ancora un NBMODES: dopo un crash il .lock resta e Windows riusa il
          // PID per un altro processo (istanza fantasma, rosso «stessa porta» falso)
          for (auto const& fi : temp.entryInfoList ({base + QStringLiteral ("*.lock"), QStringLiteral ("NBMODES*.lock")},
                                                    QDir::Files))
            {
              auto const other = fi.completeBaseName ();
              QLockFile const lock {fi.absoluteFilePath ()};   // mai tryLock: si legge soltanto
              qint64 pid = 0;
              QString host, app;
              if (!lock.getLockInfo (&pid, &host, &app) || pid <= 0 || pid == self || !procs.pids.contains (pid)) continue;
              auto const exe = procs.pids.value (pid);
              if (exe != myExe && !exe.startsWith (QLatin1String {"nbmodes"}) && !exe.startsWith (QLatin1String {"wsjtx"}))
                continue;
              if (other == ctx.appName)
                {
                  in.sameNameRunning = true;
                  continue;
                }
              bool okIni = false;
              auto const f = readFields (iniOfOther (ctx.appName, other), &okIni);
              if (!okIni) continue;
              auto const kind = catKind (f.value (QStringLiteral ("Configuration/Rig")), -1,
                                         f.value (QStringLiteral ("Configuration/CATSerialPort")),
                                         f.value (QStringLiteral ("Configuration/CATNetworkPort")));
              auto const name = nbm::instance::nameFromAppName (other);
              in.others.push_back ({name.isEmpty () ? other : name, catSerialPort (f, kind), pttSerialPort (f)});
            }
        }

      in.timeService = timeServiceState ();
      in.timeType = timeSyncType ();
      double off = 0.;
      if (ctx.ntp && ctx.ntp (&off))
        {
          in.ntpValid = true;
          in.ntpOffset = off;
        }
      return in;
    }

    QString referencePath (Context const& ctx)
    {
      return QDir {dataDirOf (ctx)}.absoluteFilePath (QStringLiteral ("nbm-station-reference.ini"));
    }

    bool loadReference (Context const& ctx, QString const& config, Fields * fields, QString * when)
    {
      auto const path = referencePath (ctx);
      if (!QFileInfo::exists (path)) return false;
      QSettings const st {path, QSettings::IniFormat};
      auto const group = referenceGroup (config);
      if (!st.childGroups ().contains (group)) return false;
      Fields f;
      for (auto const& k : fingerprintKeys ())
        if (allowed (k)) f.insert (k, st.value (group + QLatin1Char {'/'} + k).toString ());
      if (fields) *fields = onlyAllowed (f);
      if (when) *when = st.value (group + QStringLiteral ("-Info/SavedUtc")).toString ();
      return true;
    }

    bool saveReference (Context const& ctx, Fields const& fields)
    {
      auto const dir = dataDirOf (ctx);
      if (!QDir {}.mkpath (dir)) return false;
      auto const path = referencePath (ctx);
      QSettings st {path, QSettings::IniFormat};
      auto const safe = onlyAllowed (fields);
      auto const group = referenceGroup (safe.value (QStringLiteral ("MultiSettings/CurrentName")));
      st.remove (group);   // il file e' solo dell'impronta: si riscrive tutta quella di questa configurazione
      for (auto const& k : fingerprintKeys ())
        if (allowed (k)) st.setValue (group + QLatin1Char {'/'} + k, safe.value (k));
      st.setValue (group + QStringLiteral ("-Info/SavedUtc"),
                   QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("yyyy-MM-dd hh:mm 'UTC'")));
      st.sync ();
      return st.status () == QSettings::NoError;
    }

    bool saveReferenceIfMissing (Context const& ctx)
    {
      bool found = false;
      auto const f = currentFields (ctx, &found);
      if (!found) return false;
      auto const path = referencePath (ctx);
      if (QFileInfo::exists (path))
        {
          QSettings const st {path, QSettings::IniFormat};
          if (st.childGroups ().contains (referenceGroup (f.value (QStringLiteral ("MultiSettings/CurrentName"))))) return false;
        }
      return saveReference (ctx, f);
    }

    void showWindow (QWidget * parent, Context const& ctx)
    {
      if (parent)
        {
          if (auto * w = parent->findChild<QDialog *> (QStringLiteral ("nbmStationCheckWindow")))
            {
              w->show ();
              w->raise ();
              w->activateWindow ();
              return;
            }
          auto * w = new Window {parent, ctx};
          w->setAttribute (Qt::WA_DeleteOnClose);
          w->show ();
          return;
        }
      Window w {nullptr, ctx};
      w.exec ();
    }
  }
}
