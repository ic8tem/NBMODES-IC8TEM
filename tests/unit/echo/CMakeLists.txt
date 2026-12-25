add_executable (test_echo_morse test_echo_morse.f90)
wsjt_link_common_fortran (test_echo_morse)

add_test (NAME test_echo_morse COMMAND test_echo_morse)

add_executable (test_avecho_disk_metadata test_avecho_disk_metadata.f90)
wsjt_link_common_fortran (test_avecho_disk_metadata)

add_test (NAME test_avecho_disk_metadata COMMAND test_avecho_disk_metadata)
set_tests_properties (test_avecho_disk_metadata PROPERTIES
  PASS_REGULAR_EXPRESSION "Echo disk metadata test passed")

add_executable (test_avecho_silence test_avecho_silence.f90)
wsjt_link_common_fortran (test_avecho_silence)

add_test (NAME test_avecho_silence COMMAND test_avecho_silence)

# NBMODES-IC8TEM voce 27 (F4): eco simulata con CFOM / Own Echo / senza correzione
add_executable (test_echo_cfom test_echo_cfom.f90)
wsjt_link_common_fortran (test_echo_cfom)
add_test (NAME test_echo_cfom COMMAND test_echo_cfom)
set_tests_properties (test_echo_cfom PROPERTIES
  PASS_REGULAR_EXPRESSION "Echo CFOM collaudo passed")

# IC8TEM-Claude (25/12, voce 778): SNR giusto anche con echi forti
add_executable (test_echo_snr_strong test_echo_snr_strong.f90)
wsjt_link_common_fortran (test_echo_snr_strong)
add_test (NAME test_echo_snr_strong COMMAND test_echo_snr_strong)
set_tests_properties (test_echo_snr_strong PROPERTIES
  PASS_REGULAR_EXPRESSION "Echo strong SNR test passed")
