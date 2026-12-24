// IC8TEM-Claude (23/12, voce 739, IC8TEM: «Sì, ultimi 7 giorni»): finestra delle copie giornaliere delle impostazioni
#include <QtTest>
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTreeWidget>

#include "widgets/NbmIniBackup.hpp"
#include "widgets/NbmIniCopiesDialog.hpp"

using namespace nbm::inibackup;

namespace
{
  QByteArray ini (char const * call, char const * rig)
  {
    return QByteArray {"[Configuration]\nMyCall="} + call + "\nRig=" + rig + "\nSoundInName=USB Audio\n";
  }
}

class TestNbmIniCopies : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void listsTheDaysAndAsks ()
  {
    QTemporaryDir dir;
    QString const path = dir.filePath ("a.ini");
    auto const today = QDate::currentDate ();
    QVERIFY (writeWhole (path, ini ("IC8TEM", "None")));
    QVERIFY (writeWhole (dailyPath (path, today.addDays (-3)), ini ("IC8TEM", "Yaesu FT-991")));
    QVERIFY (writeWhole (dailyPath (path, today.addDays (-2)), "rotta"));   // non si propone
    QVERIFY (writeWhole (dailyPath (path, today), ini ("IC8TEM", "None")));

    nbm::IniCopiesDialog d {path};
    auto * list = d.findChild<QTreeWidget *> ("nbmIniCopiesList");
    auto * go = d.findChild<QPushButton *> ("nbmIniCopiesRestore");
    auto * cancel = d.findChild<QPushButton *> ("nbmIniCopiesCancel");
    auto * pending = d.findChild<QLabel *> ("nbmIniCopiesPending");
    QCOMPARE (list->topLevelItemCount (), 2);
    QCOMPARE (list->topLevelItem (0)->text (2), QString {});                 // nessuna radio
    QCOMPARE (list->topLevelItem (1)->text (2), QStringLiteral ("Yaesu FT-991"));
    QVERIFY (cancel->isHidden () && pending->isHidden ());
    list->setCurrentItem (nullptr);
    QVERIFY (!go->isEnabled ());
    QVERIFY (!d.request ());
    list->setCurrentItem (list->topLevelItem (1));
    QVERIFY (go->isEnabled ());
    QVERIFY (d.request ());
    QVERIFY (restorePending (path));
    QVERIFY (!cancel->isHidden () && !pending->isHidden ());
    cancel->click ();                                                        // ripensamento
    QVERIFY (!restorePending (path));
    QVERIFY (cancel->isHidden () && pending->isHidden ());
  }

  void nothingToShow ()
  {
    QTemporaryDir dir;
    nbm::IniCopiesDialog d {dir.filePath ("a.ini")};
    QCOMPARE (d.findChild<QTreeWidget *> ("nbmIniCopiesList")->topLevelItemCount (), 0);
    QVERIFY (!d.findChild<QPushButton *> ("nbmIniCopiesRestore")->isEnabled ());
  }
};

QTEST_MAIN (TestNbmIniCopies)

#include "test_nbm_ini_copies.moc"
