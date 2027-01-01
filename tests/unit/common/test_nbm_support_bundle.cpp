// IC8TEM-Claude (10/12, voce 153): pacchetto per l'assistenza. Filtro dei segreti nel .ini (per nome della chiave e
// e-mail nei valori), pulizia del registro verboso, elenco dei file (niente ADIF ne' WAV) e zip leggibile:
// si rilegge lo zip scritto, si controlla il CRC e si cerca ogni segreto finto in ogni file.
// IC8TEM-Claude (22/12, voce 518): rapporti di crash degli ultimi 7 giorni, i nostri e quelli di macOS.
#include <QtTest>

#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QPlainTextEdit>
#include <QTemporaryDir>
#include <QTimer>

#include <zlib.h>

#include "widgets/NbmSupportBundle.hpp"

namespace
{
  quint32 crc32 (QByteArray const& d)
  {
    quint32 c = 0xFFFFFFFFu;
    for (auto const ch : d)
      {
        c ^= quint8 (ch);
        for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
      }
    return c ^ 0xFFFFFFFFu;
  }

  quint16 get16 (QByteArray const& b, int at) {return quint16 (quint8 (b[at]) | (quint8 (b[at + 1]) << 8));}
  quint32 get32 (QByteArray const& b, int at) {return quint32 (get16 (b, at)) | (quint32 (get16 (b, at + 2)) << 16);}

  // lettore minimo: directory centrale in fondo, poi ogni file dall'intestazione locale; deflate grezzo -> qUncompress
  QMap<QString, QByteArray> readZip (QString const& path, QStringList * errors)
  {
    QMap<QString, QByteArray> out;
    QFile f {path};
    if (!f.open (QIODevice::ReadOnly)) {*errors << "non si apre"; return out;}
    auto const z = f.readAll ();
    int const end = z.lastIndexOf (QByteArray::fromHex ("504b0506"));
    if (end < 0) {*errors << "manca la fine della directory"; return out;}
    int const count = get16 (z, end + 10);
    int cd = int (get32 (z, end + 16));
    for (int i = 0; i < count; ++i)
      {
        if (get32 (z, cd) != 0x02014b50u) {*errors << "directory rovinata"; return out;}
        int const method = get16 (z, cd + 10);
        quint32 const crc = get32 (z, cd + 16);
        int const csize = int (get32 (z, cd + 20));
        int const usize = int (get32 (z, cd + 24));
        int const nameLen = get16 (z, cd + 28);
        int const extra = get16 (z, cd + 30);
        int const comment = get16 (z, cd + 32);
        int const local = int (get32 (z, cd + 42));
        auto const name = QString::fromUtf8 (z.mid (cd + 46, nameLen));
        cd += 46 + nameLen + extra + comment;
        if (get32 (z, local) != 0x04034b50u) {*errors << name + ": intestazione locale rovinata"; continue;}
        int const dataAt = local + 30 + get16 (z, local + 26) + get16 (z, local + 28);
        auto const body = z.mid (dataAt, csize);
        QByteArray data;
        if (method == 0) data = body;
        else if (method == 8)
          {
            // deflate grezzo come lo legge Esplora risorse (zlib con finestra -15, senza intestazione)
            data.resize (usize);
            z_stream zs {};
            zs.next_in = reinterpret_cast<Bytef *> (const_cast<char *> (body.constData ()));
            zs.avail_in = uInt (body.size ());
            zs.next_out = reinterpret_cast<Bytef *> (data.data ());
            zs.avail_out = uInt (usize);
            if (inflateInit2 (&zs, -15) != Z_OK || inflate (&zs, Z_FINISH) != Z_STREAM_END) *errors << name + ": deflate non valido";
            data.resize (int (zs.total_out));
            inflateEnd (&zs);
          }
        else {*errors << name + ": metodo sconosciuto"; continue;}
        if (data.size () != usize) *errors << name + ": dimensione sbagliata";
        if (crc32 (data) != crc) *errors << name + ": CRC sbagliato";
        out.insert (name, data);
      }
    return out;
  }

  void writeFile (QString const& path, QByteArray const& data, QDateTime const& when = {})
  {
    QDir {}.mkpath (QFileInfo {path}.absolutePath ());
    QFile f {path};
    QVERIFY (f.open (QIODevice::WriteOnly));
    f.write (data);
    f.close ();
    if (when.isValid ())
      {
        QVERIFY (f.open (QIODevice::ReadWrite));
        QVERIFY (f.setFileTime (when, QFileDevice::FileModificationTime));
      }
  }

  // segreti finti: nessuno deve comparire nello zip
  QList<QByteArray> const kSecrets {"Segreto-EQSL-123", "chiave-cloudlog-456", "seme-otp-789", "mario.rossi@esempio.it",
                                    "pw-qrz-321", "utente-lan-654", "token-finto-987", "pw-nel-log-111", "token-nel-log-222",
                                    "chiave-url-333", "segreto-wl2-444", "Mario Rossi"};
}

class TestNbmSupportBundle : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void secretKeys_data ()
  {
    QTest::addColumn<QString> ("key");
    QTest::addColumn<bool> ("secret");
    for (auto const k : {"EQSLPasswd", "Configuration/EQSLKeyAccount", "Configuration\\EQSLPasswd", "CloudLogApiKey", "wl2_secret", "OTPSeed",
                         "nbmQrzPassword", "IcomLanUser", "IcomLanPassword", "tcp_pass", "wspr_pass", "client_secret",
                         "Email", "NBM/Cluster/Password", "NBM/KST/Password", "LoTWUser", "ApiToken", "Session",
                         "MyEmailAddress", "Other%20config\\Configuration\\EQSLPasswd", "QrzLogin", "AuthHeader"})
      QTest::newRow (k) << QString::fromLatin1 (k) << true;
    for (auto const k : {"MyCall", "MyGrid", "Pass1", "nbmBandKeys", "SoundInName", "SoundOutName", "Rig", "CATSerialPort",
                         "PTTMethod", "PTTport", "CATNetworkPort", "SeenSuggestedFrequencyKeys", "Mode", "DialFreq",
                         "NBM/Cluster/Server", "NBM/Cluster/Call", "AdifLogFile", "UiLanguage", "OTPinterval_x"})
      QTest::newRow (k) << QString::fromLatin1 (k) << false;
  }

  void secretKeys ()
  {
    QFETCH (QString, key);
    QFETCH (bool, secret);
    QCOMPARE (nbm::support::isSecretKey (key), secret);
  }

  void redactIni ()
  {
    QByteArray const ini =
      "[General]\r\n"
      "ver=1\r\n"
      "\r\n"
      "[Configuration]\r\n"
      "MyCall=IC8TEM\r\n"
      "MyGrid=JN70\r\n"
      "EQSLPasswd=Segreto-EQSL-123\r\n"
      "EQSLUser=IC8TEM\r\n"
      "CloudLogApiKey=chiave-cloudlog-456\r\n"
      "CloudLogApiUrl=https://log.esempio.it/index.php/api?key=chiave-url-333&x=1\r\n"
      "OTPSeed=seme-otp-789\r\n"
      "Pass1=1\r\n"
      "TwoPass=true\r\n"
      "Note=scrivete a mario.rossi@esempio.it\r\n"
      "SoundInName=Microfono (USB Audio CODEC)\r\n"
      "PTTMethod=@Variant(\\0\\0\\0\\x7f\\0\\0\\0\\x1eTransceiverFactory::PTTMethod\\0\\0\\0\\0\\xfPTT_method_CAT\\0)\r\n"
      "[NBM]\r\n"
      "Cluster\\PasswordInKeychain=true\r\n"
      "Qrz\\nbmQrzPassword=pw-qrz-321\r\n"
      "IcomLanUser=utente-lan-654\r\n"
      "wl2_secret=segreto-wl2-444\r\n"
      "Cluster\\Server=dxc.esempio.it:7300\r\n";
    QStringList removed;
    auto const out = nbm::support::redactIni (ini, &removed);
    for (auto const& s : kSecrets) QVERIFY2 (!out.contains (s), s.constData ());
    QVERIFY (out.contains ("MyCall=IC8TEM\r\n"));
    QVERIFY (out.contains ("Pass1=1\r\n"));
    QVERIFY (out.contains ("TwoPass=true\r\n"));                           // vero/falso: nessun segreto
    QVERIFY (out.contains ("Cluster\\PasswordInKeychain=true\r\n"));
    QVERIFY (out.contains ("EQSLPasswd=<removed>\r\n"));
    QVERIFY (out.contains ("CloudLogApiUrl=<removed>\r\n"));                // ?key= nell'indirizzo
    QVERIFY (out.contains ("Note=<removed>\r\n"));                          // e-mail nel valore
    QVERIFY (out.contains ("SoundInName=Microfono (USB Audio CODEC)\r\n"));
    QVERIFY (out.contains ("Cluster\\Server=dxc.esempio.it:7300\r\n"));
    QVERIFY (out.contains ("[NBM]\r\n"));
    QCOMPARE (out.count ('\n'), ini.count ('\n'));                         // stesse righe, a capo CRLF conservati
    QVERIFY (removed.contains ("Configuration/EQSLPasswd"));
    QVERIFY (removed.contains ("NBM/IcomLanUser"));
    QVERIFY (nbm::support::redactIni ("[EmeCabrillo]\nName=Mario Rossi\nCity=Napoli\nCategory=SO\n").contains ("Category=SO"));
    QVERIFY (!nbm::support::redactIni ("[EmeCabrillo]\nName=Mario Rossi\nCity=Napoli\n").contains ("Napoli"));
    QVERIFY (!nbm::support::redactIni ("[C]\nAngelApi=http://u:segreto@10.0.0.1/x\n").contains ("segreto"));
    QVERIFY (!nbm::support::isSecretKey ("WideGraph/UserPalette"));
    QCOMPARE (removed.size (), 9);   // EQSLPasswd, EQSLUser, ApiKey, ApiUrl, OTPSeed, Note, QrzPassword, LanUser, wl2_secret
    for (auto const& r : removed) for (auto const& s : kSecrets) QVERIFY (!r.toUtf8 ().contains (s));
    QCOMPARE (nbm::support::iniValue (ini, "Configuration", "PTTMethod"), QString {"PTT_method_CAT"});
    QCOMPARE (nbm::support::iniValue (ini, "Configuration", "SoundInName"), QString {"Microfono (USB Audio CODEC)"});
    QCOMPARE (nbm::support::iniValue (ini, "NBM", "MyCall"), QString {});
  }

  void scrubText ()
  {
    QByteArray const log =
      "[SYSLOG][2026-12-10 21:00:00.000000][INFO] Carico C:\\Users\\Mario Rossi\\AppData\\Local\\NBMODES-IC8TEM\\cty.dat\n"
      "[SYSLOG][2026-12-10 21:00:01.000000][INFO] ADIF c:/Users/Mario Rossi/Documents/log.adi\n"
      "[SYSLOG][2026-12-10 21:00:02.000000][INFO] QRZ https://xmldata.qrz.com/xml/?username=IC8TEM;password=pw-nel-log-111\n"
      "[SYSLOG][2026-12-10 21:00:03.000000][INFO] Authorization: Bearer token-nel-log-222\n"
      "[SYSLOG][2026-12-10 21:00:04.000000][INFO] invio a mario.rossi@esempio.it\n"
      "[SYSLOG][2026-12-10 21:00:05.000000][INFO] decoder pass=2 ping 140 ms key=chiave-url-333\n"
      // revisione: righe dei registri gia' scritti dalle versioni di prima
      "[SYSLOG][2026-12-10 21:00:07.000000][INFO] OPZIONE Configuration/EQSLPasswd: (assente) -> Segreto-EQSL-123 con spazi\n"
      "[SYSLOG][2026-12-10 21:00:08.000000][INFO] OPZIONE NBM/IcomLanUser: utente-lan-654 -> altro\n"
      "[SYSLOG][2026-12-10 21:00:09.000000][INFO] OPZIONE Configuration/MyGrid: JN70 -> JN70AA\n"
      "++++++++++++++++++++++++++++ Settings ++++++++++++++++++++++++++++\n"
      "Configuration/CloudLogApiKey: chiave-cloudlog-456\n"
      "Configuration/MyCall: IC8TEM\n"
      "NBM/QrzXml/Password:\n"
      "\tpw-qrz-321\n"
      "Configuration/OTPSeed: <seme-otp-789\n"
      "[SYSLOG][2026-12-10 21:00:10.000000][INFO] TOTP: Generating OTP key with seme-otp-789\n"
      "[SYSLOG][2026-12-10 21:00:11.000000][INFO] Cloudlog http://utente:segreto-wl2-444@192.168.1.5/index.php\n"
      "[SYSLOG][2026-12-10 21:00:12.000000][INFO] cartella c:\\users\\mario rossi\\desktop e C:\\\\Users\\\\Mario Rossi\\\\x.ini\n"
      "[SYSLOG][2026-12-10 21:00:06.000000][INFO] MULTI ANSWER ok";
    auto const out = nbm::support::scrubText (log, "C:/Users/Mario Rossi");
    for (auto const& s : kSecrets) QVERIFY2 (!out.contains (s), s.constData ());
    QVERIFY (out.contains ("OPZIONE Configuration/EQSLPasswd: <removed>\n"));
    QVERIFY (out.contains ("OPZIONE Configuration/MyGrid: JN70 -> JN70AA\n"));
    QVERIFY (out.contains ("Configuration/MyCall: IC8TEM\n"));
    QVERIFY (out.contains ("NBM/QrzXml/Password:\n\t<removed>\n"));
    QVERIFY (out.contains ("cartella %USERPROFILE%\\desktop e %USERPROFILE%\\\\x.ini"));
    QVERIFY (out.contains ("%USERPROFILE%\\AppData\\Local\\NBMODES-IC8TEM\\cty.dat"));
    QVERIFY (out.contains ("ADIF %USERPROFILE%/Documents/log.adi"));
    QVERIFY (out.contains ("decoder pass=2 ping 140 ms"));
    QVERIFY (out.endsWith ("MULTI ANSWER ok"));
    QCOMPARE (out.count ('\n'), log.count ('\n'));
  }

  void zipContents ()
  {
    QTemporaryDir tmp;
    QVERIFY (tmp.isValid ());
    QDir const d {tmp.path ()};
    auto const data = d.filePath ("dati");
    auto const now = QDateTime::currentDateTime ();
    QByteArray log;
    for (int i = 0; i < 2000; ++i) log += "[SYSLOG][2026-12-10 21:00:00.000000][INFO] riga " + QByteArray::number (i) + " di prova\n";
    log += "[SYSLOG][2026-12-10 21:30:00.000000][INFO] invio a mario.rossi@esempio.it password=pw-nel-log-111\n";
    writeFile (data + "/NBMODES-verbose.log", log);
    writeFile (data + "/verbose-archive/NBMODES-verbose-2026-12-07.log", "vecchio 7\n", now.addDays (-3));
    writeFile (data + "/verbose-archive/NBMODES-verbose-2026-12-08.log", "vecchio 8\n", now.addDays (-2));
    writeFile (data + "/verbose-archive/NBMODES-verbose-2026-12-09.log", "vecchio 9\n", now.addDays (-1));
    writeFile (data + "/NBMODES-verbose.cfg", "[General]\nkeep_days=1\n");
    // non devono entrare
    writeFile (data + "/nbmodes_log.adi", "<call:6>IZ8ABC <eor> Mario Rossi");
    writeFile (data + "/ALL.TXT", "Mario Rossi");
    writeFile (data + "/save/120000.wav", "RIFF Mario Rossi");
    writeFile (data + "/db.sqlite", "Mario Rossi");
    auto const ini = d.filePath ("istanza.ini");
    writeFile (ini, "[Configuration]\nMyCall=IC8TEM\nEQSLPasswd=Segreto-EQSL-123\nCloudLogApiKey=chiave-cloudlog-456\n"
                    "Rig=Icom IC-7300\nCATSerialPort=COM3\nAdifLogFile=C:/Users/Mario Rossi/log.adi\n"
                    "[MultiSettings]\nCurrentName=Default\n");

    nbm::support::Inputs in;
    in.dataDir = data;
    in.iniPath = ini;
    in.homeDir = "C:/Users/Mario Rossi";
    in.instance = "NBMODES-IC8TEM - prova";
    auto items = nbm::support::plan (in);
    QStringList names;
    for (auto const& it : items) names << it.name;
    QCOMPARE (names, (QStringList {"NBMODES-verbose.log", "verbose-archive/NBMODES-verbose-2026-12-09.log",
                                   "verbose-archive/NBMODES-verbose-2026-12-08.log", "NBMODES-verbose.cfg",
                                   "settings-without-passwords.ini", "system-info.txt"}));
    QVERIFY (nbm::support::describe (items).contains ("settings-without-passwords.ini"));
    items[0].limit = 4096;   // registro troppo grande: solo la coda, da un inizio di riga

    auto const zipPath = d.filePath (nbm::support::fileName (QDateTime {{2026, 12, 10}, {22, 30, 5}, Qt::UTC}));
    QCOMPARE (QFileInfo {zipPath}.fileName (), QString {"NBMODES-support-20261210-223005Z.zip"});
    QString error;
    QVERIFY2 (nbm::support::create (zipPath, in, items, &error), qPrintable (error));
    QVERIFY (!QFileInfo::exists (zipPath + ".part"));
    QStringList errors;
    auto const files = readZip (zipPath, &errors);
    QVERIFY2 (errors.isEmpty (), qPrintable (errors.join ("; ")));
    QCOMPARE (QStringList {files.keys ()}.size (), 6);
    for (auto it = files.cbegin (); it != files.cend (); ++it)
      for (auto const& s : kSecrets) QVERIFY2 (!it.value ().contains (s), qPrintable (it.key () + ": " + s));
    auto const tail = files.value ("NBMODES-verbose.log");
    QVERIFY (tail.startsWith ("[... solo la parte finale del file"));
    QVERIFY (tail.contains ("\n[SYSLOG][2026-12-10 21:00:00.000000][INFO] riga 19"));   // righe intere
    QVERIFY (tail.contains ("<e-mail removed> password=<removed>"));
    QCOMPARE (files.value ("verbose-archive/NBMODES-verbose-2026-12-09.log"), QByteArray {"vecchio 9\n"});
    auto const iniOut = files.value ("settings-without-passwords.ini");
    QVERIFY (iniOut.contains ("EQSLPasswd=<removed>"));
    QVERIFY (iniOut.contains ("AdifLogFile=%USERPROFILE%/log.adi"));
    auto const info = QString::fromUtf8 (files.value ("system-info.txt"));
    QVERIFY (info.contains ("Radio: Icom IC-7300"));
    QVERIFY (info.contains ("CAT seriale: COM3"));
    QVERIFY (info.contains ("Configuration/EQSLPasswd"));
    QVERIFY (info.contains ("Istanza: NBMODES-IC8TEM - prova"));
    QVERIFY (info.contains ("Windows: "));
    QVERIFY (info.contains ("CPU: "));
    QVERIFY (info.contains ("\nCrash negli ultimi 7 giorni: 0\n"));   // voce 518: nessun crash, scritto lo stesso
    QVERIFY (!info.contains ("\nRapporti di macOS"));
  }

  // IC8TEM-Claude (22/12, voce 518, dal registro di IW2DNI del 19/12): fin qui i rapporti di crash finivano solo in
  // «Segnala problema». Ora anche qui: al massimo 5 degli ultimi 7 giorni e un minidump sotto i 4 MB
  void crashReports ()
  {
    QTemporaryDir tmp;
    QVERIFY (tmp.isValid ());
    QDir const d {tmp.path ()};
    auto const data = d.filePath ("dati");
    auto const now = QDateTime::currentDateTime ();
    writeFile (data + "/NBMODES-verbose.log", "riga\n");
    // nome del rapporto: giorno e ora UTC del crash; la data del file e' quella della riapertura, il giorno dopo
    auto const name = [&now] (int day, char const * ext) {
        return QStringLiteral ("CrashReports/crash-%1.%2").arg (now.toUTC ().addDays (-day).toString ("yyyyMMdd-hhmmss"), QLatin1String {ext});
      };
    auto const crash = [&] (int day, char const * ext, QByteArray const& text) {
        writeFile (data + '/' + name (day, ext), text, now.addDays (day > 1 && !qstrcmp (ext, "txt") ? 1 - day : -day));
      };
    // sei crash negli ultimi 7 giorni e due di prima: uno riaperto quando i 7 giorni non erano ancora passati
    for (int day : {1, 2, 3, 4, 5, 6, 8, 20})
      crash (day, "txt", "eccezione: 0xC0000005\r\nmodulo: nbmodes.exe + 0x" + QByteArray::number (day)
             + "\r\nC:\\Users\\Mario Rossi\\AppData mario.rossi@esempio.it\r\n");
    writeFile (data + '/' + name (8, "txt"), "riaperto ieri\n", now.addDays (-1));
    // minidump: l'ultimo troppo grande, quello prima vuoto (MiniDumpWriteDump non riuscita), poi due buoni
    crash (1, "dmp", QByteArray (5 * 1024 * 1024, 'g'));
    crash (2, "dmp", {});
    auto const wide = [] (QString const& s) {return QByteArray {reinterpret_cast<char const *> (s.utf16 ()), 2 * s.size ()};};
    // percorsi veri di un minidump: UTF-16 (moduli, anche a posto dispari) e 8 bit, nome lungo, corto e barre doppie
    auto const dump = [&wide] (QString const& user, QString const& shortName) {
        QByteArray b {"MDMP"};
        for (int i = 0; i < 256; ++i) b += char (i);
        b += wide ("c:\\users\\" + user + "\\nbmodes\\nbmodes.exe") + QByteArray (3, '\0');
        b += wide ("C:\\Users\\" + shortName + "\\x.dll") + QByteArray (2, '\0') + wide ("C:\\\\Users\\\\" + user + "\\\\y.dll") + QByteArray (2, '\0');
        b += "pila password=abc a@b.it C:/Users/" + user.toLatin1 () + "/x\n\r\nC:\\Users\\" + shortName.toLatin1 ();
        return b + '\0' + QByteArray (70000, '\x7f');
      };
    crash (3, "dmp", dump ("mario rossi", "MARIOR~1"));
    crash (4, "dmp", "MDMP piu' vecchio");
    crash (8, "dmp", "MDMP di otto giorni fa");

    nbm::support::Inputs in;
    in.dataDir = data;
    in.homeDir = "C:/Users/Mario Rossi";
    // pacchetto preparato dal cane da guardia, senza elenco a video: niente copia della memoria, ma si dice che c'e'
    auto const alone = nbm::support::plan (in);
    QVERIFY (std::none_of (alone.begin (), alone.end (), [] (nbm::support::Item const& it) {return it.dump;}));
    QVERIFY (nbm::support::systemInfo (in, alone, {}).contains ("Minidump rimasto fuori"));
    QVERIFY (!nbm::support::describe (alone).contains ("The memory snapshot is the exception"));
    in.memoryDump = true;
    auto const items = nbm::support::plan (in);
    QStringList names;
    for (auto const& it : items) names << it.name;
    QCOMPARE (names, (QStringList {"NBMODES-verbose.log", name (1, "txt"), name (2, "txt"), name (3, "txt"), name (4, "txt"),
                                   name (5, "txt"), name (3, "dmp"), "system-info.txt"}));
    auto const list = nbm::support::describe (items);
    QCOMPARE (list.count ("crash report"), 5);   // non «registro verboso»
    QCOMPARE (list.count ("verbose log"), 1);
    QVERIFY (list.contains ("cannot be filtered"));   // chi manda il file sa che il minidump non si ripulisce

    auto const zipPath = d.filePath ("prova.zip");
    QString error;
    QVERIFY2 (nbm::support::create (zipPath, in, items, &error), qPrintable (error));
    QStringList errors;
    auto const files = readZip (zipPath, &errors);
    QVERIFY2 (errors.isEmpty (), qPrintable (errors.join ("; ")));
    QCOMPARE (files.size (), names.size ());
    QCOMPARE (files.value (name (3, "txt")),
              QByteArray {"eccezione: 0xC0000005\r\nmodulo: nbmodes.exe + 0x3\r\n%USERPROFILE%\\AppData <e-mail removed>\r\n"});
    // il minidump resta lungo uguale e leggibile dal debugger: cambia solo il nome dell'utente
    QVERIFY (files.value (name (3, "dmp")) == dump ("xxxxxxxxxxx", "xxxxxxxx"));
    auto const info = QString::fromUtf8 (files.value ("system-info.txt"));
    QVERIFY2 (info.contains ("\nCrash negli ultimi 7 giorni: 6 (nel pacchetto i 5 piu' recenti)\n"), qPrintable (info));
    QVERIFY2 (info.contains ("5.0 MB"), qPrintable (info));   // il minidump rimasto fuori
  }

  // profilo nella radice di un disco: «D:\» da solo coprirebbe ogni cartella, si cerca col nome
  void dumpFromAProfileInTheDriveRoot ()
  {
    QTemporaryDir tmp;
    QVERIFY (tmp.isValid ());
    nbm::support::Inputs in;
    in.dataDir = tmp.path () + "/dati";
    in.homeDir = "D:/Mario";
    in.memoryDump = true;
    auto const wide = [] (QString const& s) {return QByteArray {reinterpret_cast<char const *> (s.utf16 ()), 2 * s.size ()};};
    auto const dump = [&wide] (QString const& user) {
        return "MDMP" + wide ("D:\\" + user + "\\AppData\\x.dll") + QByteArray (2, '\0') + wide ("D:\\Radio\\nbmodes.exe") + QByteArray (2, '\0')
          + "d:\\" + user.toLatin1 () + "\\log.adi" + '\0' + "D:/" + user.toLatin1 () + '\0';
      };
    auto const name = "CrashReports/crash-" + QDateTime::currentDateTimeUtc ().addDays (-1).toString ("yyyyMMdd-hhmmss") + ".dmp";
    writeFile (in.dataDir + '/' + name, dump ("Mario"));
    auto const zipPath = tmp.path () + "/prova.zip";
    QString error;
    QVERIFY2 (nbm::support::create (zipPath, in, nbm::support::plan (in), &error), qPrintable (error));
    QStringList errors;
    QVERIFY (readZip (zipPath, &errors).value (name) == dump ("xxxxx"));
  }

  // la copia della memoria puo' contenere password: nella finestra si legge sempre e si puo' togliere
  void dumpCanBeLeftOut ()
  {
    QTemporaryDir tmp;
    QVERIFY (tmp.isValid ());
    nbm::support::Inputs in;
    in.dataDir = tmp.path () + "/dati";
    in.homeDir = "C:/Users/Mario Rossi";
    writeFile (in.dataDir + "/CrashReports/crash-" + QDateTime::currentDateTimeUtc ().addDays (-1).toString ("yyyyMMdd-hhmmss") + ".dmp", "MDMP");
    QString with;
    QString without;
    QTimer t;
    connect (&t, &QTimer::timeout, this, [&] {
        auto * dlg = qobject_cast<QDialog *> (QApplication::activeModalWidget ());
        if (!dlg) return;
        auto * list = dlg->findChild<QPlainTextEdit *> ("nbmSupportList");
        if (auto * memory = dlg->findChild<QCheckBox *> ("nbmSupportDump"))
          {
            with = list->toPlainText ();
            memory->setChecked (false);
            without = list->toPlainText ();
          }
        dlg->reject ();
      });
    t.start (20);
    QVERIFY (!nbm::support::showAndCreate (nullptr, in, tmp.path ()));
    QVERIFY2 (with.contains (".dmp"), qPrintable (with));
    QVERIFY2 (without.contains ("system-info.txt") && !without.contains (".dmp"), qPrintable (without));
  }

  // voce 868: la foto della finestra si vede nell'elenco, entra intatta nello zip e si puo' togliere
  void windowPicture ()
  {
    QTemporaryDir tmp;
    QVERIFY (tmp.isValid ());
    nbm::support::Inputs in;
    in.dataDir = tmp.path () + "/dati";
    in.homeDir = "C:/Users/Mario Rossi";
    in.photo = QByteArray {"\x89PNG password=resta C:/Users/Mario Rossi", 41};
    QString with, without;
    QTimer t;
    connect (&t, &QTimer::timeout, this, [&] {
        auto * dlg = qobject_cast<QDialog *> (QApplication::activeModalWidget ());
        if (!dlg) return;
        auto * list = dlg->findChild<QPlainTextEdit *> ("nbmSupportList");
        if (auto * photo = dlg->findChild<QCheckBox *> ("nbmSupportPhoto"))
          {
            with = list->toPlainText ();
            photo->setChecked (false);
            without = list->toPlainText ();
          }
        dlg->reject ();
      });
    t.start (20);
    QVERIFY (!nbm::support::showAndCreate (nullptr, in, tmp.path ()));
    QVERIFY2 (with.contains ("window.png"), qPrintable (with));
    QVERIFY2 (!without.isEmpty () && !without.contains ("window.png"), qPrintable (without));
    QString error;
    auto const zipPath = tmp.path () + "/foto.zip";
    QVERIFY2 (nbm::support::create (zipPath, in, nbm::support::plan (in), &error), qPrintable (error));
    QStringList errors;
    QCOMPARE (readZip (zipPath, &errors).value ("window.png"), in.photo);
  }

  // macOS scrive i suoi rapporti in ~/Library/Logs/DiagnosticReports: per IK0LYL sono quello che ci mancava
  void macReports ()
  {
    QTemporaryDir tmp;
    QVERIFY (tmp.isValid ());
    QDir const d {QFileInfo {tmp.path ()}.canonicalFilePath ()};
    auto const home = d.filePath ("Users/mariorossi");
    auto const reports = home + "/Library/Logs/DiagnosticReports/";
    auto const now = QDateTime::currentDateTime ();
    // con il nome del computer in coda, come fino a macOS 11
    writeFile (reports + "wsjtx_2026-12-21-101010_MacBook-Pro-di-Mario.crash",
               "Process: wsjtx [1]\nPath: " + home.toUtf8 () + "/NBMODES-IC8TEM.app/Contents/MacOS/wsjtx\n", now.addDays (-1));
    writeFile (reports + "Retired/jt9-2026-12-20-111111.ips",
               "{\"procPath\":\"" + QString {home}.replace ("/", "\\/").toUtf8 () + "\\/NBMODES-IC8TEM.app\\/jt9\"}\n", now.addDays (-2));
    writeFile (reports + "wsjtx_2026-12-19-121212_Mac.crash", "Path: /Applications/wsjtx.app\n", now.addDays (-3));   // WSJT-X
    writeFile (reports + "wsjtx_2026-12-10-131313_Mac.crash", "NBMODES di prima\n", now.addDays (-12));
    writeFile (reports + "wsjtx_2026-12-18-141414_Mac.crash", "NBMODES" + QByteArray (5 * 1024 * 1024, 'g'), now.addDays (-4));
    nbm::support::Inputs in;
    in.dataDir = d.filePath ("dati");
    in.homeDir = home;
    auto const items = nbm::support::plan (in);
    QStringList names;
    for (auto const& it : items) names << it.name;
    QCOMPARE (names, (QStringList {"DiagnosticReports/wsjtx_2026-12-21-101010.crash", "DiagnosticReports/jt9-2026-12-20-111111.ips",
                                   "system-info.txt"}));
    QCOMPARE (nbm::support::describe (items).count ("crash report"), 2);
    auto const zipPath = d.filePath ("prova.zip");
    QString error;
    QVERIFY2 (nbm::support::create (zipPath, in, items, &error), qPrintable (error));
    QStringList errors;
    auto const files = readZip (zipPath, &errors);
    QVERIFY2 (errors.isEmpty (), qPrintable (errors.join ("; ")));
    QCOMPARE (files.value ("DiagnosticReports/wsjtx_2026-12-21-101010.crash"),
              QByteArray {"Process: wsjtx [1]\nPath: %USERPROFILE%/NBMODES-IC8TEM.app/Contents/MacOS/wsjtx\n"});
    QCOMPARE (files.value ("DiagnosticReports/jt9-2026-12-20-111111.ips"),
              QByteArray {"{\"procPath\":\"%USERPROFILE%\\/NBMODES-IC8TEM.app\\/jt9\"}\n"});
    auto const info = QString::fromUtf8 (files.value ("system-info.txt"));
    QVERIFY2 (info.contains ("\nCrash negli ultimi 7 giorni: 0\n"), qPrintable (info));
    QVERIFY2 (info.contains ("\nRapporti di macOS negli ultimi 7 giorni: 3\n"), qPrintable (info));   // anche quello troppo grande
  }
};

QTEST_MAIN (TestNbmSupportBundle)
#include "test_nbm_support_bundle.moc"
