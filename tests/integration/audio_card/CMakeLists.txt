# IC8TEM-Claude (22/12, voci 571, 593, 606-610 e 630): NBMODES vero con schede audio finte (un plugin audio di Qt trovato con
# QT_PLUGIN_PATH): la scheda da' un errore, sparisce e torna con un altro numero, oppure manca quando il programma si apre, oppure
# cambia numero mentre tutto funziona; anche con l'audio dalla rete e con un ricevitore SDR acceso insieme. Offscreen, niente
# radio, niente TX e nessuna scheda vera aperta
find_package (Qt5Network 5 REQUIRED)
find_package (Qt5Test 5 REQUIRED)
set (CMAKE_AUTOMOC ON)

add_library (nbm_fake_audio MODULE nbm_fake_audio.cpp)
target_link_libraries (nbm_fake_audio Qt5::Multimedia Qt5::Widgets)

add_executable (test_nbm_audio_card test_nbm_audio_card.cpp)
target_link_libraries (test_nbm_audio_card Qt5::Network Qt5::Test)
add_dependencies (test_nbm_audio_card nbm_fake_audio wsjtx)

foreach (_nbm_case IN ITEMS cardLostAndBack cardMissingAtStartup cardNumbersChange settingsCancelled tciOneDirection
         cardStuckThenGone icomLanAudio sdrGoesOn dualListening fromSdrToCard)
  add_test (NAME test_nbm_audio_card_${_nbm_case} COMMAND test_nbm_audio_card ${_nbm_case})
  set_tests_properties (test_nbm_audio_card_${_nbm_case} PROPERTIES
    # il limite di QtTest sta sopra quello di ctest: e' ctest a chiudere anche NBMODES, se no resterebbe aperto
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QTEST_FUNCTION_TIMEOUT=660000;NBM_AUDIO_PROGRAM=$<TARGET_FILE:wsjtx>;NBM_AUDIO_PLUGIN=$<TARGET_FILE:nbm_fake_audio>;NBM_AUDIO_APP=${NBM_APP_NAME}"
    LABELS "gui;audio;integration"
    PROCESSORS 1
    TIMEOUT 600)
endforeach ()
