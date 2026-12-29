# IC8TEM-Claude (29/12, voce 820): MSKMAP, MSK144 su tutta la banda dell'SDR. Segnali calcolati, niente ricevitori
foreach (_t engine window)
  add_executable (test_nbm_mskmap_${_t} test_nbm_mskmap_${_t}.cpp)
  target_link_libraries (test_nbm_mskmap_${_t} nbm_mskmap Qt5::Test)
  add_test (NAME test_nbm_mskmap_${_t} COMMAND test_nbm_mskmap_${_t})
  set_tests_properties (test_nbm_mskmap_${_t} PROPERTIES TIMEOUT 240 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach ()
