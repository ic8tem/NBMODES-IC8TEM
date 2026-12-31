#include <QtTest>
#include <QApplication>
#include <QComboBox>
#include <QCheckBox>
#include <QDialog>
#include <QFontDialog>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QTranslator>
#include <memory>

#include "Configuration.hpp"
#include "MetaDataRegistry.hpp"
#include "models/DecodeHighlightingModel.hpp"
#include "models/IARURegions.hpp"
#include "widgets/NbmKeywordFilters.hpp"
#include "widgets/itoneAndicw.h"

int volatile itone[MAX_NUM_SYMBOLS] {};
float gran () { return 0; }

class TestConfigurationPreferences final : public QObject
{
  Q_OBJECT

  QTemporaryDir directory_;
  QNetworkAccessManager network_;
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;
  QDialog * dialog_ {};
  QComboBox * language_ {};

  void loadConfiguration ()
  {
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    dialog_ = nullptr;
    for (auto widget : QApplication::topLevelWidgets ())
      if (widget->objectName () == "configuration_dialog") dialog_ = qobject_cast<QDialog *> (widget);
    QVERIFY (dialog_);
    language_ = dialog_->findChild<QComboBox *> ("language_combo_box");
    QVERIFY (language_);
    ensureAudioChoices ();
  }

  void ensureAudioChoices ()
  {
    for (auto name : {"sound_input_combo_box", "sound_input_channel_combo_box",
                      "sound_output_combo_box", "sound_output_channel_combo_box"})
      {
        auto combo = dialog_->findChild<QComboBox *> (name);
        QVERIFY (combo);
        if (combo->currentIndex () < 0) combo->addItem ("Test audio");
      }
  }

  // il corpo mostrato dalla finestra dei caratteri; con newSize lo cambia e accetta, senno' annulla
  int visitFontChooser (char const * buttonName, int newSize = 0)
  {
    auto button = dialog_->findChild<QPushButton *> (buttonName);
    if (!button) return -1;
    int initialSize = -1;
    QObject lifetime;
    QTimer::singleShot (0, &lifetime, [&] {
        auto modal = qobject_cast<QDialog *> (QApplication::activeModalWidget ());
        if (auto chooser = qobject_cast<QFontDialog *> (modal))
          {
            auto font = chooser->currentFont ();
            initialSize = font.pointSize ();
            if (newSize > 0)
              {
                font.setPointSize (newSize);
                chooser->setCurrentFont (font);
                chooser->accept ();
                return;
              }
          }
        if (modal) modal->reject ();
      });
    button->click ();
    return initialSize;
  }

private Q_SLOTS:
  void initTestCase ()
  {
    QApplication::setAttribute (Qt::AA_DontUseNativeDialogs);
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setApplicationName ("test_configuration_preferences");
    QVERIFY (directory_.isValid ());
  }

  void init ()
  {
    settings_.reset (new QSettings {directory_.filePath ("settings.ini"), QSettings::IniFormat});
    settings_->clear ();
    loadConfiguration ();
  }

  void cleanup ()
  {
    configuration_.reset ();
    settings_.reset ();
  }

  // voce 729, da WSJT-X 307376562: il carattere scelto e non ancora confermato
  void cancellingDecodedFontChooserKeepsPendingChoice ()
  {
    auto const original = configuration_->decoded_text_font ();
    int const size = original.pointSize () + 4;
    QVERIFY (visitFontChooser ("decoded_text_font_push_button", size) > 0);
    QCOMPARE (visitFontChooser ("decoded_text_font_push_button"), size);
    QCOMPARE (configuration_->decoded_text_font (), original);
    dialog_->accept ();
    QCOMPARE (configuration_->decoded_text_font ().pointSize (), size);
  }

  void cancellingSettingsDiscardsBothFontChoices ()
  {
    dialog_->accept ();
    auto const textFont = configuration_->text_font ();
    auto const decodedFont = configuration_->decoded_text_font ();
    QVERIFY (visitFontChooser ("font_push_button", textFont.pointSize () + 4) > 0);
    QVERIFY (visitFontChooser ("decoded_text_font_push_button", decodedFont.pointSize () + 4) > 0);
    dialog_->reject ();
    QTimer::singleShot (0, dialog_, [this] {ensureAudioChoices (); dialog_->accept ();});
    QCOMPARE (configuration_->exec (), int (QDialog::Accepted));
    QCOMPARE (configuration_->text_font (), textFont);
    QCOMPARE (configuration_->decoded_text_font (), decodedFont);
  }

  void preferenceInitialization ()
  {
    QCOMPARE (language_->currentData ().toString (), QString {});
    configuration_->set_ui_language_preference ("en");
    QCOMPARE (language_->currentData ().toString (), QString {"en"});
    configuration_->set_ui_language_preference ("unavailable");
    QCOMPARE (language_->currentData ().toString (), QString {});
  }

  void bestSpDefaultsAndAcceptCancel ()
  {
    QVERIFY (configuration_->best_sp_new_dxcc ());
    QVERIFY (configuration_->best_sp_new_call_on_band ());
    auto dxcc = dialog_->findChild<QCheckBox *> ("best_sp_new_dxcc_check_box");
    auto call = dialog_->findChild<QCheckBox *> ("best_sp_new_call_on_band_check_box");
    QVERIFY (dxcc && call);
    dxcc->setChecked (false);
    call->setChecked (false);
    dialog_->reject ();
    QVERIFY (configuration_->best_sp_new_dxcc ());
    QVERIFY (configuration_->best_sp_new_call_on_band ());
    QVERIFY (dxcc->isChecked () && call->isChecked ());
    dxcc->setChecked (false);
    call->setChecked (false);
    dialog_->accept ();
    QVERIFY (!configuration_->best_sp_new_dxcc ());
    QVERIFY (!configuration_->best_sp_new_call_on_band ());
    QVERIFY (!settings_->value ("Configuration/BestSPNewDXCC").toBool ());
    QVERIFY (!settings_->value ("Configuration/BestSPNewCallOnBand").toBool ());
  }

  void bestSpPartialProfileWithoutHighlightingUsesNewDefaults ()
  {
    configuration_.reset ();
    settings_->clear ();
    settings_->setValue ("Configuration/MyCall", QStringLiteral ("K1ABC"));
    QVERIFY (!settings_->contains ("Configuration/DecodeHighlighting"));
    loadConfiguration ();
    QVERIFY (configuration_->best_sp_new_dxcc ());
    QVERIFY (configuration_->best_sp_new_call_on_band ());
    QVERIFY (settings_->value ("Configuration/BestSPNewDXCC").toBool ());
    QVERIFY (settings_->value ("Configuration/BestSPNewCallOnBand").toBool ());
  }

  void bestSpMigrationIsIndependentOfLaterColors_data ()
  {
    QTest::addColumn<bool> ("dxcc");
    QTest::addColumn<bool> ("call");
    for (bool dxcc : {false, true})
      for (bool call : {false, true})
        QTest::newRow (qPrintable (QString {"%1-%2"}.arg (dxcc).arg (call))) << dxcc << call;
  }

  void bestSpMigrationIsIndependentOfLaterColors ()
  {
    QFETCH (bool, dxcc);
    QFETCH (bool, call);
    configuration_.reset ();
    settings_->clear ();
    auto highlights = DecodeHighlightingModel::default_items ();
    for (auto& item : highlights)
      {
        if (item.type_ == DecodeHighlightingModel::Highlight::DXCC) item.enabled_ = dxcc;
        if (item.type_ == DecodeHighlightingModel::Highlight::CallBand) item.enabled_ = call;
      }
    settings_->setValue ("Configuration/DecodeHighlighting", QVariant::fromValue (highlights));
    loadConfiguration ();
    QCOMPARE (configuration_->best_sp_new_dxcc (), dxcc);
    QCOMPARE (configuration_->best_sp_new_call_on_band (), call);
    QCOMPARE (settings_->value ("Configuration/BestSPNewDXCC").toBool (), dxcc);
    QCOMPARE (settings_->value ("Configuration/BestSPNewCallOnBand").toBool (), call);
    configuration_.reset ();
    for (auto& item : highlights)
      {
        if (item.type_ == DecodeHighlightingModel::Highlight::DXCC
            || item.type_ == DecodeHighlightingModel::Highlight::CallBand)
          item.enabled_ = !item.enabled_;
      }
    settings_->setValue ("Configuration/DecodeHighlighting", QVariant::fromValue (highlights));
    settings_->setValue ("Configuration/DXCCEntity", false);
    loadConfiguration ();
    QCOMPARE (configuration_->best_sp_new_dxcc (), dxcc);
    QCOMPARE (configuration_->best_sp_new_call_on_band (), call);
  }

  void translatedRegionAcceptancePreservesKeys ()
  {
    class Translator final : public QTranslator
    {
      QString translate (char const * context, char const *, char const *, int) const override
      {
        return QByteArray {context} == "IARURegions" ? QStringLiteral ("Duplicate label") : QString {};
      }
    } translator;
    configuration_.reset ();
    QCoreApplication::installTranslator (&translator);
    loadConfiguration ();
    auto combo = dialog_->findChild<QComboBox *> ("region_combo_box");
    QVERIFY (combo);
    QCOMPARE (combo->itemText (1), combo->itemText (2));
    auto const r2 = combo->findData (QVariant::fromValue (IARURegions::R2), Qt::EditRole);
    combo->setCurrentIndex (r2);
    dialog_->accept ();
    QCOMPARE (configuration_->region (), IARURegions::R2);
    dialog_->accept ();
    QCOMPARE (configuration_->region (), IARURegions::R2);
    combo->setCurrentIndex (0);
    dialog_->reject ();
    QCOMPARE (configuration_->region (), IARURegions::R2);
    QCOMPARE (combo->currentIndex (), r2);
    QCoreApplication::removeTranslator (&translator);
  }

  void cancelDiscardsPendingPreference ()
  {
    configuration_->set_ui_language_preference ("en");
    QSignalSpy changes {configuration_.get (), &Configuration::ui_language_preference_changed};
    language_->setCurrentIndex (0);
    dialog_->reject ();
    QCOMPARE (language_->currentData ().toString (), QString {"en"});
    QCOMPARE (changes.count (), 0);
  }

  // IC8TEM-Claude (11/12, voce 210, IC8TEM: «mettimi un tickbox per secondo decoder opzionale per FSK441»): la casella
  // delle Impostazioni e quella del display MS usano la stessa chiave NBM/Fsk441MotoreN; qui: accesa di serie (voce 898), si
  // rilegge dalla chiave a ogni apertura (cambiata dal display) e OK la scrive, Annulla no
  void fsk441SecondDecoderFollowsKey ()
  {
    auto * box = dialog_->findChild<QCheckBox *> ("nbm_fsk441_n_check_box");
    QVERIFY (box);
    QVERIFY (box->isChecked ());
    QVERIFY (!box->toolTip ().isEmpty ());
    settings_->setValue ("NBM/Fsk441MotoreN", false);   // come un clic sulla casella del display MS
    loadConfiguration ();
    box = dialog_->findChild<QCheckBox *> ("nbm_fsk441_n_check_box");
    QVERIFY (box && !box->isChecked ());
    settings_->setValue ("NBM/Fsk441MotoreN", true);
    loadConfiguration ();
    box = dialog_->findChild<QCheckBox *> ("nbm_fsk441_n_check_box");
    QVERIFY (box && box->isChecked ());
    box->setChecked (false);
    dialog_->reject ();
    QVERIFY (settings_->value ("NBM/Fsk441MotoreN").toBool ());
    box->setChecked (false);
    dialog_->accept ();
    QVERIFY (!settings_->value ("NBM/Fsk441MotoreN").toBool ());
    box->setChecked (true);
    dialog_->accept ();
    QVERIFY (settings_->value ("NBM/Fsk441MotoreN").toBool ());
  }

  // voce 886: le 36 caselle dei filtri (Blacklist, Whitelist, Pass) si salvano ognuna con la sua chiave, in maiuscolo, e
  // si rileggono nella stessa casella; Annulla rimette i valori salvati
  void keywordBoxesSaveAndReload ()
  {
    auto const groups = QStringList {"Blacklist", "Whitelist", "Pass"};
    auto const box = [this] (QString const& name) {return dialog_->findChild<QLineEdit *> (name);};
    auto const typed = [] (QString const& group, int n) {return QString {"%1x%2"}.arg (group.left (2).toLower ()).arg (n);};
    for (auto const& group : groups)
      for (int n = 1; n <= 12; ++n)
        {
          auto const name = group + QString::number (n);
          auto * edit = box (name);
          QVERIFY2 (edit, qPrintable (name));
          QVERIFY2 (edit->accessibleName ().endsWith (QString {" keyword %1"}.arg (n)), qPrintable (edit->accessibleName ()));
          edit->setText (typed (group, n));
          Q_EMIT edit->editingFinished ();
          QCOMPARE (edit->text (), typed (group, n).toUpper ());
          edit->setText (typed (group, n));   // senza uscire dalla casella: il maiuscolo lo mette OK
        }
    dialog_->accept ();
    auto const verify = [&] {
        auto const filters = configuration_->keyword_filters ();
        for (auto const& group : groups)
          for (int n = 1; n <= 12; ++n)
            {
              auto const name = group + QString::number (n);
              auto const wanted = typed (group, n).toUpper ();
              QCOMPARE (settings_->value ("Configuration/" + name).toString (), wanted);
              auto const& values = group == "Blacklist" ? filters.black : group == "Whitelist" ? filters.white : filters.pass;
              QCOMPARE (values.value (n - 1), wanted);
            }
        QCOMPARE (configuration_->blacklist_keywords ().size (), 12);
        QCOMPARE (configuration_->whitelist_keywords ().size (), 12);
        QCOMPARE (configuration_->pass_keywords ().size (), 12);
      };
    verify ();
    loadConfiguration ();
    verify ();
    for (auto const& group : groups)
      for (int n = 1; n <= 12; ++n)
        {
          auto * edit = box (group + QString::number (n));
          QCOMPARE (edit->text (), typed (group, n).toUpper ());
          edit->setText ("ALTRO");
        }
    dialog_->reject ();
    for (auto const& group : groups)
      for (int n = 1; n <= 12; ++n)
        QCOMPARE (box (group + QString::number (n))->text (), typed (group, n).toUpper ());
    verify ();

    // dalla finestra Filtri di NBMODES: valori, caselle nascoste e chiavi insieme
    auto filters = configuration_->keyword_filters ();
    filters.black[11] = "NUOVO";
    filters.pass[0].clear ();
    configuration_->set_keyword_filters (filters);
    QCOMPARE (box ("Blacklist12")->text (), QString {"NUOVO"});
    QCOMPARE (settings_->value ("Configuration/Blacklist12").toString (), QString {"NUOVO"});
    QCOMPARE (box ("Pass1")->text (), QString {});
    QCOMPARE (settings_->value ("Configuration/Pass1").toString (), QString {});
    QCOMPARE (box ("Whitelist1")->text (), typed ("Whitelist", 1).toUpper ());
  }

  void acceptanceEmitsOnlyChangedPreference ()
  {
    QSignalSpy changes {configuration_.get (), &Configuration::ui_language_preference_changed};
    language_->setCurrentIndex (language_->findData (QString {"en"}));
    dialog_->accept ();
    QCOMPARE (changes.count (), 1);
    QCOMPARE (changes.at (0).at (0).toString (), QString {"en"});
    dialog_->accept ();
    QCOMPARE (changes.count (), 1);
    language_->setCurrentIndex (0);
    dialog_->reject ();
    QCOMPARE (language_->currentData ().toString (), QString {"en"});
  }

  void failedValidationDoesNotCommitPreference ()
  {
    configuration_->set_ui_language_preference ("en");
    QSignalSpy changes {configuration_.get (), &Configuration::ui_language_preference_changed};
    language_->setCurrentIndex (0);
    auto latitude = dialog_->findChild<QLineEdit *> ("latitude_line_edit");
    QVERIFY (latitude);
    latitude->setText ("100");
    QTimer::singleShot (0, [] {
        auto modal = qobject_cast<QDialog *> (QApplication::activeModalWidget ());
        if (modal) modal->accept ();
      });
    dialog_->accept ();
    QCOMPARE (changes.count (), 0);
    dialog_->reject ();
    QCOMPARE (language_->currentData ().toString (), QString {"en"});
  }
};

QTEST_MAIN (TestConfigurationPreferences)
#include "test_configuration_preferences.moc"
