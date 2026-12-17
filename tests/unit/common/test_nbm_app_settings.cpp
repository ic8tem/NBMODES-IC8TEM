// IC8TEM-Claude (17/12, voce 461 secondo giro): le impostazioni del display MS e della banda larga stanno nello stesso
// .ini del programma (widgets/NbmAppSettings.hpp). Prima usavano QSettings {}, che senza organizzazione dell'applicazione
// (NBMODES non la imposta) su Windows non legge e non scrive niente: le scelte si perdevano a ogni riavvio.
#include <QtTest>
#include <QCoreApplication>
#include <QSettings>
#include <QTemporaryDir>

#include "widgets/NbmAppSettings.hpp"

class TestNbmAppSettings : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void writesAndReadsTheProgramIni ()
  {
    QTemporaryDir dir;
    QVERIFY (dir.isValid ());
    auto const file = dir.filePath ("NBMODES-prova.ini");
    nbm::appSettingsFile () = file;
    nbm::appSettings ()->setValue ("NBM/MsSLimit/JTMS", 4);
    nbm::appSettings ()->setValue ("NBM/PingDisplay/Speed", 7);
    // il QSettings del programma (come MultiSettings) vede i valori, anche senza sync esplicito
    QSettings program {file, QSettings::IniFormat};
    QCOMPARE (program.value ("NBM/MsSLimit/JTMS").toInt (), 4);
    QCOMPARE (program.value ("NBM/PingDisplay/Speed").toInt (), 7);
    // e viceversa: quello che scrive il programma si rilegge dall'helper
    program.setValue ("NBM/Wide/DefaultMode", QStringLiteral ("FT8+FT4"));
    QCOMPARE (nbm::appSettings ()->value ("NBM/Wide/DefaultMode").toString (), QStringLiteral ("FT8+FT4"));
    program.sync ();
    QCOMPARE (program.status (), QSettings::NoError);
    nbm::appSettingsFile ().clear ();
    // a file non registrato (test) torna al QSettings di serie
    QVERIFY (nbm::appSettings ()->fileName () != file);
  }

#if defined (Q_OS_WIN)
  // il motivo della correzione: senza organizzazione il QSettings di serie su Windows e' inutilizzabile
  void defaultSettingsWithoutOrganizationDoNotPersist ()
  {
    QCoreApplication::setOrganizationName (QString {});
    QSettings s;
    QCOMPARE (s.status (), QSettings::AccessError);
  }
#endif
};

QTEST_GUILESS_MAIN (TestNbmAppSettings)

#include "test_nbm_app_settings.moc"
