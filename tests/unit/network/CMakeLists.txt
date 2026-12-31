add_executable (test_linrad_packet test_linrad_packet.cpp)
target_link_libraries (test_linrad_packet Qt5::Test Qt5::Network)
add_test (NAME test_linrad_packet COMMAND test_linrad_packet)

# IC8TEM-Claude (22/12, voce 565): pacchetti persi nella ricezione dalla rete di MAP65 e QMAP
add_executable (test_linrad_sequence test_linrad_sequence.cpp)
target_link_libraries (test_linrad_sequence Qt5::Test)
add_test (NAME test_linrad_sequence COMMAND test_linrad_sequence)

# IC8TEM-Claude (22/12, voce 565): opzioni di avvio --nbmodes-iq e --test-mode di MAP65 e QMAP
add_executable (test_nbm_iq_launch test_nbm_iq_launch.cpp)
target_link_libraries (test_nbm_iq_launch Qt5::Test)
add_test (NAME test_nbm_iq_launch COMMAND test_nbm_iq_launch)

# IC8TEM-Claude (23/12, voce 729): scaricamento finito solo a file salvato
add_executable (test_file_download test_file_download.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_link_libraries (test_file_download wsjt_qt Boost::log_setup Qt5::Test Qt5::Network)
add_test (NAME test_file_download COMMAND test_file_download)

add_executable (test_lotw_users
  test_lotw_users.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
)
target_link_libraries (test_lotw_users wsjt_qt Boost::log_setup Qt5::Test Qt5::Network)
add_test (NAME test_lotw_users COMMAND test_lotw_users)

add_executable (test_pskreporter_ipfix
  test_pskreporter_ipfix.cpp
  ${CMAKE_SOURCE_DIR}/Network/PSKReporterIPFIX.cpp
  )
target_link_libraries (test_pskreporter_ipfix Qt5::Test)
add_test (NAME test_pskreporter_ipfix COMMAND test_pskreporter_ipfix)

add_executable (test_pskreporter_transport
  test_pskreporter_transport.cpp
  ${CMAKE_SOURCE_DIR}/Network/PSKReporter.cpp
  ${CMAKE_SOURCE_DIR}/Network/PSKReporterIPFIX.cpp
  )
target_link_libraries (test_pskreporter_transport wsjt_cxx Qt5::Test Qt5::Network)
add_test (NAME test_pskreporter_transport COMMAND test_pskreporter_transport)

add_executable (test_map65_pskreporter_settings
  test_map65_pskreporter_settings.cpp
  ${CMAKE_SOURCE_DIR}/map65/pskreporter_settings.cpp
  )
target_link_libraries (test_map65_pskreporter_settings Qt5::Test)
add_test (NAME test_map65_pskreporter_settings COMMAND test_map65_pskreporter_settings)

add_executable (test_map65_pskreporter_decode
  test_map65_pskreporter_decode.cpp
  ${CMAKE_SOURCE_DIR}/map65/pskreporter_decode.cpp
  ${CMAKE_SOURCE_DIR}/Network/DecodedTime.cpp
  ${CMAKE_SOURCE_DIR}/validators/LiveCQCallsign.cpp
)
target_link_libraries (test_map65_pskreporter_decode Qt5::Test)
add_test (NAME test_map65_pskreporter_decode COMMAND test_map65_pskreporter_decode)

add_executable (test_map65_livecq_decode
  test_map65_livecq_decode.cpp
  ${CMAKE_SOURCE_DIR}/map65/livecq_decode.cpp
  ${CMAKE_SOURCE_DIR}/Network/DecodedTime.cpp
  ${CMAKE_SOURCE_DIR}/validators/LiveCQCallsign.cpp
)
target_link_libraries (test_map65_livecq_decode Qt5::Test)
add_test (NAME test_map65_livecq_decode COMMAND test_map65_livecq_decode)

add_executable (test_wsprnet_upload
  test_wsprnet_upload.cpp
  ${CMAKE_SOURCE_DIR}/Network/wsprnet.cpp
  )
target_link_libraries (test_wsprnet_upload Qt5::Test Qt5::Network)
add_test (NAME test_wsprnet_upload COMMAND test_wsprnet_upload)

add_executable (test_livecq_upload
  test_livecq_upload.cpp
  ${CMAKE_SOURCE_DIR}/Network/LiveCQUpload.cpp
  )
target_link_libraries (test_livecq_upload Qt5::Test Qt5::Network)
add_test (NAME test_livecq_upload COMMAND test_livecq_upload)

# voce 811: decodifiche a LiveCQ di N6NU, con un server finto su questo PC
add_executable (test_nbm_livecq
  test_nbm_livecq.cpp
  ${CMAKE_SOURCE_DIR}/Network/NbmLiveCq.cpp
  ${CMAKE_SOURCE_DIR}/Network/LiveCQUpload.cpp
  )
target_link_libraries (test_nbm_livecq wsjt_qt wsjt_fort_common Qt5::Test Qt5::Network)
add_test (NAME test_nbm_livecq COMMAND test_nbm_livecq)

# voce 824: lettura da LiveCQ e la sua finestra, con un server finto su questo PC
add_executable (test_nbm_livecq_read
  test_nbm_livecq_read.cpp
  ${CMAKE_SOURCE_DIR}/Network/NbmLiveCqRead.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmLiveCqWindow.cpp
  )
target_include_directories (test_nbm_livecq_read PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_compile_definitions (test_nbm_livecq_read PRIVATE NBM_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_link_libraries (test_nbm_livecq_read wsjt_qt wsjt_fort_common Qt5::Test Qt5::Network Qt5::Widgets)
add_test (NAME test_nbm_livecq_read COMMAND test_nbm_livecq_read)
set_tests_properties (test_nbm_livecq_read PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 180)   # da sola 6 s, col PC carico oltre 60

add_executable (test_eqsl_upload test_eqsl_upload.cpp)
target_link_libraries (test_eqsl_upload wsjt_qt Qt5::Test Qt5::Network)
add_test (NAME test_eqsl_upload COMMAND test_eqsl_upload)

add_executable (test_message_client_adif test_message_client_adif.cpp ${CMAKE_SOURCE_DIR}/Logger.cpp)
target_link_libraries (test_message_client_adif wsjt_qt Boost::log_setup Qt5::Test Qt5::Network)
add_test (NAME test_message_client_adif COMMAND test_message_client_adif)

add_executable (test_message_client_replay
  test_message_client_replay.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
  )
target_link_libraries (test_message_client_replay wsjt_qt Boost::log_setup Qt5::Test Qt5::Network)
add_test (NAME test_message_client_replay COMMAND test_message_client_replay)

add_executable (test_message_client_inhibit_status
  test_message_client_inhibit_status.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
  )
target_link_libraries (test_message_client_inhibit_status wsjt_qt Boost::log_setup Qt5::Test Qt5::Network)
add_test (NAME test_message_client_inhibit_status COMMAND test_message_client_inhibit_status)

add_executable (test_message_server
  test_message_server.cpp
  )
target_link_libraries (test_message_server wsjtx_udp-static Qt5::Test Qt5::Network)
add_test (NAME test_message_server COMMAND test_message_server)

add_executable (test_cloudlog_connection_check
  test_cloudlog_connection_check.cpp
  test_cloudlog_revision_stub.cpp
  ${CMAKE_SOURCE_DIR}/Network/Cloudlog.cpp
  )
add_dependencies (test_cloudlog_connection_check revisiontag)
target_include_directories (test_cloudlog_connection_check PRIVATE ${CMAKE_BINARY_DIR})
target_link_libraries (test_cloudlog_connection_check Boost::log Qt5::Test Qt5::Network Qt5::Widgets)
add_test (NAME test_cloudlog_connection_check COMMAND test_cloudlog_connection_check)

add_executable (test_sample_downloader
  test_sample_downloader.cpp
  ${CMAKE_SOURCE_DIR}/SampleDownloader/RemoteFile.cpp
  ${CMAKE_SOURCE_DIR}/Logger.cpp
  )
target_include_directories (test_sample_downloader PRIVATE ${CMAKE_BINARY_DIR})
# IC8TEM-Claude (18/12, build x64 di GitHub della 1.11.0 fallita qui): dalla voce 492 RemoteFile.cpp scrive nel registro
# (Logger.hpp, Boost.Log) e usa widgets/NbmTestNoNet.hpp: servono Logger.cpp e Boost::log_setup come le altre prove
target_link_libraries (test_sample_downloader Boost::log_setup Qt5::Test Qt5::Network)
add_test (NAME test_sample_downloader COMMAND test_sample_downloader)

if (WSJT_ENABLE_TSAN)
  set (wsjt_tsan_network_test_environment
    "QT_QPA_PLATFORM=offscreen"
    "TSAN_OPTIONS=${wsjt_tsan_network_options}")
  set_tests_properties (
    test_pskreporter_transport
    test_message_client_replay
    test_message_server
    test_cloudlog_connection_check
    PROPERTIES ENVIRONMENT "${wsjt_tsan_network_test_environment}")
endif ()

# IC8TEM-Claude (10/12, voce 203, idea da wavelog/WaveLogGate): coda dei QSO per Wavelog/Cloudlog
add_executable (test_nbm_wavelog_queue
  test_nbm_wavelog_queue.cpp
  test_cloudlog_revision_stub.cpp
  ${CMAKE_SOURCE_DIR}/Network/Cloudlog.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmWavelogQueue.cpp
  ${CMAKE_SOURCE_DIR}/widgets/NbmWavelogQueue.hpp
  )
add_dependencies (test_nbm_wavelog_queue revisiontag)
target_include_directories (test_nbm_wavelog_queue PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets ${CMAKE_BINARY_DIR})
target_link_libraries (test_nbm_wavelog_queue Boost::log Qt5::Test Qt5::Network Qt5::Widgets)
add_test (NAME test_nbm_wavelog_queue COMMAND test_nbm_wavelog_queue)
set_tests_properties (test_nbm_wavelog_queue PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (23/12, voce 698): la domanda sui certificati non ferma il programma
add_executable (test_nbm_ssl_question
  test_nbm_ssl_question.cpp
  ${CMAKE_SOURCE_DIR}/Network/NetworkAccessManager.cpp
  ${CMAKE_SOURCE_DIR}/Network/NetworkAccessManager.hpp
  ${CMAKE_SOURCE_DIR}/widgets/MessageBox.cpp
  )
target_include_directories (test_nbm_ssl_question PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/widgets)
target_link_libraries (test_nbm_ssl_question Qt5::Test Qt5::Network Qt5::Widgets)
add_test (NAME test_nbm_ssl_question COMMAND test_nbm_ssl_question)
set_tests_properties (test_nbm_ssl_question PROPERTIES TIMEOUT 30 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# IC8TEM-Claude (29/12, voce 813, IC8TEM: «devi mantenere la compatibilità con linrad»): pacchetti Linrad a uno e a due canali
add_executable (test_nbm_linrad_polarization test_nbm_linrad_polarization.cpp)
target_include_directories (test_nbm_linrad_polarization PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_nbm_linrad_polarization Qt5::Test Qt5::Network)
add_test (NAME test_nbm_linrad_polarization COMMAND test_nbm_linrad_polarization)
