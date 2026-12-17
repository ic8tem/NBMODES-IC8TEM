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
  ${CMAKE_SOURCE_DIR}/mshv/nbm_ms_txgen.cpp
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
target_include_directories (mshvms PUBLIC ${CMAKE_SOURCE_DIR}/mshv ${FFTW3_INCLUDE_DIRS} ${FFTW3_INCLUDE_DIR})
target_link_libraries (mshvms PUBLIC Qt5::Widgets Qt5::Core ${NBM_FFTW3_DOUBLE_LIBRARY} Threads::Threads)
# il codice di MSHV non e' nostro: niente avvisi a valanga
target_compile_options (mshvms PRIVATE -w)

# collaudo D5: generatori TX MS -> DecoderMs (non installato)
if (UNIX AND NOT APPLE)
add_executable (nbm_ms_txgen_test ${CMAKE_SOURCE_DIR}/tools/mshv_ms/prova_txgen.cpp)
target_include_directories (nbm_ms_txgen_test PRIVATE ${CMAKE_SOURCE_DIR}/mshv)
target_link_libraries (nbm_ms_txgen_test mshvms Qt5::Core)
set_target_properties (nbm_ms_txgen_test PROPERTIES CXX_EXTENSIONS ON)
  add_test (NAME nbm_ms_txgen_roundtrip COMMAND nbm_ms_txgen_test)
endif ()
# IC8TEM-Claude (8/12, voce 24): generatore di periodi MS e decodifica in serie anche su Windows, per contare le
# decodifiche false; fuori da «all», si compilano solo su richiesta
add_executable (nbm_ms_gen EXCLUDE_FROM_ALL ${CMAKE_SOURCE_DIR}/tools/mshv_ms/ms_gen.cpp)
target_include_directories (nbm_ms_gen PRIVATE ${CMAKE_SOURCE_DIR}/mshv)
target_link_libraries (nbm_ms_gen mshvms Qt5::Core)
set_target_properties (nbm_ms_gen PROPERTIES CXX_EXTENSIONS ON)
# IC8TEM-Claude (10/12, voce 148): andata e ritorno dei messaggi TX anche su Windows, su richiesta
add_executable (nbm_ms_txgen_prova EXCLUDE_FROM_ALL ${CMAKE_SOURCE_DIR}/tools/mshv_ms/prova_txgen.cpp)
target_include_directories (nbm_ms_txgen_prova PRIVATE ${CMAKE_SOURCE_DIR}/mshv)
target_link_libraries (nbm_ms_txgen_prova mshvms Qt5::Core)
set_target_properties (nbm_ms_txgen_prova PROPERTIES CXX_EXTENSIONS ON)
add_executable (nbm_ms_ndecode EXCLUDE_FROM_ALL ${CMAKE_SOURCE_DIR}/tools/mshv_ms/ms_ndecode.cpp)
target_include_directories (nbm_ms_ndecode PRIVATE ${CMAKE_SOURCE_DIR}/mshv ${CMAKE_SOURCE_DIR})
target_link_libraries (nbm_ms_ndecode mshvms Qt5::Core)
set_target_properties (nbm_ms_ndecode PROPERTIES CXX_EXTENSIONS ON)

# IC8TEM-Claude (5/12, MS-dB): banco offline dei dB MSK144 WSJT-X (mskrtd) <-> MSHV (DecoderMs) sugli
# stessi WAV, per la doppia passata. Solo nell'albero dei test e solo su richiesta (fuori da «all»).
if (WSJT_ENABLE_TESTS)
  add_executable (nbm_msk144_dbcal EXCLUDE_FROM_ALL ${CMAKE_SOURCE_DIR}/tools/mshv_ms/msk144_dbcal.cpp)
  target_include_directories (nbm_msk144_dbcal PRIVATE ${CMAKE_SOURCE_DIR}/mshv)
  target_link_libraries (nbm_msk144_dbcal PUBLIC mshvms Qt5::Core)
  wsjt_link_common_fortran (nbm_msk144_dbcal)
  set_target_properties (nbm_msk144_dbcal PROPERTIES CXX_EXTENSIONS ON)
  # IC8TEM-Claude (8/12, voce 10): QSO FSK441 simulato fra due stazioni finte (generatore e decoder FSK441 di MSHV,
  # auto-sequenza IARU di NBMODES), niente radio
  add_executable (nbm_fsk441_qso_sim ${CMAKE_SOURCE_DIR}/tools/mshv_ms/fsk441_qso_sim.cpp ${CMAKE_SOURCE_DIR}/widgets/NbmFsk441Seq.cpp)
  target_include_directories (nbm_fsk441_qso_sim PRIVATE ${CMAKE_SOURCE_DIR}/mshv ${CMAKE_SOURCE_DIR})
  target_link_libraries (nbm_fsk441_qso_sim mshvms Qt5::Core)
  set_target_properties (nbm_fsk441_qso_sim PROPERTIES CXX_EXTENSIONS ON)
  add_test (NAME nbm_fsk441_qso_sim COMMAND nbm_fsk441_qso_sim)
  set_tests_properties (nbm_fsk441_qso_sim PROPERTIES TIMEOUT 600)
endif ()

# IC8TEM-Claude (8/12, voce 23 = #12): banco del riconoscitore MS a priori (periodi FSK441 simulati, WAV MSK144,
# periodi di solo rumore -> DecoderMs -> riconoscitore). Solo nell'albero dei test e solo su richiesta.
if (WSJT_ENABLE_TESTS)
  add_executable (nbm_ms_priori_bench EXCLUDE_FROM_ALL ${CMAKE_SOURCE_DIR}/tools/mshv_ms/ms_priori_bench.cpp
    ${CMAKE_SOURCE_DIR}/widgets/NbmMsPriori.cpp)
  target_include_directories (nbm_ms_priori_bench PRIVATE ${CMAKE_SOURCE_DIR}/mshv ${CMAKE_SOURCE_DIR})
  target_link_libraries (nbm_ms_priori_bench PUBLIC mshvms Qt5::Core)
  set_target_properties (nbm_ms_priori_bench PROPERTIES CXX_EXTENSIONS ON)
endif ()

# IC8TEM-Claude (17/12, voce 462): banco offline della fase tardiva FT8 di MSHV sui WAV (righe, ms e page fault per
# periodo), per confrontare il decoder prima e dopo un'ottimizzazione. Solo su richiesta (fuori da «all»), solo Windows (psapi).
if (WIN32)
  add_executable (nbm_ft8_late_bench EXCLUDE_FROM_ALL ${CMAKE_SOURCE_DIR}/tools/mshv_ms/ft8_late_bench.cpp)
  target_include_directories (nbm_ft8_late_bench PRIVATE ${CMAKE_SOURCE_DIR}/mshv)
  target_link_libraries (nbm_ft8_late_bench PUBLIC mshvms Qt5::Core psapi)
  set_target_properties (nbm_ft8_late_bench PROPERTIES CXX_EXTENSIONS ON)
endif ()
