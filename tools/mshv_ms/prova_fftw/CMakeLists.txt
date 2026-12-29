# IC8TEM-Claude (28/12, voce 809): prova a parte, non fa parte di NBMODES. Il decoder MSHV compilato una volta sola e collegato a
# due FFTW in doppia precisione: FFTW_OGGI (come nel pacchetto) e FFTW_NEON. Cosi' l'unica differenza e' la libreria.
# La usa .github/workflows/prova-mac-neon.yml
cmake_minimum_required (VERSION 3.16)
project (prova_fftw CXX)
set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_EXTENSIONS ON)
set (CMAKE_AUTOMOC ON)
find_package (Qt5 COMPONENTS Core Gui Widgets REQUIRED)
find_package (Threads REQUIRED)
get_filename_component (NBM ${CMAKE_CURRENT_SOURCE_DIR}/../../.. ABSOLUTE)
# stessi sorgenti e definizioni di CMake/Mshv.cmake
file (GLOB SRCS
  ${NBM}/mshv/HvDecoderMs/*.cpp
  ${NBM}/mshv/HvMsPlayer/libsound/HvGen*/*.cpp
  ${NBM}/mshv/HvMsPlayer/libsound/HvPackUnpackMsg/*.cpp)
add_library (mshvms STATIC ${SRCS}
  ${NBM}/mshv/HvMsPlayer/libsound/genpom.cpp ${NBM}/mshv/HvTxW/hvqthloc.cpp ${NBM}/mshv/nhash.cpp
  ${NBM}/mshv/nbm_mshv_astro.cpp ${NBM}/mshv/nbm_ms_txgen.cpp)
target_compile_definitions (mshvms PRIVATE _LINUX_ q65_llh=mshv_q65_llh)
target_compile_options (mshvms PRIVATE -w)
target_include_directories (mshvms PUBLIC ${NBM}/mshv ${FFTW_OGGI}/include)
target_link_libraries (mshvms PUBLIC Qt5::Widgets Qt5::Gui Qt5::Core Threads::Threads)
foreach (which OGGI NEON)
  string (TOLOWER ${which} name)
  add_executable (banco_${name} ${NBM}/tools/mshv_ms/ft8_late_bench.cpp)
  target_link_libraries (banco_${name} mshvms ${FFTW_${which}}/lib/libfftw3.a)
  if (WIN32)
    target_link_libraries (banco_${name} psapi)
  endif ()
endforeach ()
add_executable (ft_gen ft_gen.cpp)
target_link_libraries (ft_gen mshvms ${FFTW_OGGI}/lib/libfftw3.a)
