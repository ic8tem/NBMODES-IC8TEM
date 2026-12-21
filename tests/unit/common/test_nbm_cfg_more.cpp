// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (20/12, voce 526): impostazioni NBMODES nelle linguette di WSJT-X. Prova il meccanismo comune
// (nbm::CfgMore: lettura, scrittura delle sole chiavi cambiate, allineamento delle voci di menu) e la finestra vera:
// controlli nelle linguette giuste, segnale nbm_keys_changed all'OK, limiti TX per banda.
#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <memory>

#include "Configuration.hpp"
#include "MetaDataRegistry.hpp"
#include "widgets/NbmCfgMore.hpp"
#include "widgets/itoneAndicw.h"

int volatile itone[MAX_NUM_SYMBOLS] {};
float gran () { return 0; }

namespace
{
  bool inside (QWidget const * w, char const * ancestor)
  {
    for (auto const * p = w; p; p = p->parentWidget ())
      if (p->objectName () == QLatin1String {ancestor}) return true;
    return false;
  }
}

class TestNbmCfgMore final : public QObject
{
  Q_OBJECT

  QTemporaryDir directory_;
  QNetworkAccessManager network_;
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;
  QDialog * dialog_ {};

  void loadConfiguration ()
  {
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    dialog_ = nullptr;
    for (auto widget : QApplication::topLevelWidgets ())
      if (widget->objectName () == "configuration_dialog") dialog_ = qobject_cast<QDialog *> (widget);
    QVERIFY (dialog_);
    for (auto name : {"sound_input_combo_box", "sound_input_channel_combo_box",
                      "sound_output_combo_box", "sound_output_channel_combo_box"})
      {
        auto combo = dialog_->findChild<QComboBox *> (name);
        QVERIFY (combo);
        if (combo->currentIndex () < 0) combo->addItem ("Test audio");
      }
  }

private Q_SLOTS:
  void initTestCase ()
  {
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setApplicationName ("test_nbm_cfg_more");
    QVERIFY (directory_.isValid ());
  }

  void init ()
  {
    settings_.reset (new QSettings {directory_.filePath ("settings.ini"), QSettings::IniFormat});
    settings_->clear ();
  }

  void cleanup ()
  {
    configuration_.reset ();
    settings_.reset ();
  }

  // solo le chiavi cambiate si scrivono; un valore non valido toglie la chiave
  void saveWritesOnlyChanged ()
  {
    nbm::CfgMore m {settings_.get ()};
    auto * a = m.check ("NBM/A", true, "a");
    auto * b = m.spin ("NBM/B", 5, 0, 10);
    QString custom = "x";
    m.bind ("NBM/C", QVariant {}, [&custom] {return custom.isEmpty () ? QVariant {} : QVariant {custom};},
            [&custom] (QVariant const& v) {custom = v.toString ();});
    settings_->setValue ("NBM/C", "y");
    m.load ();
    QVERIFY (a->isChecked ());
    QCOMPARE (b->value (), 5);
    QCOMPARE (custom, QString {"y"});
    QVERIFY (m.save ().isEmpty ());
    QVERIFY (!settings_->contains ("NBM/A"));   // di serie e non cambiata: niente scrittura
    a->setChecked (false);
    b->setValue (7);
    custom.clear ();
    auto const keys = m.save ();
    QCOMPARE (keys, (QStringList {"NBM/A", "NBM/B", "NBM/C"}));
    QCOMPARE (settings_->value ("NBM/A").toBool (), false);
    QCOMPARE (settings_->value ("NBM/B").toInt (), 7);
    QVERIFY (!settings_->contains ("NBM/C"));
    QVERIFY (m.save ().isEmpty ());   // l'.ini rende "false"/"7" come testo: confronto tollerante
  }

  // le voci di menu con la stessa chiave seguono solo se la loro chiave e' fra quelle cambiate
  void syncActionsTriggersChangedKeysOnly ()
  {
    QObject root;
    auto * act = new QAction {&root};
    act->setCheckable (true);
    int toggles = 0;
    connect (act, &QAction::toggled, [&toggles] {++toggles;});
    nbm::CfgMore::tag (act, "NBM/X", false);
    auto * g1 = new QAction {&root};
    auto * g2 = new QAction {&root};
    for (auto * g : {g1, g2}) g->setCheckable (true);
    g1->setChecked (true);
    nbm::CfgMore::tagValue (g1, "NBM/G", 0);
    nbm::CfgMore::tagValue (g2, "NBM/G", 4);
    settings_->setValue ("NBM/X", true);
    settings_->setValue ("NBM/G", 4);
    QCOMPARE (nbm::CfgMore::syncActions (&root, settings_.get (), {"NBM/Other"}), 0);
    QVERIFY (!act->isChecked ());
    QCOMPARE (nbm::CfgMore::syncActions (&root, settings_.get (), {"NBM/X", "NBM/G"}), 2);
    QVERIFY (act->isChecked ());
    QCOMPARE (toggles, 1);
    QVERIFY (g2->isChecked ());
    QCOMPARE (nbm::CfgMore::syncActions (&root, settings_.get (), {"NBM/X", "NBM/G"}), 0);   // gia' allineate
  }

  // la finestra vera: controlli nelle linguette giuste
  void controlsAreInTheirTabs ()
  {
    loadConfiguration ();
    auto w = [this] (char const * name) {return dialog_->findChild<QWidget *> (QLatin1String {name});};
    QVERIFY (inside (w ("nbmCfg_NBM_AlcAuto"), "radio_tab"));
    QVERIFY (inside (w ("nbmExtrasAlcBox"), "radio_tab"));
    QVERIFY (inside (w ("nbmCfg_NBM_TxLock_Enabled"), "radio_tab"));
    QVERIFY (inside (w ("nbmTxLimitsBox"), "frequencies_tab"));
    QVERIFY (inside (w ("nbmCfg_NBM_FollowDx"), "general_tab"));
    QVERIFY (inside (w ("nbmExtrasWeakBox"), "general_tab"));
    QVERIFY (inside (w ("nbmCfg_NBM_Send73AfterRr73"), "general_tab"));
    QVERIFY (inside (w ("nbmCfg_NBM_TciServer"), "reporting_tab"));
    QVERIFY (inside (w ("nbmOtherServersGroup"), "reporting_tab"));
    QVERIFY (inside (w ("nbmExtrasUdpBox"), "reporting_tab"));
    QVERIFY (inside (w ("nbmCfg_NBM_DupeWarn"), "reporting_tab"));
    QVERIFY (inside (w ("nbmLogUploadGroup"), "advanced_tab"));
    QVERIFY (inside (w ("nbmTqslGroup"), "colors_tab"));
    QVERIFY (inside (w ("nbmExtrasRxLevelBox"), "audio_tab"));
    QVERIFY (inside (w ("nbmRotorGroup"), "nbmExtrasPage"));
    QVERIFY (inside (w ("nbm_fsk441_n_check_box"), "advanced_tab"));
    QVERIFY (inside (w ("nbmCfg_NBM_Jt65MaxDecodes"), "advanced_tab"));
    QVERIFY (inside (w ("nbmCfg_NBM_Theme"), "general_tab"));
  }

  // all'OK: segnale con le sole chiavi cambiate
  void acceptEmitsChangedKeys ()
  {
    loadConfiguration ();
    QSignalSpy spy {configuration_.get (), &Configuration::nbm_keys_changed};
    dialog_->accept ();
    QCOMPARE (spy.count (), 0);
    auto * warn = dialog_->findChild<QCheckBox *> ("nbmCfg_NBM_AlcWarn");
    QVERIFY (warn);
    warn->setChecked (true);
    dialog_->accept ();
    QCOMPARE (spy.count (), 1);
    QCOMPARE (spy.at (0).at (0).toStringList (), QStringList {"NBM/AlcWarn"});
    QVERIFY (settings_->value ("NBM/AlcWarn").toBool ());
    QVERIFY (!settings_->contains ("Configuration/NBM/AlcWarn"));   // fuori dal gruppo Configuration
  }

  // limiti TX per banda: "basso alto" in Hz; «Banda di serie» toglie la chiave
  void txLimitsPerBand ()
  {
    loadConfiguration ();
    auto * band = dialog_->findChild<QComboBox *> ("nbmTxLimitsBand");
    auto * lo = dialog_->findChild<QDoubleSpinBox *> ("nbmTxLimitsLow");
    auto * hi = dialog_->findChild<QDoubleSpinBox *> ("nbmTxLimitsHigh");
    QVERIFY (band && lo && hi);
    band->setCurrentText ("20m");
    QCOMPARE (lo->value (), 14.0);
    QCOMPARE (hi->value (), 14.35);
    lo->setValue (14.07);
    dialog_->accept ();
    QCOMPARE (settings_->value ("NBM/TxLimits/20m").toString (), QString {"14070000 14350000"});
    QVERIFY (!settings_->contains ("NBM/TxLimits/40m"));
    QPushButton * def {};
    for (auto * b : dialog_->findChildren<QPushButton *> ())
      if (inside (b, "nbmTxLimitsBox")) def = b;
    QVERIFY (def);
    def->click ();
    QCOMPARE (lo->value (), 14.0);
    dialog_->accept ();
    QVERIFY (!settings_->contains ("NBM/TxLimits/20m"));
  }
};

QTEST_MAIN (TestNbmCfgMore)
#include "test_nbm_cfg_more.moc"
