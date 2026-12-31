// IC8TEM-Claude (17/12, voce 458): la pulizia dei file salvati tocca solo i nomi del programma (widgets/NbmSavedFiles.hpp)
#include <QtTest/QtTest>
#include <QSettings>
#include <QTemporaryDir>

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

  // voce 474: la pulizia P2 prende anche gli spezzoni dei ping MSK144, mai i file dell'operatore
  Q_SLOT void automaticPrune ()
  {
    using nbm::savedfiles::isPingSliceName;
    using nbm::savedfiles::removableAutomatic;
    QDateTime const now {QDate {2026, 12, 17}, QTime {12, 0}, Qt::UTC};
    auto const old = now.addDays (-8);
    QVERIFY (isPingSliceName (QStringLiteral ("241217_123000_07.5s.wav")));
    QVERIFY (isPingSliceName (QStringLiteral ("241217_123000_29.9S.WAV")));
    QVERIFY (!isPingSliceName (QStringLiteral ("241217_123000_7.5s.wav")));
    QVERIFY (!isPingSliceName (QStringLiteral ("241217_123000.wav")));
    QVERIFY (removableAutomatic (QStringLiteral ("241209_120000.wav"), old, now, 7));
    QVERIFY (removableAutomatic (QStringLiteral ("241209_1200.c2"), old, now, 7));
    QVERIFY (removableAutomatic (QStringLiteral ("241209_120000_S.wav"), old, now, 7));
    QVERIFY (removableAutomatic (QStringLiteral ("241209_120000_07.5s.wav"), old, now, 7));
    QVERIFY (!removableAutomatic (QStringLiteral ("241209_120000_07.5s.wav"), now.addDays (-6), now, 7));
    QVERIFY (removableAutomatic (QStringLiteral ("241209_120000.wav"), now.addSecs (-24 * 3600 - 1), now, 1));   // voce 870: un giorno
    QVERIFY (!removableAutomatic (QStringLiteral ("241209_120000.wav"), now.addSecs (-23 * 3600), now, 1));
    QVERIFY (!removableAutomatic (QStringLiteral ("241209_120000_IK0NHT_MSK144.wav"), old, now, 7));   // Salva 1/2
    QVERIFY (!removableAutomatic (QStringLiteral ("241209_120000_123.wav"), old, now, 7));            // JTTY
    QVERIFY (!removableAutomatic (QStringLiteral ("registrazione.wav"), old, now, 7));
    QVERIFY (!removableAutomatic (QStringLiteral ("241209_120000.wav"), old, now, 0));
    // la pulizia dei 30 giorni (voce 458) resta solo sui nomi di WSJT-X
    QVERIFY (!removable (QStringLiteral ("241209_120000_07.5s.wav"), now.addDays (-40), now, 30));
  }

  // voce 514: i 7 giorni di serie al primo livello dell'ini, una volta sola, senza toccare la scelta dell'operatore
  Q_SLOT void defaultKeepDaysReachTheTopLevel_data ()
  {
    QTest::addColumn<bool> ("inUse");      // profilo gia' avviato con la versione di prima
    QTest::addColumn<int> ("chosen");      // -1 = mai scelto nel menu File
    QTest::addColumn<int> ("days");
    QTest::addColumn<bool> ("waits");
    QTest::newRow ("PC nuovo") << false << -1 << 7 << false;
    QTest::newRow ("gia' in uso, mai scelto") << true << -1 << 7 << true;
    QTest::newRow ("gia' in uso, «Per sempre» scelto") << true << 0 << 0 << false;
    QTest::newRow ("gia' in uso, 30 giorni scelti") << true << 30 << 30 << false;
  }
  Q_SLOT void defaultKeepDaysReachTheTopLevel ()
  {
    using namespace nbm::savedfiles;
    QFETCH (bool, inUse);
    QFETCH (int, chosen);
    QFETCH (int, days);
    QFETCH (bool, waits);
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const path = dir.filePath (QStringLiteral ("prova.ini"));
    QDate const today {2026, 12, 22};
    {
      QSettings settings {path, QSettings::IniFormat};
      if (inUse)
        {
          settings.beginGroup (QStringLiteral ("Common"));   // come scriveva la 1.12.0
          settings.setValue (QStringLiteral ("NBM/WavOnByDefault"), true);
          settings.setValue (QStringLiteral ("NBM/WavKeepDays"), 7);
          settings.endGroup ();
        }
      if (chosen >= 0) settings.setValue (QStringLiteral ("NBM/WavKeepDays"), chosen);
      QCOMPARE (settings.value (QStringLiteral ("NBM/WavKeepDays"), 0).toInt (), qMax (0, chosen));   // il difetto
      QCOMPARE (applyDefaultKeepDays (settings, today), chosen < 0);
    }
    {
      QSettings settings {path, QSettings::IniFormat};
      QCOMPARE (settings.value (QStringLiteral ("NBM/WavKeepDays"), 0).toInt (), days);
      QCOMPARE (pruneWaits (settings, today), waits);
      QVERIFY (!pruneWaits (settings, today.addDays (1)));   // dal giorno dopo si pulisce
      // l'operatore sceglie «Per sempre»: agli avvii dopo non si riscrive niente
      settings.setValue (QStringLiteral ("NBM/WavKeepDays"), 0);
      QVERIFY (!applyDefaultKeepDays (settings, today.addDays (1)));
      QCOMPARE (settings.value (QStringLiteral ("NBM/WavKeepDays"), 7).toInt (), 0);
    }
  }
};

QTEST_GUILESS_MAIN (TestNbmSavedFiles)
#include "test_nbm_saved_files.moc"
