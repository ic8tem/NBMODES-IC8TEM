// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (10/12, voce 153): pacchetto per l'assistenza (vedi NbmSupportBundle.hpp)
#include "NbmSupportBundle.hpp"
#include "NbmCollaudo.hpp"   // nbm::ZipWriter: zip a mano, si apre anche con Esplora risorse di Windows 7

#if defined (__has_include)
#  if __has_include ("nbm_build_info.h")
#    include "nbm_build_info.h"   // generato da CMake nella cartella di compilazione (manca nei test)
#  endif
#endif

#include <QApplication>
#include <QCheckBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QEventLoop>
#include <QFutureWatcher>
#include <QPlainTextEdit>
#include <QProgressDialog>
#include <QtConcurrent/QtConcurrentRun>
#include <QPushButton>
#include <QRegularExpression>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QSysInfo>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <cstring>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

#include "Logger.hpp"
#include "NbmReportLog.hpp"    // IC8TEM-Claude (22/12, voce 518): rapporti di crash, come «Segnala problema»
#include "NbmSafeResult.hpp"   // IC8TEM-Claude (22/12, voce 551)

namespace
{
  QString tr (char const * text) {return QCoreApplication::translate ("SupportBundle", text);}

  QByteArray const kRemoved {"<removed>"};

  // «EQSLPasswd» -> eqsl passwd, «IcomLanUser» -> icom lan user, «tcp_pass» -> tcp pass, «Pass1» -> pass1
  QStringList words (QString const& leaf)
  {
    QString spaced;
    for (int i = 0; i < leaf.size (); ++i)
      {
        QChar const c = leaf[i];
        if (!c.isLetterOrNumber ()) {spaced += QLatin1Char {' '}; continue;}
        if (i > 0 && c.isUpper ())
          {
            QChar const p = leaf[i - 1];
            bool const nextLower = i + 1 < leaf.size () && leaf[i + 1].isLower ();
            if (p.isLower () || p.isDigit () || (p.isUpper () && nextLower)) spaced += QLatin1Char {' '};
          }
        spaced += c.toLower ();
      }
    return spaced.split (QLatin1Char {' '}, Qt::SkipEmptyParts);
  }

  // «password=abc», «api_key: abc», «token = abc», «Authorization: Bearer abc» (in un indirizzo o in una riga di log)
  QRegularExpression const & secretAssignment ()
  {
    static QRegularExpression const re {
      R"(((?:password|passwd|passphrase|pwd|secret|token|api[_-]?key|apikey|otpseed|authorization|\bauth)\s*[=:]\s*)(?:bearer\s+|basic\s+)?[^\s&;,"'<>]+)",
      QRegularExpression::CaseInsensitiveOption};
    return re;
  }

  // parole deboli, solo come parola intera e con «=» («...?key=abc&pass=xyz»); «pass=2» del decoder (solo cifre) resta
  QRegularExpression const & weakAssignment ()
  {
    static QRegularExpression const re {
      R"((\b(?:pass|key|session(?:id)?|sid|seed|otp|pin)\s*=\s*)(?!\d+\b)[^\s&;,"'<>]+)",
      QRegularExpression::CaseInsensitiveOption};
    return re;
  }

  bool assignsSecret (QString const& text)
  {
    return secretAssignment ().match (text).hasMatch () || weakAssignment ().match (text).hasMatch ();
  }

  QRegularExpression const & emailRe ()
  {
    static QRegularExpression const re {R"([A-Za-z0-9._%+\-]+@[A-Za-z0-9\-]+(?:\.[A-Za-z0-9\-]+)*\.[A-Za-z]{2,})"};
    return re;
  }

  // «http://utente:password@192.168.1.5/...» in un indirizzo (anche senza dominio, che emailRe non riconosce)
  QRegularExpression const & urlCredentials ()
  {
    static QRegularExpression const re {R"((://)[^/\s:@"'<>]+:[^/\s@"'<>]+@)"};
    return re;
  }

  // sostituzione senza badare a maiuscole e minuscole (la cartella dell'utente puo' comparire come c:\users\mario)
  QByteArray replaceNoCase (QByteArray const& data, QByteArray const& what, QByteArray const& with)
  {
    if (what.isEmpty ()) return data;
    auto const low = data.toLower ();
    auto const pattern = what.toLower ();
    QByteArray out;
    int from = 0, at;
    while ((at = low.indexOf (pattern, from)) >= 0)
      {
        out += data.mid (from, at - from);
        out += with;
        from = at + pattern.size ();
      }
    if (!from) return data;
    out += data.mid (from);
    return out;
  }

  bool mentionsSecret (QByteArray const& lower)
  {
    for (auto const w : {"pass", "pwd", "secret", "token", "key", "auth", "session", "sid", "seed", "otp", "pin"})
      if (lower.contains (w)) return true;
    return false;
  }

  // parte finale di un file (al massimo limit byte), dall'inizio di una riga
  QByteArray readTail (QString const& path, qint64 limit, bool * cut)
  {
    QFile f {path};
    *cut = false;
    if (!f.open (QIODevice::ReadOnly)) return {};
    if (f.size () <= limit) return f.readAll ();
    *cut = true;
    f.seek (f.size () - limit);
    auto data = f.readAll ();
    int const nl = data.indexOf ('\n');
    if (nl >= 0 && nl < data.size () - 1) data.remove (0, nl + 1);
    return data;
  }

  QString mb (qint64 bytes)
  {
    return bytes < 1024 * 1024 ? QStringLiteral ("%1 kB").arg (qMax<qint64> (1, (bytes + 1023) / 1024))
                               : QStringLiteral ("%1 MB").arg (double (bytes) / (1024 * 1024), 0, 'f', 1);
  }

  // IC8TEM-Claude (22/12, voce 518, dal registro di IW2DNI del 19/12): i rapporti di crash finivano solo in «Segnala
  // problema», chi mandava il pacchetto non diceva mai che il programma si era chiuso da solo. Dal piu' nuovo.
  // Il giorno viene dal nome (crash-AAAAMMGG-hhmmss, ora UTC) e non dalla data del file, che alla riapertura diventa quella
  // di oggi: finalizePending aggiunge al .txt le ultime righe del registro (e non al .dmp)
  QFileInfoList ourCrashes (QDir const& data, QString const& pattern, qint64 minSize = 0)
  {
    QFileInfoList out;
    auto const since = QDateTime::currentDateTimeUtc ().addDays (-nbm::support::kCrashDays);
    for (auto const& fi : QDir {data.filePath (QStringLiteral ("CrashReports"))}.entryInfoList ({pattern}, QDir::Files, QDir::Name | QDir::Reversed))
      {
        // data e ora lette a parte e messe in UTC: un'ora che nel fuso locale non esiste (ora legale) resta valida
        auto const part = fi.completeBaseName ().split (QLatin1Char {'-'});
        QDateTime const when {QDate::fromString (part.value (1), QStringLiteral ("yyyyMMdd")),
                              QTime::fromString (part.value (2), QStringLiteral ("hhmmss")), Qt::UTC};
        if (fi.size () >= minSize && (when.isValid () ? when : fi.lastModified ()) >= since) out << fi;
      }
    return out;
  }

  // minidump degli stessi giorni; quelli vuoti (MiniDumpWriteDump non riuscita) non servono
  QFileInfoList ourDumps (QDir const& data) {return ourCrashes (data, QStringLiteral ("crash-*.dmp"), 1);}

  // quelli di macOS stanno nella cartella dell'utente (in Retired quelli gia' mandati ad Apple); altrove non c'e'
  QFileInfoList macCrashes (QString const& homeDir)
  {
    QFileInfoList out;
    if (homeDir.isEmpty ()) return out;
    QDir const reports {QDir {homeDir}.filePath (QStringLiteral ("Library/Logs/DiagnosticReports"))};
    for (auto const& dir : {reports, QDir {reports.filePath (QStringLiteral ("Retired"))}})
      if (dir.exists ())
        out += nbm::reportlog::crashReports (QDir {dir.filePath (QStringLiteral ("nessuna"))}, dir,
                                             QDateTime::currentDateTime ().addDays (-nbm::support::kCrashDays), 50);
    std::stable_sort (out.begin (), out.end (), [] (QFileInfo const& a, QFileInfo const& b) {return a.lastModified () > b.lastModified ();});
    return out;
  }

  // il minidump ha i percorsi dei moduli (UTF-16) e pezzi di pila: il nome della cartella dell'utente, cioe' quello che
  // segue «\Users\» anche nella forma corta (MARIOR~1), si copre con altrettante x senza spostare niente, e il debugger lo
  // legge lo stesso. Se il profilo sta nella radice di un disco (D:\Mario) «D:\» non basta: si cerca col nome
  QByteArray coverHome (QByteArray data, QString const& homeDir)
  {
    auto const home = QDir::cleanPath (homeDir);
    int const first = home.indexOf (QLatin1Char {'/'});
    int const last = home.lastIndexOf (QLatin1Char {'/'}) + 1;
    bool const root = last < first + 3;
    auto const users = root ? home.left (last) : home.mid (first, last - first);   // «D:/» o, senza «C:», «/Users/»
    auto const user = root ? home.mid (last) : QString {};
    if (users.size () < 3 || last >= home.size ()) return data;         // niente da riconoscere
    auto const low = data.toLower ();
    auto const cover = [&data, &low] (QByteArray const& parent, QByteArray const& name, int width) {
        auto const path = (parent + name).toLower ();
        char * const d = data.data ();
        for (int at = 0; (at = low.indexOf (path, at)) >= 0;)
          {
            at += parent.size ();
            for (int n = 0; n < 128 && at + width <= data.size (); ++n, at += width)
              {
                if ((width == 1 || !d[at + 1]) && (uchar (d[at]) < ' ' || std::strchr ("\\/\"", d[at]))) break;   // fine del nome
                d[at] = 'x';
                if (width == 2) d[at + 1] = 0;
              }
          }
      };
    auto const wide = [] (QString const& s) {return QByteArray {reinterpret_cast<char const *> (s.utf16 ()), 2 * s.size ()};};
    for (auto const& separator : {QStringLiteral ("/"), QStringLiteral ("\\"), QStringLiteral ("\\\\")})
      {
        auto const parent = QString {users}.replace (QLatin1Char {'/'}, separator);
        cover (wide (parent), wide (user), 2);
        cover (parent.toUtf8 (), user.toUtf8 (), 1);
        if (root) cover (parent.toLocal8Bit (), user.toLocal8Bit (), 1);
      }
    return data;
  }

  // «wsjtx_2026-12-19-131517_MacBook-di-Mario.crash»: il nome del computer resta fuori
  QString withoutHost (QString name)
  {
    static QRegularExpression const host {R"((_\d{4}-\d{2}-\d{2}-\d{6}(?:-\d+)?)_.*(\.\w+)$)"};
    return name.replace (host, QStringLiteral ("\\1\\2"));
  }
}

namespace nbm
{
  namespace support
  {
    bool isSecretKey (QString const& key)
    {
      auto leaf = key.section (QRegularExpression {R"([\\/])"}, -1);
      leaf.replace (QStringLiteral ("%20"), QStringLiteral (" "));
      auto const low = leaf.toLower ();
      // parole che bastano dentro il nome, ovunque: EQSLPasswd, CloudLogApiKey, wl2_secret, OTPSeed, client_secret...
      for (auto const w : {"password", "passwd", "passphrase", "pwd", "secret", "token", "apikey", "api_key", "api-key",
                           "credential", "cookie", "mail", "privatekey", "private_key", "auth", "bearer", "seed"})
        if (low.contains (QLatin1String {w})) return true;
      // parole intere (IcomLanUser, tcp_pass, QrzUser, FootswitchPin...): «Pass1» del decoder e «nbmBandKeys» restano
      if (low.contains (QLatin1String {"palette"})) return false;   // WideGraph/UserPalette: colori, non un utente
      for (auto const& w : words (leaf))
        for (auto const s : {"pass", "pw", "pin", "key", "user", "username", "login", "session", "sid", "otp"})
          if (w == QLatin1String {s}) return true;
      // dati personali con il nome intero della chiave (EmeCabrillo: Name, Address, City, Postcode...)
      for (auto const s : {"name", "fullname", "address", "street", "city", "postcode", "zipcode", "zip", "phone",
                           "telephone", "mobile"})
        if (low == QLatin1String {s}) return true;
      return false;
    }

    bool hasEmail (QByteArray const& value)
    {
      return value.contains ('@') && emailRe ().match (QString::fromUtf8 (value)).hasMatch ();
    }

    QByteArray redactIni (QByteArray const& ini, QStringList * removed)
    {
      QByteArray out;
      out.reserve (ini.size ());
      QByteArray section;
      int start = 0;
      while (start < ini.size ())
        {
          int end = ini.indexOf ('\n', start);
          if (end < 0) end = ini.size ();
          QByteArray line = ini.mid (start, end - start);
          bool const cr = line.endsWith ('\r');
          if (cr) line.chop (1);
          auto const trimmed = line.trimmed ();
          int const eq = line.indexOf ('=');
          if (trimmed.startsWith ('[') && trimmed.endsWith (']')) section = trimmed.mid (1, trimmed.size () - 2);
          else if (eq > 0 && !trimmed.startsWith (';') && !trimmed.startsWith ('#'))
            {
              auto const key = line.left (eq).trimmed ();
              auto const value = line.mid (eq + 1);
              auto const name = QString::fromUtf8 (key);
              auto const lowValue = value.toLower ();
              // anche i valori: «...?key=abc» in un indirizzo, un'e-mail in un campo qualsiasi
              bool const secret = isSecretKey (name)
                || hasEmail (value)
                || (value.contains ('@') && urlCredentials ().match (QString::fromUtf8 (value)).hasMatch ())
                || (mentionsSecret (lowValue) && assignsSecret (QString::fromUtf8 (value)));
              bool const harmless = value.trimmed ().isEmpty () || lowValue == "true" || lowValue == "false";
              if (secret && !harmless)
                {
                  line = key + '=' + kRemoved;
                  if (removed)
                    removed->append ((section.isEmpty () ? QString {} : QString::fromUtf8 (section) + QLatin1Char {'/'}) + name);
                }
            }
          out += line;
          if (cr) out += '\r';
          if (end < ini.size ()) out += '\n';
          start = end + 1;
        }
      return out;
    }

    QByteArray scrubText (QByteArray const& text, QString const& homeDir)
    {
      QByteArray data = text;
      // cartella dell'utente: «C:\Users\Mario», «C:/Users/Mario» e «C:\\Users\\Mario» (come la scrive QSettings nel .ini),
      // senza badare a maiuscole e minuscole
      auto const home = QDir::cleanPath (homeDir);
      if (home.size () > 3)
        {
          QByteArray const placeholder {"%USERPROFILE%"};
          auto const native = QString {home}.replace (QLatin1Char {'/'}, QLatin1Char {'\\'});   // voce 518: uguale su ogni sistema
          for (auto const& form : {QString {native}.replace (QLatin1Char {'\\'}, QStringLiteral ("\\\\")), native, home})
            data = replaceNoCase (data, form.toUtf8 (), placeholder);
          // voce 518: nei rapporti .ips di macOS (JSON) le barre sono «\/»
          if (data.contains ("\\/")) data = replaceNoCase (data, QString {home}.replace (QLatin1Char {'/'}, QStringLiteral ("\\/")).toUtf8 (), placeholder);
        }
      bool hideList = false;   // righe «\tvalore» dopo «chiave segreta:» nell'elenco delle impostazioni all'avvio
      // e-mail e «password=...»: riga per riga, e solo sulle righe che possono contenerle (il registro pesa decine di MB)
      QByteArray out;
      out.reserve (data.size ());
      int start = 0;
      while (start < data.size ())
        {
          int end = data.indexOf ('\n', start);
          if (end < 0) end = data.size () - 1;
          auto line = data.mid (start, end - start + 1);
          // IC8TEM-Claude (10/12, voce 153, revisione): i registri gia' scritti hanno le impostazioni in chiaro in due forme:
          //   «[...][...][info] OPZIONE Configuration/EQSLPasswd: vecchia -> nuova» (cambio di un'opzione, ogni 10 s)
          //   «Configuration/EQSLPasswd: valore» (elenco delle impostazioni all'avvio, righe senza «[»)
          // con una chiave segreta si toglie tutto il resto della riga
          bool const nl = line.endsWith ('\n');
          if (hideList && line.startsWith ('\t')) {line = "\t" + kRemoved + (nl ? "\n" : ""); start = end + 1; out += line; continue;}
          hideList = false;
          int const opt = line.indexOf ("OPZIONE ");
          int const colon = line.indexOf (": ", opt < 0 ? 0 : opt);
          int const keyFrom = opt >= 0 ? opt + 8 : 0;
          if (colon > keyFrom && (opt >= 0 || (!line.startsWith ('[') && line.indexOf (' ') > colon)))
            {
              auto const key = QString::fromUtf8 (line.mid (keyFrom, colon - keyFrom)).trimmed ();
              if (!key.contains (QLatin1Char {' '}) && isSecretKey (key))
                {
                  out += line.left (colon + 2) + kRemoved + (nl ? "\n" : "");
                  start = end + 1;
                  continue;
                }
            }
          else if (!line.startsWith ('[') && line.trimmed ().endsWith (':')
                   && isSecretKey (QString::fromUtf8 (line.trimmed ().chopped (1))))
            hideList = true;   // «chiave:» seguita dai valori dell'elenco, uno per riga
          bool const at = line.contains ('@');
          bool const word = mentionsSecret (line.toLower ());
          if (at || word)
            {
              auto s = QString::fromUtf8 (line);
              if (at)
                {
                  s.replace (urlCredentials (), QStringLiteral ("\\1<removed>@"));
                  s.replace (emailRe (), QStringLiteral ("<e-mail removed>"));
                }
              if (word)
                {
                  s.replace (secretAssignment (), QStringLiteral ("\\1<removed>"));
                  s.replace (weakAssignment (), QStringLiteral ("\\1<removed>"));
                  static QRegularExpression const otp {R"((OTP key with )\S+)", QRegularExpression::CaseInsensitiveOption};
                  s.replace (otp, QStringLiteral ("\\1<removed>"));   // riga TOTP di WSJT-X con il seme
                }
              line = s.toUtf8 ();
            }
          out += line;
          start = end + 1;
        }
      return out;
    }

    QString iniValue (QByteArray const& ini, QString const& section, QString const& key)
    {
      bool inSection = false;
      for (auto const& raw : ini.split ('\n'))
        {
          auto const line = raw.trimmed ();
          if (line.startsWith ('[') && line.endsWith (']'))
            {
              inSection = QString::fromUtf8 (line.mid (1, line.size () - 2)) == section;
              continue;
            }
          if (!inSection) continue;
          int const eq = line.indexOf ('=');
          if (eq <= 0 || QString::fromUtf8 (line.left (eq).trimmed ()) != key) continue;
          auto value = QString::fromUtf8 (line.mid (eq + 1).trimmed ());
          if (value.startsWith (QStringLiteral ("@Variant(")))
            {
              // ...TransceiverFactory::PTTMethod\0\0\0\0\xfPTT_method_CAT\0)
              // il nome segue l'escape della lunghezza (\xf, \0): QSettings non lascia mai una cifra
              // esadecimale nuda dopo un \x, quindi l'escape si toglie intero
              static QRegularExpression const name {R"((?:\\x[0-9a-fA-F]+|\\0)([A-Za-z_][A-Za-z0-9_]{2,})\\0\)$)"};
              auto const m = name.match (value);
              return m.hasMatch () ? m.captured (1) : QStringLiteral ("(binary)");
            }
          if (value.size () >= 2 && value.startsWith (QLatin1Char {'"'}) && value.endsWith (QLatin1Char {'"'}))
            value = value.mid (1, value.size () - 2);
          return value;
        }
      return {};
    }

    QList<Item> plan (Inputs const& in)
    {
      QList<Item> items;
      QDir const data {in.dataDir};
      QFileInfo const current {data.filePath (QStringLiteral ("NBMODES-verbose.log"))};
      if (current.isFile ())
        items.append ({QStringLiteral ("NBMODES-verbose.log"), current.absoluteFilePath (), current.size (), kCurrentLogLimit, false});
      // giorni messi a riposo (verbose-archive, NBMODES-verbose-AAAA-MM-GG.log) e le vecchie copie di verbose-logs:
      // i piu' recenti per primi
      QFileInfoList older;
      older += QDir {data.filePath (QStringLiteral ("verbose-archive"))}.entryInfoList ({QStringLiteral ("NBMODES-verbose*.log")}, QDir::Files);
      older += QDir {data.filePath (QStringLiteral ("verbose-logs"))}.entryInfoList ({QStringLiteral ("NBMODES-verbose*.log")}, QDir::Files);
      std::sort (older.begin (), older.end (), [] (QFileInfo const& a, QFileInfo const& b) {
          return a.lastModified () != b.lastModified () ? a.lastModified () > b.lastModified () : a.fileName () > b.fileName ();
        });
      for (int i = 0; i < older.size () && i < kArchiveDays; ++i)
        items.append ({older[i].dir ().dirName () + QLatin1Char {'/'} + older[i].fileName (), older[i].absoluteFilePath (), older[i].size (),
                       kArchiveLogLimit, false});
      QFileInfo const cfg {data.filePath (QStringLiteral ("NBMODES-verbose.cfg"))};
      if (cfg.isFile ()) items.append ({cfg.fileName (), cfg.absoluteFilePath (), cfg.size (), 64 * 1024, false});
      QFileInfo const ini {in.iniPath};
      if (ini.isFile ())
        items.append ({QStringLiteral ("settings-without-passwords.ini"), ini.absoluteFilePath (), ini.size (), 8ll * 1024 * 1024, true});
      // voce 518: rapporti di crash, poi il minidump piu' recente che sta nel limite, poi quelli di macOS
      auto const reports = [&items] (QFileInfoList const& l, QString const& folder) {
          int n = 0;
          for (auto const& fi : l)
            if (fi.size () < kCrashFileLimit && n++ < kCrashReports)
              items.append ({folder + withoutHost (fi.fileName ()), fi.absoluteFilePath (), fi.size (), kCrashFileLimit, false});
        };
      reports (ourCrashes (data, QStringLiteral ("crash-*.txt")), QStringLiteral ("CrashReports/"));
      if (in.memoryDump)
        for (auto const& fi : ourDumps (data))
          if (fi.size () < kCrashFileLimit)
            {
              items.append ({QStringLiteral ("CrashReports/") + fi.fileName (), fi.absoluteFilePath (), fi.size (), kCrashFileLimit, false, true});
              break;
            }
      reports (macCrashes (in.homeDir), QStringLiteral ("DiagnosticReports/"));
      if (!in.photo.isEmpty ()) items.append ({QStringLiteral ("window.png"), {}, in.photo.size (), 0, false, false, true});   // voce 868
      items.append ({QStringLiteral ("system-info.txt"), {}, 0, 0, false});
      return items;
    }

    QString systemInfo (Inputs const& in, QList<Item> const& items, QStringList const& removed)
    {
      QByteArray ini;
      {
        QFile f {in.iniPath};
        if (f.open (QIODevice::ReadOnly) && f.size () < 8ll * 1024 * 1024) ini = f.readAll ();
      }
      auto cfg = [&ini] (char const * key) {
          auto const v = iniValue (ini, QStringLiteral ("Configuration"), QString::fromLatin1 (key));
          return v.isEmpty () ? QStringLiteral ("-") : v;
        };
      // testo per IC8TEM: in italiano fisso, come gli altri resoconti di collaudo
      QString t;
      auto line = [&t] (QString const& label, QString const& value) {t += label + QStringLiteral (": ") + value + QLatin1Char {'\n'};};
      t += QStringLiteral ("NBMODES-IC8TEM - pacchetto per l'assistenza\n\n");
      line (QStringLiteral ("Creato"), QDateTime::currentDateTimeUtc ().toString (QStringLiteral ("yyyy-MM-dd HH:mm:ss")) + QStringLiteral (" UTC"));
      line (QStringLiteral ("Programma"), QCoreApplication::applicationName () + QStringLiteral (" ") + QCoreApplication::applicationVersion ());
#ifdef NBM_BUILD_COMMIT
      line (QStringLiteral ("Commit"), QStringLiteral (NBM_BUILD_COMMIT " (" NBM_BUILD_SHORT ") ramo " NBM_BUILD_BRANCH " del " NBM_BUILD_DATE ", " NBM_BUILD_KIND));
#else
      line (QStringLiteral ("Commit"), QStringLiteral ("(non disponibile)"));
#endif
      line (QStringLiteral ("Istanza"), in.instance + (in.testMode ? QStringLiteral ("  [--test-mode]") : QString {}));
      line (QStringLiteral ("Qt"), QString::fromLatin1 (qVersion ()));
      line (QStringLiteral ("Windows"), QSysInfo::prettyProductName () + QStringLiteral (" (kernel ") + QSysInfo::kernelVersion ()
            + QStringLiteral (", ") + QSysInfo::currentCpuArchitecture () + QStringLiteral (")"));
      QString cpu;
#ifdef Q_OS_WIN
      cpu = QSettings {QStringLiteral ("HKEY_LOCAL_MACHINE\\HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0"), QSettings::NativeFormat}
              .value (QStringLiteral ("ProcessorNameString")).toString ().simplified ();
#endif
      line (QStringLiteral ("CPU"), (cpu.isEmpty () ? QStringLiteral ("?") : cpu)
            + QStringLiteral (", %1 processori logici").arg (QThread::idealThreadCount ()));
#ifdef Q_OS_WIN
      MEMORYSTATUSEX m;
      m.dwLength = sizeof m;
      if (GlobalMemoryStatusEx (&m))   // da Windows 2000
        line (QStringLiteral ("RAM"), QStringLiteral ("%1 MB in tutto, %2 MB libera").arg (m.ullTotalPhys / (1024 * 1024)).arg (m.ullAvailPhys / (1024 * 1024)));
#endif
      QStorageInfo const disk {in.dataDir};
      if (disk.isValid ())
        line (QStringLiteral ("Disco dei dati"), QStringLiteral ("%1 MB liberi").arg (disk.bytesAvailable () / (1024 * 1024)));
      // gli schermi si leggono solo nel thread dell'interfaccia: lo zip si prepara in un altro thread
      t += in.screens.isEmpty () && QThread::currentThread () == QCoreApplication::instance ()->thread () ? screensText () : in.screens;
      t += QLatin1Char {'\n'};
      line (QStringLiteral ("Profilo in uso"), iniValue (ini, QStringLiteral ("MultiSettings"), QStringLiteral ("CurrentName")));
      line (QStringLiteral ("Audio ingresso"), cfg ("SoundInName") + QStringLiteral (" (canale ") + cfg ("AudioInputChannel") + QStringLiteral (")"));
      line (QStringLiteral ("Audio uscita"), cfg ("SoundOutName") + QStringLiteral (" (canale ") + cfg ("AudioOutputChannel") + QStringLiteral (")"));
      line (QStringLiteral ("Radio"), cfg ("Rig"));
      line (QStringLiteral ("CAT seriale"), cfg ("CATSerialPort") + QStringLiteral (" a ") + cfg ("CATSerialRate") + QStringLiteral (" baud"));
      line (QStringLiteral ("CAT di rete"), cfg ("CATNetworkPort"));
      line (QStringLiteral ("PTT"), cfg ("PTTMethod") + QStringLiteral (", porta ") + cfg ("PTTport"));
      line (QStringLiteral ("Split"), cfg ("SplitMode"));
      // IC8TEM-Claude (22/12, voce 518): sempre scritto, anche con 0: si sa subito se il programma si e' chiuso da solo
      t += QLatin1Char {'\n'};
      QDir const data {in.dataDir};
      int const crashes = ourCrashes (data, QStringLiteral ("crash-*.txt")).size ();
      line (QStringLiteral ("Crash negli ultimi %1 giorni").arg (kCrashDays), QString::number (crashes)
            + (crashes > kCrashReports ? QStringLiteral (" (nel pacchetto i %1 piu' recenti)").arg (kCrashReports) : QString {}));
      if (int const n = macCrashes (in.homeDir).size ())   // lo stesso crash di solito ha tutti e due i rapporti
        line (QStringLiteral ("Rapporti di macOS negli ultimi %1 giorni").arg (kCrashDays), QString::number (n));
      auto const dumps = ourDumps (data);
      if (!dumps.isEmpty () && (!in.memoryDump || dumps.first ().size () >= kCrashFileLimit))   // c'e', nella cartella CrashReports
        line (QStringLiteral ("Minidump rimasto fuori"), QStringLiteral ("%1, %2 (%3)")
              .arg (dumps.first ().fileName (), mb (dumps.first ().size ()),
                    in.memoryDump ? QStringLiteral ("limite %1").arg (mb (kCrashFileLimit)) : QStringLiteral ("tolto dall'operatore o pacchetto automatico")));
      t += QStringLiteral ("\nNel pacchetto:\n");
      for (auto const& it : items)
        if (!it.path.isEmpty ())
          t += QStringLiteral ("  %1 (%2%3)\n").arg (it.name, mb (it.size),
                                                     it.size > it.limit ? QStringLiteral (", solo gli ultimi %1").arg (mb (it.limit)) : QString {});
      t += QStringLiteral ("  system-info.txt\n");
      t += QStringLiteral ("\nTolti dalla configurazione (%1 valori, solo i nomi):\n").arg (removed.size ());
      for (auto const& r : removed) t += QStringLiteral ("  ") + r + QLatin1Char {'\n'};
      t += QStringLiteral ("\nNon inclusi: log ADIF, registrazioni WAV, ALL.TXT, database, password e chiavi.\n"
                           "La cartella dell'utente di Windows e' scritta come %USERPROFILE%.\n");
      for (auto const& it : items)
        if (it.dump)
          t += QStringLiteral ("%1 e' una copia della memoria: non si puo' filtrare e puo' contenere pezzi di quello che c'era in "
                               "memoria, password comprese; e' coperto solo il nome della cartella dell'utente.\n").arg (it.name);
      return t;
    }

    QString screensText ()
    {
      QString t;
      if (!qobject_cast<QGuiApplication *> (QCoreApplication::instance ())) return t;
      auto const screens = QGuiApplication::screens ();
      for (int i = 0; i < screens.size (); ++i)
        {
          auto const* s = screens[i];
          t += QStringLiteral ("Schermo %1: %2x%3, scala %4, %5 dpi%6\n").arg (i + 1).arg (s->geometry ().width ())
                 .arg (s->geometry ().height ()).arg (s->devicePixelRatio ()).arg (qRound (s->logicalDotsPerInch ()))
                 .arg (s == QGuiApplication::primaryScreen () ? QStringLiteral (", principale") : QString {});
        }
      return t;
    }

    QString fileName (QDateTime const& utc)
    {
      return QStringLiteral ("NBMODES-support-%1Z.zip").arg (utc.toUTC ().toString (QStringLiteral ("yyyyMMdd-HHmmss")));
    }

    QString defaultFolder ()
    {
      auto folder = QStandardPaths::writableLocation (QStandardPaths::DesktopLocation);
      if (folder.isEmpty () || !QFileInfo {folder}.isDir ()) folder = QStandardPaths::writableLocation (QStandardPaths::DocumentsLocation);
      return folder;
    }

    bool create (QString const& zipPath, Inputs const& in, QList<Item> const& items, QString * error)
    {
      QStringList removed;
      QByteArray iniData;
      QString const tmp = zipPath + QStringLiteral (".part");
      QFile::remove (tmp);
      bool good = false;
      bool noMemory = false;
      // IC8TEM-Claude (22/12, voce 551, seconda revisione): decine di MB di registro da leggere e ripulire. Se la memoria
      // manca il pacchetto non riesce (messaggio qui sotto), il programma resta aperto
      try
      {
        // la configurazione per prima: i nomi delle chiavi tolte vanno nel file di informazioni
        for (auto const& it : items)
          if (it.ini)
            {
              bool cut = false;
              iniData = redactIni (readTail (it.path, it.limit, &cut), &removed);
              iniData = scrubText (iniData, in.homeDir);
            }
        ZipWriter zip {tmp};
        good = zip.isOpen ();
        for (auto const& it : items)
          {
            if (!good) break;
            if (it.ini) {good = zip.add (it.name, iniData); continue;}
            if (it.photo) {good = zip.add (it.name, in.photo); continue;}   // voce 868
            if (it.path.isEmpty ()) {good = zip.add (it.name, scrubText (systemInfo (in, items, removed).toUtf8 (), in.homeDir)); continue;}
            bool cut = false;
            auto data = readTail (it.path, it.limit, &cut);   // un file alla volta: la RAM dei PC vecchi
            if (it.dump)   // voce 518: binario, cosi' com'e'; un pezzo solo non si aprirebbe
              {
                if (!cut) good = zip.add (it.name, coverHome (data, in.homeDir));
                continue;
              }
            if (cut) data.prepend (QStringLiteral ("[... solo la parte finale del file: %1 ...]\n").arg (mb (it.limit)).toUtf8 ());
            good = zip.add (it.name, scrubText (data, in.homeDir));
          }
        good = zip.close () && good;
      }
      catch (...)
      {
        good = false;
        noMemory = true;
        LOG_WARN ("Pacchetto per l'assistenza: memoria non sufficiente");
      }
      if (good)
        {
          QFile::remove (zipPath);
          good = QFile::rename (tmp, zipPath);
        }
      if (!good)
        {
          QFile::remove (tmp);
          if (error) *error = noMemory ? nbm::noMemoryText () : tr ("Cannot write %1").arg (QDir::toNativeSeparators (zipPath));
          LOG_WARN ("Pacchetto per l'assistenza NON scritto: " << QDir::toNativeSeparators (zipPath).toStdString ());
          return false;
        }
      LOG_INFO ("Pacchetto per l'assistenza scritto: " << QDir::toNativeSeparators (zipPath).toStdString ()
                << " (" << removed.size () << " valori tolti dalla configurazione)");
      return true;
    }

    QString describe (QList<Item> const& items)
    {
      QString t;
      for (auto const& it : items)
        {
          QString what;
          if (it.ini) what = tr ("settings, without passwords, API keys, tokens and e-mail addresses");
          else if (it.photo) what = tr ("picture of the NBMODES window (callsigns, frequencies and messages on the screen)");
          else if (it.path.isEmpty ()) what = tr ("program version, Windows, RAM, CPU, screens, sound cards, radio and ports");
          else if (it.name.endsWith (QStringLiteral (".cfg"))) what = tr ("options of the verbose log");
          else if (it.dump) what = tr ("memory snapshot of a crash (what the program was doing at that moment)");
          else if (it.name.startsWith (QStringLiteral ("CrashReports/")) || it.name.startsWith (QStringLiteral ("DiagnosticReports/")))
            what = tr ("crash report");
          else what = tr ("verbose log");
          t += QStringLiteral ("• %1 — %2").arg (it.name, what);
          if (!it.path.isEmpty ())
            t += it.size > it.limit ? tr (" (%1, only the last %2)").arg (mb (it.size), mb (it.limit))
                                    : QStringLiteral (" (%1)").arg (mb (it.size));
          t += QLatin1Char {'\n'};
        }
      t += QLatin1Char {'\n'} + tr ("Not included: ADIF log, WAV recordings, ALL.TXT, database, passwords and keys. "
                                    "Your Windows user folder is written as %USERPROFILE%. Nothing is sent: you send the file.");
      for (auto const& it : items)
        if (it.dump)   // voce 518 (revisione): la frase sopra per questo file non vale
          t += QStringLiteral ("\n\n") + tr ("The memory snapshot is the exception: it cannot be filtered and may contain pieces of what was in memory, passwords included.");
      return t;
    }

    bool showAndCreate (QWidget * parent, Inputs const& inputs, QString const& startFolder)
    {
      auto in = inputs;
      in.memoryDump = true;   // voce 518: qui l'elenco si vede prima di creare lo zip
      auto items = plan (in);
      QString folder = startFolder.isEmpty () ? defaultFolder () : startFolder;
      auto const name = fileName (QDateTime::currentDateTimeUtc ());
      QDialog dlg {parent};
      dlg.setWindowTitle (tr ("Support package"));
      auto * v = new QVBoxLayout {&dlg};
      auto * intro = new QLabel {tr ("A .zip file to send to IC8TEM when something does not work. It will contain:"), &dlg};
      intro->setWordWrap (true);
      v->addWidget (intro);
      auto * list = new QPlainTextEdit {describe (items), &dlg};
      list->setReadOnly (true);
      list->setObjectName (QStringLiteral ("nbmSupportList"));
      list->setMinimumSize (560, 200);
      v->addWidget (list, 1);
      // voce 518 (revisione): l'avviso in fondo all'elenco puo' restare fuori vista: qui si legge sempre, e si puo' togliere
      if (std::any_of (items.cbegin (), items.cend (), [] (Item const& it) {return it.dump;}))
        {
          auto * memory = new QCheckBox {tr ("Include the memory snapshot of the crash (it may contain passwords)"), &dlg};
          memory->setObjectName (QStringLiteral ("nbmSupportDump"));
          memory->setChecked (true);
          v->addWidget (memory);
          QObject::connect (memory, &QCheckBox::toggled, &dlg, [&in, &items, list] (bool on) {
              in.memoryDump = on;
              items = plan (in);
              list->setPlainText (describe (items));
            });
        }
      // voce 868: la foto si vede nell'elenco e si puo' togliere
      if (!in.photo.isEmpty ())
        {
          auto * photo = new QCheckBox {tr ("Include the picture of the window"), &dlg};
          photo->setObjectName (QStringLiteral ("nbmSupportPhoto"));
          photo->setChecked (true);
          v->addWidget (photo);
          QObject::connect (photo, &QCheckBox::toggled, &dlg, [&in, &items, list, png = in.photo] (bool on) {
              in.photo = on ? png : QByteArray {};
              items = plan (in);
              list->setPlainText (describe (items));
            });
        }
      auto * row = new QHBoxLayout;
      auto * where = new QLabel {&dlg};
      where->setWordWrap (true);
      auto showWhere = [where, &folder, name] {where->setText (tr ("File: %1").arg (QDir::toNativeSeparators (QDir {folder}.filePath (name))));};
      showWhere ();
      auto * change = new QPushButton {tr ("Change folder…"), &dlg};
      row->addWidget (where, 1);
      row->addWidget (change);
      v->addLayout (row);
      auto * buttons = new QHBoxLayout;
      auto * cancel = new QPushButton {tr ("Cancel"), &dlg};
      auto * ok = new QPushButton {tr ("Create package"), &dlg};
      ok->setDefault (true);
      buttons->addStretch (1);
      buttons->addWidget (cancel);
      buttons->addWidget (ok);
      v->addLayout (buttons);
      QObject::connect (change, &QPushButton::clicked, &dlg, [&dlg, &folder, showWhere] {
          auto const f = QFileDialog::getExistingDirectory (&dlg, tr ("Folder for the support package"), folder);
          if (!f.isEmpty ()) {folder = f; showWhere ();}
        });
      QObject::connect (cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
      QObject::connect (ok, &QPushButton::clicked, &dlg, &QDialog::accept);
      // prova a vista: foto della finestra (NBM_TEST_GUI e NBM_SUPPORT_GRAB=<png>), poi si crea lo zip da sola
      if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_SUPPORT_GRAB"))
        QTimer::singleShot (1500, &dlg, [&dlg] {dlg.grab ().save (qEnvironmentVariable ("NBM_SUPPORT_GRAB")); dlg.accept ();});
      if (dlg.exec () != QDialog::Accepted) return false;
      auto const zipPath = QDir {folder}.filePath (name);
      // IC8TEM-Claude (10/12, voce 153, revisione): fino a 64 MB di registro da leggere, ripulire e comprimere: su un PC
      // vecchio sono secondi. Si fa in un altro thread a bassa priorita', cosi' la finestra principale (e la sequenza di
      // TX, se si e' in aria) non si ferma; intanto una finestrella «Preparo il pacchetto…»
      auto job = in;
      job.screens = screensText ();
      QString error;
      QProgressDialog wait {tr ("Preparing the support package…"), QString {}, 0, 0, parent};
      wait.setWindowTitle (tr ("Support package"));
      wait.setWindowModality (Qt::WindowModal);
      wait.setMinimumDuration (300);
      QFutureWatcher<bool> watcher;
      QEventLoop loop;
      QObject::connect (&watcher, &QFutureWatcher<bool>::finished, &loop, &QEventLoop::quit);
      watcher.setFuture (QtConcurrent::run ([zipPath, job, items, &error] {
          QThread::currentThread ()->setPriority (QThread::LowPriority);
          QString e;
          bool const ok = create (zipPath, job, items, &e);
          error = e;   // letto solo dopo la fine del lavoro
          return ok;
        }));
      if (!watcher.isFinished ()) loop.exec ();
      wait.close ();
      bool const good = nbm::safeResult (watcher, false, "Pacchetto per l'assistenza");   // voce 551
      if (!good)
        {
          QMessageBox::warning (parent, tr ("Support package"), error);
          return false;
        }
      if (qEnvironmentVariableIsSet ("NBM_TEST_GUI") && qEnvironmentVariableIsSet ("NBM_SUPPORT_GRAB")) return true;
      QMessageBox box {QMessageBox::Information, tr ("Support package"),
                       tr ("Ready. Send this file to IC8TEM (nothing has been sent):\n%1").arg (QDir::toNativeSeparators (zipPath)),
                       QMessageBox::NoButton, parent};
      auto * open = box.addButton (tr ("Open folder"), QMessageBox::ActionRole);
      box.addButton (QMessageBox::Close);
      box.exec ();
      if (box.clickedButton () == open) QDesktopServices::openUrl (QUrl::fromLocalFile (folder));
      return true;
    }
  }
}
