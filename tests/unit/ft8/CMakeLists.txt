add_executable (test_ft8_mtd_decode_scheduler
  test_ft8_mtd_decode_scheduler.cpp
  ${CMAKE_SOURCE_DIR}/Ft8MtdDecodeScheduler.cpp
)
target_include_directories (test_ft8_mtd_decode_scheduler PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries (test_ft8_mtd_decode_scheduler Qt5::Test)
add_test (NAME test_ft8_mtd_decode_scheduler COMMAND test_ft8_mtd_decode_scheduler)

add_executable (test_ft8_mtd_decode_coordinator
  test_ft8_mtd_decode_coordinator.cpp
  ${CMAKE_SOURCE_DIR}/Ft8MtdDecodeCoordinator.cpp
  ${CMAKE_SOURCE_DIR}/Ft8MtdDecodeScheduler.cpp
  ${CMAKE_SOURCE_DIR}/DecoderIpc.cpp
)
target_include_directories (test_ft8_mtd_decode_coordinator PRIVATE
  ${CMAKE_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/lib
)
target_link_libraries (test_ft8_mtd_decode_coordinator wsjt_cxx Qt5::Test)
add_test (NAME test_ft8_mtd_decode_coordinator COMMAND test_ft8_mtd_decode_coordinator)

add_executable (test_ft8_decode_ranges
  test_ft8_decode_ranges.f90)
target_include_directories (test_ft8_decode_ranges PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_ft8_decode_ranges)

add_test (NAME test_ft8_decode_ranges COMMAND test_ft8_decode_ranges)

add_executable (test_ft8_mtd_residual
  test_ft8_mtd_residual.f90)
target_include_directories (test_ft8_mtd_residual PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_ft8_mtd_residual)

add_test (NAME test_ft8_mtd_residual COMMAND test_ft8_mtd_residual)

# IC8TEM-Claude (23/12, voce 690): il residuo comune non dipende dall'ordine di arrivo dei thread
add_executable (test_ft8_mtd_order
  test_ft8_mtd_order.f90)
target_include_directories (test_ft8_mtd_order PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_ft8_mtd_order)

add_test (NAME test_ft8_mtd_order COMMAND test_ft8_mtd_order)

add_executable (test_ft8_symbol_spectrum
  test_ft8_symbol_spectrum.f90)
wsjt_link_common_fortran (test_ft8_symbol_spectrum)
add_test (NAME test_ft8_symbol_spectrum COMMAND test_ft8_symbol_spectrum)

add_executable (test_ft8_fft32
  test_ft8_fft32.f90)
wsjt_link_common_fortran (test_ft8_fft32)
add_test (NAME test_ft8_fft32 COMMAND test_ft8_fft32)

add_executable (test_ft8_subtract_lowpass
  test_ft8_subtract_lowpass.f90)
wsjt_link_common_fortran (test_ft8_subtract_lowpass)
add_test (NAME test_ft8_subtract_lowpass COMMAND test_ft8_subtract_lowpass)
set_tests_properties (test_ft8_subtract_lowpass PROPERTIES TIMEOUT 120)

add_executable (test_ft8var_subtract_lowpass
  test_ft8var_subtract_lowpass.f90)
target_include_directories (test_ft8var_subtract_lowpass PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_ft8var_subtract_lowpass)
add_test (NAME test_ft8var_subtract_lowpass COMMAND test_ft8var_subtract_lowpass)
set_tests_properties (test_ft8var_subtract_lowpass PROPERTIES TIMEOUT 120)

# IC8TEM-Claude (22/12, voce 577): casella «AP storico»
add_executable (test_ft8var_heard_history test_ft8var_heard_history.f90)
target_include_directories (test_ft8var_heard_history PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_ft8var_heard_history)
add_test (NAME test_ft8var_heard_history COMMAND test_ft8var_heard_history)

add_executable (test_osd174_91_fast
  test_osd174_91_fast.f90)
wsjt_link_common_fortran (test_osd174_91_fast)
foreach (k 91 85 77)
  add_test (NAME test_osd174_91_fast_k${k} COMMAND test_osd174_91_fast 3000 ${k})
  set_tests_properties (test_osd174_91_fast_k${k} PROPERTIES TIMEOUT 120)
endforeach ()
add_test (NAME test_osd174_91_fast_ties COMMAND test_osd174_91_fast 10000 91 ties)
set_tests_properties (test_osd174_91_fast_ties PROPERTIES TIMEOUT 120)

add_executable (test_osd174_91var_pairs
  test_osd174_91var_pairs.f90)
wsjt_link_common_fortran (test_osd174_91var_pairs)
# About 10 times slower under ASan, so sanitizer builds run 500 cases, which
# still include ten each of ndeep 1, 2, 4 and 5. The ties run fits as it is.
set (osd_pairs_cases 3000)
if (WSJT_ENABLE_TSAN OR WSJT_ENABLE_ASAN_UBSAN)
  set (osd_pairs_cases 500)
endif ()
add_test (NAME test_osd174_91var_pairs
  COMMAND test_osd174_91var_pairs ${osd_pairs_cases})
add_test (NAME test_osd174_91var_pairs_ties COMMAND test_osd174_91var_pairs 1500 ties)
set_tests_properties (test_osd174_91var_pairs test_osd174_91var_pairs_ties PROPERTIES TIMEOUT 120)

# IC8TEM-Claude (24/12, voce 744): BP della (174,91) con i cicli veloci di lib/nbm_bp174.f90
add_executable (test_nbm_bp174
  test_nbm_bp174.f90)
wsjt_link_common_fortran (test_nbm_bp174)
add_test (NAME test_nbm_bp174 COMMAND test_nbm_bp174)
set_tests_properties (test_nbm_bp174 PROPERTIES TIMEOUT 120)

if (TARGET wsjt_fort_omp)
  add_executable (test_ft8_sync_fft_concurrent
    test_ft8_sync_fft_concurrent.f90)
  target_include_directories (test_ft8_sync_fft_concurrent PRIVATE
    ${WSJT_FORTRAN_OPENMP_MODULE_DIR})
  target_link_libraries (test_ft8_sync_fft_concurrent PRIVATE
    wsjt_fort_omp wsjt_fortran_openmp)

  add_test (NAME test_ft8_sync_fft_concurrent
    COMMAND test_ft8_sync_fft_concurrent)
  set_tests_properties (test_ft8_sync_fft_concurrent PROPERTIES
    ENVIRONMENT "OMP_DYNAMIC=FALSE;OMP_NUM_THREADS=4;OMP_THREAD_LIMIT=4"
    PROCESSORS 4
    TIMEOUT 30)

  add_executable (test_ft8var_subtract_concurrent
    test_ft8var_subtract_concurrent.f90)
  target_include_directories (test_ft8var_subtract_concurrent PRIVATE
    ${WSJT_FORTRAN_OPENMP_MODULE_DIR})
  target_link_libraries (test_ft8var_subtract_concurrent PRIVATE
    wsjt_fort_omp wsjt_fortran_openmp)
  add_test (NAME test_ft8var_subtract_concurrent
    COMMAND test_ft8var_subtract_concurrent)
  set_tests_properties (test_ft8var_subtract_concurrent PROPERTIES
    ENVIRONMENT "OMP_DYNAMIC=FALSE;OMP_NUM_THREADS=4;OMP_THREAD_LIMIT=4"
    PROCESSORS 4
    TIMEOUT 60)

  add_executable (test_ft8_mtd_transaction_concurrent
    test_ft8_mtd_transaction_concurrent.f90)
  target_include_directories (test_ft8_mtd_transaction_concurrent PRIVATE
    ${WSJT_FORTRAN_OPENMP_MODULE_DIR})
  target_link_libraries (test_ft8_mtd_transaction_concurrent PRIVATE
    wsjt_fort_omp wsjt_fortran_openmp)

  add_test (NAME test_ft8_mtd_transaction_concurrent
    COMMAND test_ft8_mtd_transaction_concurrent)
  set_tests_properties (test_ft8_mtd_transaction_concurrent PROPERTIES
    ENVIRONMENT "OMP_DYNAMIC=FALSE;OMP_NUM_THREADS=4;OMP_THREAD_LIMIT=4"
    PROCESSORS 4
    TIMEOUT 30)

  add_executable (test_ft8_mtd_decode_state_concurrent
    test_ft8_mtd_decode_state_concurrent.f90)
  target_include_directories (test_ft8_mtd_decode_state_concurrent PRIVATE
    ${WSJT_FORTRAN_OPENMP_MODULE_DIR})
  target_link_libraries (test_ft8_mtd_decode_state_concurrent PRIVATE
    wsjt_fort_omp wsjt_fortran_openmp)

  add_test (NAME test_ft8_mtd_decode_state_concurrent
    COMMAND test_ft8_mtd_decode_state_concurrent)
  set_tests_properties (test_ft8_mtd_decode_state_concurrent PROPERTIES
    ENVIRONMENT "OMP_DYNAMIC=FALSE;OMP_NUM_THREADS=2;OMP_THREAD_LIMIT=2"
    PROCESSORS 2
    TIMEOUT 30)
  add_test (NAME test_ft8_mtd_result_warning
    COMMAND ${CMAKE_COMMAND}
      "-DTEST_EXECUTABLE=$<TARGET_FILE:test_ft8_mtd_decode_state_concurrent>"
      -P ${CMAKE_CURRENT_SOURCE_DIR}/check_ft8_result_warning.cmake)
  set_tests_properties (test_ft8_mtd_result_warning PROPERTIES
    ENVIRONMENT "OMP_DYNAMIC=FALSE;OMP_NUM_THREADS=2;OMP_THREAD_LIMIT=2"
    PROCESSORS 1
    TIMEOUT 30)
  if (WSJT_ENABLE_TSAN)
    set_property (TEST test_ft8_mtd_decode_state_concurrent test_ft8_mtd_result_warning APPEND PROPERTY
      ENVIRONMENT "TSAN_OPTIONS=${wsjt_tsan_fortran_options}")
  endif ()
endif ()

add_executable (test_ft8_a7_suffix_calls test_ft8_a7_suffix_calls.f90)
target_include_directories (test_ft8_a7_suffix_calls PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_ft8_a7_suffix_calls)
add_test (NAME test_ft8_a7_suffix_calls COMMAND test_ft8_a7_suffix_calls)

add_executable (test_ft8_callsign_database
  test_ft8_callsign_database.f90
  ${CMAKE_SOURCE_DIR}/lib/ft8var/jt65_mod9.f90
  ${CMAKE_SOURCE_DIR}/lib/ft8var/searchcallsvar.f90)
set (callsign_database_module_dir "${CMAKE_CURRENT_BINARY_DIR}/callsign-database-modules")
file (MAKE_DIRECTORY "${callsign_database_module_dir}")
set_target_properties (test_ft8_callsign_database PROPERTIES
  Fortran_MODULE_DIRECTORY "${callsign_database_module_dir}")
target_include_directories (test_ft8_callsign_database BEFORE PRIVATE "${callsign_database_module_dir}")
target_compile_options (test_ft8_callsign_database PRIVATE
  $<$<COMPILE_LANG_AND_ID:Fortran,GNU>:-fcheck=bounds>)
add_test (NAME test_ft8_callsign_database
  COMMAND test_ft8_callsign_database "${CMAKE_SOURCE_DIR}/ALLCALL7.TXT")
set_tests_properties (test_ft8_callsign_database PROPERTIES TIMEOUT 30)

# NBMODES-IC8TEM (voce 370, 12/12): noise blanker NB2 comune a FT8, FT4 e Q65 (lib/nbm_blank.f90)
add_executable (test_nbm_blank
  test_nbm_blank.f90)
target_include_directories (test_nbm_blank PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_nbm_blank)
target_compile_options (test_nbm_blank PRIVATE
  $<$<COMPILE_LANG_AND_ID:Fortran,GNU>:-fcheck=bounds>)
add_test (NAME test_nbm_blank COMMAND test_nbm_blank)
set_tests_properties (test_nbm_blank PROPERTIES TIMEOUT 60)

# NBMODES-IC8TEM (voce 460, 17/12): plausibilita' delle righe di b8 in aggiunta (lib/nbm_plaus.f90) col cty.dat del sorgente
add_executable (test_nbm_plaus
  test_nbm_plaus.f90)
target_include_directories (test_nbm_plaus PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_nbm_plaus)
target_compile_options (test_nbm_plaus PRIVATE
  $<$<COMPILE_LANG_AND_ID:Fortran,GNU>:-fcheck=bounds>)
add_test (NAME test_nbm_plaus COMMAND test_nbm_plaus ${CMAKE_SOURCE_DIR})
set_tests_properties (test_nbm_plaus PROPERTIES TIMEOUT 60)

# NBMODES-IC8TEM (voci 888, 909, 911, 30/12): passaggio a fase seguita in coda alla beta8 tardiva
add_executable (test_nbm_ft8_phase
  test_nbm_ft8_phase.f90)
target_include_directories (test_nbm_ft8_phase PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_nbm_ft8_phase)
target_compile_options (test_nbm_ft8_phase PRIVATE
  $<$<COMPILE_LANG_AND_ID:Fortran,GNU>:-fcheck=bounds>)
add_test (NAME test_nbm_ft8_phase COMMAND test_nbm_ft8_phase)
set_tests_properties (test_nbm_ft8_phase PROPERTIES TIMEOUT 120)

# NBMODES-IC8TEM (voce 763, 31/12): segnali con deriva di frequenza su tutta la banda (QO-100)
add_executable (test_nbm_ft8_drift
  test_nbm_ft8_drift.f90)
target_include_directories (test_nbm_ft8_drift PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_nbm_ft8_drift)
target_compile_options (test_nbm_ft8_drift PRIVATE
  $<$<COMPILE_LANG_AND_ID:Fortran,GNU>:-fcheck=bounds>)
add_test (NAME test_nbm_ft8_drift COMMAND test_nbm_ft8_drift)
set_tests_properties (test_nbm_ft8_drift PROPERTIES TIMEOUT 120)

# NBMODES-IC8TEM (voce 914, 31/12): DX in QSO, confronto diretto con le sue risposte possibili
add_executable (test_nbm_ft8_dxlist
  test_nbm_ft8_dxlist.f90)
target_include_directories (test_nbm_ft8_dxlist PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_nbm_ft8_dxlist)
target_compile_options (test_nbm_ft8_dxlist PRIVATE
  $<$<COMPILE_LANG_AND_ID:Fortran,GNU>:-fcheck=bounds>)
add_test (NAME test_nbm_ft8_dxlist COMMAND test_nbm_ft8_dxlist)
set_tests_properties (test_nbm_ft8_dxlist PROPERTIES TIMEOUT 120)

# NBMODES-IC8TEM (voce 915, 31/12): confronto coi CQ recenti
add_executable (test_nbm_ft8_recent_cq
  test_nbm_ft8_recent_cq.f90)
target_include_directories (test_nbm_ft8_recent_cq PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_nbm_ft8_recent_cq)
target_compile_options (test_nbm_ft8_recent_cq PRIVATE
  $<$<COMPILE_LANG_AND_ID:Fortran,GNU>:-fcheck=bounds>)
add_test (NAME test_nbm_ft8_recent_cq COMMAND test_nbm_ft8_recent_cq)
set_tests_properties (test_nbm_ft8_recent_cq PROPERTIES TIMEOUT 120)

# IC8TEM-Claude (31/12, voce 893): in QSO la zona RX si legge per prima, il resto della lista non cambia
add_executable (test_ft8_rx_zone_first
  test_ft8_rx_zone_first.f90)
target_include_directories (test_ft8_rx_zone_first PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_ft8_rx_zone_first)
add_test (NAME test_ft8_rx_zone_first COMMAND test_ft8_rx_zone_first)
set_tests_properties (test_ft8_rx_zone_first PROPERTIES TIMEOUT 120)

# IC8TEM-Claude (31/12, voce 895): dB del multithread come in WSJT-X
add_executable (test_nbm_ft8_snr
  test_nbm_ft8_snr.f90)
target_include_directories (test_nbm_ft8_snr PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_nbm_ft8_snr)
add_test (NAME test_nbm_ft8_snr COMMAND test_nbm_ft8_snr)
set_tests_properties (test_nbm_ft8_snr PROPERTIES TIMEOUT 60)

# IC8TEM-Claude (31/12, voce 890): segnali sovrapposti tolti insieme dall'audio originale
add_executable (test_nbm_ft8_clean
  test_nbm_ft8_clean.f90)
target_include_directories (test_nbm_ft8_clean PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_nbm_ft8_clean)
target_compile_options (test_nbm_ft8_clean PRIVATE
  $<$<COMPILE_LANG_AND_ID:Fortran,GNU>:-fcheck=bounds>)
add_test (NAME test_nbm_ft8_clean COMMAND test_nbm_ft8_clean)
set_tests_properties (test_nbm_ft8_clean PROPERTIES TIMEOUT 60)

# IC8TEM-Claude (31/12, voce 918): elenco dei segnali FT4 non letti che il motore sensibile riprova
add_executable (test_nbm_ft4_sens
  test_nbm_ft4_sens.f90)
target_include_directories (test_nbm_ft4_sens PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_nbm_ft4_sens)
target_compile_options (test_nbm_ft4_sens PRIVATE
  $<$<COMPILE_LANG_AND_ID:Fortran,GNU>:-fcheck=bounds>)
add_test (NAME test_nbm_ft4_sens COMMAND test_nbm_ft4_sens)
set_tests_properties (test_nbm_ft4_sens PROPERTIES TIMEOUT 60)
# IC8TEM-Claude (31/12, voce 814): ricerca svelta del sincronismo FT4, uguale a quella punto per punto
add_executable (test_nbm_ft4_grid
  test_nbm_ft4_grid.f90)
target_include_directories (test_nbm_ft4_grid PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_nbm_ft4_grid)
target_compile_options (test_nbm_ft4_grid PRIVATE
  $<$<COMPILE_LANG_AND_ID:Fortran,GNU>:-fcheck=bounds>)
add_test (NAME test_nbm_ft4_grid COMMAND test_nbm_ft4_grid)
set_tests_properties (test_nbm_ft4_grid PROPERTIES TIMEOUT 60)
# NBMODES-IC8TEM (voci 861 e 911, 31/12): FT4, passaggio a fase seguita per i segnali deboli
add_executable (test_nbm_ft4_phase
  test_nbm_ft4_phase.f90)
target_include_directories (test_nbm_ft4_phase PRIVATE ${CMAKE_BINARY_DIR})
wsjt_link_common_fortran (test_nbm_ft4_phase)
target_compile_options (test_nbm_ft4_phase PRIVATE
  $<$<COMPILE_LANG_AND_ID:Fortran,GNU>:-fcheck=bounds>)
add_test (NAME test_nbm_ft4_phase COMMAND test_nbm_ft4_phase)
set_tests_properties (test_nbm_ft4_phase PROPERTIES TIMEOUT 120)
