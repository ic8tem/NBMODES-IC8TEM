# IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): il motore HPSDR (protocollo 1) contro una
# scheda finta su 127.0.0.1: campioni, due ricevitori, pacchetti persi, ripresa, e ogni pacchetto mandato controllato (mai trasmissione)
add_executable (test_nbm_hpsdr test_nbm_hpsdr.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmSdrHpsdr.cpp)
target_include_directories (test_nbm_hpsdr PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries (test_nbm_hpsdr wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Qt5::Multimedia Boost::log_setup)
add_test (NAME test_nbm_hpsdr COMMAND test_nbm_hpsdr)
set_tests_properties (test_nbm_hpsdr PROPERTIES TIMEOUT 180)
