// SPDX-License-Identifier: GPL-3.0-or-later
// IC8TEM-Claude (20/12, voce 526): impostazioni NBMODES nelle linguette di WSJT-X. Prova il meccanismo comune
// (nbm::CfgMore: lettura, scrittura delle sole chiavi cambiate, allineamento delle voci di menu) e la finestra vera:
// controlli nelle linguette giuste, segnale nbm_keys_changed all'OK, limiti TX per banda.
#include <QtTest>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QFile>
#include <QFontDatabase>
#include <QScrollArea>
#include <QScrollBar>
#include <QTranslator>
#include <algorithm>
#include <QGroupBox>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QAbstractItemView>
#include <QImage>
#include <QPainter>
#include <QStandardItemModel>
#include <QStyledItemDelegate>
#include <QToolButton>
#include <QTableView>
#include <QItemSelectionModel>
#include <memory>

#include "Configuration.hpp"
#include "MetaDataRegistry.hpp"
#include "Network/LotWUsers.hpp"
#include "widgets/NbmCfgMore.hpp"
#include "widgets/BandComboBox.hpp"
#include "models/FrequencyList.hpp"
#include "models/Modes.hpp"
#include "widgets/NbmTheme.hpp"
#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#endif
#include "widgets/itoneAndicw.h"

int volatile itone[MAX_NUM_SYMBOLS] {};
float gran () { return 0; }

namespace
{
  // memoria privata del processo in MB (0 fuori da Windows)
  double privateMb ()
  {
#ifdef Q_OS_WIN
    PROCESS_MEMORY_COUNTERS_EX pmc {};
    if (GetProcessMemoryInfo (GetCurrentProcess (), reinterpret_cast<PROCESS_MEMORY_COUNTERS *> (&pmc), sizeof pmc))
      return pmc.PrivateUsage / (1024.0 * 1024.0);
#endif
    return 0;
  }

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

  // open: la finestra si mostra e si nasconde, cosi' nascono i controlli della 526 (alla prima apertura)
  void loadConfiguration (bool open = true)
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
    if (open)
      {
        dialog_->show ();
        dialog_->hide ();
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

  // i controlli della 526 nascono alla prima apertura: prima un OK non scrive niente e non avvisa i menu
  void controlsAreBuiltOnFirstOpen ()
  {
    loadConfiguration (false);
    QVERIFY (!dialog_->findChild<QWidget *> ("nbmCfg_NBM_AlcAuto"));
    QSignalSpy keys {configuration_.get (), &Configuration::nbm_keys_changed};
    QSignalSpy built {configuration_.get (), &Configuration::nbm_settings_built};
    dialog_->accept ();
    QCOMPARE (keys.count (), 0);
    QStringList written;
    for (auto const& k : settings_->allKeys ()) if (k.startsWith ("NBM/")) written << k;
    for (auto const * k : {"NBM/AlcAuto", "NBM/Theme", "NBM/NtpServer", "NBM/Rotor/Port", "NBM/TxLock/Enabled"})
      QVERIFY2 (!written.contains (QLatin1String {k}), k);
    dialog_->show ();
    QCOMPARE (built.count (), 1);
    QVERIFY (dialog_->findChild<QWidget *> ("nbmCfg_NBM_AlcAuto"));
    QVERIFY (inside (dialog_->findChild<QWidget *> ("nbmExtrasAlcBox"), "radio_tab"));
    dialog_->hide ();
    dialog_->show ();
    QCOMPARE (built.count (), 1);   // una volta sola
    dialog_->hide ();
  }

  // a 1024x768 (area utile 1008x690) nessuna linguetta scorre di lato (greco, russo e ucraino dalla voce 721).
  // Lenta (una finestra completa per lingua): gira solo con NBM_CFG_SLOW (voce test_nbm_cfg_more_layout)
  void noTabScrollsSidewaysAt1024_data ()
  {
    QTest::addColumn<QString> ("language");
    for (auto const * language : {"it", "en", "de", "el", "ru", "uk", "ar", "ca", "cs", "da", "es", "et", "fr", "he", "hi", "hr", "hu", "id",
                                  "is", "ja", "ko", "lt", "lv", "nb", "nl", "pl", "pt", "pt_BR", "ro", "sk", "sl", "sv", "th",
                                  "tr", "ur", "zh", "zh_TW"})
      QTest::newRow (language) << QString {language};
  }

  void noTabScrollsSidewaysAt1024 ()
  {
    if (!qEnvironmentVariableIsSet ("NBM_CFG_SLOW")) QSKIP ("solo con NBM_CFG_SLOW");
    QFETCH (QString, language);
    for (auto const * file : {"Inter-Regular.ttf", "Inter-SemiBold.ttf", "Inter-Bold.ttf"})
      QVERIFY (QFontDatabase::addApplicationFont (QStringLiteral (NBM_FONTS_DIR "/") + file) >= 0);
    QTranslator translator;
    if (language != QLatin1String {"en"})
      QVERIFY (translator.load (QStringLiteral (NBM_QM_DIR "/wsjtx_") + language + QStringLiteral (".qm")));
    struct Restore
    {
      QFont font; QString sheet; QTranslator * tr;
      ~Restore () {QCoreApplication::removeTranslator (tr); qApp->setStyleSheet (sheet); qApp->setFont (font);}
    } const restore {qApp->font (), qApp->styleSheet (), &translator};
    QCoreApplication::installTranslator (&translator);
    QFont font {QStringLiteral ("Inter")};
    font.setPointSizeF (9.75);   // come main.cpp e il tema
    qApp->setFont (font);
    qApp->setStyleSheet (nbm::themeStyleSheet (nbm::defaultThemeName ()));
    loadConfiguration (false);
    dialog_->show ();
    dialog_->resize (1008, 690);
    auto * tabs = dialog_->findChild<QTabWidget *> ("configuration_tabs");
    QVERIFY (tabs);
    QStringList wide;
    for (int i = 0; i < tabs->count (); ++i)
      {
        tabs->setCurrentIndex (i);
        for (int k = 0; k < 4; ++k) QCoreApplication::processEvents ();
        auto areas = tabs->currentWidget ()->findChildren<QScrollArea *> ();
        if (auto * page = qobject_cast<QScrollArea *> (tabs->currentWidget ())) areas.prepend (page);
        for (auto * area : areas)
          if (area->isVisible () && area->horizontalScrollBar ()->maximum () > 0)
            {
              // chi allarga la scheda: i pezzi piu' larghi, cosi' si trova subito la scritta da accorciare
              for (auto * w : area->widget ()->findChildren<QWidget *> ())
                if (w->isVisible () && w->minimumSizeHint ().width () > 220)
                  qInfo () << w->minimumSizeHint ().width () << w->metaObject ()->className () << w->objectName ()
                           << w->property ("text").toString ().left (90) << w->property ("title").toString ();
              wide << QString {"%1 (%2: %3 px in piu')"}.arg (tabs->tabText (i).remove (QLatin1Char {'&'}))
                        .arg (area->objectName ()).arg (area->horizontalScrollBar ()->maximum ());
            }
      }
    dialog_->hide ();
    QVERIFY2 (wide.isEmpty (), qPrintable (language + QStringLiteral (": ") + wide.join (QStringLiteral ("; "))));
  }

  // voce 855: a 1024x768 (area utile 1008x690) la tabella delle frequenze si legge; filtri, cancellazione e ricerca
  void frequenciesPageFitsSmallScreens ()
  {
    for (auto const * file : {"Inter-Regular.ttf", "Inter-SemiBold.ttf", "Inter-Bold.ttf"})
      QVERIFY (QFontDatabase::addApplicationFont (QStringLiteral (NBM_FONTS_DIR "/") + file) >= 0);
    struct Restore
    {
      QFont font; QString sheet;
      ~Restore () {qApp->setStyleSheet (sheet); qApp->setFont (font);}
    } const restore {qApp->font (), qApp->styleSheet ()};
    QFont font {QStringLiteral ("Inter")};
    font.setPointSizeF (9.75);
    qApp->setFont (font);
    qApp->setStyleSheet (nbm::themeStyleSheet (nbm::defaultThemeName ()));
    loadConfiguration (false);
    dialog_->show ();
    auto * tabs = dialog_->findChild<QTabWidget *> ("configuration_tabs");
    auto * inner = dialog_->findChild<QTabWidget *> ("nbmFreqTabs");
    auto * table = dialog_->findChild<QTableView *> ("frequencies_table_view");
    QVERIFY (tabs && inner && table);
    QCOMPARE (inner->count (), 3);
    configuration_->select_frequencies_tab ();
    for (auto const& size : {QSize {1008, 690}, QSize {1350, 690}})
      {
        dialog_->resize (size);
        for (int k = 0; k < 4; ++k) QCoreApplication::processEvents ();
        int const rows = table->viewport ()->height () / std::max (1, table->rowHeight (0));
        qInfo () << "righe della tabella a" << dialog_->size () << ":" << rows << "alte" << table->rowHeight (0);
        QVERIFY2 (rows >= 12, qPrintable (QString::number (rows)));
      }
    // ogni riquadro nella sua linguetta
    auto page = [this] (char const * name) {return dialog_->findChild<QWidget *> (QLatin1String {name});};
    QVERIFY (inside (page ("nbmBandsShownBox"), "nbmFreqBandsPage"));
    QVERIFY (inside (page ("nbmTxLimitsBox"), "nbmFreqBandsPage"));
    QVERIFY (inside (page ("stations_table_view"), "nbmFreqXvtrPage"));
    QVERIFY (inside (page ("calibration_slope_ppm_spin_box"), "nbmFreqXvtrPage"));

    // filtri: solo le righe della banda e del modo (e quelle valide per tutti i modi)
    auto * band = dialog_->findChild<QComboBox *> ("nbmFreqBandFilter");
    auto * mode = dialog_->findChild<QComboBox *> ("nbmFreqModeFilter");
    QVERIFY (band && mode);
    auto * model = table->model ();
    int const total = model->rowCount ();
    auto shown = [&] {int n = 0; for (int r = 0; r < model->rowCount (); ++r) if (!table->isRowHidden (r)) ++n; return n;};
    QVERIFY (total > 20);
    QCOMPARE (shown (), total);
    band->setCurrentIndex (band->findData ("20m"));
    mode->setCurrentIndex (mode->findData ("FT8"));
    QVERIFY (band->currentIndex () > 0 && mode->currentIndex () > 0);
    int const few = shown ();
    QVERIFY (few > 0 && few < total);
    for (int r = 0; r < model->rowCount (); ++r)
      if (!table->isRowHidden (r))
        {
          auto const f = model->index (r, FrequencyList_v2_101::frequency_column).data (Qt::EditRole).toULongLong ();
          QVERIFY (f >= 14000000 && f <= 14350000);
          auto const m = model->index (r, FrequencyList_v2_101::mode_column).data ().toString ();
          QVERIFY2 (m == "FT8" || m == QLatin1String {Modes::name (Modes::ALL)}, qPrintable (m));
        }
    // cambiando l'ordine il filtro resta giusto
    table->sortByColumn (FrequencyList_v2_101::frequency_column, Qt::DescendingOrder);
    for (int k = 0; k < 4; ++k) QCoreApplication::processEvents ();
    QCOMPARE (shown (), few);
    // «Elimina» con tutto selezionato toglie solo le righe che si vedono
    table->selectionModel ()->select (QItemSelection {model->index (0, 0), model->index (total - 1, 0)},
                                      QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    auto * del = dialog_->findChild<QToolButton *> ("nbmFreqDelete");
    QVERIFY (del);
    del->click ();
    for (int k = 0; k < 4; ++k) QCoreApplication::processEvents ();
    QCOMPARE (model->rowCount (), total - few);

    // la ricerca trova anche cio' che sta in una linguetta chiusa, e la apre
    tabs->setCurrentIndex (0);
    inner->setCurrentIndex (0);
    auto * search = dialog_->findChild<QLineEdit *> ("nbmSettingsSearchEdit");
    QVERIFY (search);
    QTest::keyClicks (search, "Frequency Calibration");
    if (auto * list = QApplication::activePopupWidget ()) list->hide ();   // con l'elenco aperto Invio lo gestisce il QCompleter
    QTest::keyClick (search, Qt::Key_Return);
    for (int k = 0; k < 4; ++k) QCoreApplication::processEvents ();
    QCOMPARE (tabs->currentWidget ()->objectName (), QString {"frequencies_tab"});
    QCOMPARE (inner->currentIndex (), 2);
    dialog_->hide ();
  }

  // tempo e memoria per costruire la finestra (a ogni avvio) e per la prima apertura (controlli della 526).
  // Minimo di 10 ripetizioni: il carico del PC conta poco. Gira solo con NBM_CFG_SLOW (voce test_nbm_cfg_more_time)
  void constructionTime ()
  {
    if (!qEnvironmentVariableIsSet ("NBM_CFG_SLOW")) QSKIP ("solo con NBM_CFG_SLOW");
    QVector<qint64> build, open;
    QVector<double> buildMb, openMb;
    for (int i = 0; i < 10; ++i)
      {
        configuration_.reset ();
        QCoreApplication::processEvents ();
        double const mb0 = privateMb ();
        QElapsedTimer t;
        t.start ();
        loadConfiguration (false);
        build << t.elapsed ();
        double const mb1 = privateMb ();
        buildMb << mb1 - mb0;
        qint64 at = -1;
        double mbAt = 0;
        auto const c = connect (configuration_.get (), &Configuration::nbm_settings_built, this,
                                [&] {at = t.elapsed (); mbAt = privateMb ();});
        t.restart ();
        dialog_->show ();
        disconnect (c);
        dialog_->hide ();
        QVERIFY (at >= 0);
        open << at;
        openMb << mbAt - mb1;
      }
    std::sort (build.begin (), build.end ());
    std::sort (open.begin (), open.end ());
    std::sort (buildMb.begin (), buildMb.end ());
    std::sort (openMb.begin (), openMb.end ());
    qInfo ().noquote () << QString {"MISURA voce 526: costruzione della finestra min %1 ms, mediana %2 ms, %3 MB; "
                                    "controlli 526 alla prima apertura min %4 ms, mediana %5 ms, %6 MB"}
      .arg (build.first ()).arg (build.at (5)).arg (buildMb.at (5), 0, 'f', 1)
      .arg (open.first ()).arg (open.at (5)).arg (openMb.at (5), 0, 'f', 1);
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
    // foto delle linguette come su uno schermo piccolo: NBM_TEST_PHOTOS=<cartella>, NBM_TEST_PHOTO_SIZE=LxA (area
    // interna della finestra, di serie 1008x690 = schermo 1024x768 con barra delle applicazioni e cornice)
    if (qEnvironmentVariableIsSet ("NBM_TEST_PHOTOS"))
      {
        auto const dir = qEnvironmentVariable ("NBM_TEST_PHOTOS");
        auto const wh = qEnvironmentVariable ("NBM_TEST_PHOTO_SIZE", "1008x690").split (QLatin1Char {'x'});
        dialog_->show ();
        QTest::qWait (300);
        dialog_->resize (wh.value (0).toInt (), wh.value (1).toInt ());
        auto * tabs = dialog_->findChild<QTabWidget *> ("configuration_tabs");
        QVERIFY (tabs);
        for (int i = 0; i < tabs->count (); ++i)
          {
            tabs->setCurrentIndex (i);
            QTest::qWait (150);
            dialog_->grab ().save (QString {"%1/tab_%2.png"}.arg (dir).arg (i, 2, 10, QChar {'0'}));
          }
        dialog_->hide ();
      }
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
    QVERIFY (inside (w ("nbmCfg_NBM_AgcAutoCat"), "CAT_control_group_box"));   // voce 679
  }

  // voce 679: chi aveva premuto «Spegni l'AGC via CAT» nel promemoria trova la casella spuntata e ora la puo' spegnere
  void agcAutoCatFollowsIni ()
  {
    settings_->setValue ("NBM/AgcAutoCat", true);
    loadConfiguration ();
    auto * agc = dialog_->findChild<QCheckBox *> ("nbmCfg_NBM_AgcAutoCat");
    QVERIFY (agc);
    QVERIFY (agc->isChecked ());
    agc->setChecked (false);
    dialog_->accept ();
    QCOMPARE (settings_->value ("NBM/AgcAutoCat", true).toBool (), false);
  }

  // voce 679: le voci del rotore aprono le Impostazioni sulla linguetta Varie, col riquadro «Rotore» in vista; una volta sola
  void selectBoxShowsRotor ()
  {
    loadConfiguration ();
    auto * tabs = dialog_->findChild<QTabWidget *> ("configuration_tabs");
    QVERIFY (tabs);
    tabs->setCurrentIndex (0);
    configuration_->select_box ("nbmRotorGroup");
    dialog_->show ();
    auto * box = dialog_->findChild<QWidget *> ("nbmRotorGroup");
    QVERIFY (box);
    QVERIFY (tabs->currentWidget ()->isAncestorOf (box));
    QTRY_VERIFY (box->isVisible () && !box->visibleRegion ().isEmpty ());
    dialog_->hide ();
    tabs->setCurrentIndex (0);
    dialog_->show ();
    QCOMPARE (tabs->currentIndex (), 0);
    dialog_->hide ();
    // nome sconosciuto: nessun cambio di linguetta
    configuration_->select_box ("nbmNoSuchBox");
    dialog_->show ();
    QCOMPARE (tabs->currentIndex (), 0);
    dialog_->hide ();
  }

  // IC8TEM-Claude (29/12, voce 827): «fino al» spenta di serie; salvata e riletta; i giorni contano solo senza date
  void lotwUntilIsSavedAndReloaded ()
  {
    auto * days = static_cast<QWidget *> (nullptr);
    auto * on = static_cast<QCheckBox *> (nullptr);
    auto * date = static_cast<QDateEdit *> (nullptr);
    auto const open = [&] {
        loadConfiguration ();
        days = dialog_->findChild<QWidget *> ("LotW_days_since_upload_spin_box");
        on = dialog_->findChild<QCheckBox *> ("nbmLotwUntilOn");
        date = dialog_->findChild<QDateEdit *> ("nbmLotwUntilDate");
      };
    open ();
    QVERIFY (days && on && date);
    QVERIFY (!on->isChecked () && !date->isEnabled () && days->isEnabled ());
    QVERIFY (date->date () > QDate::currentDate ());
    on->setChecked (true);
    date->setDate (QDate {2030, 1, 1});
    QVERIFY (date->isEnabled () && !days->isEnabled ());
    dialog_->accept ();
    QCOMPARE (settings_->value ("NBM/LotwUntilOn").toBool (), true);
    QCOMPARE (settings_->value ("NBM/LotwUntil").toDate (), QDate (2030, 1, 1));
    settings_->sync ();
    configuration_.reset ();   // prima: chiudendosi salva ancora nelle impostazioni
    settings_.reset (new QSettings {directory_.filePath ("settings.ini"), QSettings::IniFormat});   // come al riavvio
    open ();
    QVERIFY (on->isChecked () && date->isEnabled () && !days->isEnabled ());
    QCOMPARE (date->date (), QDate (2030, 1, 1));
    on->setChecked (false);
    QVERIFY (days->isEnabled ());
    dialog_->accept ();
    QCOMPARE (settings_->value ("NBM/LotwUntilOn").toBool (), false);
    QCOMPARE (settings_->value ("NBM/LotwUntil").toDate (), QDate (2030, 1, 1));   // la data resta per la prossima volta
  }

  // voce 827, revisione: la scelta deve valere davvero anche dopo un riavvio, senza premere OK (prima «oppure dal» si perdeva)
  void lotwDatesWorkAfterRestart ()
  {
    loadConfiguration (false);
    auto const path = configuration_->writeable_data_dir ().absoluteFilePath ("lotw-user-activity.csv");
    struct Clean {QString path; ~Clean () {QFile::remove (path);}} const clean {path};
    auto const today = QDateTime::currentDateTimeUtc ().date ();
    {
      QFile f {path};
      QVERIFY (f.open (QFile::WriteOnly));
      for (auto const& c : {qMakePair (QByteArray {"K1NEW"}, 2), qMakePair (QByteArray {"K1MID"}, 200), qMakePair (QByteArray {"K1OLD"}, 3000)})
        f.write (c.first + ',' + today.addDays (-c.second).toString (Qt::ISODate).toLatin1 () + ",12:00:00\n");
    }
    auto const counted = [&] {
        QString out;
        for (auto const * c : {"K1NEW", "K1MID", "K1OLD"}) if (configuration_->lotw_users ().user (c)) out += QString {c}.mid (2) + ' ';
        return out.trimmed ();
      };
    auto const restart = [&] {
        configuration_.reset ();
        loadConfiguration (false);
        QTRY_COMPARE (configuration_->lotw_users ().size (), 3);
      };
    restart ();
    QCOMPARE (counted (), QString {"NEW MID"});   // di serie: 365 giorni
    settings_->setValue ("NBM/LotwUntilOn", true);
    settings_->setValue ("NBM/LotwUntil", QDate {today.year () + 4, 1, 1});
    restart ();
    QCOMPARE (counted (), QString {"NEW MID OLD"});
    dialog_->show ();
    dialog_->findChild<QCheckBox *> ("nbmLotwUntilOn")->setChecked (false);
    dialog_->accept ();
    QCOMPARE (counted (), QString {"NEW MID"});   // subito all'OK
    settings_->setValue ("NBM/LotwSinceOn", true);
    settings_->setValue ("NBM/LotwSince", today.addDays (-100));
    restart ();
    QCOMPARE (counted (), QString {"NEW"});
  }

  // voce 827: il rimando dai Filtri apre la linguetta «Registro e LoTW» col riquadro degli utenti LoTW in vista
  void selectBoxShowsLotw ()
  {
    loadConfiguration ();
    auto * tabs = dialog_->findChild<QTabWidget *> ("configuration_tabs");
    auto * box = dialog_->findChild<QWidget *> ("groupBox_11");
    QVERIFY (tabs && box);
    tabs->setCurrentIndex (0);
    configuration_->select_box ("groupBox_11");
    dialog_->show ();
    QVERIFY (inside (box, "colors_tab"));
    QVERIFY (tabs->currentWidget ()->isAncestorOf (box));
    QTRY_VERIFY (box->isVisible () && !box->visibleRegion ().isEmpty ());
    dialog_->hide ();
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

  // OK senza cambiare niente: nessuna chiave della voce 526 scritta (anche col rotore rotctld senza porta salvata)
  void plainOkWritesNothing ()
  {
    settings_->setValue ("NBM/Rotor/Proto", "rotctld");
    // valori del .ini non validi o fuori elenco/intervallo: restano com'erano
    settings_->setValue ("NBM/TxLimits/2m", "146000000 144000000");
    settings_->setValue ("NBM/Jt65MaxDecodes", 12);
    settings_->setValue ("NBM/RigctldPort", 900);
    loadConfiguration ();
    QSignalSpy spy {configuration_.get (), &Configuration::nbm_keys_changed};
    dialog_->accept ();
    dialog_->accept ();
    QCOMPARE (spy.count (), 0);
    for (auto const * k : {"NBM/Rotor/Port", "NBM/AlcAuto", "NBM/TxLock/Enabled", "NBM/TxLock/Group", "NBM/Fsk441CwId",
                           "NBM/Send73AfterRr73", "NBM/FollowDx", "NBM/TciServer", "NBM/Theme", "NBM/NtpServer",
                           "NBM/GpuWaterfall", "NBM/SuperFoxProbe", "NBM/Upload/Qrz", "NBM/AgcAutoCat"})
      QVERIFY2 (!settings_->contains (QLatin1String {k}), k);
    QStringList limits;
    for (auto const& k : settings_->allKeys ()) if (k.startsWith ("NBM/TxLimits/")) limits << k;
    QCOMPARE (limits, QStringList {"NBM/TxLimits/2m"});
    QCOMPARE (settings_->value ("NBM/TxLimits/2m").toString (), QString {"146000000 144000000"});
    QCOMPARE (settings_->value ("NBM/Jt65MaxDecodes").toInt (), 12);
    QCOMPARE (settings_->value ("NBM/RigctldPort").toInt (), 900);
    // campo svuotato con un valore di serie: la chiave si toglie (il programma torna a pool.ntp.org)
    auto * ntp = dialog_->findChild<QLineEdit *> ("nbmCfg_NBM_NtpServer");
    QVERIFY (ntp);
    settings_->setValue ("NBM/NtpServer", "ntp1.inrim.it");
    dialog_->reject ();
    configuration_.reset ();
    loadConfiguration ();
    ntp = dialog_->findChild<QLineEdit *> ("nbmCfg_NBM_NtpServer");
    QCOMPARE (ntp->text (), QString {"ntp1.inrim.it"});
    ntp->clear ();
    dialog_->accept ();
    QVERIFY (!settings_->contains ("NBM/NtpServer"));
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

  // voce 854 (IZ7NLJ): carattere e allineamento dell'elenco delle frequenze. Di serie non si scrive niente; il pulsante accanto torna
  // al carattere del programma
  void frequencyListFontAndAlignment ()
  {
    loadConfiguration ();
    auto * font = dialog_->findChild<QPushButton *> ("nbmCfg_NBM_FreqList_Font");
    auto * back = dialog_->findChild<QToolButton *> ("nbmCfgFreqListFontReset");
    auto * align = dialog_->findChild<QComboBox *> ("nbmCfg_NBM_FreqList_Align");
    QVERIFY (font && back && align);
    QCOMPARE (align->currentData ().toString (), QString {"right"});
    QVERIFY (!back->isEnabled ());
    dialog_->accept ();
    QVERIFY (!settings_->contains ("NBM/FreqList/Font") && !settings_->contains ("NBM/FreqList/Align"));
    QString const wanted = QFont {"Courier New", 13}.toString ();
    settings_->setValue ("NBM/FreqList/Font", wanted);
    configuration_.reset ();
    loadConfiguration ();
    font = dialog_->findChild<QPushButton *> ("nbmCfg_NBM_FreqList_Font");
    back = dialog_->findChild<QToolButton *> ("nbmCfgFreqListFontReset");
    align = dialog_->findChild<QComboBox *> ("nbmCfg_NBM_FreqList_Align");
    QCOMPARE (font->text (), QString {"Courier New, 13"});
    align->setCurrentIndex (align->findData ("left"));
    dialog_->accept ();
    QCOMPARE (settings_->value ("NBM/FreqList/Font").toString (), wanted);
    QCOMPARE (settings_->value ("NBM/FreqList/Align").toString (), QString {"left"});
    back->click ();
    dialog_->accept ();
    QVERIFY (settings_->value ("NBM/FreqList/Font").toString ().isEmpty ());
  }

  void frequencyListLook ()
  {
    BandComboBox box;
    // la colonna mostrata e' la frequency_mhz_column dell'elenco vero
    int const col = FrequencyList_v2_101::frequency_mhz_column;
    QStandardItemModel model {2, col + 1};
    model.setData (model.index (0, col), QString::fromUtf8 ("\u2055 14,074 000 MHz (20m)"));
    model.setData (model.index (1, col), QString {"14,090 000 MHz (20m)"});
    box.setModel (&model);
    box.setModelColumn (col);
    auto * const plain = box.view ()->itemDelegate ();
    int const width = box.view ()->sizeHintForColumn (col), height = box.view ()->sizeHintForRow (0);
    box.setListLook ({}, "right");
    QCOMPARE (box.view ()->itemDelegate (), plain);   // di serie non cambia niente
    box.setListLook (QFont {"Courier New", 24}.toString (), "right");
    QVERIFY (box.view ()->itemDelegate () != plain);
    QVERIFY (box.view ()->sizeHintForColumn (col) > width && box.view ()->sizeHintForRow (0) > height);
    // dove comincia l'inchiostro di ogni riga
    auto ink = [&] (int row) {
        QStyleOptionViewItem o;
        o.initFrom (box.view ());
        o.rect = QRect {0, 0, 600, 40};
        QImage img {600, 40, QImage::Format_RGB32};
        img.fill (Qt::white);
        o.palette.setColor (QPalette::Text, Qt::black);
        o.state = QStyle::State_Enabled;
        QPainter p {&img};
        box.view ()->itemDelegate ()->paint (&p, o, model.index (row, col));
        p.end ();
        int first = 600, last = -1;
        for (int y = 0; y < 40; ++y)
          for (int x = 0; x < 600; ++x)
            if (qGray (img.pixel (x, y)) < 128) {first = qMin (first, x); last = qMax (last, x);}
        return qMakePair (first, last);
      };
    auto const font = QFont {"Courier New", 14}.toString ();
    box.setListLook (font, "right");
    QVERIFY (ink (0).second > 570 && ink (1).second > 570);
    box.setListLook (font, "left");
    QVERIFY2 (ink (0).first < 40, qPrintable (QString::number (ink (0).first)));
    QVERIFY (ink (1).first > ink (0).first && ink (1).first < 80);
    QVERIFY (qAbs (ink (0).second - ink (1).second) <= 12);   // stesso testo dopo l'asterisco: finiscono insieme
    box.setListLook (font, "center");
    QVERIFY (ink (1).first > 100 && ink (1).second < 500);
    box.setListLook ("non un carattere", "left");   // .ini scritto a mano
    QVERIFY (ink (1).second > 0);
    box.setListLook ({}, "right");
    QCOMPARE (box.view ()->itemDelegate (), plain);
    QCOMPARE (box.view ()->sizeHintForRow (0), height);
  }
};

QTEST_MAIN (TestNbmCfgMore)
#include "test_nbm_cfg_more.moc"
