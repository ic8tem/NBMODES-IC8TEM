// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (28/12, voce 798): copia completa in un file. Due «PC» finti in cartelle temporanee: niente segreti nel file, nomi di
// cartella diversi, nessun QSO perso, copia rovinata o a meta' che non tocca niente.
#include <QtTest>

#include <QSettings>
#include <QTemporaryDir>

#include "widgets/NbmFullCopy.hpp"
#include "widgets/NbmIniBackup.hpp"

using namespace nbm::fullcopy;

namespace
{
  void put (QString const& path, QByteArray const& data)
  {
    QDir {}.mkpath (QFileInfo {path}.absolutePath ());
    QVERIFY (nbm::inibackup::writeWhole (path, data));
  }
  QByteArray slurp (QString const& path) {QFile f {path}; return f.open (QIODevice::ReadOnly) ? f.readAll () : QByteArray {};}
  QByteArray qso (char const * call, char const * time)
  {
    return QByteArray {"<call:5>"} + call + " <qso_date:8>20261228 <time_on:6>" + time + " <band:3>20m <mode:3>FT8 <eor>\n";
  }
  QByteArray const kHead {"log\n<eoh>\n"};

  struct Pc
  {
    QTemporaryDir root;
    QString home, data, ini;
    explicit Pc (char const * user)
    {
      home = root.path () + "/Users/" + user;
      data = home + "/AppData/Local/NBMODES-IC8TEM";
      ini = data + "/NBMODES-IC8TEM.ini";
      QDir {}.mkpath (data);
    }
  };
}

class TestNbmFullCopy : public QObject
{
  Q_OBJECT

  QString makeCopy (Pc const& a, QTemporaryDir const& usb)
  {
    put (a.ini, "[Configuration]\nMyCall=N0ME\nEQSLPasswd=segreta\nOTPSeed=SEME77\nSaveDir=" + a.data.toUtf8 () + "/save\nAzElDir=" + a.home.toUtf8 ()
         + "\nOther=" + a.home.toUtf8 () + "lisa/x\nAdifLogFile=" + a.home.toUtf8 () + "/Radio/mio.adi\n"
           "Blob=@ByteArray(" + a.home.toUtf8 () + ")\n[NBM]\nUpload\\ApiKey=abc123\nHeld\\Uploads=vecchio\n");
    put (a.data + "/nbmodes_log.adi", kHead + qso ("N0AAA", "201500") + qso ("N0BBB", "201600") + QByteArray (5000, ' '));
    put (a.data + "/ignore.list", "K1*,\n");
    put (a.data + "/uploads-in-coda.adi", "QRZ\tx\n");
    put (a.data + "/ALL.TXT", "non serve\n");
    put (a.home + "/Radio/mio.adi", kHead + qso ("N0CCC", "201700"));
    Source s;
    s.dataDir = a.data; s.ini = a.ini; s.home = a.home; s.customLogs << a.home + "/Radio/mio.adi";
    QString error;
    auto const zip = usb.filePath ("copia.zip");
    [&] {QVERIFY2 (create (zip, s, &error), qPrintable (error));} ();
    return zip;
  }

private Q_SLOTS:
  void nothingSecretInside ()
  {
    Pc a {"Anna"};
    QTemporaryDir usb;
    auto const zip = makeCopy (a, usb);
    auto const c = read (zip);
    QVERIFY2 (c.ok, qPrintable (c.error));
    QCOMPARE (c.files.keys (), (QStringList {"ignore.list", "nbmodes_log.adi", "other-logs/1-mio.adi", "settings.ini"}));
    auto const& ini = c.files["settings.ini"].data;
    QVERIFY (ini.contains ("MyCall=N0ME"));
    QVERIFY (!ini.contains ("segreta") && !ini.contains ("abc123") && !ini.contains ("vecchio") && !ini.contains ("SEME77"));
    QCOMPARE (waitingQueues (a.data), QStringList {"uploads-in-coda.adi"});
    QVERIFY (!QFile::exists (zip + ".part"));
  }

  void toAnotherPc ()
  {
    Pc a {"Anna"}, b {"Bruno Neri"};
    QTemporaryDir usb;
    auto const zip = makeCopy (a, usb);
    put (b.ini, "[Configuration]\nMyCall=N0ALTRO\nEQSLPasswd=diBruno\n");
    put (b.data + "/nbmodes_log.adi", kHead + qso ("N0BBB", "201600") + qso ("N0ZZZ", "210000"));
    QVERIFY (!applyPending (b.data, b.ini, b.home).asked);
    QVERIFY (request (zip, b.data));
    auto const r = applyPending (b.data, b.ini, b.home);
    QVERIFY2 (r.restored, qPrintable (r.error));
    QCOMPARE (r.qsosKept, 1);
    auto const log = slurp (b.data + "/nbmodes_log.adi");
    for (auto const * call : {"N0AAA", "N0BBB", "N0ZZZ"}) QCOMPARE (log.count (call), 1);
    QCOMPARE (slurp (b.data + "/ignore.list"), QByteArray {"K1*,\n"});
    // quello di prima e' tenuto
    QCOMPARE (slurp (r.keptIn + "/1-nbmodes_log.adi").count ("N0ZZZ") + slurp (r.keptIn + "/2-nbmodes_log.adi").count ("N0ZZZ"), 1);
    QVERIFY (!QFile::exists (pendingPath (b.data)));
    QVERIFY (nbm::inibackup::applyRestore (b.ini).restored);
    QSettings s {b.ini, QSettings::IniFormat};
    QCOMPARE (s.value ("Configuration/MyCall").toString (), QString {"N0ME"});
    QCOMPARE (s.value ("Configuration/EQSLPasswd").toString (), QString {"diBruno"});   // la password di questo PC
    QCOMPARE (s.value ("Configuration/SaveDir").toString (), b.data + "/save");
    QCOMPARE (s.value ("Configuration/AzElDir").toString (), b.home);
    QCOMPARE (s.value ("Configuration/Other").toString (), a.home + "lisa/x");            // un'altra cartella che comincia uguale
    // la cartella Radio qui non c'e': il log va fra i dati e le impostazioni lo sanno
    auto const moved = s.value ("Configuration/AdifLogFile").toString ();
    QCOMPARE (moved, b.data + "/1-mio.adi");
    QVERIFY (slurp (moved).contains ("N0CCC"));
  }

  void damagedChangesNothing ()
  {
    Pc a {"Anna"}, b {"Bruno"};
    QTemporaryDir usb;
    auto const zip = makeCopy (a, usb);
    auto bytes = slurp (zip);
    int const at = bytes.indexOf ("K1*");                     // ignore.list, non compresso
    QVERIFY (at > 0);
    bytes[at] = 'X';
    put (zip, bytes);
    QVERIFY (!read (zip).ok);
    put (b.data + "/nbmodes_log.adi", "mio");
    QVERIFY (request (zip, b.data));
    auto const r = applyPending (b.data, b.ini, b.home);
    QVERIFY (r.asked && !r.restored && !r.error.isEmpty ());
    QCOMPARE (slurp (b.data + "/nbmodes_log.adi"), QByteArray {"mio"});
    QVERIFY (!nbm::inibackup::restorePending (b.ini));
    QVERIFY (!applyPending (b.data, b.ini, b.home).asked);    // non si riprova a ogni avvio
    put (zip, bytes.left (bytes.size () / 2));
    QVERIFY (!read (zip).ok);
    put (zip, "ciao");
    QVERIFY (!read (zip).ok);
  }

  // accenti come li scrive QSettings (\xf2), e un nome nuovo che comincia come il vecchio
  void pathsOfOtherUsers ()
  {
    QTemporaryDir dir;
    auto const moved = [&dir] (QString const& value, QString const& from, QString const& to) {
        auto const ini = dir.filePath ("p.ini");
        QFile::remove (ini);
        {QSettings s {ini, QSettings::IniFormat}; s.setValue ("a", value); s.setValue ("l", QStringList {value, "x"});}
        put (ini, movePaths (slurp (ini), {{from + "/AppData/NBM", to + "/AppData/NBM"}, {from, to}}));
        QSettings const s {ini, QSettings::IniFormat};
        return s.value ("l").toStringList ().value (0) == s.value ("a").toString () ? s.value ("a").toString () : QString {"diversi"};
      };
    QString const nic = QString::fromUtf8 ("C:/Users/Nicol\xc3\xb2"), anna {"C:/Users/Anna"}, mario {"C:/Users/Mario"};
    QCOMPARE (moved (nic + "/log.adi", nic, mario), mario + "/log.adi");
    QCOMPARE (moved (mario + "/log.adi", mario, nic), nic + "/log.adi");
    QCOMPARE (moved (mario, mario, nic), nic);
    QCOMPARE (moved (anna + "/AppData/NBM/save", anna, anna + ".PC"), anna + ".PC/AppData/NBM/save");
    QCOMPARE (moved (anna + ".PC/x", anna, mario), anna + ".PC/x");
    QCOMPARE (moved (anna + QString::fromUtf8 ("\xc3\xb2/x"), anna, mario), anna + QString::fromUtf8 ("\xc3\xb2/x"));
    QCOMPARE (moved ("C:\\Users\\Anna\\x", anna, mario), QString {"C:\\Users\\Mario\\x"});
  }

  // Multi Answer col log diviso e riserva del log: QSO veri, fuori dal log di sempre
  void multiAnswerAndReserve ()
  {
    Pc a {"Anna"}, b {"Bruno"};
    QTemporaryDir usb;
    put (a.data + "/MultiAnswer/multianswer_20261228_201500Z.adi", kHead + qso ("N0MAA", "202000"));
    put (a.home + "/Radio/MultiAnswer/multianswer_20261228_211500Z.adi", kHead + qso ("N0MAB", "212000"));
    put (a.data + "/nbmodes_log.adi.riserva", "<APP_NBMODES_CALL:5>N0RIS <APP_NBMODES_GRID:0> <APP_NBMODES_BAND:3>20m <APP_NBMODES_MODE:3>FT8 " + qso ("N0RIS", "203000"));
    auto const zip = makeCopy (a, usb);
    QVERIFY (request (zip, b.data));
    auto const r = applyPending (b.data, b.ini, b.home);
    QVERIFY2 (r.restored, qPrintable (r.error));
    auto const log = slurp (b.data + "/nbmodes_log.adi");
    QVERIFY (log.contains ("N0RIS") && log.contains ("N0AAA") && !log.contains ("APP_NBMODES"));
    QVERIFY (slurp (b.data + "/MultiAnswer/multianswer_20261228_201500Z.adi").contains ("N0MAA"));
    bool found = false;
    for (auto const& f : QDir {b.data + "/MultiAnswer"}.entryList (QDir::Files)) found |= slurp (b.data + "/MultiAnswer/" + f).contains ("N0MAB");
    QVERIFY (found);
  }

  void readOnlyCopyIsPutBackOnce ()
  {
    Pc a {"Anna"}, b {"Bruno"};
    QTemporaryDir usb;
    auto const zip = makeCopy (a, usb);
    QVERIFY (QFile::setPermissions (zip, QFile::ReadOwner | QFile::ReadUser));
    QVERIFY (request (zip, b.data));
    QVERIFY (applyPending (b.data, b.ini, b.home).restored);
    QVERIFY (!applyPending (b.data, b.ini, b.home).asked);
    // file che non si toglie: il segno basta, e «dimentica» pulisce tutto
    QVERIFY (request (zip, b.data));
    put (pendingPath (b.data) + ".fatta", "1");
    QVERIFY (!applyPending (b.data, b.ini, b.home).asked);
    QVERIFY (request (zip, b.data));
    QVERIFY (forget (b.data));
    QVERIFY (!QFile::exists (pendingPath (b.data)));
    QFile::setPermissions (zip, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser);
  }

  void onlyKnownNames ()
  {
    for (auto const * n : {"../x.adi", "a\\b.adi", "C:x.adi", ".x.adi", "lotw-in-coda.adi", "nbmodes.exe", "ALL.TXT"})
      QVERIFY2 (!isCopied (n), n);
    QVERIFY (isCopied ("nbmodes_log.adi") && isCopied ("ignore.list"));
  }

  void mergingLogs ()
  {
    int added = -1;
    auto const same = kHead + qso ("N0AAA", "201500");
    QCOMPARE (mergeAdif (same, same, &added), same);
    QCOMPARE (added, 0);
    QVERIFY (mergeAdif ("", same, &added).contains ("N0AAA"));
    QCOMPARE (added, 1);
    QCOMPARE (mergeLines ("a\nb", "b\nc\n"), QByteArray {"a\nb\nc\n"});
  }
};

QTEST_GUILESS_MAIN (TestNbmFullCopy)
#include "test_nbm_full_copy.moc"
