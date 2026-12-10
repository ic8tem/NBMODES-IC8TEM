// NBMODES-IC8TEM voce 134 (IC8TEM 10/12): riga di wsjtx_status.txt e
// nbmodes_status.txt per YA-ROT, e scrittura atomica.
//
// Formato atteso (come MSHV mshv_status.txt):
//   frequenza MHz col punto;modo;nominativo DX;rapporto;modo TX;locatore DX
// Casi: DX vuoto, DX con locatore, frequenze HF/VHF/microonde, virgola
// decimale italiana che non deve entrare nella frequenza, file riscritto.

#include <QtTest>
#include <QLocale>
#include <QTemporaryDir>

#include "widgets/nbm_status_file.hpp"

using namespace nbm::status_file;

class TestNbmStatusFile : public QObject
{
  Q_OBJECT

private slots:
  void empty_dx ();
  void dx_with_grid ();
  void dx_without_grid ();
  void frequency_data ();
  void frequency ();
  void italian_locale_keeps_dot ();
  void file_names ();
  void write_replaces_whole_file ();
};

void TestNbmStatusFile::empty_dx ()
{
  // l'esempio di IC8TEM con NBMODES di oggi
  QCOMPARE (line (144174000u, "FT8", "", -15, "FT8", ""),
            QStringLiteral ("144.174;FT8;;-15;FT8;n/a\n"));
}

void TestNbmStatusFile::dx_with_grid ()
{
  // come l'esempio di MSHV: 7.074;FT8;G0AAA;0;FT8;IO80VQ
  QCOMPARE (line (7074000u, "FT8", "G0AAA", 0, "FT8", "IO80VQ"),
            QStringLiteral ("7.074;FT8;G0AAA;0;FT8;IO80VQ\n"));
  QCOMPARE (line (144360000u, "MSK144", "IK0ABC", 26, "MSK144", "JN61"),
            QStringLiteral ("144.36;MSK144;IK0ABC;26;MSK144;JN61\n"));
}

void TestNbmStatusFile::dx_without_grid ()
{
  QCOMPARE (line (50313000u, "FT8", "IK0ABC/P", -3, "FT8", ""),
            QStringLiteral ("50.313;FT8;IK0ABC/P;-3;FT8;n/a\n"));
}

void TestNbmStatusFile::frequency_data ()
{
  QTest::addColumn<quint64> ("hz");
  QTest::addColumn<QString> ("mhz");
  QTest::newRow ("160 m")    << quint64 (1840000u)    << "1.84";
  QTest::newRow ("40 m")     << quint64 (7074000u)    << "7.074";
  QTest::newRow ("30 m")     << quint64 (10136000u)   << "10.136";
  QTest::newRow ("20 m Hz")  << quint64 (14074123u)   << "14.074123";
  QTest::newRow ("2 m")      << quint64 (144174000u)  << "144.174";
  QTest::newRow ("70 cm")    << quint64 (432065000u)  << "432.065";
  QTest::newRow ("23 cm")    << quint64 (1296200000u) << "1296.2";
  QTest::newRow ("QO-100")   << quint64 (10489540000ull) << "10489.54";
  QTest::newRow ("3 cm Hz")  << quint64 (10368100001ull) << "10368.100001";
  QTest::newRow ("zero")     << quint64 (0u)          << "0";
}

void TestNbmStatusFile::frequency ()
{
  QFETCH (quint64, hz);
  QFETCH (QString, mhz);
  QCOMPARE (frequencyMHz (hz), mhz);
  QVERIFY (!frequencyMHz (hz).contains (','));
  QVERIFY (!frequencyMHz (hz).contains ('e'));   // mai notazione esponenziale
}

void TestNbmStatusFile::italian_locale_keeps_dot ()
{
  auto const saved = QLocale ();
  QLocale::setDefault (QLocale (QLocale::Italian, QLocale::Italy));
  QCOMPARE (frequencyMHz (144174000u), QStringLiteral ("144.174"));
  QCOMPARE (line (7074000u, "FT8", "G0AAA", 0, "FT8", "IO80VQ"),
            QStringLiteral ("7.074;FT8;G0AAA;0;FT8;IO80VQ\n"));
  QLocale::setDefault (saved);
}

void TestNbmStatusFile::file_names ()
{
  QCOMPARE (wsjtxFileName (), QStringLiteral ("wsjtx_status.txt"));
  QCOMPARE (nbmodesFileName (), QStringLiteral ("nbmodes_status.txt"));
}

void TestNbmStatusFile::write_replaces_whole_file ()
{
  QTemporaryDir dir;
  QVERIFY (dir.isValid ());
  auto const path = dir.filePath (nbmodesFileName ());
  QString error;
  QVERIFY (writeAtomic (path, line (144174000u, "FT8", "IK0ABC", -15, "FT8", "JN61AB"), &error));
  QVERIFY (writeAtomic (path, line (7074000u, "FT8", "", -15, "FT8", ""), &error));
  QFile f {path};
  QVERIFY (f.open (QIODevice::ReadOnly | QIODevice::Text));
  QCOMPARE (QString::fromUtf8 (f.readAll ()), QStringLiteral ("7.074;FT8;;-15;FT8;n/a\n"));   // niente resti della riga piu' lunga
  f.close ();
  // nessun file temporaneo rimasto nella cartella
  QCOMPARE (QDir {dir.path ()}.entryList (QDir::Files), QStringList {nbmodesFileName ()});
  // cartella che non esiste: false e un motivo
  QVERIFY (!writeAtomic (dir.filePath ("manca/nbmodes_status.txt"), "x\n", &error));
  QVERIFY (!error.isEmpty ());
}

QTEST_GUILESS_MAIN (TestNbmStatusFile)
#include "test_nbm_status_file.moc"
