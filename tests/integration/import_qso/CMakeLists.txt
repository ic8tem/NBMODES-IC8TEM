# IC8TEM-Claude (30/12, voce 846): importazione QSO da Log4OM 2 e da CQRLOG 4 dalla finestra di NBMODES vero, con database di prova
# che hanno le colonne dei programmi veri. Offscreen, scheda audio finta di ../audio_card, niente radio e niente TX
find_package (Qt5Gui 5 REQUIRED)
find_package (Qt5Sql 5 REQUIRED)
find_package (Qt5Test 5 REQUIRED)
set (CMAKE_AUTOMOC ON)

add_library (nbm_import_driver MODULE nbm_import_driver.cpp)
target_link_libraries (nbm_import_driver Qt5::Widgets)

add_executable (test_nbm_import_window test_nbm_import_window.cpp)
target_link_libraries (test_nbm_import_window Qt5::Sql Qt5::Test)
add_dependencies (test_nbm_import_window nbm_import_driver nbm_fake_audio wsjtx)

add_test (NAME test_nbm_import_window COMMAND test_nbm_import_window)
set_tests_properties (test_nbm_import_window PROPERTIES
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_AUDIO_PROGRAM=$<TARGET_FILE:wsjtx>;NBM_AUDIO_PLUGIN=$<TARGET_FILE:nbm_fake_audio>;NBM_IMPORT_DRIVER=$<TARGET_FILE:nbm_import_driver>;NBM_AUDIO_APP=${NBM_APP_NAME}"
  LABELS "gui;integration"
  PROCESSORS 1
  TIMEOUT 280)
