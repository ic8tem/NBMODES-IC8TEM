# NBMODES-IC8TEM: decoder e generatori di MSHV (LZ2HV, GPL v3) per i modi meteor scatter
# FSK441, JTMS, ISCAT, JT6M (vedi mshv/LEGGIMI.md). Libreria a parte: si compila con le estensioni
# GNU (numeri complessi C99) e usa FFTW in doppia precisione.
file (GLOB mshvms_SRCS CONFIGURE_DEPENDS
  ${CMAKE_SOURCE_DIR}/mshv/HvDecoderMs/*.cpp
  ${CMAKE_SOURCE_DIR}/mshv/HvMsPlayer/libsound/HvGen*/*.cpp
  ${CMAKE_SOURCE_DIR}/mshv/HvMsPlayer/libsound/HvPackUnpackMsg/*.cpp
  )
list (APPEND mshvms_SRCS
  ${CMAKE_SOURCE_DIR}/mshv/HvMsPlayer/libsound/genpom.cpp
  ${CMAKE_SOURCE_DIR}/mshv/HvTxW/hvqthloc.cpp
  ${CMAKE_SOURCE_DIR}/mshv/nhash.cpp
  ${CMAKE_SOURCE_DIR}/mshv/nbm_mshv_astro.cpp
  )
find_library (NBM_FFTW3_DOUBLE_LIBRARY NAMES fftw3 fftw3-3 libfftw3-3
  HINTS ${FFTW3_LIBRARY_DIRS} ${FFTW3_INCLUDE_DIRS}/../lib)
if (NOT NBM_FFTW3_DOUBLE_LIBRARY)
  message (FATAL_ERROR "FFTW in doppia precisione (libfftw3) non trovata: serve ai modi MS di MSHV")
endif ()
find_package (Threads REQUIRED)
add_library (mshvms STATIC ${mshvms_SRCS})
wsjt_enable_qt_automoc (mshvms)
target_compile_definitions (mshvms PRIVATE _LINUX_ q65_llh=mshv_q65_llh)
target_include_directories (mshvms PUBLIC ${CMAKE_SOURCE_DIR}/mshv PRIVATE ${FFTW3_INCLUDE_DIRS})
target_link_libraries (mshvms PUBLIC Qt5::Widgets Qt5::Core ${NBM_FFTW3_DOUBLE_LIBRARY} Threads::Threads)
# il codice di MSHV non e' nostro: niente avvisi a valanga
target_compile_options (mshvms PRIVATE -w)
