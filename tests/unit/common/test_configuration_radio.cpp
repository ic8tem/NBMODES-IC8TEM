#include "wsjtx_config.h"
#include <QtTest>
#include "Transceiver/NbmRigCatalog.hpp"   // voce 41
#include <QTemporaryDir>
#include <QSemaphore>
#include <atomic>
#include "OperatingFrequency.hpp"
#include "TciSimServer.hpp"
#include "TciSimScript.hpp"
#include <QThreadPool>
#include <QScrollBar>
#include <QSet>
#include <QStyleOptionButton>
#include <QTranslator>
#include <functional>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif
#include "logbook/WorkedBefore.hpp"
#include "widgets/NbmRadioGuard.hpp"

// Exercise the private dialog and its auto-connected slots without exposing a test API.
#include "Configuration.cpp"
#include "widgets/itoneAndicw.h"

int volatile itone[MAX_NUM_SYMBOLS] {};
float gran () { return 0; }

class RadioTestApplication final : public QApplication
{
public:
  using QApplication::QApplication;
  std::atomic<QThread *> catThread {nullptr};
  std::atomic<bool> wrongThread {false};
  std::atomic<bool> fenceArmed {false};
  QSemaphore completedCall;

  bool notify (QObject * receiver, QEvent * event) override
  {
    if (event->type () != QEvent::MetaCall || !qobject_cast<Transceiver *> (receiver))
      return QApplication::notify (receiver, event);
    static thread_local int depth = 0;
    ++depth;
    catThread.store (QThread::currentThread ());
    if (receiver->thread () != QThread::currentThread ()) wrongThread.store (true);
    auto const result = QApplication::notify (receiver, event);
    // Fence the outer call: TCI can process nested queued commands while awaiting a VFO.
    if (!--depth && fenceArmed.exchange (false)) completedCall.release ();
    return result;
  }
};

struct FrequencySession final : QObject
{
  using Frequency = Radio::Frequency;
  static constexpr Frequency nominal = 144200000;
  TciSimServer server;
  OperatingFrequency frequency {nominal};
  RigFrequencyChangePolicy::Activity activity;
  OperatingFrequency::Context context {true, true, true, false, false, false, true};
  OperatingFrequency::Observation previous {};
  OperatingFrequency::Dispatch dispatch;
  QVector<RigFrequency::Result> results;
  QStringList failures;
  Frequency appliedRx = 14074000;
  Frequency appliedTx = 14075000;
  QString appliedMode {"digu"};
  Transceiver::MODE observedMode = Transceiver::UNK;
  bool holdMode = false;
  Frequency withheldTarget = 0;
  QString withheld;
  bool wrongThread = false;

  explicit FrequencySession (Configuration& configuration)
  {
    dispatch = [&configuration] (RigFrequency::Request const& request) {
      return configuration.request_frequency (
        request, RigFrequencyChangePolicy::ChangeKind::TxPathCorrection);
    };
    configuration.set_frequency_activity_provider ([this] { checkThread (); return activity; });
    connect (&configuration, &Configuration::frequency_result, this,
      [this, &configuration] (RigFrequency::Result const& result) {
        checkThread ();
        frequency.setConnectionGeneration (configuration.frequency_generation ());
        results.push_back (result);
        frequency.handleResult (result);
      });
    connect (&configuration, &Configuration::frequency_observation, this,
      [this, &configuration] (RigFrequency::Evidence const& evidence) {
        checkThread ();
        frequency.setConnectionGeneration (configuration.frequency_generation ());
        frequency.observe (evidence, context);
      });
    connect (&configuration, &Configuration::transceiver_update, this,
      [this, &configuration] (Transceiver::TransceiverState const& state) {
        checkThread ();
        frequency.setConnectionGeneration (configuration.frequency_generation (), state.online ());
        activity.rigPtt = state.ptt ();
        observedMode = state.mode ();
        activity.rigTune = state.tune ();
        context.transmitting = state.ptt ();
        OperatingFrequency::Observation current {
          state.online (), state.ptt (), state.split (), state.frequency (), state.tx_frequency ()};
        frequency.reconcile (previous, current, context, dispatch);
        previous = current;
      });
    connect (&configuration, &Configuration::transceiver_closing, this,
      [this] (bool) { checkThread (); frequency.disconnect (); });
    connect (&configuration, &Configuration::frequency_failure, this,
      [this] (QString const& reason) { failures.push_back (reason); frequency.requireRecovery (); });
    connect (&configuration, &Configuration::transceiver_failure, this,
      [this] (QString const& reason) { failures.push_back (reason); });
    connect (&server, &TciSimServer::client_arrived, this, [this] (int) {
      for (auto message : TciSimScript::greeting_messages (TciSimGreeting::Thetis))
        {
          if (message.startsWith ("vfo:0,0,")) message = QString {"vfo:0,0,%1"}.arg (appliedRx);
          else if (message.startsWith ("vfo:0,1,")) message = QString {"vfo:0,1,%1"}.arg (appliedTx);
          else if (message.startsWith ("modulation:0,")) message = QString {"modulation:0,%1"}.arg (appliedMode);
          server.send_text (message);
        }
    });
    connect (&server, &TciSimServer::text_received, this, [this] (QString const& raw, int) {
      for (auto message : raw.split (';', Qt::SkipEmptyParts))
        {
          auto const colon = message.indexOf (':');
          auto const verb = message.left (colon);
          auto const args = message.mid (colon + 1).split (',');
          if (verb == "vfo" && args.size () >= 2)
            {
              auto& applied = args.at (1) == "0" ? appliedRx : appliedTx;
              if (args.size () == 3)
                {
                  if (args.at (2).toULongLong () == withheldTarget)
                    { withheld = message; continue; }
                  applied = args.at (2).toULongLong ();
                }
              server.send_text (QString {"vfo:0,%1,%2"}.arg (args.at (1)).arg (applied));
            }
          else if (verb == "modulation")
            {
              if (holdMode && args.size () >= 2) continue;
              if (args.size () >= 2) appliedMode = args.at (1);
              server.send_text (QString {"modulation:0,%1"}.arg (appliedMode));
            }
          else if (verb == "trx" || verb == "split_enable"
                   || verb == "rx_enable" || verb == "start" || verb == "stop")
            server.send_text (message);
        }
    });
  }

  void checkThread () { wrongThread |= QThread::currentThread () != thread (); }
  bool apply (RigFrequency::Path path)
  {
    return frequency.applyCorrection (path, activity, false, dispatch);
  }
  int modeWrites () const
  {
    int writes = 0;
    for (auto const& message : server.messages (TciSimServer::Direction::ClientToServer, "modulation"))
      if (message.args.size () >= 2) ++writes;
    return writes;
  }
  void selectMode (QString const& mode)
  {
    appliedMode = mode;
    server.send_text (QString {"modulation:0,%1"}.arg (mode));
    server.flush ();
  }
  void release ()
  {
    auto const message = withheld;
    auto const args = message.mid (message.indexOf (':') + 1).split (',');
    (args.at (1) == "0" ? appliedRx : appliedTx) = args.at (2).toULongLong ();
    withheld.clear ();
    withheldTarget = 0;
    server.send_text (message);
    server.flush ();
  }
};

class TestConfigurationRadio final : public QObject
{
  Q_OBJECT

  using RadioValidationError = Configuration::impl::RadioValidationError;

  QTemporaryDir directory_;
  QNetworkAccessManager network_;
  std::unique_ptr<QSettings> settings_;
  std::unique_ptr<Configuration> configuration_;
  QString serial_rig_;
  QString network_rig_;
  std::unique_ptr<FrequencySession> session_;

  Configuration::impl& dialog () { return *configuration_->m_; }

  // voce 660: RS-44, discesa in USB e salita in LSB, su due bande insieme
  static Configuration::SatelliteRig rs44 ()
  {
    Configuration::SatelliteRig rig;
    rig.active = rig.split = rig.duplex = true;
    rig.rx = Transceiver::DIG_U;
    rig.tx = Transceiver::DIG_L;
    return rig;
  }
  Ui::configuration_dialog& ui () { return *dialog ().ui_; }

  // apre il CAT sul simulatore TCI senza aspettare che risponda
  bool startFrequencySession ()
  {
    auto& session = *session_;
    ui ().rig_combo_box->setCurrentText ("TCI-client1");
    ui ().CAT_port_combo_box->setEditText (QString {"127.0.0.1:%1"}.arg (session.server.port ()));
    ui ().PTT_CAT_radio_button->setChecked (true);
    ui ().split_rig_radio_button->setChecked (true);
    ui ().tci_audio_check_box->setChecked (false);
    ui ().CAT_poll_interval_spin_box->setValue (0);
    dialog ().rig_params_ = dialog ().gather_rig_data ();
    dialog ().rig_is_dummy_ = false;
    return dialog ().open_rig ();
  }

  bool openFrequencySession ()
  {
    if (!startFrequencySession ()) return false;
    auto& session = *session_;
    session.frequency.setConnectionGeneration (configuration_->frequency_generation ());
    return session.server.wait_for ([&] { return session.previous.online || !session.failures.isEmpty (); }, 7000)
      && session.previous.online && session.failures.isEmpty ();
  }

  bool openPttTestWithLatchedYield ()
  {
    dialog ().data_mode_ = Configuration::data_mode_data;
    ui ().mode_data_radio_button->setChecked (true);
    dialog ().show ();
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    s.appliedMode = "cw";
    dialog ().radio_mode_policy_.configure (Transceiver::DIG_U);
    dialog ().radio_mode_policy_.prepare (dialog ().transceiver_command_number_);
    dialog ().handle_mode_status ({Transceiver::CW, Transceiver::ModeStatusKind::Observed},
      dialog ().transceiver_command_number_);
    if (!s.server.listen () || !openFrequencySession ()) return false;
    dialog ().have_rig_ = true;
    dialog ().rig_changed_ = false;
    return configuration_->radio_mode_yielded () && !configuration_->radio_mode_ready ()
      && s.observedMode == Transceiver::CW;
  }

  bool stageYieldedRadioWithoutTransport ()
  {
    auto& d = dialog ();
    d.data_mode_ = Configuration::data_mode_data;
    ui ().mode_data_radio_button->setChecked (true);
    d.show ();
    d.rig_params_ = d.saved_rig_params_ = d.gather_rig_data ();
    d.rig_active_ = d.have_rig_ = true;
    d.rig_changed_ = d.rig_is_dummy_ = false;
    Transceiver::TransceiverState observed;
    observed.online (true);
    observed.frequency (14074000);
    observed.mode (Transceiver::CW);
    d.cached_rig_state_ = observed;
    d.send_transceiver (Transceiver::DIG_U);
    d.handle_mode_status ({Transceiver::CW, Transceiver::ModeStatusKind::Observed}, d.transceiver_command_number_);
    d.handle_transceiver_update (observed, d.transceiver_command_number_);
    return configuration_->radio_mode_yielded () && ui ().test_PTT_push_button->isEnabled ();
  }

  bool inspectHistoryDialog (std::function<void (QDialog&)> const& inspect, bool accept = false)
  {
    bool found {false};
    auto& d = dialog ();
    QTimer::singleShot (0, &d, [&] {
        auto nested = qobject_cast<QDialog *> (QApplication::activeModalWidget ());
        if (!nested)
          {
            for (auto candidate : d.findChildren<QDialog *> ())
              if (candidate->isVisible ()) { nested = candidate; break; }
          }
        if (!nested) return;
        found = true;
        inspect (*nested);
        nested->done (accept ? QDialog::Accepted : QDialog::Rejected);
      });
    d.on_history_sources_push_button_clicked (false);
    return found;
  }

  bool writeHistoryFile (QString const& path, QByteArray const& contents)
  {
    QFile file {path};
    return file.open (QIODevice::WriteOnly) && file.write (contents) == contents.size ();
  }

  QByteArray historyFileContents (QString const& path)
  {
    QFile file {path};
    return file.open (QIODevice::ReadOnly) ? file.readAll () : QByteArray {};
  }

  bool createHistorySymlink (QString const& source, QString const& alias, bool directory)
  {
#ifdef Q_OS_WIN
    auto const target = QDir::toNativeSeparators (source).toStdWString ();
    auto const link = QDir::toNativeSeparators (alias).toStdWString ();
    DWORD const flags = directory ? SYMBOLIC_LINK_FLAG_DIRECTORY : 0;
    constexpr DWORD allow_unprivileged_create {0x2};
    return CreateSymbolicLinkW (link.c_str (), target.c_str (), flags | allow_unprivileged_create)
      || CreateSymbolicLinkW (link.c_str (), target.c_str (), flags);
#else
    Q_UNUSED (directory);
    return QFile::link (source, alias);
#endif
  }

  bool prepareHistoryDirectory (QTemporaryDir const& directory)
  {
    dialog ().writeable_data_dir_ = QDir {directory.path ()};
    dialog ().data_dir_ = QDir {directory.path ()};
    return directory.isValid () && writeHistoryFile (directory.filePath ("cty.dat"),
      "United States: 05: 08: NA: 37.0: 95.0: 5.0: K:\n K,W,N;\n"
      "Germany: 14: 28: EU: 51.0: -10.0: -1.0: DL:\n DL;\n");
  }

private slots:
  void initTestCase ()
  {
    register_types ();
    QStandardPaths::setTestModeEnabled (true);
    QCoreApplication::setApplicationName ("test_configuration_radio");
    QVERIFY (directory_.isValid ());
  }

  void init ()
  {
    auto& app = *static_cast<RadioTestApplication *> (qApp);
    app.catThread.store (nullptr);
    app.wrongThread.store (false);
    settings_.reset (new QSettings {directory_.filePath ("settings.ini"), QSettings::IniFormat});
    settings_->clear ();
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    auto& d = dialog ();
    auto& rigs = const_cast<TransceiverFactory::Transceivers&> (d.transceiver_factory_.supported_transceivers ());
    using Caps = TransceiverFactory::Capabilities;
    for (auto it = rigs.cbegin (); it != rigs.cend (); ++it)
      {
        if (it->port_type_ == Caps::serial) serial_rig_ = it.key ();
        if (it->port_type_ == Caps::network) network_rig_ = it.key ();
      }
    QVERIFY (!serial_rig_.isEmpty ());
    QVERIFY (!network_rig_.isEmpty ());
    // OmniRig's Windows COM transport is unavailable here; use its registered capabilities.
    if (!rigs.contains ("OmniRig Rig 1"))
      rigs.insert ("OmniRig Rig 1", Caps {99904, Caps::none, true, false, true, true});
    d.enumerate_rigs ();
    d.rig_params_.rig_name = serial_rig_;
    d.rig_params_.serial_port = "/dev/test-cat";
    d.rig_params_.network_port = "localhost:4532";
    d.rig_params_.ptt_port = "/dev/test-cat";
    d.rig_params_.ptt_type = TransceiverFactory::PTT_method_DTR;
    d.rig_params_.handshake = TransceiverFactory::handshake_none;
    d.initialize_models ();
    // Audio availability is independent of these radio validation cases.
    if (ui ().sound_input_combo_box->currentIndex () < 0)
      ui ().sound_input_combo_box->addItem ("Test input");
    if (ui ().sound_input_channel_combo_box->currentIndex () < 0)
      ui ().sound_input_channel_combo_box->addItem ("Mono");
    if (ui ().sound_output_combo_box->currentIndex () < 0)
      ui ().sound_output_combo_box->addItem ("Test output");
    if (d.dns_lookup_id_ > -1) QHostInfo::abortHostLookup (d.dns_lookup_id_);
    d.dns_lookup_id_ = -1;
  }

  void cleanup ()
  {
    auto& app = *static_cast<RadioTestApplication *> (qApp);
    app.fenceArmed.store (false);
    if (session_)
      {
        configuration_->transceiver_offline ();
        session_->server.wait_for ([&] { return session_->server.client_disconnected (); }, 3000);
      }
    configuration_.reset ();
    session_.reset ();
    settings_.reset ();
  }

  // NBMODES-IC8TEM: the "Use TCI Audio" box must appear for TCI-client1/2
  // (it was hidden after the rename from "TCI Client RX1/2").
  void tciAudioCheckBoxVisibleForTciClients ()
  {
    for (auto const& rig : {QString {"TCI-client1"}, QString {"TCI-client2"}})
      {
        ui ().rig_combo_box->setCurrentText (rig);
        QCOMPARE (ui ().rig_combo_box->currentText (), rig);
        QVERIFY2 (dialog ().is_tci_, qPrintable (rig));
        QVERIFY2 (!ui ().tci_audio_check_box->isHidden (), qPrintable (rig));
        QVERIFY2 (!ui ().tci_tx_audio_check_box->isHidden (), qPrintable (rig));
      }
    ui ().rig_combo_box->setCurrentIndex (0);
    QVERIFY (!dialog ().is_tci_);
    QVERIFY (ui ().tci_audio_check_box->isHidden ());
    QVERIFY (ui ().tci_tx_audio_check_box->isHidden ());
  }

  // IC8TEM-Claude (22/12, voce 619): i passi della riconfigurazione guidata aprono la loro scheda. «Avanzate» apriva Notifiche
  void guidedStepsOpenTheirPage ()
  {
    auto const& u = ui ();
    auto * tabs = u.configuration_tabs;
    QList<QWidget *> const pages {u.general_tab, u.audio_tab, u.radio_tab, u.frequencies_tab, u.advanced_tab};
    QList<int> const steps {0, 2, 1, 5, configuration_->advanced_tab_index ()};
    for (int i = 0; i < steps.size (); ++i)
      {
        configuration_->select_tab (steps[i]);
        QCOMPARE (tabs->currentWidget (), pages[i]);
      }
    configuration_->select_tab (0);
    QFile f {QStringLiteral (NBM_SOURCE_DIR "/widgets/mainwindow_nbmlayout.cpp")};
    QVERIFY (f.open (QIODevice::ReadOnly | QIODevice::Text));
    auto const code = QString::fromUtf8 (f.readAll ());
    for (auto const * step : {"{0, tr (\"Callsign and locator\")", "{2, tr (\"Sound cards\")", "{1, tr (\"Radio and CAT\")",
                              "{5, tr (\"Bands and frequencies\")", "{m_config.advanced_tab_index (), tr (\"Advanced (optional)\")"})
      QVERIFY2 (code.contains (QString::fromLatin1 (step)), step);
  }

  // IC8TEM-Claude (22/12, voce 597, IC8TEM: «avvisi sonori mai»): la linguetta «Avvisi sonori» non c'e' piu', perche'
  // prometteva suoni che NBMODES non fa. Le scelte salvate da chi l'aveva usata restano nel file come sono, ma
  // l'interruttore generale non vale piu': contava un periodo nuovo a ogni riga e nessuno potrebbe piu' spegnerlo.
  void alertSoundsPageIsGoneAndItsKeysStay ()
  {
    auto * tabs = ui ().configuration_tabs;
    QVERIFY (tabs->count () > 5);
    QCOMPARE (tabs->indexOf (ui ().alerts_tab), -1);
    QVERIFY (ui ().alerts_tab->isHidden ());
    for (int i = 0; i < tabs->count (); ++i)
      QVERIFY2 (!tabs->tabText (i).contains ("alert", Qt::CaseInsensitive), qPrintable (tabs->tabText (i)));

    // le caselle nascoste continuano a leggere e a scrivere le 16 chiavi: un OK nelle Impostazioni non ne cambia nessuna
    auto& d = dialog ();
    QStringList const keys {"CQ", "MyCall", "DXCC", "DXCCOB", "Grid", "GridOB", "Continent", "ContinentOB", "CQZ", "CQZOB",
                            "ITUZ", "ITUZOB", "DXcall", "Wanted", "QSYmessage", "Enabled"};
    auto const saved = [] (QString const& key) {return "Configuration/alert_" + key;};
    for (int const odd : {0, 1})   // ogni chiave una volta accesa e una volta spenta
      {
        for (int i = 0; i < keys.size (); ++i) settings_->setValue (saved (keys[i]), i % 2 == odd);
        d.read_settings ();
        d.initialize_models ();
        QCOMPARE (ui ().pbAlerts->isChecked (), odd == 1);
        QVERIFY (!configuration_->alert_Enabled ());   // anche per chi li aveva accesi in una versione di prima
        for (auto const& key : keys) settings_->remove (saved (key));   // le deve riscrivere l'OK
        for (QComboBox * audio : std::initializer_list<QComboBox *> {
                 ui ().sound_input_combo_box, ui ().sound_input_channel_combo_box, ui ().sound_output_combo_box})
          if (audio->currentIndex () < 0) audio->addItem ("Test");
        ui ().rig_combo_box->setCurrentText ("None");
        d.rig_params_ = d.gather_rig_data ();
        d.setResult (QDialog::Rejected);
        d.accept ();                          // e' l'OK a scriverle, non la prova
        QCOMPARE (d.result (), int (QDialog::Accepted));
        for (int i = 0; i < keys.size (); ++i)
          {
            QVERIFY2 (settings_->contains (saved (keys[i])), qPrintable (keys[i]));
            QVERIFY2 (settings_->value (saved (keys[i])).toBool () == (i % 2 == odd), qPrintable (keys[i]));
          }
        QCOMPARE (tabs->indexOf (ui ().alerts_tab), -1);
      }
  }

  // IC8TEM-Claude (11/12, voce 41): elenco radio unico. Le configurazioni salvate con un nome che
  // c'e' gia' si leggono uguali (e si riscrivono uguali); i nomi di JTDX, di un Hamlib vecchio e di MSHV
  // vanno sulla voce giusta; i driver nativi ci sono una volta sola e non hanno lo stesso nome di Hamlib.
  void savedRigNamesReadUnchangedAndAliasesResolve_data ()
  {
    QTest::addColumn<QString> ("saved");
    QTest::addColumn<QString> ("expected");
    QTest::newRow ("hamlib") << "Icom IC-7300" << "Icom IC-7300";
    QTest::newRow ("hamlib-kenwood") << "Kenwood TS-590SG" << "Kenwood TS-590SG";
    QTest::newRow ("none") << "None" << "None";
    QTest::newRow ("icom-lan") << "Icom LAN" << "Icom LAN";
    QTest::newRow ("tci") << "TCI-client2" << "TCI-client2";
    QTest::newRow ("tci-vecchio") << "TCI Client RX1" << "TCI-client1";
    QTest::newRow ("commander") << "DX Lab Suite Commander" << "DX Lab Suite Commander";
    QTest::newRow ("hrd") << "Ham Radio Deluxe" << "Ham Radio Deluxe";
    QTest::newRow ("native") << "Yaesu NEWCAT (native)" << "Yaesu NEWCAT (native)";
    QTest::newRow ("jtdx-flex") << "Flex-radio 6xxx" << "FlexRadio 6xxx";
    QTest::newRow ("jtdx-q900") << "Guohe Q900" << "Guohe Q900";     // driver diverso: nessun alias
    QTest::newRow ("jtdx-thetis") << "Thetis " << "TAPR Thetis";
    QTest::newRow ("jtdx-1000mp") << "Yaesu MARK-V FT-1000MP" << "Yaesu FT-1000MP MARK-V";
    QTest::newRow ("simile-non-all-avvio") << "Yaesu FT-DX10" << "Yaesu FT-DX10";   // approssimato solo all'importazione
    QTest::newRow ("sconosciuta") << "Radio inventata 9000" << "Radio inventata 9000";
  }

  void savedRigNamesReadUnchangedAndAliasesResolve ()
  {
    QFETCH (QString, saved);
    QFETCH (QString, expected);
    auto& d = dialog ();
    settings_->setValue ("Configuration/Rig", saved);
    d.read_settings ();
    QCOMPARE (d.rig_params_.rig_name, expected);
    d.enumerate_rigs ();
    if (d.transceiver_factory_.supported_transceivers ().contains (expected))
      QCOMPARE (ui ().rig_combo_box->currentText (), expected);
    d.write_settings ();
    QCOMPARE (settings_->value ("Configuration/Rig").toString (), expected);
  }

  void unifiedRigListHasNoDuplicatesAndShowsEngines ()
  {
    auto& d = dialog ();
    auto const& rigs = d.transceiver_factory_.supported_transceivers ();
    QSet<QString> seen;
    QSet<QString> squeezed;
    for (int i = 0; i < ui ().rig_combo_box->count (); ++i)
      {
        auto const text = ui ().rig_combo_box->itemText (i);
        QVERIFY2 (!seen.contains (text), qPrintable (text));
        seen.insert (text);
        QVERIFY2 (rigs.contains (text), qPrintable (text));
        if (text != "None")
          QVERIFY2 (!ui ().rig_combo_box->itemData (i, Qt::UserRole + 41).toString ().isEmpty (), qPrintable (text));
        // native: nessun'altra voce con lo stesso nome a meno di spazi e trattini
        QString s;
        for (auto c : text) if (c.isLetterOrNumber ()) s += c.toLower ();
        if (text.endsWith ("(native)")) QVERIFY2 (!squeezed.contains (s), qPrintable (text));
        squeezed.insert (s);
      }
    QCOMPARE (seen.size (), rigs.size ());
    // foto della tendina aperta (prova a vista): NBM_GRAB_RIGS=<file.png>
    auto const grab = qEnvironmentVariable ("NBM_GRAB_RIGS");
    if (!grab.isEmpty ())
      {
        dialog ().show ();
        ui ().rig_combo_box->setCurrentText ("Icom CI-V (native)");
        ui ().rig_combo_box->showPopup ();
        QTest::qWait (300);
        ui ().rig_combo_box->view ()->window ()->grab ().save (grab);
        ui ().rig_combo_box->hidePopup ();
        dialog ().hide ();
      }
    for (auto const name : {"Icom CI-V (native)", "Kenwood/Elecraft (native)", "Yaesu NEWCAT (native)"})
      {
        QVERIFY2 (rigs.contains (name), name);
        QCOMPARE (d.transceiver_factory_.CAT_port_type (name), TransceiverFactory::Capabilities::serial);
        QVERIFY (d.transceiver_factory_.has_CAT_PTT (name));
      }
    // ogni alias porta a una voce vera dell'elenco di questo Hamlib
    int n {0};
    auto const* a = nbm::rigs::aliases (&n);
    for (int i = 0; i < n; ++i)
      QVERIFY2 (rigs.contains (QString::fromLatin1 (a[i].to)), a[i].to);
  }

  void baudRatePresetsRemainCanonicalAcrossTranslations ()
  {
    class Translator final : public QTranslator
    {
    public:
      bool isEmpty () const override { return false; }
      QString translate (char const * context, char const * source,
                         char const * = nullptr, int = -1) const override
      {
        bool numeric {false};
        QString::fromLatin1 (source).toInt (&numeric);
        return QByteArray {context} == "configuration_dialog" && numeric
          ? QStringLiteral ("Translated baud rate") : QString {};
      }
      ~Translator () override { QCoreApplication::removeTranslator (this); }
    } translator;
    QVERIFY (QCoreApplication::installTranslator (&translator));
    QCOMPARE (QCoreApplication::translate ("configuration_dialog", "1200"),
              QStringLiteral ("Translated baud rate"));
    ui ().retranslateUi (&dialog ());

    int const rates[] {1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200};
    auto * const combo = ui ().CAT_serial_baud_combo_box;
    QCOMPARE (combo->count (), int (sizeof rates / sizeof rates[0]));
    for (int row = 0; row < combo->count (); ++row)
      {
        QCOMPARE (combo->itemText (row), QString::number (rates[row]));
        combo->setCurrentIndex ((row + 1) % combo->count ());
        dialog ().rig_params_.baud = rates[row];
        dialog ().initialize_models ();
        QCOMPARE (combo->currentIndex (), row);
        QCOMPARE (dialog ().gather_rig_data ().baud, rates[row]);

        auto const changed = (row + 1) % combo->count ();
        combo->setCurrentIndex (changed);
        QCOMPARE (dialog ().gather_rig_data ().baud, rates[changed]);
      }
  }

  void threadedFrequencyApplicationAcrossPttTail ()
  {
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    s.appliedRx = s.appliedTx = FrequencySession::nominal;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    s.frequency.setDesiredCorrection (125, -125);
    QVERIFY (s.frequency.requestNominal (FrequencySession::nominal, s.dispatch));
    QVERIFY (s.server.wait_for ([&] { return !s.frequency.snapshot ().pendingRx; }, 3000));
    QVERIFY (s.apply (RigFrequency::Path::Tx));
    QVERIFY (s.server.wait_for ([&] { return !s.frequency.snapshot ().pendingTx; }, 3000));
    configuration_->transceiver_ptt (true);
    QVERIFY (s.server.wait_for ([&] { return s.activity.rigPtt; }, 3000));
    s.activity.stopDelayActive = true;
    s.frequency.setDesiredCorrection (175, -175);
    QVERIFY (!s.apply (RigFrequency::Path::Rx));
    configuration_->transceiver_ptt (false);
    QVERIFY (s.server.wait_for ([&] { return !s.activity.rigPtt; }, 3000));
    QVERIFY (!s.apply (RigFrequency::Path::Rx));
    QCOMPARE (s.frequency.correctedRx (), FrequencySession::nominal + 125);
    s.activity.stopDelayActive = false;
    s.withheldTarget = FrequencySession::nominal + 175;
    QVERIFY (s.apply (RigFrequency::Path::Rx));
    QVERIFY (s.server.wait_for ([&] { return !s.withheld.isEmpty (); }, 1000));
    s.frequency.setDesiredCorrection (200, -200);
    QVERIFY (!s.apply (RigFrequency::Path::Rx));
    QCOMPARE (s.frequency.correctedRx (), FrequencySession::nominal + 125);
    s.release ();
    QVERIFY (s.server.wait_for ([&] { return !s.frequency.snapshot ().pendingRx; }, 3000));
    QVERIFY (s.apply (RigFrequency::Path::Rx));
    QVERIFY (s.apply (RigFrequency::Path::Tx));
    QVERIFY (s.server.wait_for ([&] {
      return !s.frequency.snapshot ().pendingRx && !s.frequency.snapshot ().pendingTx;
    }, 3000));
    QCOMPARE (s.appliedRx, FrequencySession::nominal + 200);
    QCOMPARE (s.appliedTx, FrequencySession::nominal - 200);
    QCOMPARE (s.frequency.correctedRx (), s.appliedRx);
    QCOMPARE (s.frequency.correctedTx (), s.appliedTx);
    QCOMPARE (s.frequency.snapshot ().establishedRxBasis, RigFrequency::Basis::Readback);
    QCOMPARE (s.frequency.snapshot ().establishedTxBasis, RigFrequency::Basis::Readback);
    QCOMPARE (s.frequency.rx (), FrequencySession::nominal);
    QCOMPARE (s.frequency.tx (), FrequencySession::nominal);
    QCOMPARE (s.frequency.remembered (), FrequencySession::nominal);
    QVERIFY (s.failures.isEmpty ());
    QVERIFY (!s.wrongThread);
    auto& app = *static_cast<RadioTestApplication *> (qApp);
    QCOMPARE (app.catThread.load (), dialog ().transceiver_thread_);
    QVERIFY (app.catThread.load () != QThread::currentThread ());
    QVERIFY (!app.wrongThread.load ());
  }

  // Voce 92 (QO-100): transverter 13 cm con FI 432 MHz, offset -1968 MHz, split emulato e radio
  // che rilegge 432,041. 2400,040 mostrati devono arrivare alla radio come 432,040 (mai 4367,040)
  // e la rilettura della radio deve tornare 2400,040.
  // voce 810 (IK0NHT): la radio si sposta da sola con lo split acceso. Come nel programma, chi riceve la lettura manda subito la
  // frequenza di TX: il paracadute deve accorgersene lo stesso, e non scattare per i cambi chiesti
  void radioGuardSeesAMoveWithSplit_data ()
  {
    QTest::addColumn<bool> ("emulated");
    QTest::newRow ("Rig") << false;
    QTest::newRow ("Fake It") << true;
  }
  void radioGuardSeesAMoveWithSplit ()
  {
    QFETCH (bool, emulated);
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    s.appliedRx = s.appliedTx = 14074000;
    QVERIFY (s.server.listen ());
    nbm::RadioGuard guard;
    QVector<nbm::RadioGuard::Event> events;
    QElapsedTimer clock;
    clock.start ();
    QObject here;
    connect (configuration_.get (), &Configuration::transceiver_commanded, &here, [&] (qint64 hz, bool tx, qint64 rx) {
        if (tx) guard.commandedTx (1000 + clock.elapsed (), hz, rx);
        else guard.commanded (1000 + clock.elapsed (), hz);
      });
    int reads = 0;
    connect (configuration_.get (), &Configuration::transceiver_read, &here, [&] (qint64 hz, bool ptt) {
        ++reads;
        if (auto const e = guard.reading (1000 + clock.elapsed (), hz, ptt)) events << e;
      });
    Radio::Frequency seen = 0;
    connect (configuration_.get (), &Configuration::frequency_observation, &here, [&] (RigFrequency::Evidence const& e) {
        if (e.path != RigFrequency::Path::Rx || e.value == seen) return;
        seen = e.value;
        s.frequency.requestTx (e.value + 1000, s.dispatch);
      });
    ui ().rig_combo_box->setCurrentText ("TCI-client1");
    ui ().CAT_port_combo_box->setEditText (QString {"127.0.0.1:%1"}.arg (s.server.port ()));
    ui ().PTT_CAT_radio_button->setChecked (true);
    (emulated ? ui ().split_emulate_radio_button : ui ().split_rig_radio_button)->setChecked (true);
    ui ().tci_audio_check_box->setChecked (false);
    ui ().CAT_poll_interval_spin_box->setValue (0);
    dialog ().rig_params_ = dialog ().gather_rig_data ();
    dialog ().rig_is_dummy_ = false;
    QVERIFY (dialog ().open_rig ());
    s.frequency.setConnectionGeneration (configuration_->frequency_generation ());
    QVERIFY (s.server.wait_for ([&] { return s.previous.online || !s.failures.isEmpty (); }, 7000));
    for (Radio::Frequency f : {7074000, 3573000})
      {
        guard.sdrAsked (1000 + clock.elapsed (), qint64 (f) - 30000);
        QVERIFY (s.frequency.requestNominal (f, s.dispatch));
        QVERIFY (s.server.wait_for ([&] { return !s.frequency.snapshot ().pendingRx && s.appliedRx == f; }, 3000));
      }
    QVERIFY (events.isEmpty ());
    s.appliedRx = 3543000;   // la DLL sposta la radio
    s.server.send_text ("vfo:0,0,3543000");
    s.server.flush ();
    QVERIFY2 (s.server.wait_for ([&] { return !events.isEmpty (); }, 3000), qPrintable (QString {"letture %1"}.arg (reads)));
    QCOMPARE (int (events.first ().kind), int (nbm::RadioGuard::Kind::SdrMoved));
    QCOMPARE (events.first ().from, qint64 (3573000));
    QCOMPARE (events.first ().to, qint64 (3543000));
  }

  void qo100TransverterOffsetWithEmulatedSplit ()
  {
    dialog ().stations_.station_list ({{"13cm", -1968000000, {}}});
    QCOMPARE (dialog ().stations_.offset (2400040000), Radio::FrequencyDelta {-1968000000});
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    s.appliedRx = s.appliedTx = 432041000;
    QVERIFY (s.server.listen ());
    ui ().rig_combo_box->setCurrentText ("TCI-client1");
    ui ().CAT_port_combo_box->setEditText (QString {"127.0.0.1:%1"}.arg (s.server.port ()));
    ui ().PTT_CAT_radio_button->setChecked (true);
    ui ().split_emulate_radio_button->setChecked (true);
    ui ().tci_audio_check_box->setChecked (false);
    ui ().CAT_poll_interval_spin_box->setValue (0);
    dialog ().rig_params_ = dialog ().gather_rig_data ();
    QCOMPARE (dialog ().rig_params_.split_mode, TransceiverFactory::split_mode_emulate);
    dialog ().rig_is_dummy_ = false;
    QVERIFY (dialog ().open_rig ());
    s.frequency.setConnectionGeneration (configuration_->frequency_generation ());
    QVERIFY (s.server.wait_for ([&] { return s.previous.online || !s.failures.isEmpty (); }, 7000));
    QVERIFY (s.failures.isEmpty ());
    QVERIFY (s.frequency.requestNominal (2400040000, s.dispatch));
    QVERIFY (s.server.wait_for ([&] { return !s.frequency.snapshot ().pendingRx; }, 3000));
    QCOMPARE (s.appliedRx, Radio::Frequency {432040000});
    QVERIFY (s.results.size () > 0);
    QCOMPARE (s.results.last ().request.target, Radio::Frequency {2400040000});
    QCOMPARE (s.results.last ().outcome, RigFrequency::Outcome::Established);
    QCOMPARE (s.frequency.rx (), Radio::Frequency {2400040000});
    QCOMPARE (dialog ().cached_rig_state_.frequency (), Radio::Frequency {432040000});
    QVERIFY (s.failures.isEmpty ());
  }

  void reconnectDiscardsPendingFrequencyApplication_data ()
  {
    QTest::addColumn<bool> ("tx");
    QTest::addColumn<bool> ("testCat");
    QTest::addColumn<bool> ("queuedResult");
    QTest::newRow ("offline-rx-queued") << false << false << true;
    QTest::newRow ("test-cat-rx-queued") << false << true << true;
    QTest::newRow ("test-cat-tx-queued") << true << true << true;
    QTest::newRow ("test-cat-rx-awaiting-readback") << false << true << false;
    QTest::newRow ("test-cat-tx-awaiting-readback") << true << true << false;
  }

  void reconnectDiscardsPendingFrequencyApplication ()
  {
    QFETCH (bool, tx);
    QFETCH (bool, testCat);
    QFETCH (bool, queuedResult);
    auto const path = tx ? RigFrequency::Path::Tx : RigFrequency::Path::Rx;
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    s.appliedRx = s.appliedTx = FrequencySession::nominal;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    s.frequency.setDesiredCorrection (125, -125);
    QVERIFY (s.frequency.requestNominal (FrequencySession::nominal, s.dispatch));
    QVERIFY (s.server.wait_for ([&] { return !s.frequency.snapshot ().pendingRx; }, 3000));
    QVERIFY (s.apply (RigFrequency::Path::Tx));
    QVERIFY (s.server.wait_for ([&] { return !s.frequency.snapshot ().pendingTx; }, 3000));
    s.frequency.setDesiredCorrection (175, -175);
    s.withheldTarget = tx ? FrequencySession::nominal - 175 : FrequencySession::nominal + 175;
    QVERIFY (s.apply (path));
    QVERIFY (s.server.wait_for ([&] { return !s.withheld.isEmpty (); }, 3000));
    auto& app = *static_cast<RadioTestApplication *> (qApp);
    while (app.completedCall.tryAcquire ()) {}
    if (queuedResult)
      {
        app.fenceArmed.store (true);
        s.release ();
        // Keep the GUI queue stopped until CAT has emitted its result into that queue.
        QVERIFY (app.completedCall.tryAcquire (1, 3000));
      }
    QVERIFY (tx ? s.frequency.snapshot ().pendingTx : s.frequency.snapshot ().pendingRx);
    auto const oldGeneration = configuration_->frequency_generation ();
    auto const resultsBeforeClose = s.results.size ();
    if (testCat)
      {
        // The simulator accepts one client, so retire the old socket before reconnecting.
        connect (configuration_.get (), &Configuration::transceiver_closing,
                 &s.server, &TciSimServer::abort_client);
        s.previous = {};
        dialog ().on_test_CAT_push_button_clicked ();
        QVERIFY (s.server.wait_for ([&] { return s.previous.online || !s.failures.isEmpty (); }, 7000));
        QVERIFY (s.previous.online);
        // IC8TEM-Claude (22/12, voce 556): radio in linea = misura chiusa e avanzamento fermo
        nbm::cat::OpenTiming::Step step;
        qint64 elapsed;
        QVERIFY (s.server.wait_for ([&] { return !nbm::cat::openTiming ().progress (&step, &elapsed); }, 7000));
        QVERIFY (!dialog ().cat_open_timer_->isActive ());
        QVERIFY (dialog ().cat_open_label_.contains (QStringLiteral ("TCI")));
      }
    else
      {
        configuration_->transceiver_offline ();
        QVERIFY (s.server.wait_for ([&] { return s.server.client_disconnected (); }, 3000));
        s.previous = {};
        QVERIFY (openFrequencySession ());
      }
    QCOMPARE (s.results.size (), resultsBeforeClose);
    s.withheld.clear ();
    s.withheldTarget = 0;
    QVERIFY (configuration_->frequency_generation () > oldGeneration);
    QVERIFY (s.frequency.recoveryRequired ());
    QVERIFY (!s.apply (RigFrequency::Path::Rx));
    QVERIFY (!s.apply (RigFrequency::Path::Tx));
    QVERIFY (!s.frequency.snapshot ().pendingRx);
    QVERIFY (!s.frequency.snapshot ().pendingTx);
    QCOMPARE (s.frequency.rx (), FrequencySession::nominal);
    QCOMPARE (s.frequency.remembered (), FrequencySession::nominal);
    for (auto const& message : s.server.messages (TciSimServer::Direction::ClientToServer, "vfo"))
      QVERIFY (message.connection_generation != s.server.connection_generation () || message.args.size () != 3);
    s.frequency.retry (configuration_->frequency_generation ());
    QVERIFY (s.apply (RigFrequency::Path::Rx));
    QVERIFY (s.server.wait_for ([&] { return !s.frequency.snapshot ().pendingRx; }, 3000));
    QCOMPARE (s.appliedRx, FrequencySession::nominal + 175);
    QCOMPARE (s.frequency.correctedRx (), s.appliedRx);
    QVERIFY (s.apply (RigFrequency::Path::Tx));
    QVERIFY (s.server.wait_for ([&] { return !s.frequency.snapshot ().pendingTx; }, 3000));
    QCOMPARE (s.appliedTx, FrequencySession::nominal - 175);
    QCOMPARE (s.frequency.correctedTx (), s.appliedTx);
    QVERIFY (!s.frequency.recoveryRequired ());
    QVERIFY (s.failures.isEmpty ());
    QVERIFY (!s.wrongThread);
  }

  // IC8TEM-Claude (22/12, voce 579, registro di IK0NHT: 169 spot su 3,573 MHz con la radio mai collegata): niente spot
  // finche' la radio non ha dato una frequenza, anche se il tentativo e' in corso e sono gia' partiti dei comandi
  void spotsWaitForAFrequencyFromTheRadio ()
  {
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    s.appliedRx = s.appliedTx = FrequencySession::nominal;
    QVERIFY (s.server.listen ());
    dialog ().spot_to_psk_reporter_ = true;
    QVERIFY (!configuration_->spot_to_psk_reporter ());
    ui ().rig_combo_box->setCurrentText ("TCI-client1");
    ui ().CAT_port_combo_box->setEditText (QString {"127.0.0.1:%1"}.arg (s.server.port ()));
    ui ().PTT_CAT_radio_button->setChecked (true);
    ui ().split_rig_radio_button->setChecked (true);
    ui ().tci_audio_check_box->setChecked (false);
    ui ().CAT_poll_interval_spin_box->setValue (0);
    dialog ().rig_params_ = dialog ().gather_rig_data ();
    dialog ().rig_is_dummy_ = false;
    QVERIFY (dialog ().open_rig ());
    // il tentativo e' partito, la risposta non puo' essere ancora arrivata alla finestra
    QVERIFY (configuration_->is_transceiver_online ());
    QVERIFY (configuration_->psk_reporter_open ());
    QVERIFY (!configuration_->rig_frequency_known ());
    QVERIFY (!configuration_->spot_to_psk_reporter ());
    // un comando mette «in linea» lo stato in cache, ma la radio non ha risposto
    dialog ().transceiver_mode (Transceiver::USB);
    QVERIFY (dialog ().cached_rig_state_.online ());
    QVERIFY (!configuration_->spot_to_psk_reporter ());

    QVERIFY (s.server.wait_for ([&] { return configuration_->spot_to_psk_reporter () || !s.failures.isEmpty (); }, 7000));
    QVERIFY (s.failures.isEmpty ());
    QVERIFY (configuration_->rig_frequency_known ());
    dialog ().spot_to_psk_reporter_ = false;
    QVERIFY (!configuration_->spot_to_psk_reporter ());
    dialog ().spot_to_psk_reporter_ = true;

    configuration_->transceiver_offline ();
    QVERIFY (!configuration_->rig_frequency_known ());
    QVERIFY (!configuration_->spot_to_psk_reporter ());
    QVERIFY (s.server.wait_for ([&] { return s.server.client_disconnected (); }, 3000));
  }

  // rigctld con la radio spenta risponde 0 Hz (IK0NHT, 14/12); con «None» la frequenza e' quella dell'operatore
  void zeroHertzIsNotAnAnswerAndNoneNeedsNone ()
  {
    auto& d = dialog ();
    nbm::cat::openTiming ().finish (false);   // e' una sola per tutto il programma: chiusa se una prova l'ha lasciata aperta
    d.spot_to_psk_reporter_ = true;
    d.rig_is_dummy_ = false;
    d.rig_active_ = true;
    Transceiver::TransceiverState state;
    state.online (true);
    state.frequency (0);
    d.handle_transceiver_update (state, d.transceiver_command_number_);
    QVERIFY (!configuration_->spot_to_psk_reporter ());
    state.frequency (7074000);
    d.handle_transceiver_update (state, d.transceiver_command_number_);
    QVERIFY (configuration_->spot_to_psk_reporter ());
    d.mark_rig_offline ();
    QVERIFY (!configuration_->spot_to_psk_reporter ());
    d.rig_is_dummy_ = true;
    QVERIFY (configuration_->spot_to_psk_reporter ());
    d.rig_active_ = false;
    QVERIFY (!configuration_->spot_to_psk_reporter ());
  }

  // IC8TEM-Claude (22/12, voce 556): il testo del Test CAT sparisce cambiando radio, i messaggi degli altri no
  void testCatTextGoesAwayWithTheOldChoice ()
  {
    auto * label = ui ().test_PTT_status_label;
    dialog ().cat_open_show ("Test CAT");
    QVERIFY (!label->isHidden ());
    dialog ().cat_open_hide ();
    QVERIFY (label->isHidden ());
    dialog ().cat_open_show ("Test CAT");
    dialog ().set_rig_invariants ();
    QVERIFY (label->isHidden ());
    dialog ().cat_open_show ("Test CAT");
    label->setText ("PTT");
    dialog ().cat_open_hide ();
    QVERIFY (!label->isHidden ());
    QCOMPARE (label->text (), QString {"PTT"});
  }

  // in solo ascolto (voce 491) la misura si chiude senza testi e senza dire nel registro che la radio e' collegata
  void listenOnlyOpeningIsNotLoggedAsConnected ()
  {
    dialog ().rig_opened_listen_only_ = true;
    nbm::cat::openTiming ().begin ();
    dialog ().cat_open_timer_->start ();
    dialog ().cat_open_finished (false);
    nbm::cat::OpenTiming::Report report;
    report.valid = true;
    report.total = 1234;
    report.last = nbm::cat::OpenTiming::Step::Port;
    dialog ().cat_open_label_ = "CAT: \"IC-7300\" su COM5 a 19200";
    QVERIFY (dialog ().cat_open_line (report, true, true).isEmpty ());
    dialog ().rig_opened_listen_only_ = false;
    QCOMPARE (dialog ().cat_open_line (report, true, true),
              QString {"CAT: \"IC-7300\" su COM5 a 19200 (Test CAT) collegata in 1234 ms: "});
    QCOMPARE (dialog ().cat_open_line (report, false, false),
              QString {"CAT: \"IC-7300\" su COM5 a 19200 non collegata dopo 1234 ms, ferma in: porta e primo contatto; "});
    nbm::cat::OpenTiming::Step step;
    qint64 elapsed;
    QVERIFY (!nbm::cat::openTiming ().progress (&step, &elapsed));
    QVERIFY (!dialog ().cat_open_timer_->isActive ());
    QVERIFY (ui ().test_PTT_status_label->isHidden ());
  }

  void reconnectAfterInterruptedFrequencyPreservesExternalMode_data ()
  {
    QTest::addColumn<bool> ("tx");
    QTest::addColumn<bool> ("queuedCompletion");
    QTest::addColumn<QString> ("externalMode");
    QTest::newRow ("RX-QSY-pending-CW") << false << false << QString {"cw"};
    QTest::newRow ("RX-QSY-queued-USB") << false << true << QString {"usb"};
    QTest::newRow ("TX-correction-pending-CW") << true << false << QString {"cw"};
    QTest::newRow ("TX-correction-queued-USB") << true << true << QString {"usb"};
  }

  void reconnectAfterInterruptedFrequencyPreservesExternalMode ()
  {
    QFETCH (bool, tx);
    QFETCH (bool, queuedCompletion);
    QFETCH (QString, externalMode);
    dialog ().data_mode_ = Configuration::data_mode_data;
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    s.appliedRx = s.appliedTx = FrequencySession::nominal;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    QVERIFY (configuration_->prepare_radio_mode ());
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_ready (); }, 3000));
    s.frequency.setDesiredCorrection (125, -125);
    QVERIFY (s.frequency.requestNominal (FrequencySession::nominal, s.dispatch));
    QVERIFY (s.server.wait_for ([&] { return !s.frequency.snapshot ().pendingRx; }, 3000));
    QVERIFY (s.apply (RigFrequency::Path::Tx));
    QVERIFY (s.server.wait_for ([&] { return !s.frequency.snapshot ().pendingTx; }, 3000));

    s.frequency.setDesiredCorrection (175, -175);
    s.withheldTarget = tx ? FrequencySession::nominal - 175 : FrequencySession::nominal + 1175;
    if (!tx)
      {
        QVERIFY (s.frequency.requestNominal (FrequencySession::nominal + 1000,
          [&] (RigFrequency::Request const& request) {
            return configuration_->request_frequency (request, RigFrequencyChangePolicy::ChangeKind::NominalQsy);
          }));
      }
    else QVERIFY (s.apply (RigFrequency::Path::Tx));
    QVERIFY (s.server.wait_for ([&] { return !s.withheld.isEmpty (); }, 3000));
    if (queuedCompletion)
      {
        auto& app = *static_cast<RadioTestApplication *> (qApp);
        while (app.completedCall.tryAcquire ()) {}
        app.fenceArmed.store (true);
        s.release ();
        // Leave the completed operation queued on the GUI side until CAT closes.
        QVERIFY (app.completedCall.tryAcquire (1, 3000));
      }
    QVERIFY (tx ? s.frequency.snapshot ().pendingTx : s.frequency.snapshot ().pendingRx);
    auto const oldGeneration = configuration_->frequency_generation ();
    QObject stopping;
    auto const stopConnection = connect (configuration_.get (), &Configuration::radio_mode_control_changed, &stopping,
      [&] (bool yielded, bool) {
        if (!yielded) return;
        configuration_->transceiver_ptt (false);
        configuration_->transceiver_tune (false);
        configuration_->transceiver_audio (false);
        configuration_->transceiver_txvolume (1.0, true);
      });
    QSignalSpy closingCommands {&dialog (), &Configuration::impl::set_transceiver};
    configuration_->transceiver_offline ();
    QVERIFY (closingCommands.isEmpty ());
    disconnect (stopConnection);
    QVERIFY (s.server.wait_for ([&] { return s.server.client_disconnected (); }, 3000));
    QVERIFY (s.frequency.recoveryRequired ());
    auto const resultsAfterClose = s.results.size ();

    FrequencySession::Frequency const externalDial = 7074000;
    s.appliedRx = externalDial;
    s.appliedTx = externalDial + 1000;
    s.appliedMode = externalMode;
    s.withheld.clear ();
    s.withheldTarget = 0;
    s.previous = {};
    auto const modeWritesBeforeReconnect = s.modeWrites ();
    QVector<Transceiver::TransceiverState> commands;
    QObject capture;
    connect (&dialog (), &Configuration::impl::set_transceiver, &capture,
      [&] (Transceiver::TransceiverState const& state, unsigned) { commands.push_back (state); });
    QVERIFY (openFrequencySession ());
    QVERIFY (configuration_->frequency_generation () > oldGeneration);
    QVERIFY (s.server.wait_for ([&] {
      return configuration_->radio_mode_yielded () && s.previous.rx == externalDial;
    }, 8000));   // voce 510: USB con DATA nelle Impostazioni vale solo dopo 3 s senza altre letture
    QCOMPARE (s.results.size (), resultsAfterClose);
    QVERIFY (!configuration_->radio_mode_ready ());
    QVERIFY (s.frequency.recoveryRequired ());
    QVERIFY (!s.apply (RigFrequency::Path::Rx));
    QVERIFY (!s.apply (RigFrequency::Path::Tx));

    QSignalSpy updates {configuration_.get (), &Configuration::transceiver_update};
    configuration_->transceiver_tune (true);
    configuration_->transceiver_ptt (false);
    configuration_->transceiver_tune (false);
    configuration_->transceiver_audio (false);
    configuration_->transceiver_txvolume (1.0, true);
    QVERIFY (s.server.wait_for ([&] { return !updates.isEmpty (); }, 3000));
    QCOMPARE (s.modeWrites (), modeWritesBeforeReconnect);
    QCOMPARE (s.appliedMode, externalMode);
    QCOMPARE (s.appliedRx, externalDial);
    for (auto const& message : s.server.messages (TciSimServer::Direction::ClientToServer, "vfo"))
      QVERIFY (message.connection_generation != s.server.connection_generation () || message.args.size () != 3);

    s.activity.stopDelayActive = true;
    QVERIFY (!configuration_->prepare_radio_mode ());
    QCOMPARE (s.modeWrites (), modeWritesBeforeReconnect);
    QVERIFY (configuration_->radio_mode_yielded ());
    s.activity.stopDelayActive = false;
    QVERIFY (configuration_->prepare_radio_mode ());
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_ready (); }, 3000));
    QVERIFY (!configuration_->radio_mode_yielded ());
    QCOMPARE (s.appliedMode, QString {"digu"});
    QCOMPARE (s.appliedRx, externalDial);
    QVERIFY (s.frequency.recoveryRequired ());
    for (auto const& command : commands)
      QVERIFY (!command.ptt () && !command.tune () && !command.tx_audio ());
    QVERIFY (s.failures.isEmpty ());
    QVERIFY (!s.wrongThread);
  }

  // IC8TEM-Claude (29/12, voce 836, IK0NHT): un altro programma mette la radio in LSB. La richiesta di frequenza del cambio
  // di modo viene rifiutata finche' il clic non riprende il modo; poi passa. Se l'operatore torna in CW, niente comandi
  void modeClickTakesTheRadioBackFromLsb ()
  {
    dialog ().data_mode_ = Configuration::data_mode_data;
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    QVERIFY (configuration_->prepare_radio_mode ());
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_ready () && s.appliedMode == "digu"; }, 4000));
    s.selectMode ("lsb");
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_yielded (); }, 4000));
    QCOMPARE (configuration_->radio_mode_observed (), Transceiver::LSB);
    QVERIFY (!s.frequency.requestNominal (7074000, s.dispatch));
    QCOMPARE (s.appliedMode, QString {"lsb"});
    QVERIFY (configuration_->prepare_radio_mode ());
    QVERIFY (s.frequency.requestNominal (7074000, s.dispatch));   // subito dopo, come nel clic: senza aspettare la conferma del modo
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_ready () && s.appliedMode == "digu"; }, 4000));
    QVERIFY (s.server.wait_for ([&] { return s.appliedRx == 7074000; }, 4000));
    s.selectMode ("cw");
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_yielded (); }, 4000));
    auto const writes = s.modeWrites ();
    QVERIFY (!s.server.wait_for ([&] { return s.modeWrites () != writes; }, 2000));
    QCOMPARE (s.appliedMode, QString {"cw"});
    QVERIFY (s.failures.isEmpty ());
  }

  // IC8TEM-Claude (22/12, voce 515, IW2DNI): guasto mentre NBMODES metteva la radio in DIGU, radio rimasta in LSB: alla
  // riapertura il modo si richiede da solo (con transceiver_offline, chiusura voluta, resta quello trovato: prova sopra)
  void modeIsAskedAgainAfterAFailureDuringPreparation ()
  {
    dialog ().data_mode_ = Configuration::data_mode_data;
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    s.appliedMode = "lsb";
    s.holdMode = true;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    QVERIFY (configuration_->prepare_radio_mode ());
    dialog ().handle_transceiver_failure (QStringLiteral ("TCI failed to enable split"));
    QVERIFY (configuration_->radio_mode_yielded ());
    QVERIFY (s.server.wait_for ([&] { return s.server.client_disconnected (); }, 3000));
    s.failures.clear ();
    s.holdMode = false;
    s.appliedMode = "lsb";
    s.previous = {};
    QVERIFY (openFrequencySession ());
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_ready () && s.appliedMode == "digu"; }, 4000));
    QVERIFY (s.failures.isEmpty ());
  }

  // IC8TEM-Claude (22/12, voce 591): PTT e Tune chiesti mentre la radio si sta aprendo restavano in coda: appena rispondeva
  // andava in TX sulla sua frequenza (7,150), con un'altra a video. Ora si rifiutano finche' non ha dato la sua frequenza
  void pttWaitsForTheRadioFrequency ()
  {
    dialog ().data_mode_ = Configuration::data_mode_none;
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    s.appliedRx = s.appliedTx = 7150000;
    QVERIFY (s.server.listen ());
    QVERIFY (startFrequencySession ());
    QVERIFY (configuration_->radio_mode_ready ());        // «Modo: Nessuno»: il modo non ferma la TX
    QVERIFY (configuration_->is_transceiver_online ());   // vero gia' durante il tentativo
    configuration_->transceiver_period (15.);   // come la finestra: il primo comando dopo l'apertura porta il periodo, non il PTT
    configuration_->transceiver_ptt (true);
    auto const txAsked = [&s] {
      for (auto const& message : s.server.messages (TciSimServer::Direction::ClientToServer, "trx"))
        if (message.args.size () >= 2 && message.args.at (1).startsWith ("true")) return true;
      return false;
    };
    s.server.wait_for ([&] { return configuration_->rig_frequency_known () || txAsked (); }, 7000);
    QVERIFY (!s.server.wait_for (txAsked, 1500));
    QVERIFY (configuration_->rig_frequency_known ());
    QVERIFY (!s.activity.rigPtt);
    // la radio ha risposto: da qui la TX parte come sempre
    configuration_->transceiver_ptt (true);
    QVERIFY (s.server.wait_for ([&] { return s.activity.rigPtt; }, 3000));
    configuration_->transceiver_ptt (false);
    QVERIFY (s.server.wait_for ([&] { return !s.activity.rigPtt; }, 3000));
    QVERIFY (s.failures.isEmpty ());
  }

  // voce 591: come sopra per l'accordatore e il Tune via TCI
  void tuneWaitsForTheRadioFrequency ()
  {
    dialog ().data_mode_ = Configuration::data_mode_none;
    session_.reset (new FrequencySession {*configuration_});
    QVERIFY (session_->server.listen ());
    QVERIFY (startFrequencySession ());
    configuration_->transceiver_tune (true);
    QVERIFY (!dialog ().cached_rig_state_.tune ());
    QVERIFY (session_->server.wait_for ([&] { return configuration_->rig_frequency_known (); }, 7000));
    configuration_->transceiver_tune (true);
    QVERIFY (dialog ().cached_rig_state_.tune ());
    configuration_->transceiver_tune (false);
  }

  // voce 592 (revisione): dopo una casella della taratura toccata nelle Impostazioni e poi Annulla la radio deve restare buona,
  // se no la TX (voce 591) resterebbe ferma senza che nessuno la riapra
  void calibrationTouchedThenCancelKeepsTheRadio ()
  {
    dialog ().data_mode_ = Configuration::data_mode_none;
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    QVERIFY (s.server.wait_for ([&] { return configuration_->rig_frequency_known (); }, 3000));
    dialog ().have_rig_ = true;
    dialog ().rig_changed_ = false;
    // voce 661: si trasmette con le Impostazioni aperte e si tocca la taratura: la fine della TX deve arrivare lo stesso alla
    // radio (prima il PTT spento si perdeva e, dopo Annulla, la radio restava in trasmissione)
    configuration_->transceiver_ptt (true);
    QVERIFY (s.server.wait_for ([&] { return s.activity.rigPtt; }, 3000));
    ui ().calibration_intercept_spin_box->setValue (ui ().calibration_intercept_spin_box->value () + 1.);
    QVERIFY (configuration_->is_transceiver_online ());
    QVERIFY (dialog ().rig_restart_required (dialog ().saved_rig_params_, false));   // con OK si riapre con la taratura nuova
    configuration_->transceiver_ptt (false);
    QVERIFY (s.server.wait_for ([&] { return !s.activity.rigPtt; }, 3000));
    dialog ().reject ();
    QVERIFY (!dialog ().rig_restart_required (dialog ().saved_rig_params_, false));
    QVERIFY (configuration_->is_transceiver_online ());
    QVERIFY (!configuration_->rig_awaits_frequency ());
    QVERIFY (!s.server.client_disconnected ());
    configuration_->transceiver_ptt (true);
    QVERIFY (s.server.wait_for ([&] { return s.activity.rigPtt; }, 3000));
    configuration_->transceiver_ptt (false);
    QVERIFY (s.server.wait_for ([&] { return !s.activity.rigPtt; }, 3000));
  }

  // voce 591: chi lavora senza radio («None») trasmette subito, senza aspettare niente; anche quando «None» e' solo provata
  // nelle Impostazioni e quella confermata e' una radio vera
  void noneTransmitsWithoutWaiting_data ()
  {
    QTest::addColumn<bool> ("confirmed");
    QTest::newRow ("confirmed") << true;
    QTest::newRow ("tried") << false;
  }

  void noneTransmitsWithoutWaiting ()
  {
    QFETCH (bool, confirmed);
    dialog ().data_mode_ = Configuration::data_mode_none;
    ui ().rig_combo_box->setCurrentText ("None");
    ui ().PTT_VOX_radio_button->setChecked (true);
    ui ().split_none_radio_button->setChecked (true);
    dialog ().rig_params_ = dialog ().gather_rig_data ();
    dialog ().rig_is_dummy_ = confirmed;
    bool ptt = false;
    auto const link = connect (configuration_.get (), &Configuration::transceiver_update, this,
                               [&ptt] (Transceiver::TransceiverState const& state) { ptt = state.ptt (); });
    QVERIFY (dialog ().open_rig ());
    configuration_->transceiver_ptt (true);
    QTRY_VERIFY_WITH_TIMEOUT (ptt, 5000);
    configuration_->transceiver_ptt (false);
    QTRY_VERIFY_WITH_TIMEOUT (!ptt, 5000);
    disconnect (link);
  }

  // voce 510: una sola lettura sbagliata di USB, corretta da quella dopo: il controllo del modo resta a NBMODES
  void singleUsbReadingIsIgnored ()
  {
    dialog ().data_mode_ = Configuration::data_mode_data;
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    QVERIFY (configuration_->prepare_radio_mode ());
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_ready (); }, 3000));
    auto const writes = s.modeWrites ();
    s.selectMode (QStringLiteral ("usb"));
    QVERIFY (!s.server.wait_for ([&] { return configuration_->radio_mode_yielded (); }, 1000));
    s.selectMode (QStringLiteral ("digu"));
    QVERIFY (!s.server.wait_for ([&] { return configuration_->radio_mode_yielded (); }, 5000));
    QVERIFY (configuration_->radio_mode_ready ());
    QCOMPARE (s.modeWrites (), writes);
  }

  void yieldedModeSurvivesCatRestart_data ()
  {
    QTest::addColumn<QString> ("externalMode");
    QTest::newRow ("CW") << QString {"cw"};
    QTest::newRow ("USB") << QString {"usb"};
  }

  void yieldedModeSurvivesCatRestart ()
  {
    QFETCH (QString, externalMode);
    dialog ().data_mode_ = Configuration::data_mode_data;
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    QVERIFY (configuration_->prepare_radio_mode ());
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_ready (); }, 3000));
    s.selectMode (externalMode);
    // voce 510: USB con DATA nelle Impostazioni vale solo dopo 3 s senza altre letture, gli altri modi subito
    if (externalMode == QLatin1String {"usb"})
      {
        QVERIFY (!s.server.wait_for ([&] { return configuration_->radio_mode_yielded (); }, 1500));
        QVERIFY (configuration_->radio_mode_ready ());
      }
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_yielded (); }, 8000));
    s.appliedRx += 1000;
    s.server.send_text (QString {"vfo:0,0,%1"}.arg (s.appliedRx));
    auto const externalDial = s.appliedRx;
    QVERIFY (s.server.wait_for ([&] { return s.previous.rx == externalDial; }, 3000));
    auto const modeWrites = s.modeWrites ();
    configuration_->transceiver_offline ();
    QVERIFY (s.server.wait_for ([&] { return s.server.client_disconnected (); }, 3000));
    QCOMPARE (s.appliedMode, externalMode);
    QCOMPARE (s.modeWrites (), modeWrites);
    s.previous = {};
    QVERIFY (openFrequencySession ());
    QCOMPARE (s.appliedMode, externalMode);
    QCOMPARE (s.appliedRx, externalDial);
    QCOMPARE (s.modeWrites (), modeWrites);
    QVERIFY (configuration_->radio_mode_yielded ());
    QVERIFY (!configuration_->radio_mode_ready ());
    QVERIFY (s.failures.isEmpty ());
  }

  void externalModeSurvivesHousekeepingAndRequiresExplicitRecovery ()
  {
    dialog ().data_mode_ = Configuration::data_mode_data;
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    QVERIFY (configuration_->prepare_radio_mode ());
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_ready (); }, 3000));
    auto const initialWrites = s.modeWrites ();

    s.selectMode ("cw");
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_yielded (); }, 3000));
    QVERIFY (!configuration_->radio_mode_ready ());
    QCOMPARE (s.modeWrites (), initialWrites);

    QSignalSpy blockedTune {&dialog (), &Configuration::impl::set_transceiver};
    configuration_->transceiver_tune (true);
    QVERIFY (blockedTune.isEmpty ());

    ++s.appliedRx;
    s.server.send_text (QString {"vfo:0,0,%1"}.arg (s.appliedRx));
    QVERIFY (s.server.wait_for ([&] { return s.previous.rx == s.appliedRx; }, 3000));
    auto const physicalDial = s.appliedRx;
    QVERIFY (!configuration_->transceiver_tx_frequency (
      physicalDial + 1000, RigFrequencyChangePolicy::ChangeKind::TxPathCorrection));
    QSignalSpy updates {configuration_.get (), &Configuration::transceiver_update};
    configuration_->transceiver_ptt (false);
    configuration_->transceiver_tune (false);
    configuration_->transceiver_audio (false);
    configuration_->transceiver_txvolume (1.0);
    QVERIFY (s.server.wait_for ([&] { return !updates.isEmpty (); }, 3000));
    QCOMPARE (s.appliedMode, QString {"cw"});
    QCOMPARE (s.modeWrites (), initialWrites);
    QVERIFY (configuration_->radio_mode_yielded ());

    s.selectMode ("digu");
    QVERIFY (s.server.wait_for ([&] { return s.observedMode == Transceiver::DIG_U; }, 3000));
    QVERIFY (configuration_->radio_mode_yielded ());
    QVERIFY (!configuration_->radio_mode_ready ());
    s.selectMode ("cw");
    QVERIFY (s.server.wait_for ([&] { return s.observedMode == Transceiver::CW; }, 3000));
    int preparationCommands = 0;
    QObject capture;
    connect (&dialog (), &Configuration::impl::set_transceiver, &capture,
      [&] (Transceiver::TransceiverState const& command, unsigned) {
        if (command.mode () != Transceiver::UNK) ++preparationCommands;
      });
    QVERIFY (configuration_->prepare_radio_mode ());
    auto const commandsAfterPreparation = preparationCommands;
    QVERIFY (commandsAfterPreparation > 0);
    QVERIFY (configuration_->prepare_radio_mode ());
    QCOMPARE (preparationCommands, commandsAfterPreparation);
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_ready (); }, 3000));
    QVERIFY (!configuration_->radio_mode_yielded ());
    QCOMPARE (s.appliedMode, QString {"digu"});
    QCOMPARE (s.appliedRx, physicalDial);
    QVERIFY (s.modeWrites () > initialWrites);
    QVERIFY (s.failures.isEmpty ());
    QVERIFY (!s.wrongThread);
  }

  void testPttPreparesModeBeforeKeying ()
  {
    QVERIFY (openPttTestWithLatchedYield ());
    auto& s = *session_;
    auto const dial = s.appliedRx;
    auto const writes = s.modeWrites ();
    s.holdMode = true;
    QSignalSpy commands {&dialog (), &Configuration::impl::set_transceiver};
    bool keyedBeforeReady = false;
    QObject capture;
    connect (&dialog (), &Configuration::impl::set_transceiver, &capture,
      [&] (Transceiver::TransceiverState const& state, unsigned) {
        keyedBeforeReady |= state.ptt () && !configuration_->radio_mode_ready ();
      });
    ui ().test_PTT_push_button->click ();
    QVERIFY (s.server.wait_for ([&] { return s.modeWrites () > writes; }, 1000));
    QVERIFY (!ui ().test_PTT_push_button->isChecked ());
    QCOMPARE (ui ().test_PTT_push_button->text (), QString {"Cancel PTT test"});
    QVERIFY (!ui ().test_PTT_status_label->isHidden ());
    for (auto const& command : commands)
      QVERIFY (!qvariant_cast<Transceiver::TransceiverState> (command.at (0)).ptt ());

    s.holdMode = false;
    s.selectMode ("digu");
    QVERIFY (s.server.wait_for ([&] { return s.activity.rigPtt; }, 3000));
    QVERIFY (!keyedBeforeReady);
    QVERIFY (ui ().test_PTT_push_button->isChecked ());
    QVERIFY (ui ().test_PTT_status_label->isHidden ());
    QCOMPARE (s.appliedRx, dial);
    for (auto const& command : commands)
      {
        auto const state = qvariant_cast<Transceiver::TransceiverState> (command.at (0));
        QVERIFY (!state.tune ());
        QVERIFY (!state.tx_audio ());
      }
    ui ().test_PTT_push_button->click ();
    QVERIFY (s.server.wait_for ([&] { return !s.activity.rigPtt; }, 3000));
    QVERIFY (s.failures.isEmpty ());
  }

  // IC8TEM-Claude (20/12, voce 544): da WSJT-X f638f42 (fix(cat): skip unchanged JTTY receive context updates)
  void receiveContextDispatchesOnlyChanges ()
  {
    auto& d = dialog ();
    d.rig_params_.rig_name = TransceiverFactory::basic_transceiver_name_;
    d.rig_params_.ptt_type = TransceiverFactory::PTT_method_VOX;
    d.initialize_models ();
    QVERIFY (configuration_->transceiver_online ());
    QTRY_VERIFY_WITH_TIMEOUT (d.cached_rig_state_.online (), 8000);

    QSignalSpy commands {&d, &Configuration::impl::set_transceiver};
    QVERIFY (commands.isValid ());

    configuration_->transceiver_receive_context (0);
    QVERIFY (commands.isEmpty ());

    configuration_->transceiver_receive_context (1);
    configuration_->transceiver_receive_context (1);
    configuration_->transceiver_receive_context (2);
    configuration_->transceiver_receive_context (0);
    configuration_->transceiver_receive_context (0);

    QCOMPARE (commands.size (), 3);
    quint64 const expected[] {1, 2, 0};
    for (int i = 0; i < commands.size (); ++i)
      {
        QCOMPARE (qvariant_cast<Transceiver::TransceiverState> (commands.at (i).at (0)).receive_context (),
                  expected[i]);
      }
  }

  // IC8TEM-Claude (22/12, voci 659 e 660, IC8TEM): finche' e' scelta una banda satellite, modo e split sono i suoi. Uscendo
  // tornano quelli delle Impostazioni
  void satelliteRigReplacesTheSettings ()
  {
    auto& d = dialog ();
    d.rig_is_dummy_ = false;
    for (auto data_mode : {Configuration::data_mode_none, Configuration::data_mode_USB, Configuration::data_mode_data})
      for (auto split : {TransceiverFactory::split_mode_none, TransceiverFactory::split_mode_rig,
                         TransceiverFactory::split_mode_emulate})
        {
          d.data_mode_ = data_mode;
          d.rig_params_.split_mode = split;
          bool const own_split {TransceiverFactory::split_mode_none != split};
          auto const own_mode = configuration_->radio_mode_configured ();
          QCOMPARE (configuration_->split_mode (), own_split);
          auto rig = rs44 ();
          configuration_->satellite_rig (rig);
          QVERIFY (configuration_->satellite_rig ().active);
          QVERIFY (configuration_->split_mode ());
          QCOMPARE (configuration_->radio_mode_configured (), Transceiver::DIG_U);
          rig.split = false;                               // riceve un SDR: la radio sta solo sulla salita
          rig.rx = Transceiver::UNK;
          configuration_->satellite_rig (rig);
          QVERIFY (!configuration_->split_mode ());
          QCOMPARE (configuration_->radio_mode_configured (), own_mode);
          configuration_->satellite_rig ({});
          QVERIFY (!configuration_->satellite_rig ().active);
          QCOMPARE (configuration_->split_mode (), own_split);
          QCOMPARE (configuration_->radio_mode_configured (), own_mode);
        }
  }

  // le scelte delle Impostazioni si leggono anche mentre la banda satellite mette le sue
  void settingsSplitAndModeIgnoreTheSatellite ()
  {
    auto& d = dialog ();
    d.rig_is_dummy_ = false;
    for (bool satellite : {true, false})
      {
        auto rig = rs44 ();
        rig.split = false;
        rig.rx = Transceiver::LSB;
        configuration_->satellite_rig (satellite ? rig : Configuration::SatelliteRig {});
        d.rig_params_.split_mode = TransceiverFactory::split_mode_none;
        QVERIFY (!configuration_->settings_split ());
        for (auto split : {TransceiverFactory::split_mode_rig, TransceiverFactory::split_mode_emulate})
          {
            d.rig_params_.split_mode = split;
            QVERIFY (configuration_->settings_split ());
            QCOMPARE (configuration_->split_mode (), !satellite);
          }
        d.data_mode_ = Configuration::data_mode_none;
        QCOMPARE (configuration_->settings_mode (), Transceiver::UNK);
        d.data_mode_ = Configuration::data_mode_USB;
        QCOMPARE (configuration_->settings_mode (), Transceiver::USB);
        d.data_mode_ = Configuration::data_mode_data;
        QCOMPARE (configuration_->settings_mode (), Transceiver::DIG_U);
        QCOMPARE (configuration_->radio_mode_configured (), satellite ? Transceiver::LSB : Transceiver::DIG_U);
      }
  }

  // Satellite riconosciuto a dial gia' fermo: il comando parte da solo dopo mezzo secondo, col modo, una volta sola e mai in
  // trasmissione
  void satelliteWithoutAQsyStartsByItself ()
  {
    using Kind = RigFrequencyChangePolicy::ChangeKind;
    using Path = RigFrequency::Path;
    auto& d = dialog ();
    d.rig_params_.rig_name = TransceiverFactory::basic_transceiver_name_;
    d.rig_params_.ptt_type = TransceiverFactory::PTT_method_VOX;
    d.rig_params_.split_mode = TransceiverFactory::split_mode_none;
    d.data_mode_ = Configuration::data_mode_none;
    d.initialize_models ();
    auto activity = std::make_shared<RigFrequencyChangePolicy::Activity> ();
    configuration_->set_frequency_activity_provider ([activity] {return *activity;});
    QVERIFY (configuration_->transceiver_online ());
    QTRY_VERIFY_WITH_TIMEOUT (d.cached_rig_state_.online (), 8000);
    d.rig_is_dummy_ = false;                               // come una radio vera, con modo e split
    QVERIFY (configuration_->transceiver_frequency (435612000, Kind::NominalQsy));
    QTRY_VERIFY (!d.cached_rig_state_.frequency_request (Path::Rx));
    QSignalSpy commands {&d, &Configuration::impl::set_transceiver};
    auto const command = [&commands] (int i) {return qvariant_cast<Transceiver::TransceiverState> (commands.at (i).at (0));};

    auto rig = rs44 ();
    rig.duplex = false;
    configuration_->satellite_rig (rig);                    // due scelte di seguito: un comando solo, con l'ultima
    configuration_->satellite_rig (rs44 ());
    QVERIFY (commands.isEmpty ());
    QTRY_COMPARE_WITH_TIMEOUT (commands.size (), 1, 3000);
    QVERIFY (command (0).satellite () && command (0).duplex ());
    QCOMPARE (command (0).frequency (), Radio::Frequency {435612000});
    QCOMPARE (command (0).mode (), Transceiver::DIG_U);
    QCOMPARE (command (0).tx_mode (), Transceiver::DIG_L);
    QTest::qWait (1200);
    QCOMPARE (commands.size (), 1);

    commands.clear ();                                      // in trasmissione aspetta, poi parte una volta
    activity->rigPtt = true;
    configuration_->satellite_rig ({});
    QTest::qWait (1200);
    QVERIFY (commands.isEmpty ());
    activity->rigPtt = false;
    QTRY_COMPARE_WITH_TIMEOUT (commands.size (), 1, 3000);
    QVERIFY (!command (0).satellite ());
    QTest::qWait (1200);
    QCOMPARE (commands.size (), 1);

    commands.clear ();                                      // gia' partito con la frequenza: niente altri comandi
    configuration_->satellite_rig (rs44 ());
    QVERIFY (configuration_->transceiver_frequency (435612100, Kind::NominalQsy));
    QTest::qWait (1200);
    QCOMPARE (commands.size (), 1);
    QVERIFY (command (0).satellite ());

    configuration_->transceiver_offline ();                 // radio riaperta con la banda satellite gia' scelta
    commands.clear ();
    QVERIFY (configuration_->transceiver_online ());
    QTRY_VERIFY_WITH_TIMEOUT (!commands.isEmpty () && command (commands.size () - 1).satellite (), 8000);
    QCOMPARE (command (commands.size () - 1).mode (), Transceiver::DIG_U);
  }

  // La radio non conferma il modo mentre cambia frequenza: in memoria torna la frequenza letta prima, ma il comando che segue
  // aspetta la lettura nuova e non riporta la radio sulla banda di prima
  void satelliteCommandWaitsForTheFrequencyReadAfterAYieldedMode ()
  {
    using Kind = RigFrequencyChangePolicy::ChangeKind;
    using Path = RigFrequency::Path;
    auto& d = dialog ();
    d.rig_params_.rig_name = TransceiverFactory::basic_transceiver_name_;
    d.rig_params_.ptt_type = TransceiverFactory::PTT_method_VOX;
    d.rig_params_.split_mode = TransceiverFactory::split_mode_none;
    d.data_mode_ = Configuration::data_mode_none;
    d.initialize_models ();
    QVERIFY (configuration_->transceiver_online ());
    QTRY_VERIFY_WITH_TIMEOUT (d.cached_rig_state_.online (), 8000);
    d.rig_is_dummy_ = false;                               // come una radio vera, con modo e split
    QVERIFY (configuration_->transceiver_frequency (14074000, Kind::NominalQsy));
    QTRY_VERIFY_WITH_TIMEOUT (!d.cached_rig_state_.frequency_request (Path::Rx) && d.observed_rx_frequency_ == 14074000, 8000);

    configuration_->satellite_rig (rs44 ());
    QVERIFY (configuration_->transceiver_frequency (435612000, Kind::NominalQsy));
    d.handle_mode_status ({Transceiver::UNK, Transceiver::ModeStatusKind::Unavailable}, d.transceiver_command_number_);
    QVERIFY (configuration_->radio_mode_yielded ());
    QCOMPARE (d.cached_rig_state_.frequency (), Radio::Frequency {14074000});

    QSignalSpy commands {&d, &Configuration::impl::set_transceiver};
    configuration_->satellite_rig ({});
    d.satellite_nudge ();                                   // prima della lettura: niente comando
    QVERIFY (commands.isEmpty ());
    QTRY_COMPARE_WITH_TIMEOUT (commands.size (), 1, 8000);
    QCOMPARE (qvariant_cast<Transceiver::TransceiverState> (commands.at (0).at (0)).frequency (), Radio::Frequency {435612000});
    QCOMPARE (d.cached_rig_state_.frequency (), Radio::Frequency {435612000});
  }

  // Un cambio di banda rifiutato toglie e rimette la banda satellite senza nessun comando in mezzo: la salita deve restare, se no
  // la TX dopo partiva dal dial di discesa. E l'uscita dal satellite non parte da sola sulla frequenza vecchia se quella nuova sta
  // aspettando la risposta della radio
  void satelliteLeftAndTakenAgainKeepsTheUplink ()
  {
    using Kind = RigFrequencyChangePolicy::ChangeKind;
    using Path = RigFrequency::Path;
    auto& d = dialog ();
    d.rig_params_.rig_name = TransceiverFactory::basic_transceiver_name_;
    d.rig_params_.ptt_type = TransceiverFactory::PTT_method_VOX;
    d.rig_params_.split_mode = TransceiverFactory::split_mode_none;
    d.data_mode_ = Configuration::data_mode_none;
    d.initialize_models ();
    QVERIFY (configuration_->transceiver_online ());
    QTRY_VERIFY_WITH_TIMEOUT (d.cached_rig_state_.online (), 8000);
    d.rig_is_dummy_ = false;                               // come una radio vera, con modo e split
    auto const idle = [&d] {
      return !d.cached_rig_state_.frequency_request (Path::Rx) && !d.cached_rig_state_.frequency_request (Path::Tx);
    };
    configuration_->satellite_rig (rs44 ());
    QVERIFY (configuration_->transceiver_frequency (435612000, Kind::NominalQsy));
    QTRY_VERIFY (idle ());
    QVERIFY (configuration_->transceiver_tx_frequency (145993000, Kind::NominalQsy));
    QTRY_VERIFY (idle ());
    // la «None» accetta la TX solo al PTT e la richiesta riparte ogni mezzo secondo: rimetterebbe lei la salita persa
    d.frequency_adapter_.cancel_pending ();
    QSignalSpy commands {&d, &Configuration::impl::set_transceiver};
    auto const command = [&commands] (int i) {return qvariant_cast<Transceiver::TransceiverState> (commands.at (i).at (0));};

    configuration_->satellite_rig ({});
    configuration_->satellite_rig (rs44 ());
    QVERIFY (commands.isEmpty ());
    QTRY_COMPARE_WITH_TIMEOUT (commands.size (), 1, 3000);
    QVERIFY (command (0).satellite () && command (0).duplex () && command (0).split ());
    QCOMPARE (command (0).frequency (), Radio::Frequency {435612000});
    QCOMPARE (command (0).tx_frequency (), Radio::Frequency {145993000});

    commands.clear ();
    QVERIFY (d.frequency_adapter_.submit ({d.frequency_adapter_.generation (), 900000, Path::Rx, 435611700}, {}));
    configuration_->satellite_rig ({});
    d.satellite_nudge ();
    QVERIFY (commands.isEmpty ());
    d.frequency_adapter_.cancel_pending ();
    QTRY_COMPARE_WITH_TIMEOUT (commands.size (), 1, 3000);
    QVERIFY (!command (0).satellite () && !command (0).split ());
    QCOMPARE (command (0).tx_frequency (), Radio::Frequency {0});
    QCOMPARE (d.cached_rig_state_.tx_frequency (), Radio::Frequency {0});
  }

  void enginesThatGiveTheTransmitVfoItsOwnMode ()
  {
    auto const& f = dialog ().transceiver_factory_;
    auto const none = TransceiverFactory::split_mode_none;
    auto const rig = TransceiverFactory::split_mode_rig;
    auto const emulate = TransceiverFactory::split_mode_emulate;
    for (auto const& name : {QString {"Icom IC-9700"}, QString {"Icom IC-7300"}, QString {"Kenwood TS-2000"}, QString {"Yaesu FT-847"},
                             QString {"Icom CI-V (native)"}, QString {"Kenwood/Elecraft (native)"}, QString {"Yaesu NEWCAT (native)"},
                             QString {"Icom LAN"}})
      for (auto split : {none, rig, emulate}) QVERIFY2 (f.sets_tx_mode (name, split), qPrintable (name));
    for (auto const& name : {QString {"TCI-client1"}, QString {"Ham Radio Deluxe"}, QString {"DX Lab Suite Commander"},
                             QString {"OmniRig Rig 1"}})
      {
        QVERIFY2 (!f.sets_tx_mode (name, none), qPrintable (name));
        QVERIFY2 (!f.sets_tx_mode (name, rig), qPrintable (name));
        QVERIFY2 (f.sets_tx_mode (name, emulate), qPrintable (name));
      }
    QVERIFY (!f.sets_tx_mode (TransceiverFactory::basic_transceiver_name_, emulate));
    QVERIFY (!f.sets_tx_mode ("Radio inventata 9000", emulate));
  }

  void satelliteOrdersTravelWithTheFrequencies ()
  {
    using Kind = RigFrequencyChangePolicy::ChangeKind;
    using Path = RigFrequency::Path;
    auto& d = dialog ();
    d.rig_params_.rig_name = TransceiverFactory::basic_transceiver_name_;
    d.rig_params_.ptt_type = TransceiverFactory::PTT_method_VOX;
    d.rig_params_.split_mode = TransceiverFactory::split_mode_none;
    d.data_mode_ = Configuration::data_mode_none;
    d.initialize_models ();
    QVERIFY (configuration_->transceiver_online ());
    QTRY_VERIFY_WITH_TIMEOUT (d.cached_rig_state_.online (), 8000);
    QVERIFY (!configuration_->rig_sets_tx_mode ());
    d.rig_is_dummy_ = false;                               // da qui come una radio vera, con modo e split
    QSignalSpy commands {&d, &Configuration::impl::set_transceiver};
    QSignalSpy failures {configuration_.get (), &Configuration::frequency_failure};
    auto const command = [&commands] (int i) {return qvariant_cast<Transceiver::TransceiverState> (commands.at (i).at (0));};
    auto const idle = [&d] {
      return !d.cached_rig_state_.frequency_request (Path::Rx) && !d.cached_rig_state_.frequency_request (Path::Tx);
    };

    // nessuna banda satellite: niente di nuovo nei comandi
    QVERIFY (configuration_->transceiver_frequency (145500000, Kind::NominalQsy));
    QTRY_VERIFY (idle ());
    QCOMPARE (commands.size (), 1);
    QVERIFY (!command (0).satellite () && !command (0).duplex () && !command (0).split ());
    QCOMPARE (command (0).mode (), Transceiver::UNK);
    QCOMPARE (command (0).tx_mode (), Transceiver::UNK);

    // entrata: si ricorda soltanto, parte con il cambio di frequenza
    commands.clear ();
    configuration_->satellite_rig (rs44 ());
    configuration_->satellite_rig (rs44 ());
    QVERIFY (commands.isEmpty ());
    QVERIFY (configuration_->transceiver_frequency (435612000, Kind::NominalQsy));
    QTRY_VERIFY (idle ());
    QCOMPARE (commands.size (), 1);
    QVERIFY (command (0).satellite () && command (0).duplex () && !command (0).split ());
    QCOMPARE (command (0).frequency (), Radio::Frequency {435612000});
    QCOMPARE (command (0).mode (), Transceiver::DIG_U);
    QCOMPARE (command (0).tx_mode (), Transceiver::DIG_L);
    QVERIFY (configuration_->transceiver_tx_frequency (145993000, Kind::NominalQsy));   // con «Nessuno» nelle Impostazioni
    QTRY_VERIFY (idle ());
    QCOMPARE (commands.size (), 2);
    QVERIFY (command (1).satellite () && command (1).split ());
    QCOMPARE (command (1).tx_frequency (), Radio::Frequency {145993000});
    QCOMPARE (command (1).tx_mode (), Transceiver::DIG_L);

    // uscita con una correzione della salita ancora in fila: non serve piu' e non chiude la radio
    QVERIFY (configuration_->transceiver_tx_frequency (145993100, Kind::TxPathCorrection));
    QVERIFY (configuration_->transceiver_tx_frequency (145993200, Kind::TxPathCorrection));
    commands.clear ();
    configuration_->satellite_rig ({});
    QVERIFY (configuration_->transceiver_frequency (14074000, Kind::NominalQsy));
    QTRY_VERIFY (idle ());
    QTest::qWait (700);
    QVERIFY (failures.isEmpty ());
    QVERIFY (d.rig_active_);
    QVERIFY (!commands.isEmpty ());
    for (int i = 0; i < commands.size (); ++i)
      {
        QVERIFY (!command (i).satellite () && !command (i).duplex () && !command (i).split ());
        QCOMPARE (command (i).tx_frequency (), Radio::Frequency {0});
        QCOMPARE (command (i).tx_mode (), Transceiver::UNK);
      }
    QCOMPARE (d.cached_rig_state_.frequency (), Radio::Frequency {14074000});

    // uscita senza cambio di frequenza (dial girato sulla radio): il comando parte lo stesso, una volta
    configuration_->satellite_rig (rs44 ());
    QVERIFY (configuration_->transceiver_frequency (435612000, Kind::NominalQsy));
    QTRY_VERIFY (idle ());
    commands.clear ();
    configuration_->satellite_rig ({});
    QVERIFY (commands.isEmpty ());
    QTRY_COMPARE_WITH_TIMEOUT (commands.size (), 1, 3000);
    QVERIFY (!command (0).satellite ());
    QCOMPARE (command (0).frequency (), Radio::Frequency {435612000});
    QTest::qWait (700);
    QCOMPARE (commands.size (), 1);
  }

  // Riceve un SDR e la radio sta solo sulla salita: un VFO, LSB dati, anche col TCI (un modo solo). Poi torna tutto come prima
  void uplinkOnlyRadioKeepsOneVfoAndOneMode ()
  {
    using Kind = RigFrequencyChangePolicy::ChangeKind;
    dialog ().data_mode_ = Configuration::data_mode_data;
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    QVERIFY (!configuration_->rig_sets_tx_mode ());
    QVERIFY (configuration_->split_mode ());
    auto uplink = rs44 ();
    uplink.rx = Transceiver::DIG_L;
    uplink.split = uplink.duplex = false;
    configuration_->satellite_rig (uplink);
    QVERIFY (!configuration_->split_mode ());
    QVERIFY (configuration_->transceiver_frequency (145993000, Kind::NominalQsy));
    QVERIFY (s.server.wait_for ([&] {
        return 145993000 == s.appliedRx && "digl" == s.appliedMode && configuration_->radio_mode_ready ();}, 3000));
    QVERIFY (!configuration_->radio_mode_yielded ());
    QVERIFY (!s.previous.split);
    configuration_->satellite_rig ({});
    QVERIFY (configuration_->split_mode ());
    QVERIFY (configuration_->transceiver_frequency (14074000, Kind::NominalQsy));
    QVERIFY (s.server.wait_for ([&] {
        return 14074000 == s.appliedRx && "digu" == s.appliedMode && configuration_->radio_mode_ready ();}, 3000));
    QVERIFY (!configuration_->radio_mode_yielded ());
    QVERIFY (s.failures.isEmpty ());
  }

  void testPttOffDoesNotSendToOfflineRig ()
  {
    QSignalSpy commands {&dialog (), &Configuration::impl::set_transceiver};
    dialog ().on_test_PTT_push_button_clicked (false);
    QVERIFY (commands.isEmpty ());
    QVERIFY (!dialog ().cached_rig_state_.online ());
  }

  void canceledPttTestDoesNotKeyAfterLateModeReadback_data ()
  {
    QTest::addColumn<QString> ("action");
    for (auto action : {"button", "accept", "reject", "close", "settings", "audio-source", "inhibit", "stop-delay"})
      QTest::newRow (action) << QString {action};
  }

  void canceledPttTestDoesNotKeyAfterLateModeReadback ()
  {
    QFETCH (QString, action);
    QVERIFY (stageYieldedRadioWithoutTransport ());
    QSignalSpy commands {&dialog (), &Configuration::impl::set_transceiver};
    ui ().test_PTT_push_button->click ();
    QCOMPARE (commands.size (), 1);
    QCOMPARE (dialog ().test_ptt_state_, Configuration::impl::TestPttState::Preparing);
    auto const sequence = dialog ().transceiver_command_number_;
    if (action == "button") ui ().test_PTT_push_button->click ();
    else if (action == "accept") dialog ().accept ();
    else if (action == "reject") dialog ().reject ();
    else if (action == "close") dialog ().close ();
    else if (action == "settings") ui ().mode_USB_radio_button->setChecked (true);
    else if (action == "audio-source")
      {
        for (auto button : ui ().TX_audio_source_button_group->buttons ())
          if (!button->isChecked ()) { button->setChecked (true); break; }
      }
    else if (action == "inhibit") dialog ().tx_inhibit_active_ = true;
    else dialog ().frequency_activity_provider_ = [] {
        RigFrequencyChangePolicy::Activity activity;
        activity.stopDelayActive = true;
        return activity;
      };
    dialog ().handle_mode_status ({Transceiver::DIG_U, Transceiver::ModeStatusKind::Observed}, sequence);
    QCOMPARE (dialog ().test_ptt_state_, Configuration::impl::TestPttState::Idle);
    dialog ().tx_inhibit_active_ = false;
    dialog ().frequency_activity_provider_ = {};
    dialog ().handle_mode_status ({Transceiver::DIG_U, Transceiver::ModeStatusKind::Observed}, sequence);
    for (auto const& command : commands)
      QVERIFY (!qvariant_cast<Transceiver::TransceiverState> (command.at (0)).ptt ());
    QVERIFY (!ui ().test_PTT_push_button->isChecked ());
  }

  void canceledPttTestIgnoresLateTransportReadback_data ()
  {
    QTest::addColumn<QString> ("action");
    for (auto action : {"button", "test-cat", "offline"})
      QTest::newRow (action) << QString {action};
  }

  void canceledPttTestIgnoresLateTransportReadback ()
  {
    QFETCH (QString, action);
    QVERIFY (openPttTestWithLatchedYield ());
    auto& s = *session_;
    s.holdMode = true;
    auto const writes = s.modeWrites ();
    QSignalSpy commands {&dialog (), &Configuration::impl::set_transceiver};
    ui ().test_PTT_push_button->click ();
    QVERIFY (s.server.wait_for ([&] { return s.modeWrites () > writes; }, 1000));
    if (action == "button") ui ().test_PTT_push_button->click ();
    else if (action == "test-cat")
      {
        connect (configuration_.get (), &Configuration::transceiver_closing,
                 &s.server, &TciSimServer::abort_client);
        s.previous = {};
        dialog ().on_test_CAT_push_button_clicked ();
        QVERIFY (s.server.wait_for ([&] { return s.previous.online || !s.failures.isEmpty (); }, 7000));
        QVERIFY (s.previous.online);
      }
    else
      {
        configuration_->transceiver_offline ();
        QVERIFY (s.server.wait_for ([&] { return s.server.client_disconnected (); }, 3000));
        QVERIFY (openFrequencySession ());
      }
    s.holdMode = false;
    s.selectMode ("digu");
    QVERIFY (s.server.wait_for ([&] { return s.observedMode == Transceiver::DIG_U; }, 3000));
    for (auto const& command : commands)
      QVERIFY (!qvariant_cast<Transceiver::TransceiverState> (command.at (0)).ptt ());
    QVERIFY (!s.activity.rigPtt);
    QVERIFY (!ui ().test_PTT_push_button->isChecked ());
    QVERIFY (s.failures.isEmpty ());
  }

  void failedPttModePreparationExplainsFailureWithoutKeying ()
  {
    QVERIFY (openPttTestWithLatchedYield ());
    auto& s = *session_;
    s.holdMode = true;
    QSignalSpy commands {&dialog (), &Configuration::impl::set_transceiver};
    ui ().test_PTT_push_button->click ();
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_yielded (); }, 3000));
    QVERIFY (ui ().test_PTT_status_label->text ().contains ("could not be confirmed"));
    QVERIFY (!ui ().test_PTT_status_label->isHidden ());
    QCOMPARE (ui ().test_PTT_push_button->accessibleDescription (), ui ().test_PTT_status_label->text ());
    QVERIFY (!ui ().test_PTT_push_button->isChecked ());
    s.selectMode ("digu");
    QVERIFY (s.server.wait_for ([&] { return s.observedMode == Transceiver::DIG_U; }, 3000));
    for (auto const& command : commands)
      QVERIFY (!qvariant_cast<Transceiver::TransceiverState> (command.at (0)).ptt ());
  }

  void testPttModeNonePreservesModeAndStopsOnDialogClose ()
  {
    dialog ().data_mode_ = Configuration::data_mode_none;
    dialog ().show ();
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    s.selectMode ("cw");
    QVERIFY (s.server.wait_for ([&] { return s.observedMode == Transceiver::CW; }, 3000));
    auto const writes = s.modeWrites ();
    ui ().test_PTT_push_button->click ();
    QVERIFY (s.server.wait_for ([&] { return s.activity.rigPtt; }, 3000));
    QCOMPARE (s.modeWrites (), writes);
    QCOMPARE (s.appliedMode, QString {"cw"});
    dialog ().done (QDialog::Rejected);
    QVERIFY (s.server.wait_for ([&] { return !s.activity.rigPtt; }, 3000));
  }

  void firstPreparationOnCompatibleRadioStillDetectsLaterOverride ()
  {
    dialog ().data_mode_ = Configuration::data_mode_data;
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    QVERIFY (s.server.wait_for ([&] {
      return dialog ().cached_rig_state_.mode () == Transceiver::DIG_U;
    }, 3000));
    QVERIFY (configuration_->prepare_radio_mode ());
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_ready (); }, 3000));
    s.selectMode ("cw");
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_yielded (); }, 3000));
    QVERIFY (!configuration_->radio_mode_ready ());
    QVERIFY (s.failures.isEmpty ());
  }

  void modeNoneAfterYieldAllowsQsyWithoutChangingPhysicalMode ()
  {
    dialog ().data_mode_ = Configuration::data_mode_data;
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    QVERIFY (configuration_->prepare_radio_mode ());
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_ready (); }, 3000));
    s.selectMode ("cw");
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_yielded (); }, 3000));
    auto const initialWrites = s.modeWrites ();

    ui ().mode_none_radio_button->setChecked (true);
    dialog ().accept ();
    QVERIFY (configuration_->radio_mode_ready ());
    QVERIFY (!configuration_->radio_mode_yielded ());
    auto const target = s.appliedRx + 500;
    QVERIFY (configuration_->transceiver_frequency (
      target, RigFrequencyChangePolicy::ChangeKind::NominalQsy));
    QVERIFY (s.server.wait_for ([&] { return s.appliedRx == target; }, 3000));
    QCOMPARE (s.modeWrites (), initialWrites);
    QCOMPARE (s.appliedMode, QString {"cw"});
    QVERIFY (s.failures.isEmpty ());
  }

  void frequencyMaintenancePreservesCompatibleMode ()
  {
    dialog ().data_mode_ = Configuration::data_mode_data;
    session_.reset (new FrequencySession {*configuration_});
    auto& s = *session_;
    QVERIFY (s.server.listen ());
    QVERIFY (openFrequencySession ());
    QVERIFY (configuration_->prepare_radio_mode ());
    QVERIFY (s.server.wait_for ([&] { return configuration_->radio_mode_ready (); }, 3000));
    auto const initialWrites = s.modeWrites ();

    QVector<Transceiver::TransceiverState> commands;
    QObject capture;
    connect (&dialog (), &Configuration::impl::set_transceiver, &capture,
      [&] (Transceiver::TransceiverState const& state, unsigned) { commands.push_back (state); });
    QVERIFY (configuration_->transceiver_tx_frequency (
      s.appliedRx + 1000, RigFrequencyChangePolicy::ChangeKind::TxPathCorrection));
    QVERIFY (!commands.isEmpty ());
    for (auto const& command : commands) QCOMPARE (command.mode (), Transceiver::UNK);
    QVERIFY (s.server.wait_for ([&] { return s.appliedTx == s.appliedRx + 1000; }, 3000));
    QCOMPARE (s.modeWrites (), initialWrites);
    QCOMPARE (s.appliedMode, QString {"digu"});
    QVERIFY (configuration_->radio_mode_ready ());
    QVERIFY (s.failures.isEmpty ());
  }

  void proxyCatBecomesExplicitSerialSelection_data ()
  {
    QTest::addColumn<bool> ("rts");
    QTest::newRow ("DTR") << false;
    QTest::newRow ("RTS") << true;
  }

  void proxyCatBecomesExplicitSerialSelection ()
  {
    QFETCH (bool, rts);
    auto& u = ui ();
    u.rig_combo_box->setCurrentText ("OmniRig Rig 1");
    (rts ? u.PTT_RTS_radio_button : u.PTT_DTR_radio_button)->setChecked (true);
    u.PTT_port_combo_box->setCurrentIndex (u.PTT_port_combo_box->findText ("CAT"));
    QCOMPARE (u.PTT_port_combo_box->currentText (), QString {"CAT"});
    QCOMPARE (dialog ().validate_radio_settings (), RadioValidationError::none);
    QSignalSpy changes {u.PTT_port_combo_box, &QComboBox::currentTextChanged};
    u.rig_combo_box->setCurrentText (serial_rig_);
    QCOMPARE (u.PTT_port_combo_box->currentText (), QString {});
    QCOMPARE (u.PTT_port_combo_box->currentIndex (), -1);
    QCOMPARE (changes.count (), 0);
    QCOMPARE (u.PTT_port_combo_box->findText ("USB"), -1);
    QVERIFY (u.CAT_port_combo_box->findText ("USB") >= 0);
    for (int i = 0; i != 3; ++i) dialog ().set_rig_invariants ();
    QCOMPARE (u.PTT_port_combo_box->currentText (), QString {});
    u.rig_combo_box->setCurrentText ("OmniRig Rig 1");
    QCOMPARE (u.PTT_port_combo_box->currentText (), QString {});
    u.rig_combo_box->setCurrentText (serial_rig_);
    QCOMPARE (u.PTT_port_combo_box->currentText (), QString {});
    QCOMPARE (dialog ().validate_radio_settings (), RadioValidationError::invalid_ptt_port);
    u.PTT_port_combo_box->setEditText ("/dev/manually-entered-ptt");
    QCOMPARE (dialog ().validate_radio_settings (), RadioValidationError::none);
    QCOMPARE (dialog ().gather_rig_data ().ptt_port, QString {"/dev/manually-entered-ptt"});
  }

  void networkToSerialUsesFinalPorts_data ()
  {
    QTest::addColumn<bool> ("same_port");
    QTest::addColumn<bool> ("hardware");
    QTest::addColumn<bool> ("rts");
    for (bool same : {false, true})
      for (bool hw : {false, true})
        for (bool rts : {false, true})
          QTest::newRow (qPrintable (QString {"same=%1,hardware=%2,rts=%3"}.arg (same).arg (hw).arg (rts)))
            << same << hw << rts;
  }

  void networkToSerialUsesFinalPorts ()
  {
    QFETCH (bool, same_port);
    QFETCH (bool, hardware);
    QFETCH (bool, rts);
    auto& u = ui ();
    (hardware ? u.CAT_handshake_hardware_radio_button : u.CAT_handshake_none_radio_button)->setChecked (true);
    (rts ? u.PTT_RTS_radio_button : u.PTT_DTR_radio_button)->setChecked (true);
    u.PTT_port_combo_box->setEditText (same_port ? "/dev/test-cat" : "/dev/test-ptt");
    for (int i = 0; i != 3; ++i)
      {
        u.rig_combo_box->setCurrentText (network_rig_);
        QVERIFY (u.PTT_RTS_radio_button->isEnabled ());
        u.rig_combo_box->setCurrentText (serial_rig_);
        QCOMPARE (u.CAT_port_combo_box->currentText (), QString {"/dev/test-cat"});
        QCOMPARE (u.PTT_RTS_radio_button->isEnabled (), !(same_port && hardware));
        QCOMPARE (u.force_DTR_combo_box->isEnabled (), !(same_port && !rts));
        QCOMPARE (u.force_RTS_combo_box->isEnabled (), !hardware && !(same_port && rts));
        dialog ().set_rig_invariants ();
        QCOMPARE (u.PTT_RTS_radio_button->isEnabled (), !(same_port && hardware));
        QCOMPARE (u.force_DTR_combo_box->isEnabled (), !(same_port && !rts));
        QCOMPARE (u.force_RTS_combo_box->isEnabled (), !hardware && !(same_port && rts));
      }
  }

  void editablePortsUpdateWithoutActivation ()
  {
    auto& u = ui ();
    QSignalSpy activated {u.PTT_port_combo_box, QOverload<int>::of (&QComboBox::activated)};
    QVERIFY (!u.force_DTR_combo_box->isEnabled ());
    u.PTT_port_combo_box->lineEdit ()->selectAll ();
    QTest::keyClicks (u.PTT_port_combo_box->lineEdit (), "/dev/typed-port");
    QCOMPARE (activated.count (), 0);
    QVERIFY (u.force_DTR_combo_box->isEnabled ());
    u.CAT_port_combo_box->setEditText ("/dev/typed-port");
    QVERIFY (!u.force_DTR_combo_box->isEnabled ());
    u.CAT_handshake_hardware_radio_button->setChecked (true);
    QVERIFY (!u.PTT_RTS_radio_button->isEnabled ());
    u.PTT_port_combo_box->setCurrentText ("/dev/separate-port");
    QVERIFY (u.PTT_RTS_radio_button->isEnabled ());
    QVERIFY (!u.force_RTS_combo_box->isEnabled ());
  }

  void validationRefreshesBlockedProgrammaticChanges_data ()
  {
    QTest::addColumn<QString> ("port");
    QTest::newRow ("unsupported proxy") << QString {"CAT"};
    QTest::newRow ("USB is not serial PTT") << QString {"USB"};
    QTest::newRow ("empty") << QString {};
    QTest::newRow ("whitespace") << QString {"   "};
  }

  void validationRefreshesBlockedProgrammaticChanges ()
  {
    QFETCH (QString, port);
    auto& u = ui ();
    {
      QSignalBlocker blocked {u.PTT_port_combo_box};
      u.PTT_port_combo_box->setEditText (port);
    }
    QCOMPARE (dialog ().validate_radio_settings (), RadioValidationError::invalid_ptt_port);
    QVERIFY (!dialog ().rig_active_);
    QCOMPARE (dialog ().rig_params_.ptt_port, QString {"/dev/test-cat"});
  }

  void cancelRestoresSavedPorts ()
  {
    auto& u = ui ();
    u.CAT_port_combo_box->setEditText ("/dev/edited-cat");
    u.PTT_port_combo_box->setEditText ("/dev/edited-ptt");
    u.configuration_dialog_button_box->button (QDialogButtonBox::Cancel)->click ();
    QCOMPARE (u.CAT_port_combo_box->currentText (), QString {"/dev/test-cat"});
    QCOMPARE (u.PTT_port_combo_box->currentText (), QString {"/dev/test-cat"});
    QVERIFY (!u.force_DTR_combo_box->isEnabled ());
  }

  void validationRefreshesHandshakeAfterBlockedRigChange ()
  {
    auto& u = ui ();
    u.rig_combo_box->setCurrentText (network_rig_);
    u.CAT_handshake_hardware_radio_button->setChecked (true);
    u.PTT_RTS_radio_button->setChecked (true);
    QVERIFY (u.PTT_RTS_radio_button->isEnabled ());
    {
      QSignalBlocker blocked {u.rig_combo_box};
      u.rig_combo_box->setCurrentText (serial_rig_);
    }
    QCOMPARE (dialog ().validate_radio_settings (), RadioValidationError::invalid_ptt_method);
    QCOMPARE (u.CAT_port_combo_box->currentText (), u.PTT_port_combo_box->currentText ());
    QVERIFY (!u.PTT_RTS_radio_button->isEnabled ());
    QVERIFY (!u.force_RTS_combo_box->isEnabled ());
  }

  // voce 729, da WSJT-X 38ac914d9: da una radio in rete a «None», l'indirizzo non diventa la porta seriale
  void noneAfterNetworkRigKeepsSerialPortOnAccept ()
  {
    auto& u = ui ();
    u.rig_combo_box->setCurrentText (network_rig_);
    QCOMPARE (u.CAT_port_combo_box->currentText (), QString {"localhost:4532"});
    u.rig_combo_box->setCurrentText ("None");
    u.PTT_VOX_radio_button->setChecked (true);
    dialog ().accept ();
    QCOMPARE (dialog ().result (), int (QDialog::Accepted));
    QCOMPARE (settings_->value ("Configuration/CATSerialPort").toString (), QString {"/dev/test-cat"});
    u.rig_combo_box->setCurrentText (serial_rig_);
    QCOMPARE (u.CAT_port_combo_box->currentText (), QString {"/dev/test-cat"});
  }

  void noneRetainsSerialPortSelection ()
  {
    auto& u = ui ();
    u.CAT_port_combo_box->setEditText ("/dev/edited-cat");
    u.rig_combo_box->setCurrentText ("None");
    u.rig_combo_box->setCurrentText (serial_rig_);
    QCOMPARE (u.CAT_port_combo_box->currentText (), QString {"/dev/edited-cat"});
  }

  void destructionCancelsDeferredFileInformation ()
  {
    configuration_.reset ();
    QTest::qWait (3000);
  }

  void combinedHistoryPreservesLookupSemantics ()
  {
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    auto const primary = history.filePath ("nbmodes_log.adi");
    auto const supplemental = history.filePath ("station.adi");
    QByteArray const primary_record {"<call:5>K1ABC<gridsquare:6>FN42aa<band:3>20m<mode:3>FT8<eor>"};
    QByteArray const supplemental_records {primary_record
      + "<call:5>DL1AA<gridsquare:6>JO31bb<band:3>40m<mode:4>MFSK<submode:3>FT4<eor>"
        "<call:5>K2XYZ<gridsquare:4>FN31<band:3>20m<mode:3>FT8<eor>"};
    QVERIFY (writeHistoryFile (primary, primary_record));
    QVERIFY (writeHistoryFile (supplemental, supplemental_records));
    dialog ().supplemental_history_files_ = QStringList {supplemental};

    WorkedBefore worked {configuration_.get ()};
    QSignalSpy finished {&worked, &WorkedBefore::finished_loading};
    QTRY_COMPARE (finished.count (), 1);
    QCOMPARE (finished.at (0).at (0).toInt (), 3);
    QVERIFY (finished.at (0).at (2).toString ().isEmpty ());
    QVERIFY (worked.call_worked ("k1abc", "ft8", "20m"));
    QVERIFY (worked.call_worked ("DL1AA", "FT4", "40m"));
    QVERIFY (worked.call_worked ("K2XYZ", {}, {}));
    QVERIFY (!worked.call_worked ("DL1AA", "FT8", "40m"));
    QVERIFY (!worked.call_worked ("K1ABC", "FT8", "40m"));
    QVERIFY (worked.grid_worked ("JO31cc", "FT4", "40m"));
    QVERIFY (worked.country_worked ("Germany", "FT4", "40m", AD1CCty::EntityView::DXCC));
    QVERIFY (worked.continent_worked (AD1CCty::Continent::NA, "FT8", "20m"));
    QVERIFY (worked.CQ_zone_worked (14, "FT4", "40m"));
    QVERIFY (worked.ITU_zone_worked (28, "FT4", "40m"));
  }

  void historySourcesNormalizeLexicallyAndResolveAliasesWhenLoading ()
  {
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    auto const primary = history.filePath ("nbmodes_log.adi");
    auto const source = history.filePath ("station.adi");
    auto const missing = history.filePath ("unavailable.adi");
    QVERIFY (writeHistoryFile (primary, "<call:5>K1ABC<band:3>20m<mode:3>FT8<eor>"));
    QVERIFY (writeHistoryFile (source, "<call:5>DL1AA<band:3>40m<mode:3>FT8<eor>"));
    QStringList files {primary, source, history.filePath ("./station.adi"), missing, missing};
    QStringList expected {source, missing};
#ifndef Q_OS_WIN
    auto const alias = history.filePath ("alias.adi");
    auto const primary_alias = history.filePath ("primary-alias.adi");
    QVERIFY (QFile::link (source, alias));
    QVERIFY (QFile::link (primary, primary_alias));
    files.append (alias);
    files.append (primary_alias);
    expected.append (alias);
    expected.append (primary_alias);
#endif
    QCOMPARE (WorkedBefore::normalize_history_files (files, primary), expected);
    dialog ().supplemental_history_files_ = expected;
    WorkedBefore worked {configuration_.get ()};
    QSignalSpy finished {&worked, &WorkedBefore::finished_loading};
    QTRY_COMPARE (finished.count (), 1);
    QCOMPARE (finished.at (0).at (0).toInt (), 2);
    QVERIFY (worked.call_worked ("K1ABC", "FT8", "20m"));
    QVERIFY (worked.call_worked ("DL1AA", "FT8", "40m"));
    QVERIFY (worked.load_status ().contains ("2 of 3 files loaded"));
    QVERIFY (worked.load_errors ().contains (QDir::toNativeSeparators (missing)));
    QCOMPARE (configuration_->supplemental_history_files (), expected);
  }

  void supplementalRemovalAndLoggingLeaveSourceUntouched ()
  {
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    auto const supplemental = history.filePath ("station.adi");
    QByteArray const contents {"<call:5>DL1AA<band:3>40m<mode:3>FT8<eor>"};
    QVERIFY (writeHistoryFile (supplemental, contents));
    dialog ().supplemental_history_files_ = QStringList {supplemental};
    WorkedBefore worked {configuration_.get ()};
    QSignalSpy finished {&worked, &WorkedBefore::finished_loading};
    QTRY_COMPARE (finished.count (), 1);
    QVERIFY (worked.call_worked ("DL1AA", {}, {}));
    QByteArray const new_record {"<call:5>K3NEW<gridsquare:4>FN20<band:3>20m<mode:3>FT8"};
    QVERIFY (worked.add ("K3NEW", "FN20", "20m", "FT8", new_record));
    QCOMPARE (historyFileContents (supplemental), contents);
    QVERIFY (historyFileContents (worked.path ()).contains (new_record));

    dialog ().supplemental_history_files_.clear ();
    worked.reload ();
    QTRY_COMPARE (finished.count (), 2);
    QVERIFY (!worked.call_worked ("DL1AA", {}, {}));
    QVERIFY (worked.call_worked ("K3NEW", "FT8", "20m"));
    QCOMPARE (historyFileContents (supplemental), contents);
  }

  void partialHistoryIdentifiesFailedSources ()
  {
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    auto const readable = history.filePath ("readable.adi");
    auto const missing = history.filePath ("missing.adi");
    auto const malformed = history.filePath ("malformed.adi");
    auto const unreadable = history.filePath ("directory.adi");
    QVERIFY (writeHistoryFile (readable, "<call:5>K1ABC<band:3>20m<mode:3>FT8<eor>"));
    QVERIFY (writeHistoryFile (malformed, "not an ADIF export"));
    QVERIFY (QDir {}.mkpath (unreadable));
    dialog ().supplemental_history_files_ = QStringList {readable, missing, malformed, unreadable};
    WorkedBefore worked {configuration_.get ()};
    QSignalSpy finished {&worked, &WorkedBefore::finished_loading};
    QTRY_COMPARE (finished.count (), 1);
    QCOMPARE (finished.at (0).at (0).toInt (), 1);
    auto const error = finished.at (0).at (2).toString ();
    QVERIFY2 (error.contains (QDir::toNativeSeparators (missing)), qPrintable (error));
    QVERIFY2 (error.contains (QDir::toNativeSeparators (malformed)), qPrintable (error));
    QVERIFY2 (error.contains (QDir::toNativeSeparators (unreadable)), qPrintable (error));
    QCOMPARE (worked.load_errors (), error);
    QVERIFY (worked.call_worked ("K1ABC", "FT8", "20m"));
    QCOMPARE (configuration_->supplemental_history_files ().size (), 4);

    dialog ().supplemental_history_files_ = QStringList {missing};
    worked.reload ();
    QTRY_COMPARE (finished.count (), 2);
    QCOMPARE (finished.at (1).at (0).toInt (), 0);
    QVERIFY (worked.load_errors ().contains (QDir::toNativeSeparators (missing)));
    QVERIFY (!worked.call_worked ("K1ABC", {}, {}));

    dialog ().supplemental_history_files_.clear ();
    worked.reload ();
    QTRY_COMPARE (finished.count (), 3);
    QCOMPARE (finished.at (2).at (0).toInt (), 0);
    QVERIFY (finished.at (2).at (2).toString ().isEmpty ());
    QVERIFY (worked.load_errors ().isEmpty ());
    QVERIFY (!worked.call_worked ("K1ABC", {}, {}));
  }

  void folderHistoryDiscoversCurrentFilesAndOptionalSubfolders ()
  {
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    auto const exports = history.filePath ("exports");
    auto const nested = exports + "/2026";
    QVERIFY (QDir {}.mkpath (nested));
    auto const immediate = exports + "/station.adi";
    auto const mixed_case = exports + "/contest.AdIf";
    auto const nested_file = nested + "/activation.ADI";
    QVERIFY (writeHistoryFile (immediate, "<call:5>K1ABC<band:3>20m<mode:3>FT8<eor>"));
    QVERIFY (writeHistoryFile (mixed_case, "<call:5>DL1AA<band:3>40m<mode:3>FT8<eor>"));
    QVERIFY (writeHistoryFile (nested_file, "<call:5>K2XYZ<band:3>20m<mode:3>FT8<eor>"));
    QVERIFY (writeHistoryFile (exports + "/notes.txt", "<call:5>K4TXT<eor>"));
#ifndef Q_OS_WIN
    QVERIFY (writeHistoryFile (exports + "/.hidden.adi", "<call:5>K4HID<eor>"));
    QVERIFY (QDir {}.mkpath (exports + "/.archive"));
    QVERIFY (writeHistoryFile (exports + "/.archive/backup.adi", "<call:5>K4BAK<eor>"));
#endif
    HistoryFolder const folder {exports};
    QVERIFY (!folder.include_subfolders);
    dialog ().supplemental_history_folders_ = HistoryFolders {folder};
    WorkedBefore worked {configuration_.get ()};
    QSignalSpy finished {&worked, &WorkedBefore::finished_loading};
    QTRY_COMPARE (finished.count (), 1);
    QCOMPARE (finished.at (0).at (0).toInt (), 2);
    QVERIFY (worked.call_worked ("K1ABC", "FT8", "20m"));
    QVERIFY (worked.call_worked ("DL1AA", "FT8", "40m"));
    QVERIFY (!worked.call_worked ("K2XYZ", {}, {}));
    QVERIFY (worked.load_errors ().isEmpty ());
    QVERIFY (worked.load_status ().contains ("This folder only"));
    QVERIFY (worked.load_status ().contains ("2 matching files"));

    dialog ().supplemental_history_folders_.first ().include_subfolders = true;
    worked.reload ();
    QTRY_COMPARE (finished.count (), 2);
    QCOMPARE (finished.at (1).at (0).toInt (), 3);
    QVERIFY (worked.call_worked ("K2XYZ", "FT8", "20m"));
    QVERIFY (!worked.call_worked ("K4TXT", {}, {}));
    QVERIFY (!worked.call_worked ("K4HID", {}, {}));
    QVERIFY (!worked.call_worked ("K4BAK", {}, {}));
    QVERIFY (worked.load_status ().contains ("Includes subfolders"));

    QVERIFY (QFile::remove (immediate));
    QVERIFY (QDir {}.mkpath (exports + "/2027/new"));
    QVERIFY (writeHistoryFile (exports + "/2027/new/activation.adif", "<call:5>K3NEW<eor>"));
    QVERIFY (worked.call_worked ("K1ABC", {}, {}));
    QVERIFY (!worked.call_worked ("K3NEW", {}, {}));
    worked.reload ();
    QTRY_COMPARE (finished.count (), 3);
    QCOMPARE (finished.at (2).at (0).toInt (), 3);
    QVERIFY (!worked.call_worked ("K1ABC", {}, {}));
    QVERIFY (worked.call_worked ("K3NEW", {}, {}));
  }

  void overlappingHistoryFoldersLoadEachFileOnceAndStayReadOnly ()
  {
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    auto const nested = history.filePath ("exports");
    QVERIFY (QDir {}.mkpath (nested));
    auto const source = nested + "/station.adi";
    QByteArray const contents {"<call:5>DL1AA<band:3>40m<mode:3>FT8<eor>"};
    QVERIFY (writeHistoryFile (source, contents));
    QVERIFY (writeHistoryFile (history.filePath ("nbmodes_log.adi"), "<call:5>K1ABC<eor>"));
    dialog ().supplemental_history_files_ = QStringList {source};
    dialog ().supplemental_history_folders_ = HistoryFolders {{history.path (), true}, {nested, false}};
    WorkedBefore worked {configuration_.get ()};
    QSignalSpy finished {&worked, &WorkedBefore::finished_loading};
    QTRY_COMPARE (finished.count (), 1);
    QCOMPARE (finished.at (0).at (0).toInt (), 2);
    QVERIFY2 (worked.load_status ().contains ("; 2 files loaded."), qPrintable (worked.load_status ()));
    QVERIFY (worked.load_errors ().isEmpty ());
    QVERIFY (worked.add ("K3NEW", "FN20", "20m", "FT8",
                        "<call:5>K3NEW<gridsquare:4>FN20<band:3>20m<mode:3>FT8"));
    QCOMPARE (historyFileContents (source), contents);

    dialog ().supplemental_history_folders_.clear ();
    worked.reload ();
    QTRY_COMPARE (finished.count (), 2);
    QVERIFY (worked.call_worked ("DL1AA", {}, {}));
    QVERIFY (worked.call_worked ("K3NEW", {}, {}));
    QCOMPARE (configuration_->supplemental_history_files (), QStringList {source});
    dialog ().supplemental_history_files_.clear ();
    worked.reload ();
    QTRY_COMPARE (finished.count (), 3);
    QVERIFY (!worked.call_worked ("DL1AA", {}, {}));
    QVERIFY (worked.call_worked ("K3NEW", {}, {}));
    QCOMPARE (historyFileContents (source), contents);
  }

  void folderHistoryDistinguishesEmptyMissingAndMalformedSources ()
  {
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    auto const empty = history.filePath ("empty");
    auto const exports = history.filePath ("exports");
    auto const missing = history.filePath ("disconnected");
    QVERIFY (QDir {}.mkpath (empty));
    QVERIFY (QDir {}.mkpath (exports));
    auto const good = exports + "/good.adi";
    auto const bad = exports + "/broken.adif";
    QVERIFY (writeHistoryFile (good, "<call:5>K1ABC<eor>"));
    QByteArray const damaged {"<call:5>K2BAD<eor><call:99>truncated"};
    QVERIFY (writeHistoryFile (bad, damaged));
    dialog ().supplemental_history_folders_ = HistoryFolders {{empty, false}};
    WorkedBefore worked {configuration_.get ()};
    QSignalSpy finished {&worked, &WorkedBefore::finished_loading};
    QTRY_COMPARE (finished.count (), 1);
    QVERIFY (worked.load_errors ().isEmpty ());
    QVERIFY (worked.load_status ().contains (QDir::toNativeSeparators (empty)));
    QVERIFY (worked.load_status ().contains ("0 matching files"));

    dialog ().supplemental_history_folders_ = HistoryFolders {{empty, false}, {exports, false}, {missing, true}};
    worked.reload ();
    QTRY_COMPARE (finished.count (), 2);
    QCOMPARE (finished.at (1).at (0).toInt (), 2);
    QVERIFY (worked.call_worked ("K1ABC", {}, {}));
    QVERIFY (worked.call_worked ("K2BAD", {}, {}));
    QVERIFY (!worked.call_worked ("TRUNCATED", {}, {}));
    QCOMPARE (historyFileContents (bad), damaged);
    QVERIFY (worked.load_errors ().contains (QDir::toNativeSeparators (bad)));
    QVERIFY (worked.load_errors ().contains (QDir::toNativeSeparators (missing)));
    QVERIFY (!worked.load_errors ().contains (QDir::toNativeSeparators (empty)));
    QVERIFY2 (worked.load_status ().contains ("1 of 2 files loaded"), qPrintable (worked.load_status ()));
    QVERIFY (worked.load_status ().contains ("1 incomplete; 0 failed."));
    QVERIFY (worked.load_status ().contains ("Directory discovery failures: 1"));
    QCOMPARE (configuration_->supplemental_history_folders ().size (), 3);

    QVERIFY (QDir {}.mkpath (missing));
    QVERIFY (writeHistoryFile (missing + "/returned.adi", "<call:5>K3NEW<eor>"));
    QVERIFY (QFile::remove (bad));
    worked.reload ();
    QTRY_COMPARE (finished.count (), 3);
    QVERIFY (worked.load_errors ().isEmpty ());
    QCOMPARE (finished.at (2).at (0).toInt (), 2);
    QVERIFY (worked.call_worked ("K1ABC", {}, {}));
    QVERIFY (worked.call_worked ("K3NEW", {}, {}));
    QVERIFY (!worked.call_worked ("K2BAD", {}, {}));
  }

  void folderHistoryReportsUnreadableDirectories ()
  {
#ifdef Q_OS_WIN
    QSKIP ("QFile permissions do not control directory ACL traversal on Windows.");
#else
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    auto const exports = history.filePath ("exports");
    auto const locked = exports + "/locked";
    QVERIFY (QDir {}.mkpath (locked));
    QVERIFY (writeHistoryFile (exports + "/good.adi", "<call:5>K1ABC<eor>"));
    QVERIFY (writeHistoryFile (locked + "/hidden.adi", "<call:5>K2HID<eor>"));
    auto const permissions = QFile::permissions (locked);
    QVERIFY (QFile::setPermissions (locked, {}));
    bool const inaccessible = !QFileInfo {locked}.isReadable ();
    if (!inaccessible)
      {
        QFile::setPermissions (locked, permissions);
        QSKIP ("This account can still read directories without read permission.");
      }
    dialog ().supplemental_history_folders_ = HistoryFolders {{exports, true}, {locked, false}};
    WorkedBefore worked {configuration_.get ()};
    QSignalSpy finished {&worked, &WorkedBefore::finished_loading};
    bool const completed = finished.wait (5000);
    QVERIFY (QFile::setPermissions (locked, permissions));
    QVERIFY (completed);
    QVERIFY (worked.call_worked ("K1ABC", {}, {}));
    QVERIFY (!worked.call_worked ("K2HID", {}, {}));
    QVERIFY (worked.load_errors ().contains (QDir::toNativeSeparators (locked)));
    QVERIFY (worked.load_status ().contains ("Directory discovery failures:"));
#endif
  }

  void folderHistorySkipsDirectorySymlinksAndDeduplicatesFileAliases ()
  {
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    auto const exports = history.filePath ("exports");
    auto const outside = history.filePath ("outside");
    auto const root_alias = history.filePath ("export-alias");
    QVERIFY (QDir {}.mkpath (exports));
    QVERIFY (QDir {}.mkpath (outside));
    auto const primary = history.filePath ("nbmodes_log.adi");
    auto const source = exports + "/station.adi";
    QVERIFY (writeHistoryFile (primary, "<call:5>K1ABC<eor>"));
    QVERIFY (writeHistoryFile (source, "<call:5>DL1AA<eor>"));
    QVERIFY (writeHistoryFile (outside + "/excluded.adi", "<call:5>K2OUT<eor>"));
    if (!createHistorySymlink (exports, root_alias, true))
      QSKIP ("Creating filesystem directory symlinks is unavailable.");
    QVERIFY (createHistorySymlink (outside, exports + "/outside-link", true));
    QVERIFY (createHistorySymlink (exports, exports + "/loop", true));
    if (!createHistorySymlink (source, exports + "/alias.adif", false))
      QSKIP ("Creating filesystem file symlinks is unavailable.");
    QVERIFY (createHistorySymlink (primary, exports + "/primary.adi", false));
    dialog ().supplemental_history_files_ = QStringList {source};
    dialog ().supplemental_history_folders_ = HistoryFolders {{root_alias, true}, {exports, true}};
    WorkedBefore worked {configuration_.get ()};
    QSignalSpy finished {&worked, &WorkedBefore::finished_loading};
    QTRY_COMPARE (finished.count (), 1);
    QCOMPARE (finished.at (0).at (0).toInt (), 2);
    QVERIFY (worked.call_worked ("K1ABC", {}, {}));
    QVERIFY (worked.call_worked ("DL1AA", {}, {}));
    QVERIFY (!worked.call_worked ("K2OUT", {}, {}));
    QVERIFY2 (worked.load_status ().contains ("; 2 files loaded."), qPrintable (worked.load_status ()));
    QVERIFY (worked.load_errors ().isEmpty ());
    QCOMPARE (configuration_->supplemental_history_folders ().first ().path, root_alias);
  }

  void newerHistorySelectionSupersedesQueuedCompletion ()
  {
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    auto const old_folder = history.filePath ("old");
    auto const new_folder = history.filePath ("new");
    QVERIFY (QDir {}.mkpath (old_folder));
    QVERIFY (QDir {}.mkpath (new_folder));
    auto const old_source = old_folder + "/old.adi";
    auto const new_source = new_folder + "/new.adi";
    QVERIFY (writeHistoryFile (old_source, "<call:5>DL1AA<band:3>40m<mode:3>FT8<eor>"));
    QVERIFY (writeHistoryFile (new_source, "<call:5>K1ABC<band:3>20m<mode:3>FT8<eor>"));
    dialog ().supplemental_history_folders_ = HistoryFolders {{old_folder, false}};
    WorkedBefore worked {configuration_.get ()};
    QSignalSpy finished {&worked, &WorkedBefore::finished_loading};
    dialog ().supplemental_history_folders_ = HistoryFolders {{new_folder, false}};
    worked.reload ();
    worked.reload ();
    QTRY_COMPARE (finished.count (), 1);
    QVERIFY (!worked.call_worked ("DL1AA", {}, {}));
    QVERIFY (worked.call_worked ("K1ABC", "FT8", "20m"));
    QCOMPARE (finished.at (0).at (0).toInt (), 1);
  }

  void loggedQsoSurvivesCompletedScanAwaitingDelivery ()
  {
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    QVERIFY (writeHistoryFile (history.filePath ("nbmodes_log.adi"),
                              "<call:5>K1ABC<band:3>20m<mode:3>FT8<eor>"));
    QVERIFY (writeHistoryFile (history.filePath ("station.adi"),
                              "<call:5>DL1AA<band:3>40m<mode:3>FT8<eor>"));
    dialog ().supplemental_history_folders_ = HistoryFolders {{history.path (), false}};
    WorkedBefore worked {configuration_.get ()};
    QSignalSpy finished {&worked, &WorkedBefore::finished_loading};
    QVERIFY (QThreadPool::globalInstance ()->waitForDone (5000));
    QCOMPARE (finished.count (), 0);
    QVERIFY (worked.add ("K3NEW", "FN20", "20m", "FT8",
                        "<call:5>K3NEW<gridsquare:4>FN20<band:3>20m<mode:3>FT8"));
    QTRY_COMPARE (finished.count (), 1);
    QVERIFY (worked.call_worked ("K1ABC", "FT8", "20m"));
    QVERIFY (worked.call_worked ("K3NEW", "FT8", "20m"));
    QVERIFY (worked.call_worked ("DL1AA", "FT8", "40m"));
    QCOMPARE (finished.at (0).at (0).toInt (), 3);
  }

  void reentrantReloadPreservesCompletionErrors ()
  {
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    auto const missing = history.filePath ("missing.adi");
    auto const readable = history.filePath ("readable.adi");
    QVERIFY (writeHistoryFile (readable, "<call:5>K1ABC<band:3>20m<mode:3>FT8<eor>"));
    dialog ().supplemental_history_files_ = QStringList {missing};
    WorkedBefore worked {configuration_.get ()};
    int completions {0};
    QString error_after_reload;
    connect (&worked, &WorkedBefore::finished_loading, &worked,
             [&] (int, QString, QString const& error) {
               if (++completions == 1)
                 {
                   dialog ().supplemental_history_files_ = QStringList {readable};
                   worked.reload ();
                   error_after_reload = error;
                 }
             });
    QSignalSpy finished {&worked, &WorkedBefore::finished_loading};
    QTRY_COMPARE (finished.count (), 2);
    QVERIFY (error_after_reload.contains (QDir::toNativeSeparators (missing)));
    QVERIFY (finished.at (0).at (2).toString ().contains (QDir::toNativeSeparators (missing)));
    QVERIFY (finished.at (1).at (2).toString ().isEmpty ());
    QVERIFY (worked.call_worked ("K1ABC", "FT8", "20m"));
  }

  void supplementalSettingsRequireAcceptanceAndRestore ()
  {
    auto const source = directory_.filePath ("unavailable-station-history.adi");
    auto& d = dialog ();
    ui ().rig_combo_box->setCurrentText ("None");
    d.rig_params_ = d.gather_rig_data ();
    QSignalSpy changed {configuration_.get (), &Configuration::supplemental_history_sources_changed};
    d.next_supplemental_history_files_ = QStringList {source};
    QVERIFY (configuration_->supplemental_history_files ().isEmpty ());
    d.reject ();
    QVERIFY (d.next_supplemental_history_files_.isEmpty ());
    QCOMPARE (changed.count (), 0);

    auto const primary = writable_file_path (configuration_->writeable_data_dir (), "nbmodes_log.adi");
    d.next_supplemental_history_files_ = QStringList {source, source, primary};
    d.accept ();
    QCOMPARE (configuration_->supplemental_history_files (), QStringList {source});
    QCOMPARE (changed.count (), 1);
    d.accept ();
    QCOMPARE (changed.count (), 1);
    configuration_.reset ();
    settings_->sync ();
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    QCOMPARE (configuration_->supplemental_history_files (), QStringList {source});
    QCOMPARE (dialog ().next_supplemental_history_files_, QStringList {source});
  }

  void adifLogLocationRequiresAcceptanceAndRestore ()
  {
    auto const default_log = writable_file_path (configuration_->writeable_data_dir (), "nbmodes_log.adi");
    auto const shared_log = QDir::cleanPath (directory_.filePath ("shared/our_log.adi"));
    auto& d = dialog ();
    ui ().rig_combo_box->setCurrentText ("None");
    d.rig_params_ = d.gather_rig_data ();
    QSignalSpy changed {configuration_.get (), &Configuration::supplemental_history_sources_changed};
    QCOMPARE (configuration_->adif_log_file_path (), default_log);
    d.next_adif_log_file_ = shared_log;
    d.reject ();
    QVERIFY (d.next_adif_log_file_.isEmpty ());
    QCOMPARE (configuration_->adif_log_file_path (), default_log);
    QCOMPARE (changed.count (), 0);

    {
      WorkedBefore worked {configuration_.get ()};
      QSignalSpy finished {&worked, &WorkedBefore::finished_loading};
      QTRY_COMPARE (finished.count (), 1);
      QCOMPARE (worked.path (), default_log);
      d.next_adif_log_file_ = shared_log;
      d.next_supplemental_history_files_ = QStringList {shared_log};
      d.accept ();
      QTRY_COMPARE (worked.path (), shared_log);
      QByteArray const record {"<call:5>K3NEW<gridsquare:4>FN20<band:3>20m<mode:3>FT8"};
      QVERIFY (worked.add ("K3NEW", "FN20", "20m", "FT8", record));
      QVERIFY (QFile::exists (shared_log));
    }
    QCOMPARE (configuration_->adif_log_file_path (), shared_log);
    QCOMPARE (changed.count (), 1);
    // the chosen log is the primary, so it is not also kept as a history source
    QVERIFY (configuration_->supplemental_history_files ().isEmpty ());
    d.accept ();
    QCOMPARE (changed.count (), 1);

    configuration_.reset ();
    settings_->sync ();
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    QCOMPARE (configuration_->adif_log_file_path (), shared_log);
    QCOMPARE (dialog ().next_adif_log_file_, shared_log);
  }

  void folderSettingsRequireAcceptanceAndPreserveIndependentScopes ()
  {
    auto const exports = directory_.filePath ("unavailable-exports");
    auto const archive = directory_.filePath ("archive");
    auto const source = directory_.filePath ("explicit.adi");
    HistoryFolders const expected {{exports, false}, {archive, true}};
    auto& d = dialog ();
    ui ().rig_combo_box->setCurrentText ("None");
    d.rig_params_ = d.gather_rig_data ();
    QSignalSpy changed {configuration_.get (), &Configuration::supplemental_history_sources_changed};
    QVERIFY (configuration_->supplemental_history_folders ().isEmpty ());
    d.next_supplemental_history_folders_ = expected;
    d.reject ();
    QVERIFY (d.next_supplemental_history_folders_.isEmpty ());
    QCOMPARE (changed.count (), 0);

    d.next_supplemental_history_folders_ = HistoryFolders {{exports, false}, {exports + "/.", true}, {archive, true}};
    d.next_supplemental_history_files_ = QStringList {source};
    d.accept ();
    QVERIFY (configuration_->supplemental_history_folders () == expected);
    QCOMPARE (configuration_->supplemental_history_files (), QStringList {source});
    QCOMPARE (changed.count (), 1);
    d.accept ();
    QCOMPARE (changed.count (), 1);
    d.next_supplemental_history_folders_.first ().include_subfolders = true;
    d.accept ();
    QCOMPARE (changed.count (), 2);
    QVERIFY (configuration_->supplemental_history_folders ().first ().include_subfolders);
    d.next_supplemental_history_folders_ = expected;
    d.accept ();
    QCOMPARE (changed.count (), 3);
    configuration_.reset ();
    settings_->sync ();
    QCOMPARE (settings_->value ("Configuration/SupplementalHistoryFolders/size").toInt (), 2);
    QCOMPARE (settings_->value ("Configuration/SupplementalHistoryFolders/1/Path").toString (), exports);
    QCOMPARE (settings_->value ("Configuration/SupplementalHistoryFolders/1/IncludeSubfolders").toBool (), false);
    QCOMPARE (settings_->value ("Configuration/SupplementalHistoryFolders/2/IncludeSubfolders").toBool (), true);
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    QVERIFY (configuration_->supplemental_history_folders () == expected);
    QVERIFY (dialog ().next_supplemental_history_folders_ == expected);
    QCOMPARE (configuration_->supplemental_history_files (), QStringList {source});
  }

  void folderSettingsWithoutRecursionFlagStayNonrecursive ()
  {
    configuration_.reset ();
    auto const path = directory_.filePath ("unavailable-exports");
    settings_->beginWriteArray ("Configuration/SupplementalHistoryFolders", 1);
    settings_->setArrayIndex (0);
    settings_->setValue ("Path", path);
    settings_->endArray ();
    configuration_.reset (new Configuration {&network_, QDir {directory_.path ()}, settings_.get (), nullptr});
    QCOMPARE (configuration_->supplemental_history_folders ().size (), 1);
    QCOMPARE (configuration_->supplemental_history_folders ().first ().path, path);
    QVERIFY (!configuration_->supplemental_history_folders ().first ().include_subfolders);
    QVERIFY (configuration_->supplemental_history_files ().isEmpty ());
  }

  void historyFolderScopeSelectionAndDialogCancellation ()
  {
    auto& d = dialog ();
    auto const source = directory_.filePath ("explicit.adi");
    auto const exports = directory_.filePath ("exports");
    auto const archive = directory_.filePath ("archive");
    HistoryFolders const saved {{exports, false}, {archive, true}};
    d.supplemental_history_files_ = QStringList {source};
    d.next_supplemental_history_files_ = QStringList {source};
    d.supplemental_history_folders_ = saved;
    d.next_supplemental_history_folders_ = saved;
    QSignalSpy changed {configuration_.get (), &Configuration::supplemental_history_sources_changed};
    auto edit_scope = [&] (QDialog& nested) {
        auto sources = nested.findChild<QListWidget *> ("history_sources_list");
        auto recursive = nested.findChild<QCheckBox *> ("history_include_subfolders");
        QVERIFY (sources);
        QVERIFY (recursive);
        QCOMPARE (sources->count (), 3);
        QVERIFY (!recursive->isTristate ());
        QVERIFY (!recursive->isEnabled ());
        QVERIFY (!recursive->isChecked ());
        QVERIFY (!recursive->accessibleName ().isEmpty ());
        QVERIFY (recursive->accessibleDescription ().contains ("beneath the selected folder"));
        auto first = sources->item (1);
        auto second = sources->item (2);
        QVERIFY (first->data (Qt::UserRole + 1).toBool ());
        QVERIFY (!sources->item (0)->data (Qt::UserRole + 1).toBool ());
        QCOMPARE (first->data (Qt::UserRole).toString (), exports);
        QVERIFY (first->text ().contains ("Folder — "));
        QVERIFY (first->text ().contains ("This folder only"));
        sources->setCurrentRow (1);
        QVERIFY (recursive->isEnabled ());
        QVERIFY (!recursive->isChecked ());
        recursive->setFocus ();
        QTest::keyClick (recursive, Qt::Key_Space);
        QVERIFY (recursive->isChecked ());
        QVERIFY (first->data (Qt::UserRole + 2).toBool ());
        QVERIFY (first->text ().contains ("Includes subfolders"));
        QCOMPARE (first->data (Qt::AccessibleTextRole).toString (), first->text ());
        QCOMPARE (first->toolTip (), first->text ());
        sources->setCurrentRow (0);
        QVERIFY (!recursive->isEnabled ());
        QVERIFY (!recursive->isChecked ());
        QVERIFY (first->data (Qt::UserRole + 2).toBool ());
        sources->setCurrentRow (2);
        QVERIFY (recursive->isEnabled ());
        QVERIFY (recursive->isChecked ());
        first->setSelected (true);
        QVERIFY (!recursive->isEnabled ());
        QVERIFY (!recursive->isChecked ());
        QVERIFY (first->data (Qt::UserRole + 2).toBool ());
        QVERIFY (second->data (Qt::UserRole + 2).toBool ());
        sources->clearSelection ();
        QVERIFY (!recursive->isEnabled ());
        QVERIFY (!recursive->isChecked ());
      };
    QVERIFY (inspectHistoryDialog (edit_scope));
    QVERIFY (d.next_supplemental_history_folders_ == saved);
    QVERIFY (configuration_->supplemental_history_folders () == saved);
    QVERIFY (inspectHistoryDialog (edit_scope, true));
    QVERIFY (d.next_supplemental_history_folders_.first ().include_subfolders);
    QVERIFY (configuration_->supplemental_history_folders () == saved);
    QCOMPARE (changed.count (), 0);
    d.reject ();
    QVERIFY (d.next_supplemental_history_folders_ == saved);

    QVERIFY (inspectHistoryDialog ([&] (QDialog& nested) {
        auto sources = nested.findChild<QListWidget *> ("history_sources_list");
        auto remove = nested.findChild<QPushButton *> ("history_remove");
        QVERIFY (sources);
        QVERIFY (remove);
        sources->setCurrentRow (1);
        sources->item (2)->setSelected (true);
        remove->click ();
        QCOMPARE (sources->count (), 1);
      }, true));
    QVERIFY (d.next_supplemental_history_folders_.isEmpty ());
    QCOMPARE (d.next_supplemental_history_files_, QStringList {source});
    QVERIFY (configuration_->supplemental_history_folders () == saved);
    d.reject ();
    QVERIFY (d.next_supplemental_history_folders_ == saved);
    QCOMPARE (changed.count (), 0);
  }

  void historySourceDialogAnnotatesPrimaryAliasesWithoutChangingPaths ()
  {
#ifdef Q_OS_WIN
    QSKIP ("QFile::link creates shortcuts rather than filesystem symlinks on Windows.");
#else
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    auto const primary = history.filePath ("nbmodes_log.adi");
    auto const other = history.filePath ("other.adi");
    auto const alias = history.filePath ("alias.adi");
    auto const missing = history.filePath ("missing.adi");
    QByteArray const primary_contents {"<call:5>K1ABC<eor>"};
    QByteArray const other_contents {"<call:5>W1XYZ<eor>"};
    QVERIFY (writeHistoryFile (primary, primary_contents));
    QVERIFY (writeHistoryFile (other, other_contents));
    QVERIFY (QFile::link (primary, alias));
    auto& d = dialog ();
    QStringList const paths {alias, missing};
    d.supplemental_history_files_ = paths;
    d.next_supplemental_history_files_ = paths;

    auto inspect_alias = [&] (bool expected_annotation) {
        QVERIFY (inspectHistoryDialog ([&] (QDialog& nested) {
            auto sources = nested.findChild<QListWidget *> ();
            QVERIFY (sources);
            QCOMPARE (sources->count (), 2);
            QCOMPARE (sources->item (0)->data (Qt::UserRole).toString (), alias);
            QCOMPARE (sources->item (1)->data (Qt::UserRole).toString (), missing);
            QCOMPARE (sources->item (0)->text ().contains ("Same file as primary log"), expected_annotation);
            QCOMPARE (sources->item (0)->data (Qt::AccessibleTextRole).toString (), sources->item (0)->text ());
            QCOMPARE (sources->item (0)->toolTip (), sources->item (0)->text ());
            QCOMPARE (sources->item (1)->text (), "File — " + QDir::toNativeSeparators (missing));
          }));
        QCOMPARE (d.next_supplemental_history_files_, paths);
        QCOMPARE (configuration_->supplemental_history_files (), paths);
      };
    inspect_alias (true);
    QVERIFY (QFile::remove (alias));
    QVERIFY (QFile::link (other, alias));
    inspect_alias (false);
    QVERIFY (QFile::remove (alias));
    inspect_alias (false);
    QCOMPARE (historyFileContents (primary), primary_contents);
    QCOMPARE (historyFileContents (other), other_contents);
#endif
  }

  void historySourceDialogKeepsControlsReachable_data ()
  {
    QTest::addColumn<int> ("font_delta");
    QTest::newRow ("default-font") << 0;
    QTest::newRow ("larger-accessibility-font") << 4;
  }

  void historySourceDialogKeepsControlsReachable ()
  {
    QFETCH (int, font_delta);
    QTemporaryDir history;
    QVERIFY (prepareHistoryDirectory (history));
    auto& d = dialog ();
    auto font = d.font ();
    font.setPointSize (font.pointSize () + font_delta);
    auto const source = history.filePath (QString (180, 'x') + ".adi");
    d.next_supplemental_history_files_ = QStringList {source};
    d.next_supplemental_history_folders_ = HistoryFolders {{history.filePath (QString (180, 'y')), false}};
    configuration_->set_worked_before_status ("Incomplete history: one source could not be read.",
                                              source + ": " + QString (400, 'E'));

    QVERIFY (inspectHistoryDialog ([&] (QDialog& nested) {
        auto scroll = nested.findChild<QScrollArea *> ();
        auto sources = nested.findChild<QListWidget *> ();
        auto status = nested.findChild<QTextEdit *> ();
        auto primary = nested.findChild<QLineEdit *> ();
        auto buttons = nested.findChild<QDialogButtonBox *> ();
        auto recursive = nested.findChild<QCheckBox *> ("history_include_subfolders");
        QVERIFY (scroll);
        QVERIFY (sources);
        QVERIFY (status);
        QVERIFY (primary);
        QVERIFY (buttons);
        QVERIFY (recursive);
        auto const geometry_in = [] (QWidget * widget, QWidget * ancestor) {
            return QRect {widget->mapTo (ancestor, {}), widget->size ()};
          };
        nested.resize ({650, 680});
        nested.layout ()->activate ();
        QApplication::processEvents ();
        QList<QWidget *> layout_controls {sources, recursive, status};
        for (auto const& name : {"history_add_files", "history_add_folder", "history_remove", "history_open_folder"})
          {
            auto action = nested.findChild<QPushButton *> (name);
            QVERIFY2 (action, name);
            QVERIFY (action->isVisible ());
            layout_controls.append (action);
            QString diagnostic;
            {
              QDebug debug {&diagnostic};
              debug << "initial action" << name << geometry_in (action, scroll->viewport ())
                    << "viewport" << scroll->viewport ()->rect () << "dialog" << nested.size ()
                    << "content" << scroll->widget ()->size ()
                    << "scrollPosition" << scroll->verticalScrollBar ()->value ();
            }
            QVERIFY2 (scroll->viewport ()->rect ().contains (geometry_in (action, scroll->viewport ())),
                      qPrintable (diagnostic));
          }
        for (auto const& name : {"adif_log_change", "adif_log_default"})
          {
            auto action = nested.findChild<QPushButton *> (name);
            QVERIFY2 (action, name);
            layout_controls.append (action);
          }
        auto layout_overlap = [&] {
            auto control_rect = [&] (QWidget * control) {
                auto rect = control->rect ();
                if (auto button = qobject_cast<QAbstractButton *> (control))
                  {
                    QStyleOptionButton option;
                    option.initFrom (button);
                    option.text = button->text ();
                    auto const element = qobject_cast<QCheckBox *> (button)
                      ? QStyle::SE_CheckBoxLayoutItem : QStyle::SE_PushButtonLayoutItem;
                    auto const layout_rect = button->style ()->subElementRect (element, &option, button);
                    if (!layout_rect.isEmpty ()) rect = layout_rect;
                  }
                return QRect {control->mapTo (scroll->widget (), rect.topLeft ()), rect.size ()};
              };
            for (int left = 0; left != layout_controls.size (); ++left)
              for (int right = left + 1; right != layout_controls.size (); ++right)
                {
                  auto first = layout_controls.at (left);
                  auto second = layout_controls.at (right);
                  auto const first_rect = control_rect (first);
                  auto const second_rect = control_rect (second);
                  if (first_rect.intersects (second_rect))
                    {
                      QString diagnostic;
                      QDebug debug {&diagnostic};
                      debug << "overlapping controls" << first->accessibleName () << first_rect
                            << second->accessibleName () << second_rect << "dialog" << nested.size ()
                            << "font" << nested.font ().pointSizeF ();
                      return diagnostic;
                    }
                }
            return QString {};
          };
        auto overlap = layout_overlap ();
        QVERIFY2 (overlap.isEmpty (), qPrintable (overlap));
        nested.setFont (font);
        nested.resize ({640, 480});
        nested.layout ()->activate ();
        QApplication::processEvents ();
        QCOMPARE (nested.size (), QSize (640, 480));
        QCOMPARE (status->font ().pointSizeF (), font.pointSizeF ());
        QCOMPARE (primary->font ().pointSizeF (), font.pointSizeF ());
        overlap = layout_overlap ();
        QVERIFY2 (overlap.isEmpty (), qPrintable (overlap));
        auto layout_diagnostic = [&] {
            QString diagnostic;
            {
              QDebug debug {&diagnostic};
              debug << "viewport" << scroll->viewport ()->rect ()
                    << "content" << scroll->widget ()->size () << scroll->widget ()->minimumSizeHint ()
                    << "horizontalMaximum" << scroll->horizontalScrollBar ()->maximum ()
                    << "font" << font.pointSizeF () << nested.fontMetrics ().height ();
              for (auto label : nested.findChildren<QLabel *> ())
                debug << "label" << label->text ().left (80) << label->minimumSizeHint ();
            }
            return diagnostic;
          };
        QVERIFY2 (scroll->horizontalScrollBar ()->maximum () == 0, qPrintable (layout_diagnostic ()));
        auto ok = buttons->button (QDialogButtonBox::Ok);
        auto cancel = buttons->button (QDialogButtonBox::Cancel);
        QVERIFY (ok);
        QVERIFY (cancel);
        QVERIFY (nested.contentsRect ().contains (geometry_in (buttons, &nested)));
        QVERIFY (nested.contentsRect ().contains (geometry_in (ok, &nested)));
        QVERIFY (nested.contentsRect ().contains (geometry_in (cancel, &nested)));
        QVERIFY (!scroll->isAncestorOf (buttons));
        QVERIFY (sources->horizontalScrollBar ()->maximum () > 0);
        if (font_delta) QVERIFY (scroll->verticalScrollBar ()->maximum () > 0);

        sources->setCurrentRow (1);
        QVERIFY (recursive->isEnabled ());
        QSet<QWidget *> expected_focus {primary, sources, recursive, status, ok, cancel};
        for (auto button : nested.findChildren<QPushButton *> ())
          if (button->isEnabled () && button->focusPolicy () != Qt::NoFocus)
            expected_focus.insert (button);
        QSet<QWidget *> observed_focus;
        ok->setFocus ();
        QApplication::processEvents ();
        for (int step = 0; step != 80; ++step)
          {
            auto focused = nested.focusWidget ();
            QVERIFY (focused);
            observed_focus.insert (focused);
            if (scroll->widget ()->isAncestorOf (focused))
              {
                auto focus_rect = focused->inputMethodQuery (Qt::ImCursorRectangle).toRect ();
                if (focus_rect == focused->QWidget::inputMethodQuery (Qt::ImCursorRectangle).toRect ())
                  focus_rect = focused->rect ();
                auto visible_control = focused->rect ();
                if (auto inner_scroll = qobject_cast<QAbstractScrollArea *> (focused))
                  visible_control = geometry_in (inner_scroll->viewport (), focused);
                auto const clipped_focus = focus_rect.intersected (visible_control);
                QVERIFY2 (!clipped_focus.isEmpty (), qPrintable (focused->accessibleName ()));
                auto const visible_focus = QRect {focused->mapTo (scroll->viewport (), clipped_focus.topLeft ()), clipped_focus.size ()};
                QString diagnostic;
                {
                  QDebug debug {&diagnostic};
                  debug << "focused" << focused->accessibleName () << visible_focus
                        << "viewport" << scroll->viewport ()->rect () << "font" << font.pointSizeF ()
                        << layout_diagnostic ();
                }
                QVERIFY2 (scroll->viewport ()->rect ().contains (visible_focus), qPrintable (diagnostic));
              }
            QTest::keyClick (focused, Qt::Key_Tab);
            QApplication::processEvents ();
          }
        for (auto control : expected_focus)
          QVERIFY2 (observed_focus.contains (control), qPrintable (control->accessibleName () + ' ' + control->objectName ()));
        for (auto control : {static_cast<QWidget *> (sources), static_cast<QWidget *> (status)})
          {
            auto const bounds = geometry_in (control, scroll->widget ());
            scroll->ensureVisible (bounds.center ().x (), bounds.center ().y (),
                                   bounds.width () / 2 + 1, bounds.height () / 2 + 1);
            QApplication::processEvents ();
            QString diagnostic;
            {
              QDebug debug {&diagnostic};
              debug << "control" << control->accessibleName () << geometry_in (control, scroll->viewport ())
                    << "viewport" << scroll->viewport ()->rect ()
                    << "content" << scroll->widget ()->size () << scroll->widget ()->minimumSizeHint ()
                    << "controlMinimum" << control->minimumSizeHint ()
                    << "scrollPosition" << scroll->horizontalScrollBar ()->value () << scroll->verticalScrollBar ()->value ()
                    << "scrollMaximum" << scroll->horizontalScrollBar ()->maximum () << scroll->verticalScrollBar ()->maximum ();
            }
            QVERIFY2 (scroll->viewport ()->rect ().contains (geometry_in (control, scroll->viewport ())), qPrintable (diagnostic));
          }
        QCOMPARE (sources->item (0)->data (Qt::UserRole).toString (), source);
        QVERIFY (status->toPlainText ().contains (source));
      }));
  }

  void historyDiagnosticsStayInScrollableReport ()
  {
    auto status = dialog ().ui_->worked_before_status_line_edit;
    QString const hint {"Open History sources for the full scan report and diagnostic details."};
    configuration_->set_worked_before_status ("History loaded.", {});
    QCOMPARE (status->text (), QString {"History loaded."});
    QCOMPARE (status->toolTip (), hint);

    QString const summary {"History loaded with warnings: 200 warnings."};
    QStringList details;
    for (int line = 1; line <= 200; ++line)
      details.append (QString {"history.adi: Line %1: Unreadable ADIF field length."}.arg (line));
    auto const errors = details.join ('\n');
    QVERIFY (inspectHistoryDialog ([&] (QDialog& nested) {
        auto report = nested.findChild<QTextEdit *> ();
        QVERIFY (report);
        configuration_->set_worked_before_status (summary, errors);
        QCOMPARE (status->text (), summary);
        QCOMPARE (status->toolTip (), hint);
        QVERIFY (report->isReadOnly ());
        QCOMPARE (report->toPlainText (), summary + "\n\n" + errors);
      }));
  }

  void historySourceDialogStagesRemovalAndShowsLiveStatus ()
  {
    QTemporaryDir history;
    QVERIFY (history.isValid ());
    auto const source = history.filePath ("station.adi");
    QByteArray const contents {"<call:5>K1ABC<eor>"};
    QVERIFY (writeHistoryFile (source, contents));
    auto& d = dialog ();
    d.supplemental_history_files_ = QStringList {source};
    d.next_supplemental_history_files_ = QStringList {source};
    QSignalSpy changed {configuration_.get (), &Configuration::supplemental_history_sources_changed};
    QString const summary {"Incomplete history: one source could not be read."};
    QString const errors {"station.adi: unavailable"};
    QStringList observed_paths;
    QList<bool> observed_removals;
    QStringList observed_statuses;
    auto edit = [&] (bool accept) {
        QTimer::singleShot (0, &d, [&] {
            auto nested = qobject_cast<QDialog *> (QApplication::activeModalWidget ());
            if (!nested)
              {
                for (auto candidate : d.findChildren<QDialog *> ())
                  if (candidate->isVisible ()) { nested = candidate; break; }
              }
            if (!nested) return;
            auto sources = nested->findChild<QListWidget *> ();
            auto status = nested->findChild<QTextEdit *> ();
            QPushButton * remove {nullptr};
            for (auto button : nested->findChildren<QPushButton *> ())
              if (button->text () == "&Remove") remove = button;
            observed_paths.append (sources && sources->count () == 1
              ? sources->item (0)->data (Qt::UserRole).toString () : QString {});
            if (sources && remove && sources->count () == 1)
              {
                sources->setCurrentRow (0);
                remove->click ();
              }
            observed_removals.append (sources && sources->count () == 0);
            configuration_->set_worked_before_status (summary, errors);
            observed_statuses.append (status ? status->toPlainText () : QString {});
            nested->done (accept ? QDialog::Accepted : QDialog::Rejected);
          });
        d.on_history_sources_push_button_clicked (false);
      };

    edit (false);
    QCOMPARE (d.next_supplemental_history_files_, QStringList {source});
    edit (true);
    QVERIFY (d.next_supplemental_history_files_.isEmpty ());
    QCOMPARE (configuration_->supplemental_history_files (), QStringList {source});
    QCOMPARE (changed.count (), 0);
    d.reject ();
    QCOMPARE (d.next_supplemental_history_files_, QStringList {source});
    QCOMPARE (observed_paths, QStringList ({source, source}));
    QCOMPARE (observed_removals, QList<bool> ({true, true}));
    QCOMPARE (observed_statuses, QStringList ({summary + "\n\n" + errors, summary + "\n\n" + errors}));
    QCOMPARE (historyFileContents (source), contents);
  }
};

int main (int argc, char ** argv)
{
  RadioTestApplication application {argc, argv};
  // The platform is loaded; loopback CAT and synthetic audio need no device plugins.
  QCoreApplication::setLibraryPaths ({});
  TestConfigurationRadio test;
  return QTest::qExec (&test, argc, argv);
}
#include "test_configuration_radio.moc"
