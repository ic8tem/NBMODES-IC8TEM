add_executable (test_hrd_message
  test_hrd_message.cpp
  ${CMAKE_SOURCE_DIR}/Transceiver/HRDMessage.cpp
)
target_link_libraries (test_hrd_message Qt5::Test)
add_test (NAME test_hrd_message COMMAND test_hrd_message)

add_executable (test_hrd_transceiver test_hrd_transceiver.cpp)
target_link_libraries (test_hrd_transceiver wsjt_qt Qt5::Test)
add_test (NAME test_hrd_transceiver COMMAND test_hrd_transceiver)
# IC8TEM-Claude (17/12, voce 461): 180 s invece di 90. Da solo passa in 36 s, ma nella suite a -j3 superava i 90 s
# (anche nella 412): lento sotto carico, non rotto.
set_tests_properties (test_hrd_transceiver PROPERTIES TIMEOUT 180)
