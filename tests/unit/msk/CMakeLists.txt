add_executable (test_msk_spectrum_edges test_msk_spectrum_edges.f90)
wsjt_link_common_fortran (test_msk_spectrum_edges)
add_test (NAME test_msk_spectrum_edges COMMAND test_msk_spectrum_edges)
# IC8TEM-Claude (23/12, voce 730): quattro fili chiesti e uno solo dato
if (TARGET wsjt_fort_omp)
  set (msk_omp_test test_msk_spectrum_edges)
  if (TARGET wsjt_fort)
    set (msk_omp_test test_msk_spectrum_edges_omp)
    add_executable (${msk_omp_test} test_msk_spectrum_edges.f90)
    target_link_libraries (${msk_omp_test} PRIVATE wsjt_fort_omp)
    add_test (NAME ${msk_omp_test} COMMAND ${msk_omp_test})
  endif ()
  set_tests_properties (${msk_omp_test} PROPERTIES
    ENVIRONMENT "OMP_DYNAMIC=FALSE;OMP_NUM_THREADS=4;OMP_THREAD_LIMIT=1")
endif ()

add_executable (test_hspec_committed_boundary test_hspec_committed_boundary.f90)
set_source_files_properties (test_hspec_committed_boundary.f90 PROPERTIES
  COMPILE_FLAGS "-Wno-unused-dummy-argument")
wsjt_link_common_fortran (test_hspec_committed_boundary)
add_test (NAME test_hspec_committed_boundary COMMAND test_hspec_committed_boundary)
set_tests_properties (test_hspec_committed_boundary PROPERTIES
  TIMEOUT 30 LABELS "receive-handoff")
if (WSJT_ENABLE_TSAN)
  set_tests_properties (test_hspec_committed_boundary PROPERTIES
    ENVIRONMENT "TSAN_OPTIONS=halt_on_error=1:exitcode=66")
endif ()

add_executable (test_msk144_stream_window test_msk144_stream_window.f90)
set_source_files_properties (test_msk144_stream_window.f90 PROPERTIES
  COMPILE_FLAGS "-Wno-unused-dummy-argument")
wsjt_link_common_fortran (test_msk144_stream_window)
add_test (NAME test_msk144_stream_window COMMAND test_msk144_stream_window)
set_tests_properties (test_msk144_stream_window PROPERTIES TIMEOUT 30 LABELS "streaming")
if (WSJT_ENABLE_TSAN)
  set_tests_properties (test_msk144_stream_window PROPERTIES
    ENVIRONMENT "TSAN_OPTIONS=${wsjt_tsan_fortran_options}")
endif ()

add_executable (test_msk144_single_tone test_msk144_single_tone.f90)
wsjt_link_common_fortran (test_msk144_single_tone)
add_test (NAME test_msk144_single_tone COMMAND test_msk144_single_tone)

add_executable (test_msk144_training_file test_msk144_training_file.f90)
wsjt_link_common_fortran (test_msk144_training_file)
file (MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/msk144_training")
add_test (NAME test_msk144_training_file
  COMMAND test_msk144_training_file "${CMAKE_CURRENT_BINARY_DIR}/msk144_training")
set_tests_properties (test_msk144_training_file PROPERTIES TIMEOUT 30 LABELS "streaming")
if (WSJT_ENABLE_TSAN)
  set_tests_properties (test_msk144_training_file PROPERTIES
    ENVIRONMENT "TSAN_OPTIONS=${wsjt_tsan_fortran_options}")
endif ()

# NBMODES voce 9e: interruttore «somma delle trame dentro il ping»
add_executable (test_msk144_frame_sum test_msk144_frame_sum.f90)
wsjt_link_common_fortran (test_msk144_frame_sum)
add_test (NAME test_msk144_frame_sum COMMAND test_msk144_frame_sum)
set_tests_properties (test_msk144_frame_sum PROPERTIES TIMEOUT 60)

# IC8TEM-Claude (29/12, voce 828): fase mobile di MSK144, righe di oggi identiche e messaggi in piu'
add_executable (test_msk144_mobile_phase test_msk144_mobile_phase.f90)
set_source_files_properties (test_msk144_mobile_phase.f90 PROPERTIES
  COMPILE_FLAGS "-Wno-unused-dummy-argument")
wsjt_link_common_fortran (test_msk144_mobile_phase)
add_test (NAME test_msk144_mobile_phase COMMAND test_msk144_mobile_phase)
set_tests_properties (test_msk144_mobile_phase PROPERTIES TIMEOUT 600 LABELS "msk144")

# IC8TEM-Claude (30/12, voce 900): MSK144, aiuto coi due nominativi noti: righe di oggi identiche e messaggi in piu'
add_executable (test_msk144_ap test_msk144_ap.f90)
set_source_files_properties (test_msk144_ap.f90 PROPERTIES
  COMPILE_FLAGS "-Wno-unused-dummy-argument")
wsjt_link_common_fortran (test_msk144_ap)
add_test (NAME test_msk144_ap COMMAND test_msk144_ap)
set_tests_properties (test_msk144_ap PROPERTIES TIMEOUT 600 LABELS "msk144")

# IC8TEM-Claude (30/12, voce 902): MSK144, segnale sotto quello forte: righe di oggi identiche e messaggi in piu'
add_executable (test_msk144_under test_msk144_under.f90)
set_source_files_properties (test_msk144_under.f90 PROPERTIES
  COMPILE_FLAGS "-Wno-unused-dummy-argument")
wsjt_link_common_fortran (test_msk144_under)
add_test (NAME test_msk144_under COMMAND test_msk144_under)
set_tests_properties (test_msk144_under PROPERTIES TIMEOUT 600 LABELS "msk144")

# IC8TEM-Claude (9/12, voce 96): mskrtd chiamato insieme da hspec (tempo reale) e dal clic del display MS
add_executable (test_mskrtd_threads test_mskrtd_threads.cpp)
target_link_libraries (test_mskrtd_threads PRIVATE Qt5::Test)
wsjt_link_common_fortran (test_mskrtd_threads)
if (EXISTS "${CMAKE_SOURCE_DIR}/samples/MSK144/181211_120500.wav")
  target_compile_definitions (test_mskrtd_threads PRIVATE MSK144_SAMPLES="${CMAKE_SOURCE_DIR}/samples/MSK144")
endif ()
add_test (NAME test_mskrtd_threads COMMAND test_mskrtd_threads)
set_tests_properties (test_mskrtd_threads PROPERTIES TIMEOUT 900 LABELS "msk144"
  ENVIRONMENT "QTEST_FUNCTION_TIMEOUT=840000")
