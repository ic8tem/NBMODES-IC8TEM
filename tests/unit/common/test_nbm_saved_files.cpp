// IC8TEM-Claude (17/12, voce 458): la pulizia dei file salvati tocca solo i nomi del programma (widgets/NbmSavedFiles.hpp)
#include <QtTest/QtTest>

#include "widgets/NbmSavedFiles.hpp"

using nbm::savedfiles::isProgramSavedName;
using nbm::savedfiles::removable;

class TestNbmSavedFiles : public QObject
{
  Q_OBJECT

private:
  Q_SLOT void programNames_data ()
  {
    QTest::addColumn<QString> ("name");
    QTest::addColumn<bool> ("ours");
    QTest::newRow ("FT8") << QStringLiteral ("241217_123015.wav") << true;
    QTest::newRow ("FT4 arrotondato") << QStringLiteral ("241217_120008.wav") << true;
    QTest::newRow ("maiuscole") << QStringLiteral ("241217_123015.WAV") << true;
    QTest::newRow ("WSPR wav") << QStringLiteral ("241217_1230.wav") << true;
    QTest::newRow ("WSPR c2") << QStringLiteral ("241217_1230.c2") << true;
    QTest::newRow ("doppio ascolto") << QStringLiteral ("241217_123015_S.wav") << true;
    QTest::newRow ("c2 con secondi") << QStringLiteral ("241217_123015.c2") << false;
    QTest::newRow ("_S su WSPR") << QStringLiteral ("241217_1230_S.wav") << false;
    QTest::newRow ("WAV dell'operatore") << QStringLiteral ("registrazione.wav") << false;
    QTest::newRow ("spezzone ping") << QStringLiteral ("241217_123000_07.5s.wav") << false;
    QTest::newRow ("Display MS") << QStringLiteral ("241217_123000_IK0NHT_MSK144.wav") << false;
    QTest::newRow ("documento") << QStringLiteral ("241217_123015.txt") << false;
    QTest::newRow ("doppia estensione") << QStringLiteral ("241217_123015.wav.bak") << false;
    QTest::newRow ("prefisso") << QStringLiteral ("x241217_123015.wav") << false;
    QTest::newRow ("cifre in meno") << QStringLiteral ("24121_123015.wav") << false;
    QTest::newRow ("ALL.TXT") << QStringLiteral ("ALL.TXT") << false;
    QTest::newRow ("vuoto") << QStringLiteral ("") << false;
  }
  Q_SLOT void programNames ()
  {
    QFETCH (QString, name);
    QFETCH (bool, ours);
    QCOMPARE (isProgramSavedName (name), ours);
  }

  Q_SLOT void onlyOlderThanDays ()
  {
    QDateTime const now {QDate {2026, 12, 17}, QTime {12, 0}, Qt::UTC};
    QVERIFY (removable ("241117_120000.wav", now.addDays (-31), now, 30));
    QVERIFY (!removable ("241117_120000.wav", now.addDays (-29), now, 30));
    QVERIFY (!removable ("note.wav", now.addDays (-400), now, 30));      // nome non del programma: mai
    QVERIFY (!removable ("241117_120000.wav", now.addDays (-400), now, 0));
    QVERIFY (!removable ("241117_120000.wav", QDateTime {}, now, 30));
  }
};

QTEST_GUILESS_MAIN (TestNbmSavedFiles)
#include "test_nbm_saved_files.moc"
