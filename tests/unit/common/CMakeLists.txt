qt5_wrap_ui (test_astro_UIS ${CMAKE_SOURCE_DIR}/widgets/astro.ui)
add_executable (test_astro
  test_astro.cpp
  ${CMAKE_SOURCE_DIR}/widgets/astro.cpp
  ${test_astro_UIS}
)
target_include_directories (test_astro PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_compile_definitions (test_astro PRIVATE NBM_TEST_JPLEPH="${CMAKE_SOURCE_DIR}/contrib/Ephemeris/JPLEPH")
target_link_libraries (test_astro wsjt_qt wsjt_fort_common Qt5::Test Qt5::Widgets)
add_test (NAME test_astro COMMAND test_astro)
set_tests_properties (test_astro PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# voce 80: Own Echo col Tx Shift come MSHV-IC8TEM (funzioni pure di widgets/nbm_echo_txshift.hpp)
add_executable (test_echo_txshift test_echo_txshift.cpp)
target_include_directories (test_echo_txshift PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_echo_txshift Qt5::Test)
add_test (NAME test_echo_txshift COMMAND test_echo_txshift)

# voce 503 (IU1DOF): «Chi mi riceve» da PSK Reporter, logica pura di widgets/nbm_heard_list.hpp
add_executable (test_heard_list test_heard_list.cpp)
target_include_directories (test_heard_list PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_heard_list Qt5::Test)
add_test (NAME test_heard_list COMMAND test_heard_list)

# voce 782 (IK6BFH): tabella di «Stazioni che mi ricevono», ordine per colonna, vuoti in fondo, selezione e scorrimento
add_executable (test_heard_table test_heard_table.cpp)
target_include_directories (test_heard_table PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_heard_table Qt5::Widgets Qt5::Test)
add_test (NAME test_heard_table COMMAND test_heard_table)
set_tests_properties (test_heard_table PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# voce 808: le colonne si misurano sul disegno; senza la cartella dei caratteri offscreen non scrive niente
if (WIN32)
  set_property (TEST test_heard_table APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
endif ()

# voce 107 (voce 79): correzioni RX/TX al passo della radio senza tremolio (widgets/nbm_doppler_step.hpp)
add_executable (test_doppler_step test_doppler_step.cpp)
target_include_directories (test_doppler_step PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_doppler_step Qt5::Test)
add_test (NAME test_doppler_step COMMAND test_doppler_step)

add_executable (test_radio_callsign test_radio_callsign.cpp)
target_link_libraries (test_radio_callsign wsjt_qt Qt5::Test)
add_test (NAME test_radio_callsign COMMAND test_radio_callsign)

add_executable (test_tx_output_fault_policy test_tx_output_fault_policy.cpp)
target_link_libraries (test_tx_output_fault_policy Qt5::Core Qt5::Test)
add_test (NAME test_tx_output_fault_policy COMMAND test_tx_output_fault_policy)

add_executable (test_frequency_list
  test_frequency_list.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
)
target_link_libraries (test_frequency_list wsjt_qt Boost::log_setup Qt5::Test)
add_test (NAME test_frequency_list COMMAND test_frequency_list)

add_executable (test_qt_helpers
  test_qt_helpers.cpp
  ${CMAKE_SOURCE_DIR}/qt_helpers.cpp
)
target_include_directories (test_qt_helpers PRIVATE ${CMAKE_BINARY_DIR})
target_link_libraries (test_qt_helpers Qt5::Test Qt5::Network Qt5::Widgets)
add_test (NAME test_qt_helpers COMMAND test_qt_helpers)

add_executable (test_configuration_radio
  test_configuration_radio.cpp
  ${CMAKE_SOURCE_DIR}/OperatingFrequency.cpp)
add_dependencies (test_configuration_radio wsjt_qt_autogen)
target_include_directories (test_configuration_radio PRIVATE
  ${CMAKE_BINARY_DIR}
  ${CMAKE_BINARY_DIR}/wsjt_qt_autogen/include
  ${CMAKE_BINARY_DIR}/wsjt_qt_autogen/include_$<CONFIG>)
target_compile_definitions (test_configuration_radio PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")   # voce 619: passi della guida
target_link_libraries (test_configuration_radio wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test tci_simulator)
add_test (NAME test_configuration_radio COMMAND test_configuration_radio)
# IC8TEM-Claude (17/12, voce 461): 180 s invece di 90. Da solo passa in 64-67 s, ma nella suite a -j3 superava i 90 s
# (anche nella 412): lento sotto carico, non rotto.
set_tests_properties (test_configuration_radio PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  LABELS "frequency-control;threading"
  TIMEOUT 300)   # 22/12: 131 s nel giro di prova, e la voce 526 allunga la costruzione delle Impostazioni
if (WSJT_ENABLE_TSAN)
  set_property (TEST test_configuration_radio APPEND PROPERTY ENVIRONMENT
    "TSAN_OPTIONS=halt_on_error=1:exitcode=66")
endif ()

add_test (NAME test_configuration_history_sources_fusion
  COMMAND test_configuration_radio historySourceDialogKeepsControlsReachable)
set_tests_properties (test_configuration_history_sources_fusion PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_STYLE_OVERRIDE=Fusion"
  TIMEOUT 60)
add_test (NAME test_configuration_history_sources_scaled
  COMMAND test_configuration_radio historySourceDialogKeepsControlsReachable)
set_tests_properties (test_configuration_history_sources_scaled PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_ENABLE_HIGHDPI_SCALING=1;QT_SCALE_FACTOR=1.5"
  TIMEOUT 60)

add_executable (test_callsign_validator
  test_callsign_validator.cpp
  ${CMAKE_SOURCE_DIR}/validators/CallsignValidator.cpp
)
target_link_libraries (test_callsign_validator Qt5::Test Qt5::Gui)
add_test (NAME test_callsign_validator COMMAND test_callsign_validator)

add_executable (test_livecq_callsign
  test_livecq_callsign.cpp
)
target_link_libraries (test_livecq_callsign wsjt_qt Qt5::Test)
add_test (NAME test_livecq_callsign COMMAND test_livecq_callsign)

add_executable (test_decoded_message_fields test_decoded_message_fields.cpp)
target_link_libraries (test_decoded_message_fields wsjt_qt wsjt_fort_common Qt5::Test)
add_test (NAME test_decoded_message_fields COMMAND test_decoded_message_fields)

add_executable (test_decoded_time
  test_decoded_time.cpp
  ${CMAKE_SOURCE_DIR}/Network/DecodedTime.cpp
)
target_link_libraries (test_decoded_time Qt5::Test)
add_test (NAME test_decoded_time COMMAND test_decoded_time)

add_executable (test_nbm_import
  test_nbm_import.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmImport.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
)
target_link_libraries (test_nbm_import wsjt_qt wsjt_cxx wsjt_fort_common Qt5::Sql Qt5::Test Boost::log_setup)
add_test (NAME test_nbm_import COMMAND test_nbm_import)

add_executable (test_displaytext
  test_displaytext.cpp
  ${CMAKE_SOURCE_DIR}/widgets/displaytext.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmPskHeard.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmPskValidate.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmFalseDecode.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmNetLearn.cpp   # voce 11: tetto di CPU e apprendimento delle reti
  ${CMAKE_SOURCE_DIR}/widgets/NbmMsPriori.cpp   # nbm::msPrioriMark (voce 23), usato da displaytext.cpp
)
target_link_libraries (test_displaytext wsjt_qt wsjt_fort_common Qt5::Test)
add_test (NAME test_displaytext COMMAND test_displaytext)

add_executable (test_fox_operator_actions
  test_fox_operator_actions.cpp
)
target_link_libraries (test_fox_operator_actions Qt5::Test)
add_test (NAME test_fox_operator_actions COMMAND test_fox_operator_actions)

add_executable (test_wf_palette
  test_wf_palette.cpp
)
target_link_libraries (test_wf_palette wsjt_qt Qt5::Test)
add_test (NAME test_wf_palette COMMAND test_wf_palette)

add_executable (test_decode_highlighting_model
  test_decode_highlighting_model.cpp
)
target_link_libraries (test_decode_highlighting_model wsjt_qt Qt5::Test)
add_test (NAME test_decode_highlighting_model COMMAND test_decode_highlighting_model)

add_executable (test_waterfall_scale
  test_waterfall_scale.cpp
)
target_link_libraries (test_waterfall_scale Qt5::Test)
add_test (NAME test_waterfall_scale COMMAND test_waterfall_scale)

add_executable (test_plotter_timestamps
  test_plotter_timestamps.cpp
  ${CMAKE_SOURCE_DIR}/widgets/plotter.cpp)
target_link_libraries (test_plotter_timestamps PRIVATE wsjt_qt Qt5::Test)
wsjt_link_common_fortran (test_plotter_timestamps)
add_test (NAME test_plotter_timestamps COMMAND test_plotter_timestamps)
if (WIN32)
  # The Windows offscreen plugin does not load system fonts.
  set_tests_properties (test_plotter_timestamps PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=windows")
else ()
  set_tests_properties (test_plotter_timestamps PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif ()

add_executable (test_http_user_agent
  test_http_user_agent.cpp
  )
target_link_libraries (test_http_user_agent wsjt_qt Qt5::Test)
add_test (NAME test_http_user_agent COMMAND test_http_user_agent)

add_executable (test_fox_guard_bands
  test_fox_guard_bands.cpp
  ${CMAKE_SOURCE_DIR}/FoxGuardBands.cpp
)
target_link_libraries (test_fox_guard_bands Qt5::Test)
add_test (NAME test_fox_guard_bands COMMAND test_fox_guard_bands)

add_executable (test_highlighting_rules
  test_highlighting_rules.cpp
  ${CMAKE_SOURCE_DIR}/HighlightingRules.cpp
)
target_link_libraries (test_highlighting_rules Qt5::Test)
add_test (NAME test_highlighting_rules COMMAND test_highlighting_rules)

add_executable (test_tx_start_policy
  test_tx_start_policy.cpp
)
target_link_libraries (test_tx_start_policy Qt5::Test)
add_test (NAME test_tx_start_policy COMMAND test_tx_start_policy)

add_executable (test_beacon_tx_controller
  test_beacon_tx_controller.cpp
  ${CMAKE_SOURCE_DIR}/BeaconTxController.cpp
)
target_link_libraries (test_beacon_tx_controller Qt5::Test)
add_test (NAME test_beacon_tx_controller COMMAND test_beacon_tx_controller)

add_executable (test_footswitch_input
  test_footswitch_input.cpp
  ${CMAKE_SOURCE_DIR}/FootswitchInput.cpp
)
target_link_libraries (test_footswitch_input Qt5::Test Qt5::SerialPort)
add_test (NAME test_footswitch_input COMMAND test_footswitch_input)

add_executable (test_round_robin_selection
  test_round_robin_selection.cpp
  ${CMAKE_SOURCE_DIR}/widgets/RoundRobinSelection.cpp
  ${CMAKE_SOURCE_DIR}/BeaconTxController.cpp
)
target_link_libraries (test_round_robin_selection Qt5::Test Qt5::Widgets)
add_test (NAME test_round_robin_selection COMMAND test_round_robin_selection)
set_tests_properties (test_round_robin_selection PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable (test_log_window_deletion
  test_log_window_deletion.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
)
target_link_libraries (test_log_window_deletion wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test Qt5::Widgets Qt5::Sql)
add_test (NAME test_log_window_deletion COMMAND test_log_window_deletion)
set_tests_properties (test_log_window_deletion PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)

add_executable (test_rig_frequency_change_policy
  test_rig_frequency_change_policy.cpp
)
target_link_libraries (test_rig_frequency_change_policy Qt5::Test)
add_test (NAME test_rig_frequency_change_policy COMMAND test_rig_frequency_change_policy)

add_executable (test_wait_feature_policy
  test_wait_feature_policy.cpp
)
target_link_libraries (test_wait_feature_policy Qt5::Test)
add_test (NAME test_wait_feature_policy COMMAND test_wait_feature_policy)

add_executable (test_superfox_tx_planner
  test_superfox_tx_planner.cpp
  ${CMAKE_SOURCE_DIR}/SuperFoxTxPlanner.cpp
)
target_link_libraries (test_superfox_tx_planner Qt5::Test)
add_test (NAME test_superfox_tx_planner COMMAND test_superfox_tx_planner)

add_executable (test_auto_respond_selection_latch
  test_auto_respond_selection_latch.cpp
  ${CMAKE_SOURCE_DIR}/AutoRespondSelectionLatch.cpp
)
target_link_libraries (test_auto_respond_selection_latch Qt5::Test)
add_test (NAME test_auto_respond_selection_latch COMMAND test_auto_respond_selection_latch)

add_executable (test_auto_respond_scoring
  test_auto_respond_scoring.cpp
)
target_link_libraries (test_auto_respond_scoring Qt5::Test)
add_test (NAME test_auto_respond_scoring COMMAND test_auto_respond_scoring)

add_executable (test_auto_respond_period
  test_auto_respond_period.cpp
  ${CMAKE_SOURCE_DIR}/AutoRespondPeriod.cpp
)
target_link_libraries (test_auto_respond_period wsjt_qt wsjt_fort_common Qt5::Test)
add_test (NAME test_auto_respond_period COMMAND test_auto_respond_period)

# voce 4: piu' risposte al mio CQ, prima DXCC nuovi poi il piu' lontano
add_executable (test_auto_respond_priority
  test_auto_respond_priority.cpp
  ${CMAKE_SOURCE_DIR}/AutoRespondPeriod.cpp
)
target_link_libraries (test_auto_respond_priority wsjt_qt wsjt_fort_common Qt5::Test)
add_test (NAME test_auto_respond_priority COMMAND test_auto_respond_priority)

add_executable (test_emulate_split_transceiver
  test_emulate_split_transceiver.cpp
  ${CMAKE_SOURCE_DIR}/OperatingFrequency.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/TransceiverBase.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/EmulateSplitTransceiver.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/PollingTransceiver.cpp   # IC8TEM-Claude (12/12): il test v360 usa un PolledRig sopra PollingTransceiver
  ${CMAKE_SOURCE_DIR}/Transceiver/Transceiver.cpp
  ${CMAKE_SOURCE_DIR}/qt_helpers.cpp
)
target_include_directories (test_emulate_split_transceiver PRIVATE ${CMAKE_BINARY_DIR})
target_link_libraries (test_emulate_split_transceiver Boost::log Qt5::Test Qt5::Network Qt5::Widgets)
add_test (NAME test_emulate_split_transceiver COMMAND test_emulate_split_transceiver)

add_executable (test_tx_inhibit_transceiver
  test_tx_inhibit_transceiver.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/TxInhibitTransceiver.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/TransceiverBase.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/Transceiver.cpp
  ${CMAKE_SOURCE_DIR}/qt_helpers.cpp
)
target_include_directories (test_tx_inhibit_transceiver PRIVATE ${CMAKE_BINARY_DIR})
target_link_libraries (test_tx_inhibit_transceiver Boost::log Qt5::Test Qt5::Network Qt5::Widgets)
add_test (NAME test_tx_inhibit_transceiver COMMAND test_tx_inhibit_transceiver)

add_executable (test_transceiver_frequency
  test_transceiver_frequency.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/TransceiverBase.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/Transceiver.cpp
  ${CMAKE_SOURCE_DIR}/qt_helpers.cpp
)
target_include_directories (test_transceiver_frequency PRIVATE ${CMAKE_BINARY_DIR})
target_link_libraries (test_transceiver_frequency Boost::log Qt5::Test Qt5::Network Qt5::Widgets)
add_test (NAME test_transceiver_frequency COMMAND test_transceiver_frequency)

add_executable (test_radio_mode_policy test_radio_mode_policy.cpp)
target_link_libraries (test_radio_mode_policy wsjt_qt Qt5::Test)
add_test (NAME test_radio_mode_policy COMMAND test_radio_mode_policy)

add_executable (test_hamlib_mode
  test_hamlib_mode.cpp
)
target_include_directories (test_hamlib_mode PRIVATE ${CMAKE_BINARY_DIR})
target_link_libraries (test_hamlib_mode wsjt_qt Qt5::Test)
add_test (NAME test_hamlib_mode COMMAND test_hamlib_mode)

add_executable (test_hamlib_transceiver
  test_hamlib_transceiver.cpp
)
target_include_directories (test_hamlib_transceiver PRIVATE ${CMAKE_BINARY_DIR})
target_link_libraries (test_hamlib_transceiver wsjt_qt wsjt_fort_common Qt5::Test)
add_test (NAME test_hamlib_transceiver COMMAND test_hamlib_transceiver)

add_executable (test_hamlib_vfo_role_state
  test_hamlib_vfo_role_state.cpp
)
target_link_libraries (test_hamlib_vfo_role_state Hamlib::Hamlib Qt5::Test)
add_test (NAME test_hamlib_vfo_role_state COMMAND test_hamlib_vfo_role_state)

add_executable (test_active_station_list
  test_active_station_list.cpp
  ${CMAKE_SOURCE_DIR}/ActiveStationList.cpp
)
target_link_libraries (test_active_station_list Qt5::Test)
add_test (NAME test_active_station_list COMMAND test_active_station_list)

add_executable (test_frequency_editors
  test_frequency_editors.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
)
target_link_libraries (test_frequency_editors wsjt_qt Boost::log_setup Qt5::Test Qt5::Widgets Qt5::Sql)
add_test (NAME test_frequency_editors COMMAND test_frequency_editors)

add_executable (test_frequency_suggestions
  test_frequency_suggestions.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
)
target_link_libraries (test_frequency_suggestions wsjt_qt Boost::log_setup Qt5::Test Qt5::Widgets)
add_test (NAME test_frequency_suggestions COMMAND test_frequency_suggestions)
set_tests_properties (test_frequency_suggestions PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable (test_decoded_message_reaction
  test_decoded_message_reaction.cpp
  ${CMAKE_SOURCE_DIR}/AutoRespondPeriod.cpp
)
target_link_libraries (test_decoded_message_reaction wsjt_qt wsjt_fort_common Qt5::Test)
add_test (NAME test_decoded_message_reaction COMMAND test_decoded_message_reaction)

add_executable (test_best_sp_controller test_best_sp_controller.cpp)
target_link_libraries (test_best_sp_controller wsjt_qt wsjt_fort_common Qt5::Test)
add_test (NAME test_best_sp_controller COMMAND test_best_sp_controller)

add_executable (test_decode_output_plan
  test_decode_output_plan.cpp
)
target_link_libraries (test_decode_output_plan wsjt_qt wsjt_fort_common Qt5::Test)
add_test (NAME test_decode_output_plan COMMAND test_decode_output_plan)

add_executable (test_auto_sequence_reaction
  test_auto_sequence_reaction.cpp
)
target_link_libraries (test_auto_sequence_reaction wsjt_qt wsjt_fort_common Qt5::Test)
add_test (NAME test_auto_sequence_reaction COMMAND test_auto_sequence_reaction)

add_executable (test_rr73_policy
  test_rr73_policy.cpp
  ${CMAKE_SOURCE_DIR}/Rr73Policy.cpp
)
target_link_libraries (test_rr73_policy Qt5::Test)
add_test (NAME test_rr73_policy COMMAND test_rr73_policy)

add_executable (test_qso_reaction
  test_qso_reaction.cpp
)
target_link_libraries (test_qso_reaction wsjt_qt wsjt_fort_common Qt5::Test)
add_test (NAME test_qso_reaction COMMAND test_qso_reaction)

add_executable (test_hound_transmission_policy
  test_hound_transmission_policy.cpp
  ${CMAKE_SOURCE_DIR}/HoundTransmissionPolicy.cpp
)
target_link_libraries (test_hound_transmission_policy Qt5::Test)
add_test (NAME test_hound_transmission_policy COMMAND test_hound_transmission_policy)

# IC8TEM-Claude (9/12, voce 7): Hound automatico con decodifiche finte di un Fox
add_executable (test_hound_auto_tracker
  test_hound_auto_tracker.cpp
  ${CMAKE_SOURCE_DIR}/HoundAutoTracker.cpp
)
target_link_libraries (test_hound_auto_tracker Qt5::Test)
add_test (NAME test_hound_auto_tracker COMMAND test_hound_auto_tracker)

add_executable (test_qsy_message_parser
  test_qsy_message_parser.cpp
  ${CMAKE_SOURCE_DIR}/widgets/QSYMessageParser.cpp
)
target_link_libraries (test_qsy_message_parser Qt5::Test)
add_test (NAME test_qsy_message_parser COMMAND test_qsy_message_parser)

add_executable (test_spec_op_label
  test_spec_op_label.cpp
  ${CMAKE_SOURCE_DIR}/widgets/SpecOpLabel.cpp
)
target_link_libraries (test_spec_op_label Qt5::Test)
add_test (NAME test_spec_op_label COMMAND test_spec_op_label)

qt5_wrap_ui (test_active_stations_UIS ${CMAKE_SOURCE_DIR}/widgets/activeStations.ui)
add_executable (test_active_stations
  test_active_stations.cpp
  ${CMAKE_SOURCE_DIR}/widgets/activeStations.cpp
  ${test_active_stations_UIS}
)
target_include_directories (test_active_stations PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries (test_active_stations wsjt_qt Qt5::Test Qt5::Widgets)
add_test (NAME test_active_stations COMMAND test_active_stations)
set_tests_properties (test_active_stations PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

if (WSJT_ENABLE_TSAN)
  # These tests exercise Qt GUI classes but do not test the window-system
  # integration. Offscreen QPA avoids Arch xcb/DBus startup reports while
  # preserving the tests' widget and event-loop behavior.
  set_tests_properties (
    test_qt_helpers
    test_displaytext
    test_wf_palette
    test_emulate_split_transceiver
    test_hamlib_mode
    test_frequency_editors
    test_decoded_message_reaction
    test_decode_output_plan
    test_auto_sequence_reaction
    test_qso_reaction
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif ()
qt5_wrap_ui (test_configuration_dialog_layout_UIS
  ${CMAKE_SOURCE_DIR}/Configuration.ui
)
add_executable (test_configuration_dialog_layout
  test_configuration_dialog_layout.cpp
  ${test_configuration_dialog_layout_UIS}
)
target_compile_definitions (test_configuration_dialog_layout PRIVATE NBM_FONTS_DIR="${CMAKE_SOURCE_DIR}/fonts")
target_include_directories (test_configuration_dialog_layout PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries (test_configuration_dialog_layout wsjt_qt Qt5::Test Qt5::Widgets)
add_test (NAME test_configuration_dialog_layout COMMAND test_configuration_dialog_layout)
add_test (NAME test_configuration_dialog_layout_fusion COMMAND test_configuration_dialog_layout)
set_tests_properties (test_configuration_dialog_layout_fusion PROPERTIES
  ENVIRONMENT "QT_STYLE_OVERRIDE=Fusion"
)
add_test (NAME test_configuration_dialog_layout_scaled COMMAND test_configuration_dialog_layout)
set_tests_properties (test_configuration_dialog_layout_scaled PROPERTIES
  ENVIRONMENT "QT_ENABLE_HIGHDPI_SCALING=1;QT_SCALE_FACTOR=1.5"
)

# IC8TEM-Claude (19/12, voce 531, IT9SVJ): linguetta «CPU LOAD» (classi di carico, profilo leggero, aggancio delle righe)
# MessageBox e la ricerca delle Impostazioni (in wsjt_qt) scrivono nel registro: serve Logger.cpp come negli altri test
add_executable (test_nbm_cpu_load test_nbm_cpu_load.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_link_libraries (test_nbm_cpu_load wsjt_qt Boost::log_setup Qt5::Test Qt5::Widgets)
target_compile_definitions (test_nbm_cpu_load PRIVATE NBM_FONTS_DIR="${CMAKE_SOURCE_DIR}/fonts")
add_test (NAME test_nbm_cpu_load COMMAND test_nbm_cpu_load)
set_tests_properties (test_nbm_cpu_load PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (20/12, voce 526): impostazioni NBMODES nelle linguette di WSJT-X (nbm::CfgMore e la finestra vera)
add_executable (test_nbm_cfg_more test_nbm_cfg_more.cpp)
target_link_libraries (test_nbm_cfg_more wsjt_qt wsjt_cxx wsjt_fort_common Boost::log_setup Qt5::Test)
target_compile_definitions (test_nbm_cfg_more PRIVATE NBM_FONTS_DIR="${CMAKE_SOURCE_DIR}/fonts" NBM_QM_DIR="${CMAKE_BINARY_DIR}")
if (WIN32)
  target_link_libraries (test_nbm_cfg_more psapi)   # memoria privata nella misura della costruzione
endif ()
# wsjtx_it.qm e wsjtx_de.qm per la prova delle linguette (il bersaglio nasce dopo, nel CMakeLists principale)
add_dependencies (test_nbm_cfg_more translations)
add_test (NAME test_nbm_cfg_more COMMAND test_nbm_cfg_more)
set_tests_properties (test_nbm_cfg_more PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
# 22/12 (sessione generale): a 1024x768 nessuna linguetta scorre di lato (tutte le lingue tranne el, ru, uk: voce 721); tempo e memoria della costruzione
# IC8TEM-Claude (24/12, giro 28): 37 lingue in quattro prove insieme; una sola durava 116 s sul limite di 120
add_test (NAME test_nbm_cfg_more_layout_1 COMMAND test_nbm_cfg_more noTabScrollsSidewaysAt1024:it noTabScrollsSidewaysAt1024:en noTabScrollsSidewaysAt1024:de noTabScrollsSidewaysAt1024:el noTabScrollsSidewaysAt1024:ru noTabScrollsSidewaysAt1024:uk noTabScrollsSidewaysAt1024:ar noTabScrollsSidewaysAt1024:ca noTabScrollsSidewaysAt1024:cs)
set_tests_properties (test_nbm_cfg_more_layout_1 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_CFG_SLOW=1" TIMEOUT 120)
add_test (NAME test_nbm_cfg_more_layout_2 COMMAND test_nbm_cfg_more noTabScrollsSidewaysAt1024:da noTabScrollsSidewaysAt1024:es noTabScrollsSidewaysAt1024:et noTabScrollsSidewaysAt1024:fr noTabScrollsSidewaysAt1024:he noTabScrollsSidewaysAt1024:hi noTabScrollsSidewaysAt1024:hr noTabScrollsSidewaysAt1024:hu noTabScrollsSidewaysAt1024:id)
set_tests_properties (test_nbm_cfg_more_layout_2 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_CFG_SLOW=1" TIMEOUT 120)
add_test (NAME test_nbm_cfg_more_layout_3 COMMAND test_nbm_cfg_more noTabScrollsSidewaysAt1024:is noTabScrollsSidewaysAt1024:ja noTabScrollsSidewaysAt1024:ko noTabScrollsSidewaysAt1024:lt noTabScrollsSidewaysAt1024:lv noTabScrollsSidewaysAt1024:nb noTabScrollsSidewaysAt1024:nl noTabScrollsSidewaysAt1024:pl noTabScrollsSidewaysAt1024:pt)
set_tests_properties (test_nbm_cfg_more_layout_3 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_CFG_SLOW=1" TIMEOUT 120)
add_test (NAME test_nbm_cfg_more_layout_4 COMMAND test_nbm_cfg_more noTabScrollsSidewaysAt1024:pt_BR noTabScrollsSidewaysAt1024:ro noTabScrollsSidewaysAt1024:sk noTabScrollsSidewaysAt1024:sl noTabScrollsSidewaysAt1024:sv noTabScrollsSidewaysAt1024:th noTabScrollsSidewaysAt1024:tr noTabScrollsSidewaysAt1024:ur noTabScrollsSidewaysAt1024:zh noTabScrollsSidewaysAt1024:zh_TW)
set_tests_properties (test_nbm_cfg_more_layout_4 PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_CFG_SLOW=1" TIMEOUT 120)
add_test (NAME test_nbm_cfg_more_time COMMAND test_nbm_cfg_more constructionTime)
set_tests_properties (test_nbm_cfg_more_time PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_CFG_SLOW=1" TIMEOUT 120)

# IC8TEM-Claude (23/12, voce 751): OK, Annulla e gli altri pulsanti di Qt nelle 12 lingue senza qtbase
add_executable (test_nbm_qt_buttons test_nbm_qt_buttons.cpp)
target_link_libraries (test_nbm_qt_buttons Qt5::Widgets Qt5::Test)
target_compile_definitions (test_nbm_qt_buttons PRIVATE NBM_QM_DIR="${CMAKE_BINARY_DIR}")
add_dependencies (test_nbm_qt_buttons translations)
add_test (NAME test_nbm_qt_buttons COMMAND test_nbm_qt_buttons)
set_tests_properties (test_nbm_qt_buttons PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)

add_executable (test_operating_frequency
  test_operating_frequency.cpp
  ${CMAKE_SOURCE_DIR}/OperatingFrequency.cpp
)
target_include_directories (test_operating_frequency PRIVATE ${CMAKE_BINARY_DIR})
target_link_libraries (test_operating_frequency Qt5::Test)
add_test (NAME test_operating_frequency COMMAND test_operating_frequency)

add_executable (test_operating_band
  test_operating_band.cpp
  ${CMAKE_SOURCE_DIR}/OperatingBand.cpp
)
target_include_directories (test_operating_band PRIVATE ${CMAKE_BINARY_DIR})
target_link_libraries (test_operating_band Qt5::Test)
add_test (NAME test_operating_band COMMAND test_operating_band)

add_executable (test_mode_entry
  test_mode_entry.cpp
  ${CMAKE_SOURCE_DIR}/ModeEntry.cpp
)
target_include_directories (test_mode_entry PRIVATE ${CMAKE_BINARY_DIR})
target_link_libraries (test_mode_entry Qt5::Test)
add_test (NAME test_mode_entry COMMAND test_mode_entry)

add_executable (test_frequency_adapter test_frequency_adapter.cpp)
target_link_libraries (test_frequency_adapter Qt5::Test)
add_test (NAME test_frequency_adapter COMMAND test_frequency_adapter)

# NBMODES (voce 106): segno dell'offset del transverter (offset = radio - mostrata)
add_executable (test_transverter_offset test_transverter_offset.cpp)
target_include_directories (test_transverter_offset PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_transverter_offset Qt5::Test)
add_test (NAME test_transverter_offset COMMAND test_transverter_offset)

add_executable (test_mainwindow_compact_controls
  test_mainwindow_compact_controls.cpp
  ${CMAKE_SOURCE_DIR}/widgets/TxDriveSlider.cpp
)
target_include_directories (test_mainwindow_compact_controls PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_mainwindow_compact_controls Qt5::Test Qt5::Widgets)
add_test (NAME test_mainwindow_compact_controls COMMAND test_mainwindow_compact_controls)
add_test (NAME test_mainwindow_compact_controls_scaled COMMAND test_mainwindow_compact_controls)
set_tests_properties (test_mainwindow_compact_controls_scaled PROPERTIES
  ENVIRONMENT "QT_ENABLE_HIGHDPI_SCALING=1;QT_SCALE_FACTOR=1.5"
)
# IC8TEM-Claude (9/12, voce 103): in offscreen Qt non trova caratteri senza la cartella di Windows, e le
# larghezze di pulsanti e righe risultano false (con lo schermo vero la variabile non ha effetto)
if (WIN32)
  set_property (TEST test_mainwindow_compact_controls test_mainwindow_compact_controls_scaled test_displaytext
    APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
endif ()

qt5_add_translation (test_l10n_QM_FILES
  l10n/wsjtx_hu.ts
  l10n/wsjtx_de.ts
  l10n/wsjtx_de_AT.ts
  l10n/wsjtx_en_GB.ts
  l10n/qt_hu.ts
  l10n/qt_de.ts
  l10n/local_de.ts
)
set (test_l10n_RESOURCES "<RCC><qresource prefix=\"/Translations\">")
foreach (catalog ${test_l10n_QM_FILES})
  get_filename_component (catalog_name ${catalog} NAME)
  string (APPEND test_l10n_RESOURCES "<file alias=\"${catalog_name}\">${catalog}</file>")
endforeach ()
string (APPEND test_l10n_RESOURCES "</qresource></RCC>")
file (WRITE ${CMAKE_CURRENT_BINARY_DIR}/test_l10n.qrc "${test_l10n_RESOURCES}")
qt5_add_resources (test_l10n_RCC ${CMAKE_CURRENT_BINARY_DIR}/test_l10n.qrc)
add_executable (test_l10n_loader
  test_l10n_loader.cpp
  ${CMAKE_SOURCE_DIR}/L10nLoader.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
  ${test_l10n_QM_FILES}
  ${test_l10n_RCC}
)
target_link_libraries (test_l10n_loader Boost::log_setup Qt5::Test Qt5::Widgets Qt5::Network)
add_test (NAME test_l10n_loader COMMAND test_l10n_loader)
set_tests_properties (test_l10n_loader PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable (test_configuration_preferences test_configuration_preferences.cpp)
target_link_libraries (test_configuration_preferences wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_configuration_preferences COMMAND test_configuration_preferences)
set_tests_properties (test_configuration_preferences PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)
if (CMAKE_HOST_WIN32 AND WIN32)
  # voce 729: offscreen usa FreeType, la finestra dei caratteri vuole una cartella di font
  set_property (TEST test_configuration_preferences APPEND PROPERTY ENVIRONMENT
    "QT_QPA_FONTDIR=$ENV{SystemRoot}/Fonts")
endif ()

foreach (target test_displaytext test_frequency_editors)
  add_dependencies (${target} translations)
  target_compile_definitions (${target} PRIVATE WSJT_JAPANESE_QM="${CMAKE_BINARY_DIR}/wsjtx_ja.qm")
endforeach ()

add_executable (test_configuration_udp_destinations test_configuration_udp_destinations.cpp)
target_link_libraries (test_configuration_udp_destinations wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_configuration_udp_destinations COMMAND test_configuration_udp_destinations)
set_tests_properties (test_configuration_udp_destinations PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 180)

set (test_widegraph_palette_RESOURCES "<RCC><qresource prefix=\"/Palettes\">")
foreach (palette Default Digipan)
  string (APPEND test_widegraph_palette_RESOURCES
    "<file alias=\"${palette}.pal\">${CMAKE_SOURCE_DIR}/Palettes/${palette}.pal</file>")
endforeach ()
string (APPEND test_widegraph_palette_RESOURCES "</qresource></RCC>")
file (WRITE ${CMAKE_CURRENT_BINARY_DIR}/test_widegraph_palette.qrc "${test_widegraph_palette_RESOURCES}")
qt5_add_resources (test_widegraph_palette_RCC ${CMAKE_CURRENT_BINARY_DIR}/test_widegraph_palette.qrc)
qt5_wrap_ui (test_widegraph_palette_UIS ${CMAKE_SOURCE_DIR}/widgets/widegraph.ui)
add_executable (test_widegraph_palette test_widegraph_palette.cpp
  ${CMAKE_SOURCE_DIR}/widgets/widegraph.cpp
  ${CMAKE_SOURCE_DIR}/widgets/plotter.cpp
  ${CMAKE_SOURCE_DIR}/widgets/JttySpectrum.cpp
  ${test_widegraph_palette_UIS}
  ${test_l10n_QM_FILES} ${test_l10n_RCC} ${test_widegraph_palette_RCC})
target_include_directories (test_widegraph_palette PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries (test_widegraph_palette wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_widegraph_palette COMMAND test_widegraph_palette)
set_tests_properties (test_widegraph_palette PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 30)

add_executable (test_nbm_colors
  test_nbm_colors.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmPskHeard.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmPskValidate.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmFalseDecode.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmNetLearn.cpp   # voce 11: tetto di CPU e apprendimento delle reti
  ${CMAKE_SOURCE_DIR}/widgets/NbmWspr.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmRigServer.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmCluster.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmTelnet.cpp   # voce 409
  ${CMAKE_SOURCE_DIR}/widgets/NbmAircraft.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
)
target_include_directories (test_nbm_colors PRIVATE ${CMAKE_SOURCE_DIR}/lib)
target_link_libraries (test_nbm_colors wsjt_qt wsjt_cxx wsjt_fort_common Qt5::Test Qt5::WebSockets Boost::log_setup)
add_test (NAME test_nbm_colors COMMAND test_nbm_colors)

# IC8TEM-Claude (19/12, voce 525): server TCI per gli altri programmi: porta, audio RX, comandi CAT (WebSocket locale)
add_executable (test_nbm_tci_relay
  test_nbm_tci_relay.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmRigServer.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
)
target_include_directories (test_nbm_tci_relay PRIVATE ${CMAKE_SOURCE_DIR}/lib)
# voce 525 seguito: anche i campi dei parametri (NbmTciServerParams in wsjt_qt), finestre senza schermo
target_link_libraries (test_nbm_tci_relay wsjt_qt wsjt_cxx Qt5::Test Qt5::WebSockets Qt5::Network Qt5::Widgets Boost::log_setup)
add_test (NAME test_nbm_tci_relay COMMAND test_nbm_tci_relay)
set_tests_properties (test_nbm_tci_relay PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)

# IC8TEM-Claude (9/12, voce 19): prefiltro di aircraft::windows(), stesse finestre del calcolo completo (dati finti)
add_executable (test_nbm_aircraft_prefilter
  test_nbm_aircraft_prefilter.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmAircraft.cpp
)
target_link_libraries (test_nbm_aircraft_prefilter Qt5::Test)
add_test (NAME test_nbm_aircraft_prefilter COMMAND test_nbm_aircraft_prefilter)

# IC8TEM-Claude (11/12, voce 174): finestre KST di Airscatter nel thread di lavoro: stessi risultati del calcolo in
# linea, un lotto alla volta, giro nuovo durante il calcolo, chiusura col calcolo in corso (solo dati finti)
add_executable (test_nbm_aircraft_async
  test_nbm_aircraft_async.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmAircraft.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmAircraftAsync.cpp
)
target_link_libraries (test_nbm_aircraft_async Qt5::Concurrent Qt5::Test)
add_test (NAME test_nbm_aircraft_async COMMAND test_nbm_aircraft_async)
set_tests_properties (test_nbm_aircraft_async PROPERTIES TIMEOUT 900)   # 22/12: 137 s da sola, oltre 300 s col PC carico

# IC8TEM-Claude (9/12, voce 89): riquadro degli errori senza ridisegni continui, stessa altezza della 1.6.0
add_executable (test_nbm_banner_fit test_nbm_banner_fit.cpp)
target_link_libraries (test_nbm_banner_fit Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_banner_fit COMMAND test_nbm_banner_fit)
set_tests_properties (test_nbm_banner_fit PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)

# IC8TEM-Claude (9/12, voce 98): Tx1-Tx6 leggibili nella disposizione JTDX a 900 px (anche dopo la vista compatta)
add_executable (test_nbm_jtdx_tx_rows test_nbm_jtdx_tx_rows.cpp)
target_link_libraries (test_nbm_jtdx_tx_rows Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_jtdx_tx_rows COMMAND test_nbm_jtdx_tx_rows)
# in offscreen Qt non trova caratteri senza la cartella di Windows: le altezze sarebbero false
set (_nbm_jtdx_env "QT_QPA_PLATFORM=offscreen")
if (WIN32)
  list (APPEND _nbm_jtdx_env "QT_QPA_FONTDIR=C:/Windows/Fonts")
endif ()
set_tests_properties (test_nbm_jtdx_tx_rows PROPERTIES
  ENVIRONMENT "${_nbm_jtdx_env}"
  TIMEOUT 60)

# IC8TEM-Claude (22/12, voce 554, IW1ACL): spazio perso su Linux e Mac: carattere, margini, riga delle bande, righe dei comandi
add_executable (test_nbm_ui_space test_nbm_ui_space.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmStrips.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_ui_space PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ui_space wsjt_qt wsjt_cxx Qt5::Widgets Qt5::Test Boost::log_setup)
set_target_properties (test_nbm_ui_space PROPERTIES AUTOMOC ON)
add_test (NAME test_nbm_ui_space COMMAND test_nbm_ui_space)
set_tests_properties (test_nbm_ui_space PROPERTIES ENVIRONMENT "${_nbm_jtdx_env}" TIMEOUT 60)

# IC8TEM-Claude (19/12, voce 530, IT9SVJ): pulsanti e campi della finestra principale alti quanto il testo piu' poco
# (non un minimo fisso), mai sotto 20 px, anche a scala 125% e 150%
add_executable (test_nbm_button_height test_nbm_button_height.cpp)
target_include_directories (test_nbm_button_height PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_button_height PRIVATE NBM_FONTS_DIR="${CMAKE_SOURCE_DIR}/fonts")
target_link_libraries (test_nbm_button_height wsjt_qt Qt5::Widgets Qt5::Test)
set_target_properties (test_nbm_button_height PROPERTIES AUTOMOC ON)
add_test (NAME test_nbm_button_height COMMAND test_nbm_button_height)
add_test (NAME test_nbm_button_height_125 COMMAND test_nbm_button_height)
add_test (NAME test_nbm_button_height_150 COMMAND test_nbm_button_height)
add_test (NAME test_nbm_button_height_dpi120 COMMAND test_nbm_button_height)
set_tests_properties (test_nbm_button_height PROPERTIES ENVIRONMENT "${_nbm_jtdx_env}" TIMEOUT 60)
set_tests_properties (test_nbm_button_height_125 PROPERTIES ENVIRONMENT "${_nbm_jtdx_env};QT_ENABLE_HIGHDPI_SCALING=1;QT_SCALE_FACTOR=1.25" TIMEOUT 60)
set_tests_properties (test_nbm_button_height_150 PROPERTIES ENVIRONMENT "${_nbm_jtdx_env};QT_ENABLE_HIGHDPI_SCALING=1;QT_SCALE_FACTOR=1.5" TIMEOUT 60)
# Windows a 125% con Qt 5.15 (fattore arrotondato a 1): caratteri piu' grandi in px, valori del foglio di stile invariati
set_tests_properties (test_nbm_button_height_dpi120 PROPERTIES ENVIRONMENT "${_nbm_jtdx_env};QT_FONT_DPI=120" TIMEOUT 60)

# IC8TEM-Claude (10/12, voce 104): fascia in alto della vista compatta G19 a 750/960/1366 px, italiano e tedesco
add_executable (test_nbm_compact_bar_fit test_nbm_compact_bar_fit.cpp)
target_link_libraries (test_nbm_compact_bar_fit Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_compact_bar_fit COMMAND test_nbm_compact_bar_fit)
set_tests_properties (test_nbm_compact_bar_fit PROPERTIES
  ENVIRONMENT "${_nbm_jtdx_env}"
  TIMEOUT 60)
# IC8TEM-Claude (16/12, voce 399): Bypass mai acceso insieme a «Filtri» o CQ/73, pulsanti delle viste allineati
add_executable (test_nbm_bypass test_nbm_bypass.cpp)
target_include_directories (test_nbm_bypass PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_bypass Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_bypass COMMAND test_nbm_bypass)
set_tests_properties (test_nbm_bypass PROPERTIES
  ENVIRONMENT "${_nbm_jtdx_env}"
  TIMEOUT 60)

# IC8TEM-Claude (22/12, voce 581, IK0NHT): gli avvisi della barra di stato nascosta, in ogni vista
add_executable (test_nbm_notices test_nbm_notices.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmNotices.cpp)
set_target_properties (test_nbm_notices PROPERTIES AUTOMOC ON)
target_include_directories (test_nbm_notices PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_notices Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_notices COMMAND test_nbm_notices)
set_tests_properties (test_nbm_notices PROPERTIES
  ENVIRONMENT "${_nbm_jtdx_env}"
  TIMEOUT 60)

# IC8TEM-Claude (29/12, voce 818): contatore dei QSO e dei quadrati, conti e scritta nello spazio vuoto
add_executable (test_nbm_qso_count test_nbm_qso_count.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmQsoCounter.cpp)
set_target_properties (test_nbm_qso_count PROPERTIES AUTOMOC ON)
target_include_directories (test_nbm_qso_count PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_qso_count Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_qso_count COMMAND test_nbm_qso_count)
set_tests_properties (test_nbm_qso_count PROPERTIES
  ENVIRONMENT "${_nbm_jtdx_env}"
  TIMEOUT 60)

# IC8TEM-Claude (16/12, voce 410): blocco di ascolto uguale in tutte le viste
add_executable (test_nbm_listen test_nbm_listen.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmListenBlock.cpp)
set_target_properties (test_nbm_listen PROPERTIES AUTOMOC ON)
target_include_directories (test_nbm_listen PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_listen PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")   # voce 460: righe AP confermate
target_link_libraries (test_nbm_listen Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_listen COMMAND test_nbm_listen)
set_tests_properties (test_nbm_listen PROPERTIES
  ENVIRONMENT "${_nbm_jtdx_env}"
  TIMEOUT 60)

# IC8TEM-Claude (11/12, voce 320, IC8TEM: «mi serve stringere!»): scheda dei comandi stretta, niente tagliato in it/en/de
add_executable (test_nbm_card_narrow test_nbm_card_narrow.cpp)
target_link_libraries (test_nbm_card_narrow Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_card_narrow COMMAND test_nbm_card_narrow)
set_tests_properties (test_nbm_card_narrow PROPERTIES
  ENVIRONMENT "${_nbm_jtdx_env}"
  TIMEOUT 60)
# IC8TEM-Claude (10/12, voce 109, foto IU1TKT/IW1DQS): righe di Attivita' di banda tagliate con «…» e pallino sempre in vista
add_executable (test_nbm_band_line_fit
  test_nbm_band_line_fit.cpp
  ${CMAKE_SOURCE_DIR}/widgets/displaytext.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmPskHeard.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmPskValidate.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmFalseDecode.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmNetLearn.cpp   # voce 11: tetto di CPU e apprendimento delle reti
  ${CMAKE_SOURCE_DIR}/widgets/NbmMsPriori.cpp
)
target_include_directories (test_nbm_band_line_fit PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_band_line_fit wsjt_qt wsjt_fort_common Qt5::Test)
add_test (NAME test_nbm_band_line_fit COMMAND test_nbm_band_line_fit)
set_tests_properties (test_nbm_band_line_fit PROPERTIES
  ENVIRONMENT "${_nbm_jtdx_env}"
  TIMEOUT 120)

# IC8TEM-Claude (4/12, prove simulate): banco di prove simulate (niente radio, rete o porte seriali)
# Wanted / DXpedition: evidenziazione e rimozione dopo un QSO registrato (cty.dat e log finti)
add_executable (test_nbm_wanted_sim test_nbm_wanted_sim.cpp)
target_link_libraries (test_nbm_wanted_sim wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_nbm_wanted_sim COMMAND test_nbm_wanted_sim)
set_tests_properties (test_nbm_wanted_sim PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)

# IC8TEM-Claude (4/12, prove simulate): C16 lavorati per gruppo di bande (log ADIF finto)
add_executable (test_nbm_worked_group_sim test_nbm_worked_group_sim.cpp)
target_link_libraries (test_nbm_worked_group_sim wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_nbm_worked_group_sim COMMAND test_nbm_worked_group_sim)
set_tests_properties (test_nbm_worked_group_sim PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)

# IC8TEM-Claude (9/12, voce 56): azzeramento fittizio del log anche per colori e «gia' lavorato» (log finto)
add_executable (test_nbm_log_reset_sim test_nbm_log_reset_sim.cpp)
target_link_libraries (test_nbm_log_reset_sim wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_nbm_log_reset_sim COMMAND test_nbm_log_reset_sim)
set_tests_properties (test_nbm_log_reset_sim PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)

# IC8TEM-Claude (9/12, voce 88): fumetti lunghi a capo (decisione e larghezza massima)
add_executable (test_nbm_tooltip_wrap test_nbm_tooltip_wrap.cpp)
target_link_libraries (test_nbm_tooltip_wrap wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_nbm_tooltip_wrap COMMAND test_nbm_tooltip_wrap)
set_tests_properties (test_nbm_tooltip_wrap PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)

# IC8TEM-Claude (17/12, voce 412): fumetti dei menu (testo, posizione, tabella)
add_executable (test_nbm_menu_tips test_nbm_menu_tips.cpp)
target_link_libraries (test_nbm_menu_tips wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_nbm_menu_tips COMMAND test_nbm_menu_tips)
set_tests_properties (test_nbm_menu_tips PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)

# IC8TEM-Claude (28/12, voce 805, IZ8ESX): QSO nuovi aggiunti in fondo all'ADIF dell'altro programma (solo file inventati)
add_executable (test_nbm_other_adif_append test_nbm_other_adif_append.cpp)
target_link_libraries (test_nbm_other_adif_append wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_nbm_other_adif_append COMMAND test_nbm_other_adif_append)
set_tests_properties (test_nbm_other_adif_append PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)

# IC8TEM-Claude (22/12, voce 560, IW1DQS): ADIF di un altro programma in sola lettura (scelte e finestra)
add_executable (test_nbm_other_adif test_nbm_other_adif.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmOtherAdifDialog.cpp)
target_link_libraries (test_nbm_other_adif wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_other_adif COMMAND test_nbm_other_adif)
set_tests_properties (test_nbm_other_adif PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)

# IC8TEM-Claude (5/12, C16): lo stesso C16 col log VERO, solo se NBM_C16_REAL_ADIF punta a una copia del log
# (il log non sta nel repository); senza la variabile la prova si salta
add_executable (test_nbm_worked_group_reallog test_nbm_worked_group_reallog.cpp)
target_link_libraries (test_nbm_worked_group_reallog wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_nbm_worked_group_reallog COMMAND test_nbm_worked_group_reallog)
set_tests_properties (test_nbm_worked_group_reallog PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  SKIP_RETURN_CODE 77
  TIMEOUT 600)

# IC8TEM-Claude (4/12, prove simulate): allarme risorse con sequenze simulate (solo logica)
add_executable (test_nbm_resources_sim
  test_nbm_resources_sim.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmResources.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
)
target_link_libraries (test_nbm_resources_sim wsjt_qt Boost::log_setup Qt5::Test)
if (WIN32)
  target_link_libraries (test_nbm_resources_sim psapi)
endif ()
add_test (NAME test_nbm_resources_sim COMMAND test_nbm_resources_sim)
set_tests_properties (test_nbm_resources_sim PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)

# IC8TEM-Claude (20/12, voce 551): memoria sul Mac (livello di pressione, phys_footprint) e chiavi di Darwin/Info.plist.in
add_executable (test_nbm_mac_memory test_nbm_mac_memory.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmResources.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_mac_memory PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_mac_memory PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_mac_memory wsjt_qt Boost::log_setup Qt5::Test)
if (WIN32)
  target_link_libraries (test_nbm_mac_memory psapi)
endif ()
add_test (NAME test_nbm_mac_memory COMMAND test_nbm_mac_memory)
set_tests_properties (test_nbm_mac_memory PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)

# IC8TEM-Claude (4/12, prove simulate): bande programmate FT8 con orologio e stazione finti
add_executable (test_nbm_band_schedule_sim
  test_nbm_band_schedule_sim.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmBandSchedule.cpp
)
target_link_libraries (test_nbm_band_schedule_sim Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_band_schedule_sim COMMAND test_nbm_band_schedule_sim)
set_tests_properties (test_nbm_band_schedule_sim PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 30)

# IC8TEM-Claude (5/12, D11): regolatore del carico di decodifica e riduzione dei candidati FT8 (solo logica)
add_executable (test_nbm_decode_load test_nbm_decode_load.cpp)
target_include_directories (test_nbm_decode_load PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_decode_load Qt5::Test)
add_test (NAME test_nbm_decode_load COMMAND test_nbm_decode_load)
set_tests_properties (test_nbm_decode_load PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (5/12, B2/V9): coppie RX/TX crossband (QO-100, RS-44, 160 m Asia) e campi ADIF per LoTW
add_executable (test_nbm_crossband test_nbm_crossband.cpp ${CMAKE_SOURCE_DIR}/logbook/AdifQso.cpp)
target_include_directories (test_nbm_crossband PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_crossband Qt5::Test)
add_test (NAME test_nbm_crossband COMMAND test_nbm_crossband)
set_tests_properties (test_nbm_crossband PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (22/12, voce 660, IV3DXW): la finestra Log QSO vera con un QSO via satellite (RS-44, QO-100): campi e ADIF
qt5_wrap_ui (test_nbm_log_satellite_UIS ${CMAKE_SOURCE_DIR}/widgets/logqso.ui)
add_executable (test_nbm_log_satellite test_nbm_log_satellite.cpp
  ${CMAKE_SOURCE_DIR}/widgets/logqso.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmHunt.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmHunt.hpp
  ${test_nbm_log_satellite_UIS})
target_include_directories (test_nbm_log_satellite PRIVATE ${CMAKE_CURRENT_BINARY_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_log_satellite wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_log_satellite COMMAND test_nbm_log_satellite)
set_tests_properties (test_nbm_log_satellite PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)

# IC8TEM-Claude (22/12, voce 659): bande satellite (QO-100, RS-44): full duplex, mia eco, periodi trasmessi, SDR o radio
add_executable (test_nbm_sat_band test_nbm_sat_band.cpp)
target_include_directories (test_nbm_sat_band PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_sat_band Qt5::Test)
add_test (NAME test_nbm_sat_band COMMAND test_nbm_sat_band)
set_tests_properties (test_nbm_sat_band PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (22/12, voce 660): SGP4 per orbite basse (vettori pubblicati di Vallado), TLE, azimut, elevazione, velocita'
# radiale e passaggi (NbmSgp4.hpp, NbmSatOrbit.hpp: funzioni pure)
add_executable (test_nbm_sgp4 test_nbm_sgp4.cpp)
target_include_directories (test_nbm_sgp4 PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_sgp4 Qt5::Test)
add_test (NAME test_nbm_sgp4 COMMAND test_nbm_sgp4)
set_tests_properties (test_nbm_sgp4 PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (22/12, voce 660): Doppler di RS-44: dial fra un periodo e l'altro, audio ricevuto e onda TX corretti in
# continuo, salita sempre dentro il trasponder, dati orbitali una volta al giorno (NbmSatDoppler.hpp, NbmSatStation.hpp)
add_executable (test_nbm_sat_doppler test_nbm_sat_doppler.cpp)
target_include_directories (test_nbm_sat_doppler PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_sat_doppler Qt5::Test)
add_test (NAME test_nbm_sat_doppler COMMAND test_nbm_sat_doppler)
set_tests_properties (test_nbm_sat_doppler PROPERTIES TIMEOUT 60)

# IC8TEM-Claude (22/12, voce 603): calcolo degli aerei solo dai 2 m in su e mai su QO-100 (regola pura)
add_executable (test_nbm_aircraft_band test_nbm_aircraft_band.cpp ${CMAKE_SOURCE_DIR}/models/Bands.cpp)
target_include_directories (test_nbm_aircraft_band PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_BINARY_DIR})
target_link_libraries (test_nbm_aircraft_band Qt5::Test)
add_test (NAME test_nbm_aircraft_band COMMAND test_nbm_aircraft_band)
set_tests_properties (test_nbm_aircraft_band PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (5/12, prove simulate): Multi Answer (coda, slot, SMSG, niente doppioni entro 10 minuti,
# «rispondi subito») e RR73 tardivo con decodifiche finte; decisioni pure in widgets/NbmMaLogic.hpp.
# Radio.cpp compilato qui (solo base_callsign): niente dipendenza da wsjt_qt, che si ricompila con il programma
add_executable (test_nbm_multianswer_sim test_nbm_multianswer_sim.cpp ${CMAKE_SOURCE_DIR}/Radio.cpp)
target_include_directories (test_nbm_multianswer_sim PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_BINARY_DIR})
target_compile_definitions (test_nbm_multianswer_sim PRIVATE UDP_STATIC_DEFINE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")   # voci 665-667
target_link_libraries (test_nbm_multianswer_sim Qt5::Test)
add_test (NAME test_nbm_multianswer_sim COMMAND test_nbm_multianswer_sim)
set_tests_properties (test_nbm_multianswer_sim PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (12/12, voce 390 A1): database dei nominativi della fase tardiva con gli hash (widgets/NbmLateCallDb.hpp)
add_executable (test_nbm_late_calldb test_nbm_late_calldb.cpp)
target_include_directories (test_nbm_late_calldb PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_late_calldb Qt5::Test)
add_test (NAME test_nbm_late_calldb COMMAND test_nbm_late_calldb)
set_tests_properties (test_nbm_late_calldb PROPERTIES TIMEOUT 60)

# IC8TEM-Claude (17/12, voce 484): lotti tardivi che non vengono dall'audio del periodo (WAV di un'altra istanza)
add_executable (test_nbm_late_batch test_nbm_late_batch.cpp)
target_include_directories (test_nbm_late_batch PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_late_batch Qt5::Test)
add_test (NAME test_nbm_late_batch COMMAND test_nbm_late_batch)
set_tests_properties (test_nbm_late_batch PROPERTIES TIMEOUT 60)

# IC8TEM-Claude (31/12, voce 894): filtro a somme mobili della sottrazione FT8 e FT4 di MSHV
add_executable (test_nbm_sliding_lowpass test_nbm_sliding_lowpass.cpp)
target_include_directories (test_nbm_sliding_lowpass PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_sliding_lowpass Qt5::Test)
add_test (NAME test_nbm_sliding_lowpass COMMAND test_nbm_sliding_lowpass)
set_tests_properties (test_nbm_sliding_lowpass PROPERTIES TIMEOUT 60)

# IC8TEM-Claude (31/12, voce 920): sicurezza della riga nel fumetto
add_executable (test_nbm_row_confidence test_nbm_row_confidence.cpp)
target_include_directories (test_nbm_row_confidence PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_row_confidence Qt5::Test)
add_test (NAME test_nbm_row_confidence COMMAND test_nbm_row_confidence)
set_tests_properties (test_nbm_row_confidence PROPERTIES TIMEOUT 60)

# NBMODES-IC8TEM (voce 915, 31/12): elenco di chi ha chiamato CQ da poco
add_executable (test_nbm_recent_cq test_nbm_recent_cq.cpp)
target_include_directories (test_nbm_recent_cq PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_recent_cq Qt5::Test)
add_test (NAME test_nbm_recent_cq COMMAND test_nbm_recent_cq)
set_tests_properties (test_nbm_recent_cq PROPERTIES TIMEOUT 60)

# IC8TEM-Claude (10/12, voci 181, 183, 184, 185): idee dal firmware sBITX di VU3EXH, funzioni pure scritte da zero
# (TX nel buco libero, CQ persi, protezione SWR con valori finti, maschera delle portanti con il suo costo per riga)
add_executable (test_nbm_sbitx_ideas test_nbm_sbitx_ideas.cpp)
target_include_directories (test_nbm_sbitx_ideas PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_BINARY_DIR})
target_link_libraries (test_nbm_sbitx_ideas Qt5::Test)
add_test (NAME test_nbm_sbitx_ideas COMMAND test_nbm_sbitx_ideas)
set_tests_properties (test_nbm_sbitx_ideas PROPERTIES TIMEOUT 60)

# IC8TEM-Claude (5/12, S4): sorgente SDR rtl_tcp con un finto server rtl_tcp su 127.0.0.1 (niente chiavetta)
add_executable (test_nbm_rtltcp test_nbm_rtltcp.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmRtlTcp.cpp ${CMAKE_SOURCE_DIR}/lib/nbm_iqchan.cpp)
target_include_directories (test_nbm_rtltcp PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_rtltcp Qt5::Network Qt5::Test)
add_test (NAME test_nbm_rtltcp COMMAND test_nbm_rtltcp)
set_tests_properties (test_nbm_rtltcp PROPERTIES TIMEOUT 60)
# IC8TEM-Claude (16/12, voce 44b S7): SpyServer senza Airspy, con un finto server
add_executable (test_nbm_spyserver test_nbm_spyserver.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSpyServer.cpp ${CMAKE_SOURCE_DIR}/lib/nbm_iqchan.cpp)
target_include_directories (test_nbm_spyserver PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_spyserver Qt5::Network Qt5::Test)
add_test (NAME test_nbm_spyserver COMMAND test_nbm_spyserver)
set_tests_properties (test_nbm_spyserver PROPERTIES TIMEOUT 60)

# IC8TEM-Claude (16/12, voce 44b S7): KiwiSDR in I/Q senza ricevitore, con un finto server websocket
add_executable (test_nbm_kiwi_iq test_nbm_kiwi_iq.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmKiwiIq.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmKiwiAudio.cpp ${CMAKE_SOURCE_DIR}/lib/nbm_iqchan.cpp)
target_include_directories (test_nbm_kiwi_iq PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_kiwi_iq Qt5::Network Qt5::WebSockets Qt5::Test)
add_test (NAME test_nbm_kiwi_iq COMMAND test_nbm_kiwi_iq)
set_tests_properties (test_nbm_kiwi_iq PROPERTIES TIMEOUT 200)

# IC8TEM-Claude (16/12, voce 44b S7): KiwiSDR in audio USB (ADPCM contro un tono noto, nuova frequenza, server pieno,
# riconnessione) con un finto server websocket, e il trucco (2x, 0) attraverso il canalizzatore
add_executable (test_nbm_kiwi_audio test_nbm_kiwi_audio.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmKiwiIq.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmKiwiAudio.cpp ${CMAKE_SOURCE_DIR}/lib/nbm_iqchan.cpp)
target_include_directories (test_nbm_kiwi_audio PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_kiwi_audio Qt5::Network Qt5::WebSockets Qt5::Test)
add_test (NAME test_nbm_kiwi_audio COMMAND test_nbm_kiwi_audio)
set_tests_properties (test_nbm_kiwi_audio PROPERTIES TIMEOUT 90)

# IC8TEM-Claude (29/12, voce 832): indirizzo della pagina incollato, ricevitori usati e preferiti, elenco pubblico nel browser
add_executable (test_nbm_kiwi_panel test_nbm_kiwi_panel.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmKiwiPanel.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmKiwiPanel.hpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmKiwiIq.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmKiwiAudio.cpp)
target_include_directories (test_nbm_kiwi_panel PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_kiwi_panel Qt5::Widgets Qt5::Network Qt5::WebSockets Qt5::Test)
add_test (NAME test_nbm_kiwi_panel COMMAND test_nbm_kiwi_panel)
set_tests_properties (test_nbm_kiwi_panel PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (11/12, voce 13): flusso I/Q TCI che si corregge da solo (riavvio del flusso, riconnessione, cambio
# sorgente, resa dopo il limite) contro un finto server TCI su 127.0.0.1 (nbm_fake_tci.hpp), senza radio ne' TX
add_executable (test_nbm_tci_iq test_nbm_tci_iq.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmTciIq.cpp)
target_include_directories (test_nbm_tci_iq PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries (test_nbm_tci_iq Qt5::Network Qt5::WebSockets Qt5::Test)
add_test (NAME test_nbm_tci_iq COMMAND test_nbm_tci_iq)
set_tests_properties (test_nbm_tci_iq PROPERTIES TIMEOUT 120)
# banda larga con l'audio TCI: la sorgente SDR vera (SdrAudioInput) avviata con startSecondOnly, caduta del server,
# chiusura del flusso a finestra chiusa
# SdrAudioInput sta nell'eseguibile nbmodes, non in una libreria: qui i suoi sorgenti e quelli delle sorgenti I/Q
set (NBM_SDR_INPUT_SOURCES
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrInput.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmSmartBlanker.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrExtIo.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmSdrExtIoBridge.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmSdrPlay.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrTci.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmTciIq.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrAngel.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmSdrIcomD3xx.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrIc7610Auto.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrSoundIq.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmSdrRtlTcp.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmRtlTcp.cpp ${CMAKE_SOURCE_DIR}/lib/nbm_iqchan.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrSpyServer.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmSpyServer.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrKiwiIq.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmKiwiIq.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrKiwiAudio.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmKiwiAudio.cpp
  # voce 813
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrRtlSdr.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrAirspy.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrAirspyHf.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrHackRf.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrSoapy.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrHpsdr.cpp
  ${CMAKE_SOURCE_DIR}/Audio/soundin.cpp ${CMAKE_SOURCE_DIR}/Audio/AudioInputSource.hpp
  ${CMAKE_SOURCE_DIR}/Audio/AudioStreamDescriptor.cpp)
add_executable (test_nbm_tci_wide test_nbm_tci_wide.cpp ${NBM_SDR_INPUT_SOURCES})
target_include_directories (test_nbm_tci_wide PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries (test_nbm_tci_wide wsjt_qt wsjt_cxx wsjt_fort_common Qt5::Test Qt5::WebSockets Qt5::Network Qt5::Multimedia Boost::log_setup)
add_test (NAME test_nbm_tci_wide COMMAND test_nbm_tci_wide)
set_tests_properties (test_nbm_tci_wide PROPERTIES TIMEOUT 120)

# IC8TEM-Claude (22/12, voce 565): uscita I/Q per MAP65 e QMAP con la sorgente SDR vera: TCI (finto server) e, su Windows,
# IC-7610 (FTD3XX.dll finta) col transverter e DLL ExtIO finte; due programmi in ascolto, ricevitore fermo, stato per la finestra
add_executable (test_nbm_iq_out_sdr test_nbm_iq_out_sdr.cpp ${NBM_SDR_INPUT_SOURCES})
target_include_directories (test_nbm_iq_out_sdr PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries (test_nbm_iq_out_sdr wsjt_qt wsjt_cxx wsjt_fort_common Qt5::Test Qt5::WebSockets Qt5::Network Qt5::Multimedia Boost::log_setup)
add_test (NAME test_nbm_iq_out_sdr COMMAND test_nbm_iq_out_sdr)
set_tests_properties (test_nbm_iq_out_sdr PROPERTIES TIMEOUT 400)   # un minuto e mezzo; col PC al 100 % quasi tre

# IC8TEM-Claude (22/12, voce 557, IK0NHT, IC-7610): comandi CI-V e campioni della porta [USB 2] (guida Icom A7380-10EX)
add_executable (test_nbm_icom_iq test_nbm_icom_iq.cpp)
target_include_directories (test_nbm_icom_iq PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_icom_iq Qt5::Test)
add_test (NAME test_nbm_icom_iq COMMAND test_nbm_icom_iq)
set_tests_properties (test_nbm_icom_iq PROPERTIES TIMEOUT 30)
# la sorgente SDR vera con una FTD3XX.dll finta (I/Q sintetico, risposte CI-V, cavo staccato): niente radio
if (WIN32)
  target_link_libraries (test_nbm_tci_wide setupapi)
  add_library (ftd3xx_finta SHARED nbm_fake_d3xx.cpp)
  set_target_properties (ftd3xx_finta PROPERTIES PREFIX "" LINK_FLAGS "-Wl,--kill-at")
  add_executable (test_nbm_icom_d3xx test_nbm_icom_d3xx.cpp ${NBM_SDR_INPUT_SOURCES})
  add_dependencies (test_nbm_icom_d3xx ftd3xx_finta)
  target_compile_definitions (test_nbm_icom_d3xx PRIVATE FAKE_D3XX_DLL="$<TARGET_FILE:ftd3xx_finta>")
  target_include_directories (test_nbm_icom_d3xx PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries (test_nbm_icom_d3xx wsjt_qt wsjt_cxx wsjt_fort_common Qt5::Test Qt5::WebSockets Qt5::Network Qt5::Multimedia Boost::log_setup setupapi)
  add_test (NAME test_nbm_icom_d3xx COMMAND test_nbm_icom_d3xx)
  set_tests_properties (test_nbm_icom_d3xx PROPERTIES TIMEOUT 300)   # voce 596: tre attese di 5-10 s in piu', 90 s su un PC carico
  add_dependencies (test_nbm_iq_out_sdr ftd3xx_finta)
  target_compile_definitions (test_nbm_iq_out_sdr PRIVATE FAKE_D3XX_DLL="$<TARGET_FILE:ftd3xx_finta>")
  target_link_libraries (test_nbm_iq_out_sdr setupapi)
  # IC8TEM-Claude (22/12, voce 632): il motore SDRplay con un'API finta: parametri, tono alla frequenza giusta, cavo staccato e
  # ripresa. Ha il nome di quella vera, perche' il motore la cerca cosi': sta in una cartella sua, se no la troverebbero le altre prove
  add_library (sdrplay_finta SHARED nbm_fake_sdrplay.cpp)
  set_target_properties (sdrplay_finta PROPERTIES PREFIX "" OUTPUT_NAME sdrplay_api
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/sdrplay_finta")
  add_executable (test_nbm_sdrplay test_nbm_sdrplay.cpp ${NBM_SDR_INPUT_SOURCES})
  add_dependencies (test_nbm_sdrplay sdrplay_finta)
  target_compile_definitions (test_nbm_sdrplay PRIVATE FAKE_SDRPLAY_DLL="$<TARGET_FILE:sdrplay_finta>")
  target_include_directories (test_nbm_sdrplay PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries (test_nbm_sdrplay wsjt_qt wsjt_cxx wsjt_fort_common Qt5::Test Qt5::WebSockets Qt5::Network Qt5::Multimedia Boost::log_setup setupapi)
  add_test (NAME test_nbm_sdrplay COMMAND test_nbm_sdrplay)
  set_tests_properties (test_nbm_sdrplay PROPERTIES TIMEOUT 300)
endif ()

# IC8TEM-Claude (22/12, voce 565): il motore ExtIO con DLL finte (extio_finta32.c): a 32 bit col ponte nbm-extio32.exe (nomi
# semplici, e nomi decorati con le sole funzioni obbligatorie) e a 64 bit dentro il programma. Niente radio
# IC8TEM-Claude (29/12, voce 813): quelle a 64 bit anche col ponte nbm-extio64.exe, che c'e' solo con NBMODES a 64 bit
if (TARGET nbm-extio64)
  set (_nbm_finta "${CMAKE_CURRENT_BINARY_DIR}/extio_finta32.dll")
  set (_nbm_povera "${CMAKE_CURRENT_BINARY_DIR}/extio_finta32_povera.dll")
  nbm_extio32_build ("${_nbm_finta}" "${CMAKE_CURRENT_SOURCE_DIR}/extio_finta32.c"
    LINK -shared -Wl,-e,_DllMain@12 "${CMAKE_CURRENT_SOURCE_DIR}/extio_finta32.def"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/extio_finta32.def")
  nbm_extio32_build ("${_nbm_povera}" "${CMAKE_CURRENT_SOURCE_DIR}/extio_finta32.c" CFLAGS -DFINTA_POVERA
    LINK -shared -Wl,-e,_DllMain@12 "${CMAKE_CURRENT_SOURCE_DIR}/extio_finta32_povera.def" "${_nbm_finta}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/extio_finta32_povera.def" "${_nbm_finta}")
  add_custom_target (extio_finte32 DEPENDS "${_nbm_finta}" "${_nbm_povera}")
  add_dependencies (extio_finte32 nbm-extio32)
  add_library (extio_finta64 SHARED extio_finta32.c)
  set_target_properties (extio_finta64 PROPERTIES PREFIX "")
  add_executable (test_nbm_extio_bridge test_nbm_extio_bridge.cpp
    ${CMAKE_SOURCE_DIR}/Audio/NbmSdrExtIo.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmSdrExtIoBridge.cpp)
  add_dependencies (test_nbm_extio_bridge extio_finte32 extio_finta64 nbm-extio64)
  target_compile_definitions (test_nbm_extio_bridge PRIVATE NBM_EXTIO32_EXE="${NBM_EXTIO32_EXE}"
    NBM_EXTIO64_EXE="${NBM_EXTIO64_EXE}" FINTA32_DLL="${_nbm_finta}" FINTA32_POVERA_DLL="${_nbm_povera}" FINTA64_DLL="$<TARGET_FILE:extio_finta64>")
  target_include_directories (test_nbm_extio_bridge PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries (test_nbm_extio_bridge wsjt_qt wsjt_cxx Qt5::Test Boost::log_setup psapi)
  add_test (NAME test_nbm_extio_bridge COMMAND test_nbm_extio_bridge)
  set_tests_properties (test_nbm_extio_bridge PROPERTIES TIMEOUT 400)   # meno di un minuto; col PC al 100 % quasi quattro
  add_dependencies (test_nbm_iq_out_sdr extio_finte32 extio_finta64)
  target_compile_definitions (test_nbm_iq_out_sdr PRIVATE NBM_EXTIO32_EXE="${NBM_EXTIO32_EXE}"
    FINTA32_DLL="${_nbm_finta}" FINTA64_DLL="$<TARGET_FILE:extio_finta64>")
  # IC8TEM-Claude (29/12, voce 833, IK0XBX): IC-7610 automatico, con la FTD3XX.dll e le DLL ExtIO finte: scelta della strada, foto
  add_executable (test_nbm_ic7610_auto test_nbm_ic7610_auto.cpp ${NBM_SDR_INPUT_SOURCES})
  add_dependencies (test_nbm_ic7610_auto ftd3xx_finta extio_finte32 extio_finta64 nbm-extio64)
  target_compile_definitions (test_nbm_ic7610_auto PRIVATE FAKE_D3XX_DLL="$<TARGET_FILE:ftd3xx_finta>"
    NBM_EXTIO32_EXE="${NBM_EXTIO32_EXE}" FINTA32_DLL="${_nbm_finta}")
  target_include_directories (test_nbm_ic7610_auto PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries (test_nbm_ic7610_auto wsjt_qt wsjt_cxx wsjt_fort_common Qt5::Test Qt5::WebSockets Qt5::Network Qt5::Multimedia Boost::log_setup setupapi)
  add_test (NAME test_nbm_ic7610_auto COMMAND test_nbm_ic7610_auto)
  set_tests_properties (test_nbm_ic7610_auto PROPERTIES TIMEOUT 300)
  # IC8TEM-Claude (22/12, voce 707): aprire e chiudere un ricevitore lento non ferma il thread dell'audio. Misura dei tempi: da sola
  add_executable (test_nbm_sdr_no_gap test_nbm_sdr_no_gap.cpp ${NBM_SDR_INPUT_SOURCES})
  add_dependencies (test_nbm_sdr_no_gap sdrplay_finta ftd3xx_finta extio_finte32 extio_finta64)
  target_compile_definitions (test_nbm_sdr_no_gap PRIVATE FAKE_SDRPLAY_DLL="$<TARGET_FILE:sdrplay_finta>"
    FAKE_D3XX_DLL="$<TARGET_FILE:ftd3xx_finta>" NBM_EXTIO32_EXE="${NBM_EXTIO32_EXE}"
    FINTA32_DLL="${_nbm_finta}" FINTA64_DLL="$<TARGET_FILE:extio_finta64>")
  target_include_directories (test_nbm_sdr_no_gap PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries (test_nbm_sdr_no_gap wsjt_qt wsjt_cxx wsjt_fort_common Qt5::Test Qt5::WebSockets Qt5::Network Qt5::Multimedia Boost::log_setup setupapi)
  add_test (NAME test_nbm_sdr_no_gap COMMAND test_nbm_sdr_no_gap)
  set_tests_properties (test_nbm_sdr_no_gap PROPERTIES TIMEOUT 300 RUN_SERIAL TRUE)
endif ()

# IC8TEM-Claude (5/12, filtro a priori): marca AP, mittente, risposta PSKReporter in scatola e stati
# trattenuta/confermata/dubbia con orologio finto (niente rete ne' decoder)
add_executable (test_nbm_ap_filter test_nbm_ap_filter.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmApFilter.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmPskConfirm.cpp)
target_include_directories (test_nbm_ap_filter PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_ap_filter PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")   # voce 646
target_link_libraries (test_nbm_ap_filter Qt5::Test)
add_test (NAME test_nbm_ap_filter COMMAND test_nbm_ap_filter)
set_tests_properties (test_nbm_ap_filter PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (8/12, voce 23): riconoscitore MS a priori: candidati, pezzi di testo, righe dubbie, gate appreso
# IC8TEM-Claude (30/12, voce 904): avviso «MSK144 lento, stringi F Tol»
add_executable (test_nbm_msk_slow test_nbm_msk_slow.cpp)
target_include_directories (test_nbm_msk_slow PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_msk_slow Qt5::Test)
add_test (NAME test_nbm_msk_slow COMMAND test_nbm_msk_slow)
set_tests_properties (test_nbm_msk_slow PROPERTIES TIMEOUT 30)
add_executable (test_nbm_ms_priori test_nbm_ms_priori.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmMsPriori.cpp)
target_include_directories (test_nbm_ms_priori PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ms_priori Qt5::Test)
add_test (NAME test_nbm_ms_priori COMMAND test_nbm_ms_priori)
set_tests_properties (test_nbm_ms_priori PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (8/12, voce 10): FSK441, messaggi IARU, rapporto dai ping e auto-sequenza come MSHV con righe finte
add_executable (test_nbm_fsk441_seq test_nbm_fsk441_seq.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmFsk441Seq.cpp)
target_include_directories (test_nbm_fsk441_seq PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_fsk441_seq Qt5::Test)
add_test (NAME test_nbm_fsk441_seq COMMAND test_nbm_fsk441_seq)
set_tests_properties (test_nbm_fsk441_seq PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (19/12, voce 537, IK0NHT): ricerca della FTD3XX.dll per l'IC-7610 diretto (intestazione PE a 32/64 bit,
# elenco dei percorsi, messaggi), senza radio e senza DLL vere
add_executable (test_nbm_d3xx_find test_nbm_d3xx_find.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmD3xxFind.hpp)
target_include_directories (test_nbm_d3xx_find PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_d3xx_find Qt5::Test)
add_test (NAME test_nbm_d3xx_find COMMAND test_nbm_d3xx_find)
set_tests_properties (test_nbm_d3xx_find PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (16/12, voce 427): macro Tx1-Tx7 come MSHV, macro di serie = messaggi di oggi
add_executable (test_nbm_tx_macros test_nbm_tx_macros.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmTxMacros.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmFsk441Seq.cpp)
target_include_directories (test_nbm_tx_macros PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_tx_macros Qt5::Test)
add_test (NAME test_nbm_tx_macros COMMAND test_nbm_tx_macros)
set_tests_properties (test_nbm_tx_macros PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (9/12, voce 90): aggancio di un nominativo col tasto destro su Abilita TX (armare, scatto prima dei
# filtri, cicli del watchdog, ritorno all'attesa, disarmo al log)
add_executable (test_nbm_call_arm test_nbm_call_arm.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmCallArm.cpp)
target_include_directories (test_nbm_call_arm PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_call_arm Qt5::Test)
add_test (NAME test_nbm_call_arm COMMAND test_nbm_call_arm)
set_tests_properties (test_nbm_call_arm PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (24/12): quote del terreno *.q16 e fattore k a strati dai dati di LIVETROPOVHF, con file finti
add_executable (test_nbm_livetropo test_nbm_livetropo.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmLiveTropo.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmAircraft.cpp)
target_include_directories (test_nbm_livetropo PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_livetropo Qt5::Test)
add_test (NAME test_nbm_livetropo COMMAND test_nbm_livetropo)
set_tests_properties (test_nbm_livetropo PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (5/12, S4): collaudo automatico rtl_tcp dall'inizio alla fine: finto rtl_tcp in tempo reale con un
# periodo FT8 vero in I/Q a 8 bit, client vero, IqChannel, decoder vero (nbmodes-decoder); circa 90 s.
# jt9 si definisce dopo tests/: $<TARGET_FILE:jt9> si risolve lo stesso alla generazione, la dipendenza
# (add_dependencies) si mette nel CMakeLists.txt principale dopo add_executable (jt9)
add_executable (test_nbm_rtltcp_collaudo test_nbm_rtltcp_collaudo.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmRtlTcp.cpp ${CMAKE_SOURCE_DIR}/lib/nbm_iqchan.cpp)
target_include_directories (test_nbm_rtltcp_collaudo PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_rtltcp_collaudo PRIVATE
  NBM_SAMPLE_FT8_WAV="${CMAKE_SOURCE_DIR}/samples/FT8/210703_133430.wav")
target_link_libraries (test_nbm_rtltcp_collaudo Qt5::Network Qt5::Test)
add_test (NAME test_nbm_rtltcp_collaudo
  COMMAND ${CMAKE_COMMAND} -E env NBM_DECODER=$<TARGET_FILE:jt9> $<TARGET_FILE:test_nbm_rtltcp_collaudo>)
# in serie (tempo reale) e fuori dai giri lenti e di rilascio come le altre prove lunghe (decode-thread-long)
set_tests_properties (test_nbm_rtltcp_collaudo PROPERTIES TIMEOUT 600 RUN_SERIAL TRUE
  LABELS "collaudo;decode-thread-long")

# IC8TEM-Claude (5/12, T3 multimodo): ascolto a banda larga con piu' modi insieme (FT8+FT4, FT2): modi e frequenze
# dal campo Frequenze e periodi per corsia; parti pure in widgets/NbmWideModes.hpp (niente MSHV)
add_executable (test_nbm_wide_modes test_nbm_wide_modes.cpp ${CMAKE_SOURCE_DIR}/lib/nbm_iqchan.cpp)   # voce 115: stesso criterio di banda
target_include_directories (test_nbm_wide_modes PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_wide_modes Qt5::Test)
add_test (NAME test_nbm_wide_modes COMMAND test_nbm_wide_modes)
set_tests_properties (test_nbm_wide_modes PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (29/12, voce 829): linguette dell'ascolto a banda larga: chi puo' usare il ricevitore, impostazioni, finestra
add_executable (test_nbm_wide_use test_nbm_wide_use.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmWideTabs.cpp)
target_compile_definitions (test_nbm_wide_use PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_include_directories (test_nbm_wide_use PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_wide_use Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_wide_use COMMAND test_nbm_wide_use)
set_tests_properties (test_nbm_wide_use PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QPA_FONTDIR=C:/Windows/Fonts")
# IC8TEM-Claude (16/12, voce 62 / T3): scheda Segnalazioni DX dell'ascolto a banda larga (logica pura)
add_executable (test_nbm_dx_alert test_nbm_dx_alert.cpp)
target_include_directories (test_nbm_dx_alert PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_dx_alert Qt5::Test)
add_test (NAME test_nbm_dx_alert COMMAND test_nbm_dx_alert)
set_tests_properties (test_nbm_dx_alert PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (24/12, voce 748): DX che interessa in FT4 mentre si e' in FT8 (logica pura)
add_executable (test_nbm_ft4_alert test_nbm_ft4_alert.cpp)
target_include_directories (test_nbm_ft4_alert PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ft4_alert Qt5::Test)
add_test (NAME test_nbm_ft4_alert COMMAND test_nbm_ft4_alert)
set_tests_properties (test_nbm_ft4_alert PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (6/12, V2): ordine delle versioni degli aggiornamenti silenziosi (rc1 < rc2 < finale, 1.0.4 < 1.0.10)
add_executable (test_nbm_version_compare test_nbm_version_compare.cpp)
target_include_directories (test_nbm_version_compare PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_version_compare Qt5::Test)
add_test (NAME test_nbm_version_compare COMMAND test_nbm_version_compare)
set_tests_properties (test_nbm_version_compare PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (20/12, voce 552): su Linux da dove arriva NBMODES (deb, pacchetto Arch, AppImage) per l'aggiornatore
add_executable (test_nbm_install_source test_nbm_install_source.cpp)
target_include_directories (test_nbm_install_source PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_install_source Qt5::Test)
add_test (NAME test_nbm_install_source COMMAND test_nbm_install_source)
set_tests_properties (test_nbm_install_source PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (6/12): benchmark dei decoder FT8 (riepilogo del decoder e riga CSV)
add_executable (test_nbm_decoder_bench test_nbm_decoder_bench.cpp)
target_include_directories (test_nbm_decoder_bench PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_decoder_bench Qt5::Test)
add_test (NAME test_nbm_decoder_bench COMMAND test_nbm_decoder_bench)
set_tests_properties (test_nbm_decoder_bench PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (6/12, voce 37): filtro delle decodifiche, «nascondi il mio continente»
add_executable (test_nbm_decode_filter test_nbm_decode_filter.cpp)
target_include_directories (test_nbm_decode_filter PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_decode_filter Qt5::Test)
target_compile_definitions (test_nbm_decode_filter PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")   # voce 561: punti di chiamata
add_test (NAME test_nbm_decode_filter COMMAND test_nbm_decode_filter)
set_tests_properties (test_nbm_decode_filter PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (6/12, vista compatta): nome dell'istanza (-r) e colore dell'istanza
add_executable (test_nbm_instance test_nbm_instance.cpp)
target_include_directories (test_nbm_instance PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_instance Qt5::Gui Qt5::Test)
add_test (NAME test_nbm_instance COMMAND test_nbm_instance)
set_tests_properties (test_nbm_instance PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (6/12, voce 9a): spezzoni WAV dei ping MSK144 decodificati
add_executable (test_nbm_ping_wav test_nbm_ping_wav.cpp)
target_include_directories (test_nbm_ping_wav PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ping_wav Qt5::Test)
add_test (NAME test_nbm_ping_wav COMMAND test_nbm_ping_wav)
set_tests_properties (test_nbm_ping_wav PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (6/12, voce 9d): ping del periodo MS e statistica della sessione
add_executable (test_nbm_ping_stats test_nbm_ping_stats.cpp)
target_include_directories (test_nbm_ping_stats PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ping_stats Qt5::Test)
add_test (NAME test_nbm_ping_stats COMMAND test_nbm_ping_stats)
set_tests_properties (test_nbm_ping_stats PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (17/12, voce 464): misure del display MS in finestra a parte e passo delle etichette dei secondi
add_executable (test_nbm_ping_size test_nbm_ping_size.cpp)
target_include_directories (test_nbm_ping_size PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ping_size Qt5::Test)
add_test (NAME test_nbm_ping_size COMMAND test_nbm_ping_size)
set_tests_properties (test_nbm_ping_size PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (6/12, voce 9c): decoder MSK144 automatici
add_executable (test_nbm_msk_decoders test_nbm_msk_decoders.cpp)
target_include_directories (test_nbm_msk_decoders PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_msk_decoders Qt5::Test)
add_test (NAME test_nbm_msk_decoders COMMAND test_nbm_msk_decoders)
set_tests_properties (test_nbm_msk_decoders PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (6/12, voce 38): decoder SD verificato sul WAV FT8 di esempio col benchmark dei decoder
add_test (NAME test_nbm_ft8_sd
  COMMAND ${CMAKE_COMMAND} -DJT9=$<TARGET_FILE:jt9> -DWAV=${CMAKE_SOURCE_DIR}/samples/FT8/210703_133430.wav
          -DWORK=${CMAKE_CURRENT_BINARY_DIR}/ft8_sd -P ${CMAKE_CURRENT_SOURCE_DIR}/check_ft8_sd.cmake)
set_tests_properties (test_nbm_ft8_sd PROPERTIES TIMEOUT 300 RUN_SERIAL TRUE LABELS "collaudo;decode-thread-long")

# IC8TEM-Claude (7/12, voce 28): le impostazioni non perdono le chiavi sconosciute (QSettings e copia di JTDX.ini)
add_executable (test_nbm_settings_keep_keys test_nbm_settings_keep_keys.cpp)
target_include_directories (test_nbm_settings_keep_keys PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_settings_keep_keys Qt5::Test)
add_test (NAME test_nbm_settings_keep_keys COMMAND test_nbm_settings_keep_keys)
set_tests_properties (test_nbm_settings_keep_keys PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (10/12, voce 123): import completo delle impostazioni MSHV
add_executable (test_nbm_mshv_full_import test_nbm_mshv_full_import.cpp)
target_include_directories (test_nbm_mshv_full_import PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_mshv_full_import Qt5::Test)
add_test (NAME test_nbm_mshv_full_import COMMAND test_nbm_mshv_full_import)
set_tests_properties (test_nbm_mshv_full_import PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (9/12, voce 95): vista MSHV nei modi MS, comandi a destra di Tx1-Tx6 (widgets/NbmMshvMsCard.hpp)
add_executable (test_nbm_mshv_ms_card test_nbm_mshv_ms_card.cpp)
target_include_directories (test_nbm_mshv_ms_card PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_mshv_ms_card Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_mshv_ms_card COMMAND test_nbm_mshv_ms_card)
set_tests_properties (test_nbm_mshv_ms_card PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (16/12, voce 406): quote in percentuale di righe e colonne (NbmPercentGrid.hpp)
add_executable (test_nbm_percent_grid test_nbm_percent_grid.cpp)
target_include_directories (test_nbm_percent_grid PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_percent_grid Qt5::Test)
add_test (NAME test_nbm_percent_grid COMMAND test_nbm_percent_grid)
set_tests_properties (test_nbm_percent_grid PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (29/12, voce 819): pulsanti che si stringono (NbmShrinkButton.hpp) e riga che va a capo (NbmWrapRow.hpp)
add_executable (test_nbm_shrink test_nbm_shrink.cpp)
target_include_directories (test_nbm_shrink PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_shrink Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_shrink COMMAND test_nbm_shrink)
set_tests_properties (test_nbm_shrink PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)
if (WIN32)   # senza caratteri le misure offscreen non valgono
  set_property (TEST test_nbm_shrink APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
endif ()

# IC8TEM-Claude (16/12, voce 407): chi cede nella vista normale sulle finestre piccole (NbmNormalFold.hpp)
add_executable (test_nbm_normal_fold test_nbm_normal_fold.cpp)
target_include_directories (test_nbm_normal_fold PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_normal_fold Qt5::Test)
add_test (NAME test_nbm_normal_fold COMMAND test_nbm_normal_fold)
set_tests_properties (test_nbm_normal_fold PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (17/12, voce 456): la finestra si ingrandisce da sola solo al primo avvio (NbmFirstStartWindow.hpp)
add_executable (test_nbm_first_start_window test_nbm_first_start_window.cpp)
target_include_directories (test_nbm_first_start_window PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_first_start_window Qt5::Test)
add_test (NAME test_nbm_first_start_window COMMAND test_nbm_first_start_window)
set_tests_properties (test_nbm_first_start_window PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (17/12, voce 475): scheda Multi Answer piu' piccola nella vista JTDX fino a 1366 px (NbmMaCardFit.hpp)
add_executable (test_nbm_ma_card_fit test_nbm_ma_card_fit.cpp)
target_include_directories (test_nbm_ma_card_fit PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ma_card_fit Qt5::Test)
add_test (NAME test_nbm_ma_card_fit COMMAND test_nbm_ma_card_fit)
set_tests_properties (test_nbm_ma_card_fit PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (9/12, voce 93): F Tol MSK144 riparte sempre da 500
add_executable (test_nbm_ftol_start test_nbm_ftol_start.cpp)
target_include_directories (test_nbm_ftol_start PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_ftol_start PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_ftol_start Qt5::Test)
add_test (NAME test_nbm_ftol_start COMMAND test_nbm_ftol_start)
set_tests_properties (test_nbm_ftol_start PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (7/12, voce 16): modi per regolamento ed estratto ADIF della serata FT8 Activity
add_executable (test_nbm_band_rules test_nbm_band_rules.cpp)
target_include_directories (test_nbm_band_rules PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_band_rules Qt5::Test)
add_test (NAME test_nbm_band_rules COMMAND test_nbm_band_rules)
set_tests_properties (test_nbm_band_rules PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (7/12): colori e scelte della scheda Notifications di JTDX
add_executable (test_nbm_jtdx_notify_import test_nbm_jtdx_notify_import.cpp)
target_include_directories (test_nbm_jtdx_notify_import PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_jtdx_notify_import Qt5::Gui Qt5::Test)
add_test (NAME test_nbm_jtdx_notify_import COMMAND test_nbm_jtdx_notify_import)
set_tests_properties (test_nbm_jtdx_notify_import PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (10/12, voce 122): import completo delle impostazioni JTDX e valori applicati al riavvio
add_executable (test_nbm_jtdx_full_import test_nbm_jtdx_full_import.cpp)
target_include_directories (test_nbm_jtdx_full_import PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_jtdx_full_import PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")   # voce 597
target_link_libraries (test_nbm_jtdx_full_import Qt5::Gui Qt5::Test)
add_test (NAME test_nbm_jtdx_full_import COMMAND test_nbm_jtdx_full_import)
set_tests_properties (test_nbm_jtdx_full_import PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (7/12): due serie di colori della scheda Notifiche
add_executable (test_nbm_notify_colors test_nbm_notify_colors.cpp)
target_include_directories (test_nbm_notify_colors PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_notify_colors PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_notify_colors wsjt_qt Qt5::Test)
add_test (NAME test_nbm_notify_colors COMMAND test_nbm_notify_colors)
set_tests_properties (test_nbm_notify_colors PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (7/12): impostazioni di serie
add_executable (test_nbm_defaults test_nbm_defaults.cpp)
target_include_directories (test_nbm_defaults PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_defaults PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_defaults Qt5::Gui Qt5::Test)
add_test (NAME test_nbm_defaults COMMAND test_nbm_defaults)
set_tests_properties (test_nbm_defaults PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (7/12): riga di decodifica in stile JTDX
add_executable (test_nbm_jtdx_line test_nbm_jtdx_line.cpp)
target_include_directories (test_nbm_jtdx_line PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_jtdx_line wsjt_qt wsjt_fort_common Qt5::Test)
add_test (NAME test_nbm_jtdx_line COMMAND test_nbm_jtdx_line)
set_tests_properties (test_nbm_jtdx_line PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (7/12): importazione QSO che si somma al log senza doppioni
add_executable (test_nbm_import_dupes
  test_nbm_import_dupes.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmImport.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
)
target_include_directories (test_nbm_import_dupes PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_import_dupes wsjt_qt wsjt_cxx wsjt_fort_common Qt5::Sql Qt5::Test Boost::log_setup)
add_test (NAME test_nbm_import_dupes COMMAND test_nbm_import_dupes)

# IC8TEM-Claude (7/12): finestra Log come MSHV-IC8TEM (parte pura)
add_executable (test_nbm_logbook test_nbm_logbook.cpp)
target_include_directories (test_nbm_logbook PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_logbook Qt5::Test)
add_test (NAME test_nbm_logbook COMMAND test_nbm_logbook)
set_tests_properties (test_nbm_logbook PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (13/12): la finestra Log vera su un log finto (QSO fatti a finestra aperta, copie, scritture non riuscite)
add_executable (test_nbm_log_window test_nbm_log_window.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmLogWindow.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmImport.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmAircraft.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmResources.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)   # voce 522: nbm::MemoryStep
target_include_directories (test_nbm_log_window PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_log_window wsjt_qt wsjt_cxx wsjt_fort_common Qt5::Sql Qt5::Widgets Qt5::Test Boost::log_setup)
if (WIN32)
  target_link_libraries (test_nbm_log_window psapi)
endif ()
add_test (NAME test_nbm_log_window COMMAND test_nbm_log_window)
set_tests_properties (test_nbm_log_window PROPERTIES ENVIRONMENT "${_nbm_jtdx_env}" TIMEOUT 120)

# IC8TEM-Claude (9/12, voce 66): Info nominativo, parte pura su log e XML QRZ finti
# IC8TEM-Claude (11/12, voce 171): anche QRZ.com/HamQTH con un QNetworkAccessManager FINTO (nessuna rete)
add_executable (test_nbm_callinfo test_nbm_callinfo.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmCallInfoOnline.cpp)
target_include_directories (test_nbm_callinfo PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_callinfo Qt5::Network Qt5::Test)
add_test (NAME test_nbm_callinfo COMMAND test_nbm_callinfo)
set_tests_properties (test_nbm_callinfo PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (8/12): confronto dei locatori per l'Attivita' del mercoledi'
add_executable (test_nbm_locator_vote test_nbm_locator_vote.cpp)
target_include_directories (test_nbm_locator_vote PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_locator_vote Qt5::Test)
add_test (NAME test_nbm_locator_vote COMMAND test_nbm_locator_vote)
set_tests_properties (test_nbm_locator_vote PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (16/12, voce 419): «Ricerca» oltre il milione di righe di CALL3.TXT (indice, lettura completa, file cambiato)
add_executable (test_nbm_call3_lookup test_nbm_call3_lookup.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmG7.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmResources.cpp   # voce 522: nbm::MemoryStep
  ${CMAKE_SOURCE_DIR}/widgets/NbmNetLearn.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_call3_lookup PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_call3_lookup wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Qt5::Concurrent Boost::log_setup)
if (WIN32)
  target_link_libraries (test_nbm_call3_lookup psapi)
endif ()
# IC8TEM-Claude (17/12, voce 486): lettura veloce confrontata con quella di prima anche sul CALL3.TXT di serie
target_compile_definitions (test_nbm_call3_lookup PRIVATE NBM_CALL3_SOURCE="${CMAKE_SOURCE_DIR}/CALL3.TXT")
add_test (NAME test_nbm_call3_lookup COMMAND test_nbm_call3_lookup)
set_tests_properties (test_nbm_call3_lookup PROPERTIES TIMEOUT 300)

# IC8TEM-Claude (22/12, voce 550, G1): aggiornamento quotidiano di CALL3 con record compatti, stesso testo di prima
add_executable (test_nbm_call3_merge test_nbm_call3_merge.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmCall3.cpp)
target_include_directories (test_nbm_call3_merge PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_call3_merge wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Qt5::Concurrent)
if (WIN32)
  target_link_libraries (test_nbm_call3_merge psapi)
endif ()
target_compile_definitions (test_nbm_call3_merge PRIVATE NBM_CALL3_SOURCE="${CMAKE_SOURCE_DIR}/CALL3.TXT")
add_test (NAME test_nbm_call3_merge COMMAND test_nbm_call3_merge)
set_tests_properties (test_nbm_call3_merge PROPERTIES TIMEOUT 300)

# IC8TEM-Claude (8/12, bozzetto KST approvato): righe vere di ON4KST (messaggi col nome, diretti, utenti, inviti)
add_executable (test_nbm_kst_parse test_nbm_kst_parse.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmKstChat.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_kst_parse PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_kst_parse wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Boost::log_setup)
add_test (NAME test_nbm_kst_parse COMMAND test_nbm_kst_parse)
set_tests_properties (test_nbm_kst_parse PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (11/12, voce 350): pulsante «Rientro CQ», decisioni pure in widgets/NbmCqReturn.hpp
add_executable (test_nbm_cq_return test_nbm_cq_return.cpp)
target_include_directories (test_nbm_cq_return PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_cq_return PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")   # voce 460: Tx CQ dopo le Impostazioni
target_link_libraries (test_nbm_cq_return Qt5::Test)
add_test (NAME test_nbm_cq_return COMMAND test_nbm_cq_return)
set_tests_properties (test_nbm_cq_return PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (19/12, voce 529, IZ8EDJ): CQ selettivo (CQ NA...) fuori dal Fox con la casella SuperFox accesa, in
# tutte le viste (NbmCqDirected.hpp; le prove sui sorgenti leggono mainwindow.cpp e mainwindow_nbmlayout.cpp)
add_executable (test_nbm_cq_directed test_nbm_cq_directed.cpp)
target_include_directories (test_nbm_cq_directed PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_cq_directed PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_cq_directed Qt5::Test)
add_test (NAME test_nbm_cq_directed COMMAND test_nbm_cq_directed)
set_tests_properties (test_nbm_cq_directed PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (16/12, voce 455, IZ1DNQ): dial TX vicina alla RX prima del PTT
add_executable (test_nbm_tx_window test_nbm_tx_window.cpp ${CMAKE_SOURCE_DIR}/OperatingFrequency.cpp)   # voce 675
target_include_directories (test_nbm_tx_window PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_BINARY_DIR})
target_compile_definitions (test_nbm_tx_window PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_tx_window Qt5::Test)
add_test (NAME test_nbm_tx_window COMMAND test_nbm_tx_window)
set_tests_properties (test_nbm_tx_window PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (17/12, voce 458): la pulizia dei file salvati tocca solo i nomi del programma
# IC8TEM-Claude (31/12, voce 869): ultimi 10 minuti di audio
add_executable (test_nbm_last10 test_nbm_last10.cpp)
target_include_directories (test_nbm_last10 PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_last10 Qt5::Test)
add_test (NAME test_nbm_last10 COMMAND test_nbm_last10)
set_tests_properties (test_nbm_last10 PROPERTIES TIMEOUT 30)

add_executable (test_nbm_saved_files test_nbm_saved_files.cpp)
target_include_directories (test_nbm_saved_files PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_saved_files Qt5::Test)
add_test (NAME test_nbm_saved_files COMMAND test_nbm_saved_files)
set_tests_properties (test_nbm_saved_files PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (22/12, voce 566): pulizia dei WAV in sottofondo (NbmWavPrune.hpp) e primo aggiornamento quotidiano (NbmDailyStart.hpp)
add_executable (test_nbm_wav_prune test_nbm_wav_prune.cpp)
target_include_directories (test_nbm_wav_prune PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_wav_prune Qt5::Concurrent Qt5::Test)
add_test (NAME test_nbm_wav_prune COMMAND test_nbm_wav_prune)
set_tests_properties (test_nbm_wav_prune PROPERTIES TIMEOUT 120)

# IC8TEM-Claude (17/12, voce 459): doppio clic su uno spot con la TX armata («Cambia e spegni TX»)
add_executable (test_nbm_spot_qsy test_nbm_spot_qsy.cpp)
target_include_directories (test_nbm_spot_qsy PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_spot_qsy Qt5::Test)
add_test (NAME test_nbm_spot_qsy COMMAND test_nbm_spot_qsy)
set_tests_properties (test_nbm_spot_qsy PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (8/12): log verboso troncato a N giorni e archivio per giorno
add_executable (test_nbm_verbose_rest test_nbm_verbose_rest.cpp)
target_include_directories (test_nbm_verbose_rest PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_verbose_rest Qt5::Test)
add_test (NAME test_nbm_verbose_rest COMMAND test_nbm_verbose_rest)
set_tests_properties (test_nbm_verbose_rest PROPERTIES TIMEOUT 300)

# NBMODES-IC8TEM (voce 68): protocollo Icom LAN (login, gettone, flussi, CI-V, audio 48 kHz nei due sensi)
# con una finta radio UDP su 127.0.0.1: niente radio vera, niente trasmissione
add_executable (test_nbm_icomlan test_nbm_icomlan.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmIcomLan.cpp)
target_include_directories (test_nbm_icomlan PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_icomlan Qt5::Network Qt5::Test)
add_test (NAME test_nbm_icomlan COMMAND test_nbm_icomlan)
set_tests_properties (test_nbm_icomlan PROPERTIES TIMEOUT 60)

# IC8TEM-Claude (11/12, voce 41): driver CAT nativi (Icom CI-V, Kenwood/Elecraft, Yaesu NEWCAT) e elenco
# radio unico, con radio finte in memoria: niente porta seriale, niente radio vera, niente trasmissione
add_executable (test_nbm_native_cat
  test_nbm_native_cat.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/NbmNativeCat.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/NbmNativeCatTransceiver.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/EmulateSplitTransceiver.cpp   # voce 557: split della radio col Fake It
  ${CMAKE_SOURCE_DIR}/Transceiver/NbmRigCatalog.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/PollingTransceiver.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/TransceiverBase.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/Transceiver.cpp
  ${CMAKE_SOURCE_DIR}/OperatingFrequency.cpp
  ${CMAKE_SOURCE_DIR}/qt_helpers.cpp
)
target_include_directories (test_nbm_native_cat PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_BINARY_DIR})
target_link_libraries (test_nbm_native_cat Boost::log Qt5::SerialPort Qt5::Test Qt5::Network Qt5::Widgets)
add_test (NAME test_nbm_native_cat COMMAND test_nbm_native_cat)
set_tests_properties (test_nbm_native_cat PROPERTIES TIMEOUT 120)

# IC8TEM-Claude (8/12, voce 0): cambio della TX gia' in aria (fase tardiva) - decisioni pure di widgets/NbmTxSwitch.hpp
# sui toni veri di ft8code/ft4code
add_executable (test_nbm_tx_switch test_nbm_tx_switch.cpp ${CMAKE_SOURCE_DIR}/Radio.cpp)
target_include_directories (test_nbm_tx_switch PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_BINARY_DIR})
target_compile_definitions (test_nbm_tx_switch PRIVATE UDP_STATIC_DEFINE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")   # voce 674: punti di chiamata
target_link_libraries (test_nbm_tx_switch Qt5::Test)
add_test (NAME test_nbm_tx_switch COMMAND test_nbm_tx_switch)
set_tests_properties (test_nbm_tx_switch PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (9/12, voce 2): avviso e correzione dell'orologio (NTP e DT medio)
add_executable (test_nbm_clockfix test_nbm_clockfix.cpp)
target_include_directories (test_nbm_clockfix PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_clockfix Qt5::Test Qt5::Network)
add_test (NAME test_nbm_clockfix COMMAND test_nbm_clockfix)
set_tests_properties (test_nbm_clockfix PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (9/12, voce 5 + V11): log quando parte il mio RR73 e niente doppio log (stesso nominativo, banda e
# modo entro 10 minuti; il pulsante Log QSO registra sempre); decisioni pure in widgets/NbmLogGuard.hpp
add_executable (test_nbm_log_guard test_nbm_log_guard.cpp ${CMAKE_SOURCE_DIR}/Radio.cpp)
target_include_directories (test_nbm_log_guard PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_BINARY_DIR})
target_compile_definitions (test_nbm_log_guard PRIVATE UDP_STATIC_DEFINE)
target_link_libraries (test_nbm_log_guard Qt5::Test)
add_test (NAME test_nbm_log_guard COMMAND test_nbm_log_guard)
set_tests_properties (test_nbm_log_guard PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (9/12, voce 18): bande mostrate/nascoste (pillole, tendina compatta, Impostazioni › Frequenze)
add_executable (test_nbm_band_visibility test_nbm_band_visibility.cpp)
target_include_directories (test_nbm_band_visibility PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_band_visibility Qt5::Test)
add_test (NAME test_nbm_band_visibility COMMAND test_nbm_band_visibility)
set_tests_properties (test_nbm_band_visibility PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (22/12, voce 656, IC8TEM: «clicco su una pillola delle bande, essa non si spegne del tutto»): pillola delle finestre
# di dialogo appena spenta col mouse, uguale a una mai toccata in ogni tema
add_executable (test_nbm_choice_pill test_nbm_choice_pill.cpp)
target_include_directories (test_nbm_choice_pill PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_choice_pill wsjt_qt Qt5::Widgets Qt5::Test)
set_target_properties (test_nbm_choice_pill PROPERTIES AUTOMOC ON)
add_test (NAME test_nbm_choice_pill COMMAND test_nbm_choice_pill)
set_tests_properties (test_nbm_choice_pill PROPERTIES ENVIRONMENT "${_nbm_jtdx_env}" TIMEOUT 60)
# IC8TEM-Claude (31/12, voce 864): temi ad alto contrasto
add_executable (test_nbm_high_contrast test_nbm_high_contrast.cpp)
target_include_directories (test_nbm_high_contrast PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_high_contrast wsjt_qt Qt5::Widgets Qt5::Test)
target_compile_definitions (test_nbm_high_contrast PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
set_target_properties (test_nbm_high_contrast PROPERTIES AUTOMOC ON)
add_test (NAME test_nbm_high_contrast COMMAND test_nbm_high_contrast)
set_tests_properties (test_nbm_high_contrast PROPERTIES ENVIRONMENT "${_nbm_jtdx_env}" TIMEOUT 60)
# IC8TEM-Claude (22/12, voce 658, CE3SX): Tx1 saltato resta saltato (regola unica) e si vede in ogni tema
add_executable (test_nbm_tx1_choice test_nbm_tx1_choice.cpp)
target_include_directories (test_nbm_tx1_choice PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_tx1_choice wsjt_qt Qt5::Widgets Qt5::Test)
set_target_properties (test_nbm_tx1_choice PROPERTIES AUTOMOC ON)
add_test (NAME test_nbm_tx1_choice COMMAND test_nbm_tx1_choice)
set_tests_properties (test_nbm_tx1_choice PROPERTIES ENVIRONMENT "${_nbm_jtdx_env}" TIMEOUT 60)
# IC8TEM-Claude (24/12, voce 767; prima 655): la «×» nella casella del nominativo, in ogni tema e misura
add_executable (test_nbm_box_clear test_nbm_box_clear.cpp)
target_include_directories (test_nbm_box_clear PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_box_clear wsjt_qt Qt5::Widgets Qt5::Test)
set_target_properties (test_nbm_box_clear PROPERTIES AUTOMOC ON)
add_test (NAME test_nbm_box_clear COMMAND test_nbm_box_clear)
set_tests_properties (test_nbm_box_clear PROPERTIES ENVIRONMENT "${_nbm_jtdx_env}" TIMEOUT 60)
# IC8TEM-Claude (22/12, voce 657, CE3SX): linee RX e TX intere o solo in alto e ora a destra, scelte dalla finestra Spettro
# (risorse e finestra di test_widegraph_palette)
add_executable (test_widegraph_look test_widegraph_look.cpp
  ${CMAKE_SOURCE_DIR}/widgets/widegraph.cpp
  ${CMAKE_SOURCE_DIR}/widgets/plotter.cpp
  ${CMAKE_SOURCE_DIR}/widgets/JttySpectrum.cpp
  ${test_widegraph_palette_UIS}
  ${test_l10n_QM_FILES} ${test_l10n_RCC} ${test_widegraph_palette_RCC})
target_include_directories (test_widegraph_look PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries (test_widegraph_look wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_widegraph_look COMMAND test_widegraph_look)
set_tests_properties (test_widegraph_look PROPERTIES ENVIRONMENT "${_nbm_jtdx_env}" TIMEOUT 120)
# IC8TEM-Claude (9/12, voce 31): riconnessione automatica ogni 5 s del CAT e della scheda audio (tempi, tentativi, stato)
add_executable (test_nbm_reconnect test_nbm_reconnect.cpp)
target_include_directories (test_nbm_reconnect PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_reconnect Qt5::Test)
add_test (NAME test_nbm_reconnect COMMAND test_nbm_reconnect)
set_tests_properties (test_nbm_reconnect PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 495): audio di ricezione fermo (5 s, una riga per buco, scheda ritrovata per nome)
add_executable (test_nbm_audio_stall test_nbm_audio_stall.cpp)
target_include_directories (test_nbm_audio_stall PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_audio_stall PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")   # voce 574: chi segna l'audio
target_link_libraries (test_nbm_audio_stall Qt5::Test)
add_test (NAME test_nbm_audio_stall COMMAND test_nbm_audio_stall)
set_tests_properties (test_nbm_audio_stall PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 495): ripresa dopo standby o ibernazione (avviso di Windows, buco del timer, uno solo)
add_executable (test_nbm_resume test_nbm_resume.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmPowerEvents.cpp)   # uptimeMs
target_include_directories (test_nbm_resume PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_resume Qt5::Test)
if (APPLE)
  target_link_libraries (test_nbm_resume "-framework IOKit" "-framework CoreFoundation")   # voce 551
endif ()
add_test (NAME test_nbm_resume COMMAND test_nbm_resume)
set_tests_properties (test_nbm_resume PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 495): porte UDP gia' usate da un altro NBMODES (conflitto, porta proposta, file comune)
add_executable (test_nbm_udp_log_in test_nbm_udp_log_in.cpp)   # voce 789
target_include_directories (test_nbm_udp_log_in PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_udp_log_in Qt5::Test Qt5::Core)
add_test (NAME test_nbm_udp_log_in COMMAND test_nbm_udp_log_in)
set_tests_properties (test_nbm_udp_log_in PROPERTIES TIMEOUT 30)
add_executable (test_nbm_udp_ports test_nbm_udp_ports.cpp)
target_include_directories (test_nbm_udp_ports PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_udp_ports Qt5::Test Qt5::Network)
add_test (NAME test_nbm_udp_ports COMMAND test_nbm_udp_ports)
set_tests_properties (test_nbm_udp_ports PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (12/12, log di IZ7NLJ): coda dei clic del display MS e riepilogo delle righe ripetute del registro
add_executable (test_nbm_ms_pick_queue test_nbm_ms_pick_queue.cpp)
target_include_directories (test_nbm_ms_pick_queue PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ms_pick_queue Qt5::Test)
add_test (NAME test_nbm_ms_pick_queue COMMAND test_nbm_ms_pick_queue)
set_tests_properties (test_nbm_ms_pick_queue PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (17/12, voce 473): MSK144, ping decodificato una volta sola (decodifica automatica solo se mskrtd no)
add_executable (test_nbm_ping_once test_nbm_ping_once.cpp)
target_include_directories (test_nbm_ping_once PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ping_once Qt5::Test)
add_test (NAME test_nbm_ping_once COMMAND test_nbm_ping_once)
set_tests_properties (test_nbm_ping_once PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (29/12, voce 828): righe della fase mobile di MSK144 solo in aggiunta a quelle di oggi
add_executable (test_nbm_msk_mobile_rows test_nbm_msk_mobile_rows.cpp)
target_include_directories (test_nbm_msk_mobile_rows PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_msk_mobile_rows Qt5::Test)
add_test (NAME test_nbm_msk_mobile_rows COMMAND test_nbm_msk_mobile_rows)
set_tests_properties (test_nbm_msk_mobile_rows PROPERTIES TIMEOUT 60)
# IC8TEM-Claude (17/12, voce 481): guardia della memoria con la cascata su GPU (widgets/NbmGpuLeakGuard.hpp)
add_executable (test_nbm_gpu_leak_guard test_nbm_gpu_leak_guard.cpp)
target_include_directories (test_nbm_gpu_leak_guard PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_gpu_leak_guard Qt5::Test)
add_test (NAME test_nbm_gpu_leak_guard COMMAND test_nbm_gpu_leak_guard)
set_tests_properties (test_nbm_gpu_leak_guard PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (17/12, voce 481 A9, IC8TEM: «Sì, stasera»): aree audio impegnate solo per il periodo del modo
add_executable (test_nbm_lazy_alloc test_nbm_lazy_alloc.cpp ${CMAKE_SOURCE_DIR}/DecDataMutex.cpp)
target_include_directories (test_nbm_lazy_alloc PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_lazy_alloc Qt5::Core Qt5::Test)
add_test (NAME test_nbm_lazy_alloc COMMAND test_nbm_lazy_alloc)
set_tests_properties (test_nbm_lazy_alloc PROPERTIES TIMEOUT 60)
# IC8TEM-Claude (9/12, voce 6): chiamata automatica dei Ricercati, decisione con CQ finti (niente radio)
add_executable (test_nbm_wanted_call test_nbm_wanted_call.cpp)
target_include_directories (test_nbm_wanted_call PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_wanted_call Qt5::Core Qt5::Test)
add_test (NAME test_nbm_wanted_call COMMAND test_nbm_wanted_call)
# IC8TEM-Claude (28/12, voce 794, IK4ICZ): righe dei Ricercati in grassetto e copiate in Frequenza RX (widgets/NbmWantedRows.hpp)
add_executable (test_nbm_wanted_rows test_nbm_wanted_rows.cpp)
target_include_directories (test_nbm_wanted_rows PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_wanted_rows Qt5::Core Qt5::Test)
add_test (NAME test_nbm_wanted_rows COMMAND test_nbm_wanted_rows)
set_tests_properties (test_nbm_wanted_rows PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (9/12, voce 89): timer di «chi mi chiama» solo con la voce accesa (widgets/NbmTimerGate.hpp)
add_executable (test_nbm_timer_gate test_nbm_timer_gate.cpp)
target_include_directories (test_nbm_timer_gate PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_timer_gate Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_timer_gate COMMAND test_nbm_timer_gate)
set_tests_properties (test_nbm_timer_gate PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)

# IC8TEM-Claude (9/12, voce 50): NB-smart sull'I/Q dell'SDR: I/Q sintetici (portante debole + rumore + impulsi),
# SNR prima e dopo, nessun cambio senza impulsi; con jt9 anche un periodo FT8 vero con impulsi, prima e dopo
add_executable (test_nbm_smart_blanker test_nbm_smart_blanker.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSmartBlanker.cpp ${CMAKE_SOURCE_DIR}/lib/nbm_iqchan.cpp)
target_include_directories (test_nbm_smart_blanker PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_smart_blanker PRIVATE
  NBM_SAMPLE_FT8_WAV="${CMAKE_SOURCE_DIR}/samples/FT8/210703_133430.wav")
target_link_libraries (test_nbm_smart_blanker Qt5::Test)
add_test (NAME test_nbm_smart_blanker
  COMMAND ${CMAKE_COMMAND} -E env NBM_DECODER=$<TARGET_FILE:jt9> $<TARGET_FILE:test_nbm_smart_blanker>)
set_tests_properties (test_nbm_smart_blanker PROPERTIES TIMEOUT 300)
# IC8TEM-Claude (9/12, voce 34 / V8): stato DXCC dal log locale e notifica del desktop ATNO / nuovo sulla banda
# (log ADIF e cty.dat finti, righe decodificate finte; niente rete)
add_executable (test_nbm_dxcc_alert test_nbm_dxcc_alert.cpp)
target_link_libraries (test_nbm_dxcc_alert wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_nbm_dxcc_alert COMMAND test_nbm_dxcc_alert)
set_tests_properties (test_nbm_dxcc_alert PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)
# IC8TEM-Claude (29/12, voce 840): locatore fuori dal paese del mittente
add_executable (test_nbm_grid_country test_nbm_grid_country.cpp)
target_compile_definitions (test_nbm_grid_country PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_grid_country wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_nbm_grid_country COMMAND test_nbm_grid_country)
set_tests_properties (test_nbm_grid_country PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)
# IC8TEM-Claude (30/12, voce 841): stato USA da quadrato, CALL3 e campo STATE del log
add_executable (test_nbm_us_state test_nbm_us_state.cpp)
target_compile_definitions (test_nbm_us_state PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_us_state wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Test)
add_test (NAME test_nbm_us_state COMMAND test_nbm_us_state)
set_tests_properties (test_nbm_us_state PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)
# IC8TEM-Claude (11/12, voce 34 seguito): stato DXCC da Club Log (JSON finto, cache, orari, unione col log) e
# avvisi Telegram; la rete solo verso un server finto dentro la prova (127.0.0.1), credenziali inventate
add_executable (test_nbm_clublog_dxcc test_nbm_clublog_dxcc.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmClubLogDxccFetch.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmTelegram.cpp)
target_include_directories (test_nbm_clublog_dxcc PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_clublog_dxcc wsjt_qt wsjt_cxx
  Boost::log_setup Qt5::Network Qt5::Test)
add_test (NAME test_nbm_clublog_dxcc COMMAND test_nbm_clublog_dxcc)
set_tests_properties (test_nbm_clublog_dxcc PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 120)
# IC8TEM-Claude (10/12, voce 116): WAE con IH9/IG9/IT9 sul cty.dat vero (colori, avviso DXCC, Info nominativo),
# entita' WAE spente e accese; log ADIF finto
add_executable (test_nbm_wae_ih9 test_nbm_wae_ih9.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmCallInfo.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmCallInfoOnline.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmKeychain.cpp)
target_include_directories (test_nbm_wae_ih9 PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_wae_ih9 wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Network Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_wae_ih9 COMMAND test_nbm_wae_ih9)
set_tests_properties (test_nbm_wae_ih9 PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 120)
# IC8TEM-Claude (9/12, voce 91): regolatore lento del guadagno RX via TCI (isteresi, un passo ogni N periodi,
# niente in TX, limiti), logica pura con livelli finti; niente radio
add_executable (test_nbm_tci_agc test_nbm_tci_agc.cpp)
target_include_directories (test_nbm_tci_agc PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_tci_agc Qt5::Core Qt5::Test)
add_test (NAME test_nbm_tci_agc COMMAND test_nbm_tci_agc)

# IC8TEM-Claude (9/12, QO-100): catena, inseguitore del beacon, banda QO-100 nell'ADIF
add_executable (test_nbm_qo100 test_nbm_qo100.cpp ${CMAKE_SOURCE_DIR}/logbook/AdifQso.cpp)
target_include_directories (test_nbm_qo100 PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_qo100 Qt5::Test)
add_test (NAME test_nbm_qo100 COMMAND test_nbm_qo100)
set_tests_properties (test_nbm_qo100 PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (22/12, voce 705): linguetta QO-100 delle Impostazioni: un OK non cambia da solo la sorgente SDR
add_executable (test_nbm_qo100_page test_nbm_qo100_page.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmQo100Page.cpp)
target_compile_definitions (test_nbm_qo100_page PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_include_directories (test_nbm_qo100_page PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_qo100_page Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_qo100_page COMMAND test_nbm_qo100_page)
set_tests_properties (test_nbm_qo100_page PROPERTIES TIMEOUT 120 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (9/12, voce 105): controllo degli indirizzi di rete (nbm::address, parte pura)
add_executable (test_nbm_address_check test_nbm_address_check.cpp)
target_include_directories (test_nbm_address_check PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_address_check Qt5::Network Qt5::Test)
add_test (NAME test_nbm_address_check COMMAND test_nbm_address_check)
set_tests_properties (test_nbm_address_check PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (9/12, voce 97): ricezione in un solo periodo in MSK144 e FSK441 (decisione pura nbm::rxperiod)
add_executable (test_nbm_rx_period test_nbm_rx_period.cpp)
target_include_directories (test_nbm_rx_period PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_rx_period Qt5::Test)
add_test (NAME test_nbm_rx_period COMMAND test_nbm_rx_period)
# IC8TEM-Claude (9/12, voce 99): Wait and Pounce e Locatori e DXCC in ogni vista e nel menu ☰
add_executable (test_nbm_wait_pounce test_nbm_wait_pounce.cpp)
target_include_directories (test_nbm_wait_pounce PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_wait_pounce Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_wait_pounce COMMAND test_nbm_wait_pounce)
set_tests_properties (test_nbm_wait_pounce PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (10/12, voce 101): collaudo delle impostazioni di Wait & Pounce e del tasto destro su Abilita TX
# (clic W&P, ripetizioni senza risposta e «poi CQ», watchdog dell'aggancio, Caccia W&P+)
add_executable (test_nbm_wp_collaudo test_nbm_wp_collaudo.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmCallArm.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmHunt.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmHunt.hpp)
target_include_directories (test_nbm_wp_collaudo PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_compile_definitions (test_nbm_wp_collaudo PRIVATE _USE_MATH_DEFINES)
target_link_libraries (test_nbm_wp_collaudo Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_wp_collaudo COMMAND test_nbm_wp_collaudo)
set_tests_properties (test_nbm_wp_collaudo PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (10/12, voce 102): collaudo guidato IC-7300 in HF (logica pura nbm::ic7300check)
add_executable (test_nbm_ic7300_checkup test_nbm_ic7300_checkup.cpp)
target_include_directories (test_nbm_ic7300_checkup PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ic7300_checkup Qt5::Test)
add_test (NAME test_nbm_ic7300_checkup COMMAND test_nbm_ic7300_checkup)
set_tests_properties (test_nbm_ic7300_checkup PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (10/12, voce 110 = resto della voce 10): FSK441, periodo T/R 15/30 s, soglia bassa dei ping e testo
# parziale dei ping corti, con segnali sintetici (generatore e decoder FSK441 di MSHV)
add_executable (test_nbm_fsk441_resto test_nbm_fsk441_resto.cpp)
target_include_directories (test_nbm_fsk441_resto PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/mshv)
target_link_libraries (test_nbm_fsk441_resto mshvms Qt5::Test)
set_target_properties (test_nbm_fsk441_resto PROPERTIES CXX_EXTENSIONS ON)
add_test (NAME test_nbm_fsk441_resto COMMAND test_nbm_fsk441_resto)
set_tests_properties (test_nbm_fsk441_resto PROPERTIES TIMEOUT 600)

# IC8TEM-Claude (10/12, voce 150): FSK441, somma dei ping deboli e vincolo del QSO (idee di FSK441-PLUS, GW4WND, MIT)
add_executable (test_nbm_fsk441_accum test_nbm_fsk441_accum.cpp)
target_include_directories (test_nbm_fsk441_accum PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/mshv)
target_link_libraries (test_nbm_fsk441_accum mshvms Qt5::Test)
set_target_properties (test_nbm_fsk441_accum PROPERTIES CXX_EXTENSIONS ON)
add_test (NAME test_nbm_fsk441_accum COMMAND test_nbm_fsk441_accum)
set_tests_properties (test_nbm_fsk441_accum PROPERTIES TIMEOUT 900)

# IC8TEM-Claude (10/12, voce 133): W&P al mio CQ risponde a tutti (anche gia' a log, su questa o altre bande)
add_executable (test_nbm_wp_answer_all test_nbm_wp_answer_all.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmHunt.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmHunt.hpp)
target_include_directories (test_nbm_wp_answer_all PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_compile_definitions (test_nbm_wp_answer_all PRIVATE _USE_MATH_DEFINES)
target_link_libraries (test_nbm_wp_answer_all Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_wp_answer_all COMMAND test_nbm_wp_answer_all)
set_tests_properties (test_nbm_wp_answer_all PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (28/12, voce 804, IZ8ESX): Caccia W&P+, stati USA e quadrati nuovi, elenchi, impostazioni vecchie, finestra
add_executable (test_nbm_hunt_states test_nbm_hunt_states.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmHunt.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmHunt.hpp)
target_include_directories (test_nbm_hunt_states PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_compile_definitions (test_nbm_hunt_states PRIVATE _USE_MATH_DEFINES)
target_link_libraries (test_nbm_hunt_states Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_hunt_states COMMAND test_nbm_hunt_states)
set_tests_properties (test_nbm_hunt_states PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# voce 134: riga di wsjtx_status.txt / nbmodes_status.txt per YA-ROT (widgets/nbm_status_file.hpp)
add_executable (test_nbm_status_file test_nbm_status_file.cpp)
target_include_directories (test_nbm_status_file PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_status_file Qt5::Test)
add_test (NAME test_nbm_status_file COMMAND test_nbm_status_file)
set_tests_properties (test_nbm_status_file PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (10/12, voce 112): FT8 Activity con un solo comando, auto-mercoledi' (widgets/NbmFt8Activity.hpp)
add_executable (test_nbm_ft8_activity test_nbm_ft8_activity.cpp)
target_include_directories (test_nbm_ft8_activity PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ft8_activity Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_ft8_activity COMMAND test_nbm_ft8_activity)
set_tests_properties (test_nbm_ft8_activity PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (10/12, voce 113 = voce 32 V6): la rotella cambia caselle numeriche e tendine solo dopo un clic,
# filtro unico sull'applicazione (widgets/NbmWheelGuard); liste e waterfall non toccati
add_executable (test_nbm_wheel_guard test_nbm_wheel_guard.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmWheelGuard.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmWheelGuard.hpp)
target_include_directories (test_nbm_wheel_guard PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_wheel_guard Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_wheel_guard COMMAND test_nbm_wheel_guard)
set_tests_properties (test_nbm_wheel_guard PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (28/12, voce 810, IK0NHT): paracadute, la radio che si sposta da sola (widgets/NbmRadioGuard.hpp)
add_executable (test_nbm_radio_guard test_nbm_radio_guard.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmRadioGuard.hpp)
target_include_directories (test_nbm_radio_guard PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_radio_guard Qt5::Test)
add_test (NAME test_nbm_radio_guard COMMAND test_nbm_radio_guard)
set_tests_properties (test_nbm_radio_guard PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (29/12, voce 817): quando avvisare con l'Hound sulla frequenza di chiamata FT8 (widgets/NbmHoundFreq.hpp)
add_executable (test_nbm_hound_freq test_nbm_hound_freq.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmHoundFreq.hpp)
target_include_directories (test_nbm_hound_freq PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_hound_freq wsjt_qt wsjt_cxx Qt5::Test Qt5::Widgets Boost::log_setup)
add_test (NAME test_nbm_hound_freq COMMAND test_nbm_hound_freq)
set_tests_properties (test_nbm_hound_freq PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (28/12, voce 802, DK5EW): la rotella sulla frequenza non torna indietro con la radio lenta
# (widgets/NbmWheelDial.hpp)
add_executable (test_nbm_wheel_dial test_nbm_wheel_dial.cpp
  ${CMAKE_SOURCE_DIR}/OperatingFrequency.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmWheelDial.hpp)
target_include_directories (test_nbm_wheel_dial PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_BINARY_DIR})
target_link_libraries (test_nbm_wheel_dial Qt5::Test)
add_test (NAME test_nbm_wheel_dial COMMAND test_nbm_wheel_dial)
set_tests_properties (test_nbm_wheel_dial PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (16/12, voce 446): rotella su Vol RX/TX solo dopo un clic, ogni cambio di volume nel registro con la
# causa, media del livello audio ogni 5 minuti (widgets/NbmVolumeWatch.hpp)
add_executable (test_nbm_volume_watch test_nbm_volume_watch.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmWheelGuard.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmWheelGuard.hpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmVolumeWatch.hpp)
target_include_directories (test_nbm_volume_watch PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_volume_watch Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_volume_watch COMMAND test_nbm_volume_watch)
set_tests_properties (test_nbm_volume_watch PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# NBMODES-IC8TEM, voce 135: collaudo in aria RX/TX guidato (logica pura, solo QtCore)
add_executable (test_nbm_air_checkup test_nbm_air_checkup.cpp)
target_include_directories (test_nbm_air_checkup PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_air_checkup Qt5::Test)
add_test (NAME test_nbm_air_checkup COMMAND test_nbm_air_checkup)
set_tests_properties (test_nbm_air_checkup PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (10/12, voce 152): invio in tempo reale a Club Log e QRZ, regole prese da IK2JUB (licenza MIT):
# 403, pausa di 5 s, coda lunga a blocchi, timer di nuovo tentativo (widgets/NbmLogUploadPolicy.hpp, solo QtCore)
add_executable (test_nbm_log_upload_policy test_nbm_log_upload_policy.cpp)
target_include_directories (test_nbm_log_upload_policy PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_log_upload_policy Qt5::Test)
add_test (NAME test_nbm_log_upload_policy COMMAND test_nbm_log_upload_policy)
set_tests_properties (test_nbm_log_upload_policy PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (11/12, voce 310): testo di --view-cfg (percorsi, radio, stazione, primo avvio, porte)
add_executable (test_nbm_view_cfg test_nbm_view_cfg.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmViewCfg.cpp)
target_include_directories (test_nbm_view_cfg PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_view_cfg Qt5::Test Qt5::Core)
target_compile_definitions (test_nbm_view_cfg PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
add_test (NAME test_nbm_view_cfg COMMAND test_nbm_view_cfg)
set_tests_properties (test_nbm_view_cfg PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (11/12, voce 310): risposte di --version/--help/--view-cfg su file o pipe (prova dell'installatore)
add_executable (test_nbm_console_out test_nbm_console_out.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmConsoleOut.cpp)
target_include_directories (test_nbm_console_out PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_console_out Qt5::Test Qt5::Core)
add_test (NAME test_nbm_console_out COMMAND test_nbm_console_out)
set_tests_properties (test_nbm_console_out PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (10/12, voce 153): pacchetto per l'assistenza, filtro dei segreti e zip riletto (zlib solo nel test)
find_package (ZLIB)
if (ZLIB_FOUND)
  add_executable (test_nbm_support_bundle test_nbm_support_bundle.cpp
    ${CMAKE_SOURCE_DIR}/widgets/NbmSupportBundle.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmCollaudo.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
  target_include_directories (test_nbm_support_bundle PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
  target_link_libraries (test_nbm_support_bundle wsjt_qt wsjt_cxx Qt5::Test Qt5::Widgets Qt5::Concurrent Boost::log_setup ZLIB::ZLIB)
  add_test (NAME test_nbm_support_bundle COMMAND test_nbm_support_bundle)
  set_tests_properties (test_nbm_support_bundle PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif ()
# IC8TEM-Claude (10/12, voce 154): spot POTA dal JSON finto salvato nei test (niente rete)
add_executable (test_nbm_pota test_nbm_pota.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmPota.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmCluster.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmTelnet.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_pota PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_compile_definitions (test_nbm_pota PRIVATE POTA_SAMPLE="${CMAKE_CURRENT_SOURCE_DIR}/pota-activator-finto.json")
target_link_libraries (test_nbm_pota wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Qt5::Widgets Boost::log_setup)
add_test (NAME test_nbm_pota COMMAND test_nbm_pota)
set_tests_properties (test_nbm_pota PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (10/12, voce 190): Q65 EME, RRR e Tx fino al 73
add_executable (test_nbm_q65_eme test_nbm_q65_eme.cpp)
target_include_directories (test_nbm_q65_eme PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_q65_eme Qt5::Core Qt5::Test)
add_test (NAME test_nbm_q65_eme COMMAND test_nbm_q65_eme)
set_tests_properties (test_nbm_q65_eme PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (11/12, voce 270, IC8TEM: «q65 jt65 ... restano spenti»): Q65 e JT65 bloccati finche' non sbloccati
add_executable (test_nbm_experimental_modes test_nbm_experimental_modes.cpp)
target_include_directories (test_nbm_experimental_modes PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_experimental_modes Qt5::Core Qt5::Test)
add_test (NAME test_nbm_experimental_modes COMMAND test_nbm_experimental_modes)
set_tests_properties (test_nbm_experimental_modes PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (10/12, voce 201, idea di F4NJU/FT8-Autopilot): DXCC non confermati su LoTW (coda MA e Caccia)
add_executable (test_nbm_lotw_unconfirmed test_nbm_lotw_unconfirmed.cpp
  ${CMAKE_SOURCE_DIR}/Radio.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmHunt.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmHunt.hpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmMultiAnswer.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmMultiAnswer.hpp)
target_include_directories (test_nbm_lotw_unconfirmed PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets ${CMAKE_BINARY_DIR})
target_compile_definitions (test_nbm_lotw_unconfirmed PRIVATE _USE_MATH_DEFINES UDP_STATIC_DEFINE)
target_link_libraries (test_nbm_lotw_unconfirmed Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_lotw_unconfirmed COMMAND test_nbm_lotw_unconfirmed)
set_tests_properties (test_nbm_lotw_unconfirmed PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (10/12, voce 202, idea di sq5wbw/BANDHOPPER): ascolto a rotazione delle bande, solo RX
add_executable (test_nbm_rxhop test_nbm_rxhop.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmRxHop.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmRxHop.hpp)
target_include_directories (test_nbm_rxhop PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_rxhop Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_rxhop COMMAND test_nbm_rxhop)
set_tests_properties (test_nbm_rxhop PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (10/12, voce 211): Controllo della stazione (idea da Shack-Doctor di KF0OZX), decisioni pure
add_executable (test_nbm_station_check test_nbm_station_check.cpp)
target_include_directories (test_nbm_station_check PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_station_check Qt5::Network Qt5::Test)
add_test (NAME test_nbm_station_check COMMAND test_nbm_station_check)
set_tests_properties (test_nbm_station_check PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (11/12, voce 280, IC8TEM: «Sì, procedi»): schede DAX di SmartSDR, decisioni pure
add_executable (test_nbm_flex_dax test_nbm_flex_dax.cpp)
target_include_directories (test_nbm_flex_dax PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_flex_dax Qt5::Core Qt5::Test)
add_test (NAME test_nbm_flex_dax COMMAND test_nbm_flex_dax)
set_tests_properties (test_nbm_flex_dax PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (10/12, voce 212): blocco della TX fra istanze (idea da WS-Hub di WA1HCO), logica e memoria condivisa
add_executable (test_nbm_tx_lock test_nbm_tx_lock.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmTxLockShared.cpp)
target_include_directories (test_nbm_tx_lock PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_tx_lock Qt5::Test)
add_test (NAME test_nbm_tx_lock COMMAND test_nbm_tx_lock)
set_tests_properties (test_nbm_tx_lock PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (11/12, voce 210): motore FSK441 «N» (idee di wstools G4KLX, sdroxide/FSK441-PLUS, M1GEO), confrontato
# col decoder FSK441 di MSHV sugli stessi periodi sintetici
add_executable (test_nbm_fsk441n test_nbm_fsk441n.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmFsk441N.cpp ${CMAKE_SOURCE_DIR}/lib/nbm_mscleaner.cpp)
target_include_directories (test_nbm_fsk441n PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/mshv)
target_link_libraries (test_nbm_fsk441n mshvms Qt5::Test)
set_target_properties (test_nbm_fsk441n PROPERTIES CXX_EXTENSIONS ON)
add_test (NAME test_nbm_fsk441n COMMAND test_nbm_fsk441n)
set_tests_properties (test_nbm_fsk441n PROPERTIES TIMEOUT 900)
# NBMODES-IC8TEM, voce 160: colonne di pingSegments gia' calcolate, stessi segmenti byte per byte (memcmp)
add_executable (test_nbm_ping_columns test_nbm_ping_columns.cpp ${CMAKE_SOURCE_DIR}/lib/nbm_pingfeatures.cpp)
target_include_directories (test_nbm_ping_columns PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ping_columns Qt5::Test)
add_test (NAME test_nbm_ping_columns COMMAND test_nbm_ping_columns)
set_tests_properties (test_nbm_ping_columns PROPERTIES TIMEOUT 300)
# NBMODES-IC8TEM, voce 160: display MS ridisegnato solo nella striscia nuova, pixel uguali al ridisegno completo
# IC8TEM-Claude (11/12, revisione dell'unione 1.8.0): dopo la voce 11 il display usa il tetto CPU e la taratura delle reti (NbmNetLearn)
add_executable (test_nbm_ping_display test_nbm_ping_display.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmPingDisplay.cpp ${CMAKE_SOURCE_DIR}/lib/nbm_pingfeatures.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmNetLearn.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmFalseDecode.cpp nbm_net_learn_cty_stub.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_ping_display PRIVATE ${CMAKE_SOURCE_DIR})
# voce 461 (secondo giro): dalla voce 473 il display scrive nel registro (LOG_INFO), serve Boost.Log come agli altri test
target_link_libraries (test_nbm_ping_display Boost::log_setup Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_ping_display COMMAND test_nbm_ping_display)
set_tests_properties (test_nbm_ping_display PROPERTIES TIMEOUT 300 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_test (NAME test_nbm_ping_display_scala150 COMMAND test_nbm_ping_display)
set_tests_properties (test_nbm_ping_display_scala150 PROPERTIES TIMEOUT 300 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=1.5")
add_test (NAME test_nbm_ping_display_scala175 COMMAND test_nbm_ping_display)
set_tests_properties (test_nbm_ping_display_scala175 PROPERTIES TIMEOUT 300 ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=1.75")
# IC8TEM-Claude (11/12, voce 11): reti neurali, tetto comune del 5% di CPU (orologio finto), apprendimento locale entro
# i limiti, file appreso rovinato, N2 che impara dagli esiti veri
add_executable (test_nbm_net_learn test_nbm_net_learn.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmNetLearn.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmFalseDecode.cpp
  ${CMAKE_SOURCE_DIR}/lib/nbm_pingfeatures.cpp
  nbm_net_learn_cty_stub.cpp)
target_include_directories (test_nbm_net_learn PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_net_learn Qt5::Core Qt5::Test)
add_test (NAME test_nbm_net_learn COMMAND test_nbm_net_learn)
set_tests_properties (test_nbm_net_learn PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (11/12, voce 11): strumento per riaddestrare la N2 sulle decodifiche dei WAV veri (non e' una prova:
# solo su richiesta, «make nbm_n2_features»; vedi tools/n2/LEGGIMI.md)
add_executable (nbm_n2_features EXCLUDE_FROM_ALL nbm_n2_features.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmNetLearn.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmFalseDecode.cpp)
target_include_directories (nbm_n2_features PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (nbm_n2_features wsjt_qt wsjt_cxx wsjt_fort_common
  Boost::log_setup Qt5::Network Qt5::Widgets Qt5::WebSockets Qt5::Test)
# NBMODES-IC8TEM, voce 160: Fast Graph nascosta (track) e riaperta (redraw) come se fosse stata disegnata sempre
add_executable (test_nbm_fastplot test_nbm_fastplot.cpp ${CMAKE_SOURCE_DIR}/widgets/fastplot.cpp)
target_include_directories (test_nbm_fastplot PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_fastplot Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_fastplot COMMAND test_nbm_fastplot)
set_tests_properties (test_nbm_fastplot PROPERTIES TIMEOUT 120 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (11/12, voce 210, IC8TEM: «idea interessante, manda a compilare»): scarto degli impulsi corti a larga
# banda nei due motori FSK441 (lib/nbm_impulse_reject.hpp, idea dalla guida RTL-SDR di M1GEO)
add_executable (test_nbm_impulse_reject test_nbm_impulse_reject.cpp ${CMAKE_SOURCE_DIR}/lib/nbm_impulse_reject.hpp)
target_include_directories (test_nbm_impulse_reject PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_impulse_reject Qt5::Test)
set_target_properties (test_nbm_impulse_reject PROPERTIES CXX_EXTENSIONS ON)
add_test (NAME test_nbm_impulse_reject COMMAND test_nbm_impulse_reject)
set_tests_properties (test_nbm_impulse_reject PROPERTIES TIMEOUT 120)

# IC8TEM-Claude (11/12, voce 192): DT sospetto in EME, Q65 e JT65
add_executable (test_nbm_eme_dt test_nbm_eme_dt.cpp)
target_include_directories (test_nbm_eme_dt PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_eme_dt Qt5::Core Qt5::Test)
add_test (NAME test_nbm_eme_dt COMMAND test_nbm_eme_dt)
set_tests_properties (test_nbm_eme_dt PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (11/12, voce 193): preimpostazioni Q65 per uso e avvisi
add_executable (test_nbm_q65_presets test_nbm_q65_presets.cpp)
target_include_directories (test_nbm_q65_presets PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_q65_presets Qt5::Core Qt5::Test)
add_test (NAME test_nbm_q65_presets COMMAND test_nbm_q65_presets)
set_tests_properties (test_nbm_q65_presets PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (22/12, voce 564): Q65, FTOL multiplo a finestre strette (tempo massimo, bit, riepilogo, chiamanti)
add_executable (test_nbm_q65_windows test_nbm_q65_windows.cpp)
target_include_directories (test_nbm_q65_windows PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_q65_windows Qt5::Core Qt5::Test)
add_test (NAME test_nbm_q65_windows COMMAND test_nbm_q65_windows)
set_tests_properties (test_nbm_q65_windows PROPERTIES TIMEOUT 30)

# NBMODES-IC8TEM, voci 220-234 (11/12): impostazioni prese da MSHV (S Limit, JT65 massimo, righe senza decodifiche,
# copie del log, chiavi esportate, avvisi ALC/potenza, 73 dopo RR73) e rapporto di crash
add_executable (test_nbm_mshv_settings test_nbm_mshv_settings.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmCrashReport.cpp)
target_include_directories (test_nbm_mshv_settings PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_mshv_settings Qt5::Test)
add_test (NAME test_nbm_mshv_settings COMMAND test_nbm_mshv_settings)
set_tests_properties (test_nbm_mshv_settings PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (11/12, voci 250-251, da JTDX 2.2.160 rc9): DX non decodificato, pausa se il DX lavora un altro,
# CQ direzionali (logica pura nbm::jtdxseq)
# voce 261 (12/12): due nominativi non standard, serve Radio.cpp (nbm::twononstd)
add_executable (test_nbm_jtdx_rc9 test_nbm_jtdx_rc9.cpp ${CMAKE_SOURCE_DIR}/Radio.cpp)
target_include_directories (test_nbm_jtdx_rc9 PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_BINARY_DIR})
target_compile_definitions (test_nbm_jtdx_rc9 PRIVATE UDP_STATIC_DEFINE)
target_link_libraries (test_nbm_jtdx_rc9 Qt5::Test)
add_test (NAME test_nbm_jtdx_rc9 COMMAND test_nbm_jtdx_rc9)
set_tests_properties (test_nbm_jtdx_rc9 PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (11/12, voci 230-237): idee da Decodium 4 (IU8LMC), logica pura
add_executable (test_nbm_decodium test_nbm_decodium.cpp)
target_include_directories (test_nbm_decodium PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_decodium Qt5::Test)
add_test (NAME test_nbm_decodium COMMAND test_nbm_decodium)
set_tests_properties (test_nbm_decodium PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (11/12, voce 180 = T1 #21): indice di wsjtx.log per «lavorato oggi/ieri», uguale alla regex di prima
add_executable (test_nbm_txlog_index test_nbm_txlog_index.cpp)
target_include_directories (test_nbm_txlog_index PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_txlog_index Qt5::Test)
add_test (NAME test_nbm_txlog_index COMMAND test_nbm_txlog_index)
set_tests_properties (test_nbm_txlog_index PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (12/12, voce 392): ppm, calibrazione e pausa in TX della sorgente SDR (solo intestazioni)
add_executable (test_nbm_sdr_cal test_nbm_sdr_cal.cpp)
target_include_directories (test_nbm_sdr_cal PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_sdr_cal Qt5::Test)
add_test (NAME test_nbm_sdr_cal COMMAND test_nbm_sdr_cal)
set_tests_properties (test_nbm_sdr_cal PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (12/12, voce 394): uscita I/Q a 96 kHz per QMAP/MAP65 (Audio/NbmIqOut.hpp)
add_executable (test_nbm_iq_out test_nbm_iq_out.cpp)
target_include_directories (test_nbm_iq_out PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_iq_out Qt5::Test)
add_test (NAME test_nbm_iq_out COMMAND test_nbm_iq_out)
set_tests_properties (test_nbm_iq_out PROPERTIES TIMEOUT 60)

# IC8TEM-Claude (29/12, voce 821): SDR sulla IF della radio per MAP65 e QMAP (Audio/NbmIfTap.hpp, solo intestazioni)
add_executable (test_nbm_if_tap test_nbm_if_tap.cpp)
target_include_directories (test_nbm_if_tap PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_if_tap Qt5::Test)
add_test (NAME test_nbm_if_tap COMMAND test_nbm_if_tap)
set_tests_properties (test_nbm_if_tap PROPERTIES TIMEOUT 60)

# IC8TEM-Claude (12/12, voce 393): riga «DX de», doppioni e ALL_WIDE delle uscite per gli altri programmi (solo intestazioni)
add_executable (test_nbm_spot_format test_nbm_spot_format.cpp)
target_include_directories (test_nbm_spot_format PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_spot_format Qt5::Test)
add_test (NAME test_nbm_spot_format COMMAND test_nbm_spot_format)
set_tests_properties (test_nbm_spot_format PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (12/12, voce 396): doppio ascolto (S+R, nostra TX) e righe «TX playout evidence» della sola sessione
add_executable (test_nbm_dual_listen test_nbm_dual_listen.cpp)
target_include_directories (test_nbm_dual_listen PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_dual_listen Qt5::Test)
add_test (NAME test_nbm_dual_listen COMMAND test_nbm_dual_listen)
set_tests_properties (test_nbm_dual_listen PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (16/12, voce 450, IV3DXW; IC8TEM: «Strada 1 subito», «Solo per KiwiSDR/remoti»): contatori S+R / solo S /
# solo R del doppio ascolto e freno delle righe «solo S» dei ricevitori lontani (widgets/NbmDiversity.hpp)
add_executable (test_nbm_diversity test_nbm_diversity.cpp)
target_include_directories (test_nbm_diversity PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_diversity Qt5::Test Qt5::Network)
add_test (NAME test_nbm_diversity COMMAND test_nbm_diversity)
set_tests_properties (test_nbm_diversity PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (16/12, voce 452, IK3BNO): spia AUDIO con isteresi e «ingresso saturo», conteggio delle decodifiche
# nei periodi vuoti (widgets/NbmStatoSpie.hpp)
add_executable (test_nbm_stato_spie test_nbm_stato_spie.cpp)
target_include_directories (test_nbm_stato_spie PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_stato_spie Qt5::Test)
add_test (NAME test_nbm_stato_spie COMMAND test_nbm_stato_spie)
set_tests_properties (test_nbm_stato_spie PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (13/12, voce 381): riga «SDR» del riquadro Stato, spia del flusso I/Q (solo intestazioni)
add_executable (test_nbm_sdr_status test_nbm_sdr_status.cpp)
target_include_directories (test_nbm_sdr_status PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_sdr_status Qt5::Test)
add_test (NAME test_nbm_sdr_status COMMAND test_nbm_sdr_status)
set_tests_properties (test_nbm_sdr_status PROPERTIES TIMEOUT 30)

# sottoprofili per nominativo (12/12): regole dei sottoprofili per nominativo (widgets/NbmSubProfiles.hpp)
add_executable (test_nbm_subprofiles test_nbm_subprofiles.cpp)
target_include_directories (test_nbm_subprofiles PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_subprofiles Qt5::Test)
add_test (NAME test_nbm_subprofiles COMMAND test_nbm_subprofiles)
set_tests_properties (test_nbm_subprofiles PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (22/12, voce 650): profili completi (radio, audio e impostazioni): elenco, nomi, rifiuti, --config con --rig-name
add_executable (test_nbm_full_profiles test_nbm_full_profiles.cpp)
target_include_directories (test_nbm_full_profiles PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_full_profiles PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_full_profiles Qt5::Test)
add_test (NAME test_nbm_full_profiles COMMAND test_nbm_full_profiles)
set_tests_properties (test_nbm_full_profiles PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (16/12, voci 405 e 420): nbm::shown con la scheda dei comandi nascosta dalla vista
add_executable (test_nbm_shown test_nbm_shown.cpp)
target_include_directories (test_nbm_shown PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_shown Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_shown COMMAND test_nbm_shown)
set_tests_properties (test_nbm_shown PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (16/12, voce 405): Vol TX abbassato dall'ALC (letture solo 0/100 %, tre di fila, al massimo 6 dB)
add_executable (test_nbm_alc_guard test_nbm_alc_guard.cpp)
target_include_directories (test_nbm_alc_guard PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_alc_guard Qt5::Core Qt5::Test)
add_test (NAME test_nbm_alc_guard COMMAND test_nbm_alc_guard)
set_tests_properties (test_nbm_alc_guard PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (16/12, voce 400): un solo menu ☰ in tutte le viste (widgets/NbmMainMenu.hpp): ordine, nessuna voce
# persa o doppia, scorciatoie dei sottomenu
add_executable (test_nbm_main_menu test_nbm_main_menu.cpp ${CMAKE_SOURCE_DIR}/HelpText.cpp)   # voce 578: anche le lettere dell'aiuto F3
target_include_directories (test_nbm_main_menu PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_main_menu PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_main_menu Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_main_menu COMMAND test_nbm_main_menu)
set_tests_properties (test_nbm_main_menu PROPERTIES TIMEOUT 90 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")   # voce 578: legge le 37 traduzioni

# IC8TEM-Claude (22/12, voce 578): Alt+H ferma sempre la TX (widgets/NbmHaltKey.hpp), prima di menu, pulsanti e campi
add_executable (test_nbm_halt_key test_nbm_halt_key.cpp)
target_include_directories (test_nbm_halt_key PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_halt_key PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_halt_key Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_halt_key COMMAND test_nbm_halt_key)
set_tests_properties (test_nbm_halt_key PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (16/12, voce 402): una sola scelta Fox/Hound (widgets/NbmDxped.hpp): menu, pulsanti, avvisi
add_executable (test_nbm_dxped test_nbm_dxped.cpp)
target_include_directories (test_nbm_dxped PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_dxped Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_dxped COMMAND test_nbm_dxped)
set_tests_properties (test_nbm_dxped PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# voce 442 (16/12): riga indirizzata al mio nominativo (widgets/NbmAddressedToMe.hpp)
add_executable (test_nbm_addressed_to_me test_nbm_addressed_to_me.cpp)
target_include_directories (test_nbm_addressed_to_me PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_addressed_to_me Qt5::Gui Qt5::Test)
add_test (NAME test_nbm_addressed_to_me COMMAND test_nbm_addressed_to_me)
set_tests_properties (test_nbm_addressed_to_me PROPERTIES TIMEOUT 30)
# NBMODES-IC8TEM, voce 403 (16/12): punti HOT A/B del meteor scatter per il rotore
add_executable (test_nbm_hot_spot test_nbm_hot_spot.cpp)
target_include_directories (test_nbm_hot_spot PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_hot_spot Qt5::Core Qt5::Test)
add_test (NAME test_nbm_hot_spot COMMAND test_nbm_hot_spot)
set_tests_properties (test_nbm_hot_spot PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (16/12, voce 409): finestre «Telnet cluster» e «Dati aerei». Parti pure (pulizia del testo telnet,
# password nascoste, tabella di controllo dei JSON di adsb.fi/OpenSky/VHF e Superiori, risposte vuote o rotte,
# tetti, file .feed finto) e le due finestre con un cluster finto in locale (QTcpServer); niente rete vera
add_executable (test_nbm_telnet_airdata test_nbm_telnet_airdata.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmTelnet.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmTelnetWindow.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmClusterSettingsPanel.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmCluster.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmAirData.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmAirDataWindow.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmAircraft.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmKeychain.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_telnet_airdata PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_telnet_airdata wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Qt5::Widgets Boost::log_setup)
add_test (NAME test_nbm_telnet_airdata COMMAND test_nbm_telnet_airdata)
set_tests_properties (test_nbm_telnet_airdata PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)

# IC8TEM-Claude (22/12, voce 506, IW2DNI): tentativi, riserva e silenzio del client DX cluster con server finti su 127.0.0.1
add_executable (test_nbm_cluster_retry test_nbm_cluster_retry.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmCluster.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmTelnet.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_cluster_retry PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_cluster_retry wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Boost::log_setup)
add_test (NAME test_nbm_cluster_retry COMMAND test_nbm_cluster_retry)
set_tests_properties (test_nbm_cluster_retry PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 300)

# IC8TEM-Claude (29/12, voce 838, IC8FAX): spot automatico del QSO messo a log, cluster finto su 127.0.0.1
add_executable (test_nbm_auto_spot test_nbm_auto_spot.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmCluster.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmTelnet.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_auto_spot PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_compile_definitions (test_nbm_auto_spot PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_auto_spot wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Boost::log_setup)
add_test (NAME test_nbm_auto_spot COMMAND test_nbm_auto_spot)
set_tests_properties (test_nbm_auto_spot PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)

# IC8TEM-Claude (25/12, voce 792, IC8FAX): il DX cluster segue il nominativo del profilo (widgets/NbmClusterCall.hpp), cluster finto su 127.0.0.1
add_executable (test_nbm_cluster_call test_nbm_cluster_call.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmCluster.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmTelnet.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_cluster_call PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_compile_definitions (test_nbm_cluster_call PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_cluster_call wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Boost::log_setup)
add_test (NAME test_nbm_cluster_call COMMAND test_nbm_cluster_call)
set_tests_properties (test_nbm_cluster_call PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 300)

# IC8TEM-Claude (16/12, voce 444): caselle di testo dei filtri senza il limite di 32767 caratteri (widgets/NbmUnlimitedBoxes.hpp)
add_executable (test_nbm_unlimited_boxes test_nbm_unlimited_boxes.cpp)
target_include_directories (test_nbm_unlimited_boxes PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_unlimited_boxes Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_unlimited_boxes COMMAND test_nbm_unlimited_boxes)
set_tests_properties (test_nbm_unlimited_boxes PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (16/12, voce 428, IZ0JNY): finestra «Stazione» (rotore e wattmetro): conti, riquadri, segnali, nessun
# timer a finestra chiusa
add_executable (test_nbm_station_window test_nbm_station_window.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmStationWindow.cpp)
target_include_directories (test_nbm_station_window PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_station_window Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_station_window COMMAND test_nbm_station_window)
set_tests_properties (test_nbm_station_window PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (16/12, voce 413, IZ0BTV): regole per accendere e spegnere la radio via CAT (Transceiver/NbmRigPower.hpp)
add_executable (test_nbm_rig_power test_nbm_rig_power.cpp)
target_include_directories (test_nbm_rig_power PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/Transceiver ${CMAKE_BINARY_DIR})
target_link_libraries (test_nbm_rig_power Boost::log Qt5::Test Qt5::Network Qt5::Widgets)
add_test (NAME test_nbm_rig_power COMMAND test_nbm_rig_power)
set_tests_properties (test_nbm_rig_power PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 504, IU8MHG): FT-847, potenza in TX dal misuratore PO e scritta al posto del cursore Potenza
add_executable (test_nbm_ft847_meter test_nbm_ft847_meter.cpp)
target_include_directories (test_nbm_ft847_meter PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ft847_meter Qt5::Test)
add_test (NAME test_nbm_ft847_meter COMMAND test_nbm_ft847_meter)
set_tests_properties (test_nbm_ft847_meter PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (16/12): righe nominativi / locatori / paesi della vista JTDX da evidenziare (widgets/NbmJtdxHighlight.hpp)
add_executable (test_nbm_jtdx_highlight test_nbm_jtdx_highlight.cpp)
target_include_directories (test_nbm_jtdx_highlight PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_jtdx_highlight Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_jtdx_highlight COMMAND test_nbm_jtdx_highlight)
set_tests_properties (test_nbm_jtdx_highlight PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (16/12, voce 448, IU1MJS): senza CAT si riparte dall'ultima QRG usata (widgets/NbmQrgNoCat.hpp)
add_executable (test_nbm_qrg_no_cat test_nbm_qrg_no_cat.cpp)
target_include_directories (test_nbm_qrg_no_cat PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_qrg_no_cat Qt5::Core Qt5::Test)
add_test (NAME test_nbm_qrg_no_cat COMMAND test_nbm_qrg_no_cat)
set_tests_properties (test_nbm_qrg_no_cat PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (16/12, voce 449, IW1ACL): tendine delle schede audio con molti dispositivi (widgets/NbmAudioDeviceCombo.hpp),
# anche con lo stile Fusion dei pacchetti Linux
add_executable (test_nbm_audio_device_combo test_nbm_audio_device_combo.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmTheme.cpp)
target_include_directories (test_nbm_audio_device_combo PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_audio_device_combo Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_audio_device_combo COMMAND test_nbm_audio_device_combo)
set_tests_properties (test_nbm_audio_device_combo PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (16/12, voce 453, IC8TEM: «NON CHIAMA LA BANDA 1296», IK3BNO): pillola di banda -> frequenza per modo
add_executable (test_nbm_band_pill test_nbm_band_pill.cpp)
target_include_directories (test_nbm_band_pill PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_band_pill Qt5::Core Qt5::Test)
add_test (NAME test_nbm_band_pill COMMAND test_nbm_band_pill)
set_tests_properties (test_nbm_band_pill PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (17/12, voce 407, verifica notturna 451 punto 3): tendine Modo/Banda della riga unica, solo dall'elenco aperto
add_executable (test_nbm_popup_only_combo test_nbm_popup_only_combo.cpp)
target_include_directories (test_nbm_popup_only_combo PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_popup_only_combo Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_popup_only_combo COMMAND test_nbm_popup_only_combo)
set_tests_properties (test_nbm_popup_only_combo PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (17/12, voce 461): architettura delle DLL ExtIO (Audio/NbmPeMachine.hpp), 32 bit accetta 32 bit
add_executable (test_nbm_pe_machine test_nbm_pe_machine.cpp)
target_include_directories (test_nbm_pe_machine PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_pe_machine Qt5::Test)
add_test (NAME test_nbm_pe_machine COMMAND test_nbm_pe_machine)
set_tests_properties (test_nbm_pe_machine PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (17/12, voce 461 secondo giro): impostazioni del display MS e della banda larga nello stesso .ini del
# programma (widgets/NbmAppSettings.hpp); QSettings {} senza organizzazione su Windows non salvava niente
add_executable (test_nbm_app_settings test_nbm_app_settings.cpp)
target_include_directories (test_nbm_app_settings PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_app_settings Qt5::Test)
add_test (NAME test_nbm_app_settings COMMAND test_nbm_app_settings)
set_tests_properties (test_nbm_app_settings PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (17/12, voce 483 seguito, IC8TEM: «Decodifica sempre fino a 4000 Hz»): limite alto della decodifica
add_executable (test_nbm_decode_band test_nbm_decode_band.cpp)
target_include_directories (test_nbm_decode_band PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_decode_band Qt5::Test)
add_test (NAME test_nbm_decode_band COMMAND test_nbm_decode_band)
set_tests_properties (test_nbm_decode_band PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (17/12, voce 478): cosa sta nella barra blu in alto (profilo, tendine Modo e Banda), secondo la larghezza
add_executable (test_nbm_header_fit test_nbm_header_fit.cpp)
target_include_directories (test_nbm_header_fit PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_header_fit Qt5::Test)
add_test (NAME test_nbm_header_fit COMMAND test_nbm_header_fit)
set_tests_properties (test_nbm_header_fit PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (23/12, voce 528, seguito): forma della griglia presa e rimessa dalla Vista 1024 (widgets/NbmGridSnap.hpp)
add_executable (test_nbm_grid_snap test_nbm_grid_snap.cpp)
target_include_directories (test_nbm_grid_snap PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_grid_snap Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_grid_snap COMMAND test_nbm_grid_snap)
set_tests_properties (test_nbm_grid_snap PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (23/12, voce 683): righe della Fox per l'Hound (widgets/NbmHoundLine.hpp)
add_executable (test_nbm_hound_line test_nbm_hound_line.cpp)
target_include_directories (test_nbm_hound_line PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_hound_line PRIVATE SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_hound_line Qt5::Test)
add_test (NAME test_nbm_hound_line COMMAND test_nbm_hound_line)
set_tests_properties (test_nbm_hound_line PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (23/12, voce 685): nomi dei paesi scritti nei Filtri (logbook/NbmTerritory.hpp)
add_executable (test_nbm_territory test_nbm_territory.cpp)
target_include_directories (test_nbm_territory PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_territory Qt5::Test)
add_test (NAME test_nbm_territory COMMAND test_nbm_territory)
set_tests_properties (test_nbm_territory PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (17/12, voce 482, IK0NHT): «Permetti la TX sulla stessa frequenza del DX» (widgets/NbmTxOnDxFreq.hpp)
add_executable (test_nbm_tx_on_dx_freq test_nbm_tx_on_dx_freq.cpp)
target_include_directories (test_nbm_tx_on_dx_freq PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_tx_on_dx_freq Qt5::Test)
add_test (NAME test_nbm_tx_on_dx_freq COMMAND test_nbm_tx_on_dx_freq)
set_tests_properties (test_nbm_tx_on_dx_freq PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (24/12, voce 745): «Attendi e chiama» resta armato dopo uno stop per QRM (widgets/NbmWaitCallKeep.hpp)
add_executable (test_nbm_wait_call_keep test_nbm_wait_call_keep.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmCallArm.cpp)
target_include_directories (test_nbm_wait_call_keep PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_wait_call_keep PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_wait_call_keep Qt5::Test)
add_test (NAME test_nbm_wait_call_keep COMMAND test_nbm_wait_call_keep)
set_tests_properties (test_nbm_wait_call_keep PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (17/12, voce 479, IK0LYL): blocco dell'istanza all'avvio (copia appesa, orfana, aperta) e seconda istanza
add_executable (test_nbm_instance_lock test_nbm_instance_lock.cpp)
target_include_directories (test_nbm_instance_lock PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_instance_lock PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_instance_lock Qt5::Core Qt5::Test)
add_test (NAME test_nbm_instance_lock COMMAND test_nbm_instance_lock)
set_tests_properties (test_nbm_instance_lock PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (17/12, voce 479, IK0LYL): frase dell'errore di Hamlib separata dal suo debug
add_executable (test_nbm_hamlib_error test_nbm_hamlib_error.cpp)
target_include_directories (test_nbm_hamlib_error PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_hamlib_error Qt5::Core Qt5::Test)
add_test (NAME test_nbm_hamlib_error COMMAND test_nbm_hamlib_error)
set_tests_properties (test_nbm_hamlib_error PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (22/12, voce 556, IZ1KGY): durata di ogni passaggio dell'apertura della radio (Transceiver/NbmCatTiming.hpp)
add_executable (test_nbm_cat_timing test_nbm_cat_timing.cpp)
target_include_directories (test_nbm_cat_timing PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_cat_timing Qt5::Core Qt5::Test)
add_test (NAME test_nbm_cat_timing COMMAND test_nbm_cat_timing)
set_tests_properties (test_nbm_cat_timing PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (22/12, voce 579, registro di IK0NHT): spot solo con una frequenza letta dalla radio (widgets/NbmSpotGate.hpp)
add_executable (test_nbm_spot_gate test_nbm_spot_gate.cpp)
target_include_directories (test_nbm_spot_gate PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_spot_gate Qt5::Core Qt5::Test)
add_test (NAME test_nbm_spot_gate COMMAND test_nbm_spot_gate)
set_tests_properties (test_nbm_spot_gate PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (22/12, voce 572, IK0NHT): Monitor acceso anche se la radio non risponde all'avvio (widgets/NbmMonitorNoRig.hpp)
add_executable (test_nbm_monitor_no_rig test_nbm_monitor_no_rig.cpp)
target_include_directories (test_nbm_monitor_no_rig PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_monitor_no_rig Qt5::Core Qt5::Test)
add_test (NAME test_nbm_monitor_no_rig COMMAND test_nbm_monitor_no_rig)
set_tests_properties (test_nbm_monitor_no_rig PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (22/12, voce 591): niente TX finche' la radio non ha dato la sua frequenza (widgets/NbmNoRigTx.hpp)
add_executable (test_nbm_no_rig_tx test_nbm_no_rig_tx.cpp)
target_include_directories (test_nbm_no_rig_tx PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_no_rig_tx Qt5::Core Qt5::Test)
add_test (NAME test_nbm_no_rig_tx COMMAND test_nbm_no_rig_tx)
set_tests_properties (test_nbm_no_rig_tx PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (23/12, voce 699): niente TX a vuoto o inattesa (widgets/NbmTxIdle.hpp)
add_executable (test_nbm_tx_idle test_nbm_tx_idle.cpp)
target_include_directories (test_nbm_tx_idle PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_tx_idle PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_tx_idle Qt5::Core Qt5::Test)
add_test (NAME test_nbm_tx_idle COMMAND test_nbm_tx_idle)
set_tests_properties (test_nbm_tx_idle PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (31/12, voce 928): decoder WSPR guasto o mancante, NBMODES resta aperto (widgets/NbmWsprdFault.hpp)
add_executable (test_nbm_wsprd_fault test_nbm_wsprd_fault.cpp)
target_include_directories (test_nbm_wsprd_fault PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_wsprd_fault PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_wsprd_fault Qt5::Core Qt5::Test)
add_test (NAME test_nbm_wsprd_fault COMMAND test_nbm_wsprd_fault)
set_tests_properties (test_nbm_wsprd_fault PROPERTIES TIMEOUT 60)
# IC8TEM-Claude (31/12, voce 927): limite alla TX senza operatore (widgets/NbmAwayLimit.hpp)
add_executable (test_nbm_away_limit test_nbm_away_limit.cpp)
target_include_directories (test_nbm_away_limit PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_away_limit PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_away_limit Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_away_limit COMMAND test_nbm_away_limit)
set_tests_properties (test_nbm_away_limit PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (23/12, voce 698): guasti di file e di registrazione senza finestre (widgets/NbmFileAlert.hpp)
add_executable (test_nbm_file_alert test_nbm_file_alert.cpp)
target_include_directories (test_nbm_file_alert PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_file_alert PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_file_alert Qt5::Core Qt5::Test)
add_test (NAME test_nbm_file_alert COMMAND test_nbm_file_alert)
set_tests_properties (test_nbm_file_alert PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (22/12, voce 521): TX rimandata da un doppio clic tardivo (widgets/NbmTxDefer.hpp, NbmWaitButton.hpp) e audio dal
# TCI con il TCI giu' (widgets/NbmTciAudioNote.hpp)
add_executable (test_nbm_tx_defer test_nbm_tx_defer.cpp)
target_include_directories (test_nbm_tx_defer PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_tx_defer Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_tx_defer COMMAND test_nbm_tx_defer)
set_tests_properties (test_nbm_tx_defer PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (17/12, voce 489, IC8TEM: «non funziona il tickbox di eliminazione dal prossimo avvio»): casella della
# schermata d'avvio (clic, finestra modale che la bloccava, scritta tradotta)
add_executable (test_nbm_splash_checkbox test_nbm_splash_checkbox.cpp)
set_target_properties (test_nbm_splash_checkbox PROPERTIES AUTOMOC ON)
target_include_directories (test_nbm_splash_checkbox PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_splash_checkbox wsjt_qt Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_splash_checkbox COMMAND test_nbm_splash_checkbox)
set_tests_properties (test_nbm_splash_checkbox PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)
# IC8TEM-Claude (23/12, voce 742): decoder FT8 leggero o pieno al primo avvio sui PC con 2 core e 4 GB
add_executable (test_nbm_ft8_light test_nbm_ft8_light.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmCores.cpp)
set_target_properties (test_nbm_ft8_light PROPERTIES AUTOMOC ON)
target_include_directories (test_nbm_ft8_light PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ft8_light wsjt_qt Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_ft8_light COMMAND test_nbm_ft8_light)
set_tests_properties (test_nbm_ft8_light PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  TIMEOUT 60)
# IC8TEM-Claude (17/12, voce 487): cane da guardia della finestra (soglie, blocco, sospensione, messaggio aperto)
add_executable (test_nbm_gui_watch test_nbm_gui_watch.cpp)
target_include_directories (test_nbm_gui_watch PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_gui_watch Qt5::Core Qt5::Test)
add_test (NAME test_nbm_gui_watch COMMAND test_nbm_gui_watch)
set_tests_properties (test_nbm_gui_watch PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (20/12, voce 545, Mac di DV6YDG: «Thread stack size exceeded»): pila dei thread di decodifica
# (lib/nbm_thread_stack.h, mshv/mshv_thread_helper.h). Su Windows la pila dei thread e' quella dell'eseguibile: il test
# si linka con 16 MB come wsjtx (-Wl,--stack), perche' il suo thread usa davvero 4 MB di pila.
find_package (Threads REQUIRED)
add_executable (test_nbm_thread_stack test_nbm_thread_stack.cpp nbm_thread_stack_refused.cpp)
target_include_directories (test_nbm_thread_stack PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_thread_stack Qt5::Core Qt5::Test Threads::Threads)
if (WIN32)
  set_property (TARGET test_nbm_thread_stack APPEND_STRING PROPERTY LINK_FLAGS " -Wl,--stack,16777216")
endif ()
add_test (NAME test_nbm_thread_stack COMMAND test_nbm_thread_stack)
set_tests_properties (test_nbm_thread_stack PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (20/12, voce 551, processi del Mac): SIGPIPE ignorato, SIGTRAP nel rapporto di crash, testo
# dell'eccezione nel rapporto di SIGABRT (widgets/NbmCrashReport.cpp). Le prove col segnale vero girano in un figlio.
add_executable (test_nbm_posix_signals test_nbm_posix_signals.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmCrashReport.cpp)
target_include_directories (test_nbm_posix_signals PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_posix_signals Qt5::Core Qt5::Test)
add_test (NAME test_nbm_posix_signals COMMAND test_nbm_posix_signals)
set_tests_properties (test_nbm_posix_signals PROPERTIES TIMEOUT 240)
# IC8TEM-Claude (20/12, voce 551): pila dei thread di Qt (QThreadPool, QtConcurrent, QThread) sul Mac
add_executable (test_nbm_qt_thread_stack test_nbm_qt_thread_stack.cpp)
target_include_directories (test_nbm_qt_thread_stack PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_qt_thread_stack Qt5::Core Qt5::Concurrent Qt5::Test Threads::Threads)
add_test (NAME test_nbm_qt_thread_stack COMMAND test_nbm_qt_thread_stack)
set_tests_properties (test_nbm_qt_thread_stack PROPERTIES TIMEOUT 60)
# IC8TEM-Claude (20/12, voce 551): thread di MSHV nel processo (piani FFTW, buffer e nominativi comuni a due decoder,
# modo cambiato a decodifica in corso, eccezione nel thread, nessun thread vivo sull'oggetto dopo la fine). Pila di 16 MB
# su Windows come wsjtx (DecoderFt8 tiene array grandi sulla pila)
add_executable (test_nbm_mshv_threads test_nbm_mshv_threads.cpp)
target_include_directories (test_nbm_mshv_threads PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/mshv)
target_compile_definitions (test_nbm_mshv_threads PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_mshv_threads mshvms Qt5::Test)
set_target_properties (test_nbm_mshv_threads PROPERTIES CXX_EXTENSIONS ON)
if (WIN32)
  set_property (TARGET test_nbm_mshv_threads APPEND_STRING PROPERTY LINK_FLAGS " -Wl,--stack,16777216")
endif ()
add_test (NAME test_nbm_mshv_threads COMMAND test_nbm_mshv_threads)
set_tests_properties (test_nbm_mshv_threads PROPERTIES TIMEOUT 1200)
# IC8TEM-Claude (30/12, voce 903): ping forte non letto riprovato negli altri modi MS (motore di MSHV vero)
add_executable (test_nbm_ms_other test_nbm_ms_other.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmMsOther.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmMsPriori.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmMshvEngine.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmFsk441N.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmApFilter.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmPskConfirm.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmApPskQuery.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmPskHeard.cpp)
target_include_directories (test_nbm_ms_other PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets ${CMAKE_SOURCE_DIR}/mshv)
target_link_libraries (test_nbm_ms_other wsjt_qt wsjt_cxx mshvms Qt5::Test Qt5::Network Boost::log_setup)
set_target_properties (test_nbm_ms_other PROPERTIES CXX_EXTENSIONS ON)
if (WIN32)
  set_property (TARGET test_nbm_ms_other APPEND_STRING PROPERTY LINK_FLAGS " -Wl,--stack,16777216")
endif ()
add_test (NAME test_nbm_ms_other COMMAND test_nbm_ms_other)
set_tests_properties (test_nbm_ms_other PROPERTIES TIMEOUT 300)
# IC8TEM-Claude (1/1, voce 943): MSK144 col motore di MSHV vero, periodo intero e ping chiesti insieme
add_executable (test_nbm_mshv_msk144 test_nbm_mshv_msk144.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmMshvEngine.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmApFilter.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmPskConfirm.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmApPskQuery.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmPskHeard.cpp)
target_include_directories (test_nbm_mshv_msk144 PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets ${CMAKE_SOURCE_DIR}/mshv)
target_compile_definitions (test_nbm_mshv_msk144 PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_mshv_msk144 wsjt_qt wsjt_cxx mshvms Qt5::Test Qt5::Network Boost::log_setup)
set_target_properties (test_nbm_mshv_msk144 PROPERTIES CXX_EXTENSIONS ON)
if (WIN32)
  set_property (TARGET test_nbm_mshv_msk144 APPEND_STRING PROPERTY LINK_FLAGS " -Wl,--stack,16777216")
endif ()
add_test (NAME test_nbm_mshv_msk144 COMMAND test_nbm_mshv_msk144)
set_tests_properties (test_nbm_mshv_msk144 PROPERTIES TIMEOUT 300)
# IC8TEM-Claude (28/12, voce 809): LDPC di MSHV a bit impacchettati, stesse uscite del codice di prima fino all'ultimo bit
add_executable (test_nbm_mshv_ldpc test_nbm_mshv_ldpc.cpp)
target_include_directories (test_nbm_mshv_ldpc PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/mshv)
target_link_libraries (test_nbm_mshv_ldpc mshvms Qt5::Test)
set_target_properties (test_nbm_mshv_ldpc PROPERTIES CXX_EXTENSIONS ON)
add_test (NAME test_nbm_mshv_ldpc COMMAND test_nbm_mshv_ldpc)
set_tests_properties (test_nbm_mshv_ldpc PROPERTIES TIMEOUT 300)
# IC8TEM-Claude (20/12, voce 551): four2a (FFTW del Fortran) da piu' thread. four2a si compila qui senza OpenMP, come nel
# programma sul Mac, qualunque sia la variante della libreria; i lucchetti sono quelli del Mac (lib/ft8var/ft8_tsan.c)
file (MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/fftw-lock-modules)
add_executable (test_nbm_fftw_lock test_nbm_fftw_lock.cpp
  ${CMAKE_SOURCE_DIR}/lib/fftw3mod.f90 ${CMAKE_SOURCE_DIR}/lib/fftw_tsan.f90 ${CMAKE_SOURCE_DIR}/lib/four2a.f90
  ${CMAKE_SOURCE_DIR}/lib/ft8var/ft8_tsan.c)
set_target_properties (test_nbm_fftw_lock PROPERTIES
  Fortran_MODULE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/fftw-lock-modules)
target_include_directories (test_nbm_fftw_lock PRIVATE ${FFTW3_INCLUDE_DIRS} ${CMAKE_CURRENT_BINARY_DIR}/fftw-lock-modules)
if (NOT APPLE)
  target_compile_definitions (test_nbm_fftw_lock PRIVATE NBM_FFTW_REAL_LOCK)
endif ()
target_link_libraries (test_nbm_fftw_lock Qt5::Test ${FFTW3_LIBRARIES} ${LIBM_LIBRARIES} Threads::Threads)
add_test (NAME test_nbm_fftw_lock COMMAND test_nbm_fftw_lock)
set_tests_properties (test_nbm_fftw_lock PROPERTIES TIMEOUT 120)
# IC8TEM-Claude (20/12, voce 551): risultato dei lavori in sottofondo senza abort (widgets/NbmSafeResult.hpp)
add_executable (test_nbm_safe_result test_nbm_safe_result.cpp)
target_include_directories (test_nbm_safe_result PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_safe_result Qt5::Core Qt5::Concurrent Qt5::Test)
add_test (NAME test_nbm_safe_result COMMAND test_nbm_safe_result)
set_tests_properties (test_nbm_safe_result PROPERTIES TIMEOUT 60)
# IC8TEM-Claude (20/12, voce 548, IK0LYL sul Mac): maniglia di Attivita' di banda spinta contro il limite (widgets/NbmBandDrag.hpp)
add_executable (test_nbm_band_drag test_nbm_band_drag.cpp)
target_include_directories (test_nbm_band_drag PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_band_drag Qt5::Core Qt5::Test)
add_test (NAME test_nbm_band_drag COMMAND test_nbm_band_drag)
set_tests_properties (test_nbm_band_drag PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 496, IC8TEM: «Riavvio da solo»): decoder che si chiude da solo (riavvio, avviso dopo 3 in 10 minuti)
add_executable (test_nbm_decoder_restart test_nbm_decoder_restart.cpp)
target_include_directories (test_nbm_decoder_restart PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_decoder_restart Qt5::Core Qt5::Test)
add_test (NAME test_nbm_decoder_restart COMMAND test_nbm_decoder_restart)
set_tests_properties (test_nbm_decoder_restart PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 496, IC8TEM: «File di riserva e riprova»): log ADIF bloccato (riserva, ordine, niente doppioni)
add_executable (test_nbm_adif_reserve test_nbm_adif_reserve.cpp)
target_include_directories (test_nbm_adif_reserve PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_adif_reserve Qt5::Core Qt5::Test)
add_test (NAME test_nbm_adif_reserve COMMAND test_nbm_adif_reserve)
set_tests_properties (test_nbm_adif_reserve PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 496, IC8TEM: «La riporto sullo schermo»): finestre fuori dallo schermo all'avvio
add_executable (test_nbm_screen_fit test_nbm_screen_fit.cpp)
target_include_directories (test_nbm_screen_fit PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_screen_fit Qt5::Core Qt5::Test)
add_test (NAME test_nbm_screen_fit COMMAND test_nbm_screen_fit)
set_tests_properties (test_nbm_screen_fit PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 496 pezzo 4, IC8TEM: «Spiego cosa fare»): decoder o DLL mancanti (antivirus)
add_executable (test_nbm_decoder_missing test_nbm_decoder_missing.cpp)
target_include_directories (test_nbm_decoder_missing PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_decoder_missing PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_decoder_missing Qt5::Core Qt5::Test)
add_test (NAME test_nbm_decoder_missing COMMAND test_nbm_decoder_missing)
set_tests_properties (test_nbm_decoder_missing PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (17/12, voce 487): pulizie all'avvio (registri verbosi oltre 30 giorni, avanzo di NBMODES-tardiva)
add_executable (test_nbm_housekeeping test_nbm_housekeeping.cpp)
target_include_directories (test_nbm_housekeeping PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_housekeeping Qt5::Core Qt5::Test)
add_test (NAME test_nbm_housekeeping COMMAND test_nbm_housekeeping)
set_tests_properties (test_nbm_housekeeping PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (17/12, voce 485): una radio, un solo NBMODES (chiave del blocco fra istanze, solo ascolto)
add_executable (test_nbm_rig_share test_nbm_rig_share.cpp)
target_include_directories (test_nbm_rig_share PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_rig_share Qt5::Core Qt5::Test)
add_test (NAME test_nbm_rig_share COMMAND test_nbm_rig_share)
set_tests_properties (test_nbm_rig_share PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 508): PTT del TCI, OFF durante un ON in attesa e radio tornata in TX (IW2DNI, SunSDR)
add_executable (test_nbm_tci_ptt test_nbm_tci_ptt.cpp)
target_include_directories (test_nbm_tci_ptt PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_tci_ptt Qt5::Core Qt5::Test)
add_test (NAME test_nbm_tci_ptt COMMAND test_nbm_tci_ptt)
set_tests_properties (test_nbm_tci_ptt PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 497): memoria della versione a 32 bit, «Libera e avvisa» (widgets/NbmMemGuard.hpp)
add_executable (test_nbm_mem_guard test_nbm_mem_guard.cpp)
target_include_directories (test_nbm_mem_guard PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_mem_guard Qt5::Core Qt5::Test)
add_test (NAME test_nbm_mem_guard COMMAND test_nbm_mem_guard)
set_tests_properties (test_nbm_mem_guard PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 497): radio in un modo sbagliato con Abilita TX acceso, «Rimetto io il modo giusto»
add_executable (test_nbm_rig_mode_fix test_nbm_rig_mode_fix.cpp)
# voce 510 (USB al posto di DATA): anche con RadioModePolicy.hpp e Transceiver/NbmIcomCiv.hpp
target_include_directories (test_nbm_rig_mode_fix PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_rig_mode_fix wsjt_qt Qt5::Test)
add_test (NAME test_nbm_rig_mode_fix COMMAND test_nbm_rig_mode_fix)
set_tests_properties (test_nbm_rig_mode_fix PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 497): ALL.TXT «Un file al mese» (widgets/NbmAllTxtFiles.hpp)
add_executable (test_nbm_alltxt_files test_nbm_alltxt_files.cpp)
target_include_directories (test_nbm_alltxt_files PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_alltxt_files Qt5::Core Qt5::Test)
add_test (NAME test_nbm_alltxt_files COMMAND test_nbm_alltxt_files)
set_tests_properties (test_nbm_alltxt_files PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 498): ricerca nella guida, come «Cerca nel manuale» di YA-NEC
add_executable (test_nbm_manual_search test_nbm_manual_search.cpp)
target_include_directories (test_nbm_manual_search PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_manual_search PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_manual_search Qt5::Core Qt5::Test)
add_test (NAME test_nbm_manual_search COMMAND test_nbm_manual_search)
set_tests_properties (test_nbm_manual_search PROPERTIES TIMEOUT 60)
set_target_properties (test_nbm_manual_search PROPERTIES AUTOMOC ON)
# IC8TEM-Claude (23/12, voce 708): la finestra vera del manuale, senza schermo, col manuale italiano e quello del W&P
qt5_add_resources (test_nbm_manual_window_RCC test_nbm_manual_window.qrc)
add_executable (test_nbm_manual_window test_nbm_manual_window.cpp ${test_nbm_manual_window_RCC}
  ${CMAKE_SOURCE_DIR}/widgets/NbmManualWindow.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmManualWindow.hpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmTheme.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmScreen.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_manual_window PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_manual_window Qt5::Widgets Qt5::Test Boost::log_setup)
add_test (NAME test_nbm_manual_window COMMAND test_nbm_manual_window)
set_tests_properties (test_nbm_manual_window PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 120)
set_target_properties (test_nbm_manual_window PROPERTIES AUTOMOC ON)
# IC8TEM-Claude (18/12, voce 499, IC8TEM: «Riconnette da solo»): porta COM del CAT che sparisce e ricompare
add_executable (test_nbm_cat_port test_nbm_cat_port.cpp)
target_include_directories (test_nbm_cat_port PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_cat_port Qt5::Core Qt5::Test)
add_test (NAME test_nbm_cat_port COMMAND test_nbm_cat_port)
set_tests_properties (test_nbm_cat_port PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (22/12, voce 511): radio fuori da tutte le bande con MA o Caccia accese (widgets/NbmOutOfBand.hpp)
add_executable (test_nbm_out_of_band test_nbm_out_of_band.cpp)
target_include_directories (test_nbm_out_of_band PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_BINARY_DIR})
target_link_libraries (test_nbm_out_of_band wsjt_qt Qt5::Test)
add_test (NAME test_nbm_out_of_band COMMAND test_nbm_out_of_band)
set_tests_properties (test_nbm_out_of_band PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (18/12, voce 499, IC8TEM: «Copia di sicurezza»): copia dell'ultimo .ini buono e ripristino all'avvio
add_executable (test_nbm_ini_backup test_nbm_ini_backup.cpp)
target_include_directories (test_nbm_ini_backup PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ini_backup Qt5::Core Qt5::Test)
add_test (NAME test_nbm_ini_backup COMMAND test_nbm_ini_backup)
set_tests_properties (test_nbm_ini_backup PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (23/12, voce 739): finestra delle copie giornaliere delle impostazioni
add_executable (test_nbm_ini_copies test_nbm_ini_copies.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmIniCopiesDialog.cpp)
target_include_directories (test_nbm_ini_copies PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_ini_copies Qt5::Test Qt5::Widgets)
add_test (NAME test_nbm_ini_copies COMMAND test_nbm_ini_copies)
set_tests_properties (test_nbm_ini_copies PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)
# IC8TEM-Claude (20/12, voce 546, IU1DOF): riavvio dopo l'aggiornamento e impostazioni di prima (NbmUpdateRestart.hpp)
add_executable (test_nbm_update_restart test_nbm_update_restart.cpp)
target_include_directories (test_nbm_update_restart PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_update_restart PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")   # voce 631
target_link_libraries (test_nbm_update_restart Qt5::Core Qt5::Test)
add_test (NAME test_nbm_update_restart COMMAND test_nbm_update_restart)
set_tests_properties (test_nbm_update_restart PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (22/12, voce 559, IU1DOF): decoder tardivi fermati prima che la finestra si smonti (NbmChildProcess.hpp)
add_executable (test_nbm_child_process test_nbm_child_process.cpp)
target_include_directories (test_nbm_child_process PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_child_process Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_child_process COMMAND test_nbm_child_process)
set_tests_properties (test_nbm_child_process PROPERTIES TIMEOUT 60)
# IC8TEM-Claude (22/12, voce 569): cambio di configurazione rifiutato dall'operatore (MultiSettings::cancelRestart)
add_executable (test_nbm_multi_settings test_nbm_multi_settings.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_multi_settings PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_multi_settings wsjt_qt Boost::log_setup Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_multi_settings COMMAND test_nbm_multi_settings)
set_tests_properties (test_nbm_multi_settings PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (22/12, voci 584 e 585): ordine della chiusura (QSO in sospeso, TX, finestre) e avviso della MA divisa
add_executable (test_nbm_close_order test_nbm_close_order.cpp)
target_include_directories (test_nbm_close_order PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_definitions (test_nbm_close_order PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_close_order Qt5::Core Qt5::Test Threads::Threads)
add_test (NAME test_nbm_close_order COMMAND test_nbm_close_order)
set_tests_properties (test_nbm_close_order PROPERTIES TIMEOUT 60)
# IC8TEM-Claude (1/1, voce 935): domanda di uscita in TX o a meta' QSO, con le finestre vere
add_executable (test_nbm_exit_dialog test_nbm_exit_dialog.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmHostDialogs.cpp)
target_include_directories (test_nbm_exit_dialog PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_exit_dialog Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_exit_dialog COMMAND test_nbm_exit_dialog)
set_tests_properties (test_nbm_exit_dialog PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (22/12, voci 693-695, IU1DOF): doppio clic con la Multi Answer accesa (NbmMaLogic.hpp)
add_executable (test_nbm_ma_click test_nbm_ma_click.cpp ${CMAKE_SOURCE_DIR}/Radio.cpp)
target_include_directories (test_nbm_ma_click PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_BINARY_DIR})
target_compile_definitions (test_nbm_ma_click PRIVATE UDP_STATIC_DEFINE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_ma_click Qt5::Test)
add_test (NAME test_nbm_ma_click COMMAND test_nbm_ma_click)
set_tests_properties (test_nbm_ma_click PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (19/12, voce 524): scheda Multi Answer nascosta dall'operatore (NbmMaCardShow.hpp)
add_executable (test_nbm_ma_card_show test_nbm_ma_card_show.cpp)
target_include_directories (test_nbm_ma_card_show PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_ma_card_show Qt5::Test)
add_test (NAME test_nbm_ma_card_show COMMAND test_nbm_ma_card_show)
set_tests_properties (test_nbm_ma_card_show PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (19/12, voce 527, IT9SVJ): barra dei secondi in tutte le viste, conti in NbmPeriodBar.hpp (FT4, FT8, Q65, MSK144)
add_executable (test_nbm_period_bar test_nbm_period_bar.cpp)
target_include_directories (test_nbm_period_bar PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_period_bar Qt5::Test)
add_test (NAME test_nbm_period_bar COMMAND test_nbm_period_bar)
set_tests_properties (test_nbm_period_bar PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (19/12, voce 528, IC8TEM per IK5AEQ: «Variante A»): vista «1024» essenziale FT8 (NbmView1024.hpp)
add_executable (test_nbm_view1024 test_nbm_view1024.cpp)
target_include_directories (test_nbm_view1024 PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_view1024 Qt5::Core Qt5::Test)
add_test (NAME test_nbm_view1024 COMMAND test_nbm_view1024)
set_tests_properties (test_nbm_view1024 PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (22/12, voce 583): ordine in cui cedono i pezzi della vista compatta con la finestra bassa (NbmCompactLow.hpp)
add_executable (test_nbm_compact_low test_nbm_compact_low.cpp)
target_include_directories (test_nbm_compact_low PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_compact_low Qt5::Core Qt5::Test)
add_test (NAME test_nbm_compact_low COMMAND test_nbm_compact_low)
set_tests_properties (test_nbm_compact_low PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (23/12, voce 678): misure del divisore tenute da parte nelle altre viste
add_executable (test_nbm_split_keep test_nbm_split_keep.cpp)
target_include_directories (test_nbm_split_keep PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_split_keep Qt5::Core Qt5::Test)
add_test (NAME test_nbm_split_keep COMMAND test_nbm_split_keep)
set_tests_properties (test_nbm_split_keep PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (19/12, voce 542): file nbm_*.cfg per il decoder riscritti solo se cambiano (widgets/NbmCfgWrite.hpp)
add_executable (test_nbm_cfg_write test_nbm_cfg_write.cpp)
target_include_directories (test_nbm_cfg_write PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_cfg_write Qt5::Test)
add_test (NAME test_nbm_cfg_write COMMAND test_nbm_cfg_write)
set_tests_properties (test_nbm_cfg_write PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (19/12, voce 542): cascata, al movimento del mouse si ridisegnano solo le strisce delle linee bianche
add_executable (test_plotter_hover
  test_plotter_hover.cpp
  ${CMAKE_SOURCE_DIR}/widgets/plotter.cpp)
target_link_libraries (test_plotter_hover PRIVATE wsjt_qt Qt5::Test)
wsjt_link_common_fortran (test_plotter_hover)
add_test (NAME test_plotter_hover COMMAND test_plotter_hover)
set_tests_properties (test_plotter_hover PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 120)
# IC8TEM-Claude (19/12, voce 543, IK0LYL su macOS): «Segnala problema» con il registro in UTC, la fine della sessione
# precedente e i rapporti di crash (widgets/NbmReportLog.hpp)
add_executable (test_nbm_report_log test_nbm_report_log.cpp)
target_include_directories (test_nbm_report_log PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_report_log Qt5::Test)
add_test (NAME test_nbm_report_log COMMAND test_nbm_report_log)
set_tests_properties (test_nbm_report_log PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (23/12, voce 681): «Segnala problema» con un registro grande, uguale a prima e piu' veloce
add_executable (test_nbm_report_log_big test_nbm_report_log_big.cpp)
target_include_directories (test_nbm_report_log_big PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_report_log_big Qt5::Core Qt5::Test)
add_test (NAME test_nbm_report_log_big COMMAND test_nbm_report_log_big)
set_tests_properties (test_nbm_report_log_big PROPERTIES TIMEOUT 60)
# IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): finestra MAP65 e QMAP e
# controllo di quello che serve al ricevitore (Audio/NbmIqNeeds.hpp). Niente ricevitori e nessun programma avviato
add_executable (test_nbm_map65_window test_nbm_map65_window.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmMap65Window.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmIqPrograms.cpp)
target_compile_definitions (test_nbm_map65_window PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_include_directories (test_nbm_map65_window PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_map65_window Qt5::Widgets Qt5::Network Qt5::Multimedia Qt5::Test)
if (WIN32)
  target_link_libraries (test_nbm_map65_window iphlpapi ws2_32)
endif ()
add_test (NAME test_nbm_map65_window COMMAND test_nbm_map65_window)
set_tests_properties (test_nbm_map65_window PROPERTIES TIMEOUT 120 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (29/12, voce 813, IC8TEM: «sia in map65, sia in qmap deve partire un popup con la fonte scelta e l'assegnazione
# della polarizzazione»): popup, impostazioni che scrive, collegamento col processo che tiene il ricevitore e quel processo con
# un server TCI finto. Niente ricevitori veri
add_executable (test_nbm_iq_source test_nbm_iq_source.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmIqSourceServer.cpp ${NBM_SDR_INPUT_SOURCES})
target_include_directories (test_nbm_iq_source PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries (test_nbm_iq_source nbm_iq_source wsjt_qt wsjt_cxx wsjt_fort_common Qt5::Test Qt5::WebSockets Qt5::Network Qt5::Multimedia Boost::log_setup)
if (WIN32)
  target_link_libraries (test_nbm_iq_source setupapi)
endif ()
add_test (NAME test_nbm_iq_source COMMAND test_nbm_iq_source)
set_tests_properties (test_nbm_iq_source PROPERTIES TIMEOUT 200 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
# IC8TEM-Claude (22/12, voci 639-641): MAP65 e QMAP su questo PC: di chi e' la porta UDP, e avvio senza lasciargli i file aperti
add_executable (test_nbm_iq_programs test_nbm_iq_programs.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmIqPrograms.cpp)
target_include_directories (test_nbm_iq_programs PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_iq_programs Qt5::Network Qt5::Test)
if (WIN32)
  target_link_libraries (test_nbm_iq_programs iphlpapi ws2_32)
endif ()
add_test (NAME test_nbm_iq_programs COMMAND test_nbm_iq_programs)
set_tests_properties (test_nbm_iq_programs PROPERTIES TIMEOUT 120)

# IC8TEM-Claude (24/12, voci 769 e 770, DK5EW): fine del QSO in Q65, pulizia da sola e ritorno al CQ
add_executable (test_nbm_qso_done test_nbm_qso_done.cpp ${CMAKE_SOURCE_DIR}/Radio.cpp)
target_include_directories (test_nbm_qso_done PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_qso_done Qt5::Core Qt5::Test)
add_test (NAME test_nbm_qso_done COMMAND test_nbm_qso_done)
set_tests_properties (test_nbm_qso_done PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (22/12, voce 594): elenco degli avvisi del riquadro rosso e loro precedenza
add_executable (test_nbm_alerts test_nbm_alerts.cpp)
target_include_directories (test_nbm_alerts PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_alerts Qt5::Core Qt5::Test)
add_test (NAME test_nbm_alerts COMMAND test_nbm_alerts)
set_tests_properties (test_nbm_alerts PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (24/12, voce 740): regole delle viste sugli schermi piccoli
add_executable (test_nbm_small_more test_nbm_small_more.cpp)
target_include_directories (test_nbm_small_more PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_small_more Qt5::Test)
add_test (NAME test_nbm_small_more COMMAND test_nbm_small_more)
set_tests_properties (test_nbm_small_more PROPERTIES TIMEOUT 30)
# IC8TEM-Claude (28/12, voci 796-800, idee dello studio di Signal DX, K9CJS): token di Club Log contro un server finto, suggerimento per
# <...>, asterischi negli ignorati; coda di LoTW con un TQSL finto; copia completa fra due PC finti
add_executable (test_nbm_signaldx_ideas test_nbm_signaldx_ideas.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmLogUpload.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmLogBatchUpload.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmKeychain.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_signaldx_ideas PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_signaldx_ideas wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Qt5::Widgets Boost::log_setup)
add_test (NAME test_nbm_signaldx_ideas COMMAND test_nbm_signaldx_ideas)
set_tests_properties (test_nbm_signaldx_ideas PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 90)
# IC8TEM-Claude (1/1/2027, voce 939): eQSL nella coda di QRZ e Club Log, con un server finto su questo PC
add_executable (test_nbm_eqsl_queue test_nbm_eqsl_queue.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmLogUpload.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmLogBatchUpload.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmKeychain.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_eqsl_queue PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_eqsl_queue wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Qt5::Widgets Boost::log_setup)
add_test (NAME test_nbm_eqsl_queue COMMAND test_nbm_eqsl_queue)
# IC8TEM-Claude (1/1/2027, voce 942): password di eQSL nel portachiavi (finto; quello vero solo con voci di prova, poi tolte)
add_executable (test_nbm_eqsl_secret test_nbm_eqsl_secret.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmLogUpload.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmLogBatchUpload.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmKeychain.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_eqsl_secret PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_compile_definitions (test_nbm_eqsl_secret PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_eqsl_secret wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Qt5::Widgets Boost::log_setup)
add_test (NAME test_nbm_eqsl_secret COMMAND test_nbm_eqsl_secret)
set_tests_properties (test_nbm_eqsl_secret PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 120)
# IC8TEM-Claude (1/1/2027, voce 940): QSO corretto nel log mentre aspetta in coda o e' in viaggio
add_executable (test_nbm_not_sent test_nbm_not_sent.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmNotSentWindow.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmLogWindow.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmImport.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmAircraft.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmResources.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmLogUpload.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmLogBatchUpload.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmKeychain.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp)   # voce 941: elenco dei QSO non inviati
target_include_directories (test_nbm_not_sent PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_not_sent wsjt_qt wsjt_cxx wsjt_fort_common Qt5::Sql Qt5::Test Qt5::Network Qt5::Widgets Boost::log_setup)
if (WIN32)
  target_link_libraries (test_nbm_not_sent psapi)
endif ()
add_test (NAME test_nbm_not_sent COMMAND test_nbm_not_sent)
set_tests_properties (test_nbm_not_sent PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 120)
add_executable (test_nbm_qso_fix test_nbm_qso_fix.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmLogUpload.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmLogBatchUpload.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmKeychain.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmLotwAuto.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_qso_fix PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_qso_fix wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Qt5::Widgets Boost::log_setup)
add_test (NAME test_nbm_qso_fix COMMAND test_nbm_qso_fix)
set_tests_properties (test_nbm_qso_fix PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 120)
set_tests_properties (test_nbm_eqsl_queue PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 120)
add_executable (test_nbm_lotw_auto test_nbm_lotw_auto.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmLotwAuto.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmLogUpload.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmLogBatchUpload.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmKeychain.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_lotw_auto PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_lotw_auto wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Qt5::Widgets Boost::log_setup)
add_test (NAME test_nbm_lotw_auto COMMAND test_nbm_lotw_auto)
set_tests_properties (test_nbm_lotw_auto PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 90)
add_executable (test_nbm_full_copy test_nbm_full_copy.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmFullCopy.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmCollaudo.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_full_copy PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_full_copy wsjt_qt wsjt_cxx Qt5::Test Qt5::Widgets Qt5::Concurrent Boost::log_setup)
add_test (NAME test_nbm_full_copy COMMAND test_nbm_full_copy)
set_tests_properties (test_nbm_full_copy PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
include (NbmSdrNative.cmake)
# voce 813: la catena a due antenne, col ricevitore SoapySDR finto
add_dependencies (test_nbm_iq_source soapy8_finta)
target_compile_definitions (test_nbm_iq_source PRIVATE FAKE_SOAPY_DIR="${CMAKE_CURRENT_BINARY_DIR}/sdr_finte/soapy8")
include (NbmSdrHpsdr.cmake)

# IC8TEM-Claude (31/12, voce 896): conto delle righe del confronto notturno (serve node; senza, la prova non c'e')
find_program (NBM_NODE_EXECUTABLE node HINTS "C:/Program Files/nodejs")   # nel guscio di MSYS2 il PATH di Windows non c'e'
if (NBM_NODE_EXECUTABLE)
  add_test (NAME test_nbm_confronto_notturno COMMAND ${NBM_NODE_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/confronto-notturno/prova.js)
  set_tests_properties (test_nbm_confronto_notturno PROPERTIES TIMEOUT 60)
endif ()
# IC8TEM-Claude (31/12, voce 882): configurazioni di WSJT-X importate come profili completi
add_executable (test_nbm_wsjtx_profiles test_nbm_wsjtx_profiles.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_include_directories (test_nbm_wsjtx_profiles PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_wsjtx_profiles wsjt_qt wsjt_cxx wsjt_fort_common Boost::log_setup Qt5::Widgets Qt5::Test)
add_test (NAME test_nbm_wsjtx_profiles COMMAND test_nbm_wsjtx_profiles)
set_tests_properties (test_nbm_wsjtx_profiles PROPERTIES TIMEOUT 60 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (1/1/2027, voce 926): guardiano del PTT, con programmi della radio finti su 127.0.0.1 e un finto NBMODES ucciso in TX
if (WIN32)
  add_executable (test_nbm_ptt_guard test_nbm_ptt_guard.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmCrashReport.cpp)
  target_include_directories (test_nbm_ptt_guard PRIVATE ${CMAKE_SOURCE_DIR})
  target_compile_definitions (test_nbm_ptt_guard PRIVATE NBM_PTT_GUARD_EXE="$<TARGET_FILE:nbm-ptt-guard>" NBM_RIGCTLD_EXE="${RIGCTLD_EXE}")
  target_link_libraries (test_nbm_ptt_guard wsjt_qt wsjt_cxx wsjt_fort_common Qt5::Test Qt5::WebSockets)
  add_dependencies (test_nbm_ptt_guard nbm-ptt-guard)
  add_test (NAME test_nbm_ptt_guard COMMAND test_nbm_ptt_guard)
  set_tests_properties (test_nbm_ptt_guard PROPERTIES TIMEOUT 240)
endif ()

# IC8TEM-Claude (31/12, voce 865): fine della finestra comune della Luna (Q65 EME)
add_executable (test_nbm_moon_end test_nbm_moon_end.cpp)
target_include_directories (test_nbm_moon_end PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_moon_end Qt5::Core Qt5::Test)
add_test (NAME test_nbm_moon_end COMMAND test_nbm_moon_end)
set_tests_properties (test_nbm_moon_end PROPERTIES TIMEOUT 30)

# IC8TEM-Claude (31/12, voce 709): le intestazioni con testi da tradurre sono tutte in CMake/Sources.cmake
add_test (NAME nbm_translation_headers
  COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/check_translation_headers.cmake)
set_tests_properties (nbm_translation_headers PROPERTIES TIMEOUT 60)
