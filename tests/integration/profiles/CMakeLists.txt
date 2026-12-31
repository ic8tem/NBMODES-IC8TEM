# IC8TEM-Claude (22/12, voce 650, chiesta da Luca IZ5MMT, Maurizio IU1MJS e Carmelo IT9RWB): i profili completi (radio, audio e
# tutte le impostazioni) su NBMODES vero, con le schede audio finte di ../audio_card e due radio finte, che stanno dentro la prova
# e rispondono come rigctld. Offscreen, niente radio vera, niente TX e nessuna scheda vera aperta
find_package (Qt5Test 5 REQUIRED)
find_package (Qt5Network 5 REQUIRED)
find_package (Qt5Gui 5 REQUIRED)   # voce 850: QColor salvato nel .ini
set (CMAKE_AUTOMOC ON)

add_executable (test_nbm_profiles test_nbm_profiles.cpp)
target_link_libraries (test_nbm_profiles Qt5::Test Qt5::Network Qt5::Gui)
add_dependencies (test_nbm_profiles nbm_fake_audio wsjtx)

foreach (_nbm_case IN ITEMS switchRadioAndAudio refusedWhileEnableTx decodesStay oldRowsDoNotCall frequencyStaysOnTheSameRadio
    frequencyWithoutCat oldConfigurationsFound startWithConfig qsoToLogIsKept everyView everyLineOnOnce everyLineClassicTheme everyLineProfiles newRenameDelete ic9700AndFtdx10 plusLeadsToTheRadioProfile
    lightTurnsIntoRadioProfile settingsTellAboutTheRadio settingsTellOnlyOnce tenSwitches
    blockedRadioRestarts stuckCloseRestarts startReturnsToLastFrequency)
  add_test (NAME test_nbm_profiles_${_nbm_case} COMMAND test_nbm_profiles ${_nbm_case})
  set_tests_properties (test_nbm_profiles_${_nbm_case} PROPERTIES
    # il limite di QtTest sta sopra quello di ctest: e' ctest a chiudere anche NBMODES, se no resterebbe aperto
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QTEST_FUNCTION_TIMEOUT=660000;NBM_AUDIO_PROGRAM=$<TARGET_FILE:wsjtx>;NBM_AUDIO_PLUGIN=$<TARGET_FILE:nbm_fake_audio>;NBM_AUDIO_APP=${NBM_APP_NAME}"
    LABELS "gui;audio;profiles;integration"
    PROCESSORS 1
    TIMEOUT 600)
endforeach ()
