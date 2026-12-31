# IC8TEM-Claude (29/12, voce 820): MSKMAP, le decodifiche MSK144 su tutta la banda dell'SDR. Una libreria per le prove e il programma
add_library (nbm_mskmap STATIC engine.cpp screen.cpp receiver.cpp window.cpp engine.hpp screen.hpp receiver.hpp window.hpp)
target_include_directories (nbm_mskmap PUBLIC ${CMAKE_SOURCE_DIR} ${FFTW3_INCLUDE_DIRS})
# il motore fa solo conti: -O3 anche dove il resto del programma ne ha di meno
if (NOT MSVC)
  set_property (SOURCE engine.cpp screen.cpp APPEND PROPERTY COMPILE_OPTIONS -O3)
endif ()
target_link_libraries (nbm_mskmap wsjt_cxx wsjt_fort_common ${FFTW3_LIBRARIES} Qt5::Widgets Qt5::Network)
wsjt_enable_qt_automoc (nbm_mskmap)

add_executable (mskmap main.cpp mskmap.rc)
target_link_libraries (mskmap nbm_iq_source nbm_mskmap)
if (WSJT_CREATE_WINMAIN)
  set_target_properties (mskmap PROPERTIES WIN32_EXECUTABLE ON)
endif ()
