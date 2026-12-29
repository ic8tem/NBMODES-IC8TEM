# IC8TEM-Claude (29/12, voce 813, IC8TEM: «voglio implementare quanti più sdr in map65 e qmap»): i motori SDR che usano la
# libreria del produttore (RTL-SDR, Airspy, Airspy HF+, HackRF, SoapySDR), con librerie finte: nbm_fake_usbsdr.cpp compilato una
# volta per ognuna. Hanno i nomi di quelle vere e stanno in cartelle loro, dove le cerca solo la prova (NBM_TEST_SDR_LIBS)
set (_nbm_usb "${CMAKE_CURRENT_BINARY_DIR}/sdr_finte")
set (_nbm_usb_fakes)
function (nbm_fake_usbsdr target name folder define)
  add_library (${target} SHARED nbm_fake_usbsdr.cpp)
  set_target_properties (${target} PROPERTIES OUTPUT_NAME ${name}
    RUNTIME_OUTPUT_DIRECTORY "${_nbm_usb}/${folder}" LIBRARY_OUTPUT_DIRECTORY "${_nbm_usb}/${folder}"
    ARCHIVE_OUTPUT_DIRECTORY "${_nbm_usb}/${folder}")
  if (WIN32)
    set_target_properties (${target} PROPERTIES PREFIX "")
  endif ()
  target_compile_definitions (${target} PRIVATE ${define})
  target_link_libraries (${target} PRIVATE Threads::Threads)
endfunction ()
find_package (Threads REQUIRED)
nbm_fake_usbsdr (rtlsdr_finta rtlsdr usb FAKE_RTLSDR)
nbm_fake_usbsdr (airspy_finta airspy usb FAKE_AIRSPY)
nbm_fake_usbsdr (airspyhf_finta airspyhf usb FAKE_AIRSPYHF)
nbm_fake_usbsdr (hackrf_finta hackrf usb FAKE_HACKRF)
nbm_fake_usbsdr (soapy7_finta SoapySDR soapy7 FAKE_SOAPY=7)
nbm_fake_usbsdr (soapy8_finta SoapySDR soapy8 FAKE_SOAPY=8)

add_executable (test_nbm_sdr_native test_nbm_sdr_native.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmSdrRtlSdr.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrAirspy.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmSdrAirspyHf.cpp ${CMAKE_SOURCE_DIR}/Audio/NbmSdrHackRf.cpp
  ${CMAKE_SOURCE_DIR}/Audio/NbmSdrSoapy.cpp)
add_dependencies (test_nbm_sdr_native rtlsdr_finta airspy_finta airspyhf_finta hackrf_finta soapy7_finta soapy8_finta)
target_compile_definitions (test_nbm_sdr_native PRIVATE FAKE_USB_DIR="${_nbm_usb}")
target_include_directories (test_nbm_sdr_native PRIVATE ${CMAKE_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries (test_nbm_sdr_native wsjt_qt wsjt_cxx Qt5::Test Qt5::Network Qt5::Multimedia Boost::log_setup Threads::Threads)
add_test (NAME test_nbm_sdr_native COMMAND test_nbm_sdr_native)
set_tests_properties (test_nbm_sdr_native PROPERTIES TIMEOUT 300 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
