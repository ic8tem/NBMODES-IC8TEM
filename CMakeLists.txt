cmake_minimum_required (VERSION 3.12 FATAL_ERROR)

if (APPLE)
  #
  # The following variables define the portability and compatability attributes of the Mac macOS build
  # they are choosen with care and should not be changed without good cause.
  #
  # Among other things these options are chosen to match the portability and compatability options of the
  # Qt framework dylibs which can be checked as follows:
  #
  # otool -l <binary> | grep -A3 LC_VERSION_MIN_MACOSX
  #
  if (NOT CMAKE_OSX_SYSROOT)
    execute_process (COMMAND xcrun --show-sdk-path
            OUTPUT_VARIABLE _SDK_PATH
            OUTPUT_STRIP_TRAILING_WHITESPACE)
    set (CMAKE_OSX_SYSROOT ${_SDK_PATH} CACHE STRING "Path to macOS SDK")
  endif ()

  # CI and release builds pass this explicitly. For local macOS builds, choose
  # the default deployment target from the target architecture.
  if (NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    if (DEFINED ENV{MACOSX_DEPLOYMENT_TARGET} AND NOT "$ENV{MACOSX_DEPLOYMENT_TARGET}" STREQUAL "")
      set (_WSJTX_MACOS_DEPLOYMENT_TARGET "$ENV{MACOSX_DEPLOYMENT_TARGET}")
    else ()
      set (_WSJTX_MACOS_ARCHITECTURES "${CMAKE_OSX_ARCHITECTURES}")
      if (NOT _WSJTX_MACOS_ARCHITECTURES)
        execute_process (COMMAND uname -m
          OUTPUT_VARIABLE _WSJTX_MACOS_ARCHITECTURES
          OUTPUT_STRIP_TRAILING_WHITESPACE)
      endif ()

      if (_WSJTX_MACOS_ARCHITECTURES MATCHES "(^|;)arm64($|;)")
        set (_WSJTX_MACOS_DEPLOYMENT_TARGET 11.0)
      else ()
        set (_WSJTX_MACOS_DEPLOYMENT_TARGET 10.13)
      endif ()
    endif ()

    set (CMAKE_OSX_DEPLOYMENT_TARGET "${_WSJTX_MACOS_DEPLOYMENT_TARGET}"
      CACHE STRING "Earliest macOS version supported by the target architecture")
  endif ()

  set (CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-headerpad_max_install_names -Wl,-dead_strip_dylibs")
endif (APPLE)

if(APPLE)
    add_compile_definitions(FORTRAN_APPLE)
endif()

#
# CMake policies
#
if (POLICY CMP0020)
  cmake_policy (SET CMP0020 NEW) # link to Qt winmain on Windows
endif ()

if (POLICY CMP0043)
  cmake_policy (SET CMP0043 NEW) # ignore COMPILE_DEFINITIONS_<CONFIG>
endif ()

if (POLICY CMP0048)
  cmake_policy (SET CMP0048 NEW) # clear PROJECT_Version_* variables if not set in project() command
endif ()

if (POLICY CMP0063)
  cmake_policy (SET CMP0063 NEW) # honour visibility properties for all library types
endif ()

if (POLICY CMP0071)
  cmake_policy (SET CMP0071 NEW) # run automoc and autouic on generated sources
endif ()

if (POLICY CMP0075)
  cmake_policy (SET CMP0075 NEW) # honour CMAKE_REQUIRED_LIBRARIES in config checks
endif ()

include ("${CMAKE_CURRENT_LIST_DIR}/CMake/Modules/read_release_state.cmake")
set (wsjt_release_state_file "${CMAKE_CURRENT_LIST_DIR}/release-state.txt")
wsjt_read_release_state (
  "${wsjt_release_state_file}"
  WSJT_SOURCE_VERSION
  WSJT_SOURCE_RELEASE_CHANNEL
  WSJT_SOURCE_PRERELEASE_NUMBER
  WSJT_ARCHIVE_SOURCE_REVISION)
set_property (DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${wsjt_release_state_file}")

project (wsjtx
  VERSION ${WSJT_SOURCE_VERSION}.0
  LANGUAGES C CXX Fortran
  )

# NBMODES-IC8TEM: versione propria del programma (la base WSJT-X resta in PROJECT_VERSION)
# la compilazione di collaudo passa -DNBM_VERSION=1.0.0-rcXX: serve agli aggiornamenti silenziosi
if (NOT NBM_VERSION)
  set (NBM_VERSION 1.0.0)
endif ()
# parte numerica (X.Y.Z) per l'installatore: NSIS vuole VIFileVersion nel formato X.X.X.X
string (REGEX REPLACE "-.*$" "" NBM_VERSION_NUMERIC "${NBM_VERSION}")
# NBMODES-IC8TEM: log verboso NBMODES-verbose.log (acceso nelle versioni di collaudo).
option (NBM_VERBOSE_LOG "Write the verbose NBMODES-verbose.log (test builds)" ON)
if (NBM_VERBOSE_LOG)
  add_compile_definitions (NBM_VERBOSE_LOG)
endif ()
add_compile_definitions (NBM_VERSION_STR="${NBM_VERSION}")

# IC8TEM-Claude (8/12, voce 29 / V2, decisione IC8TEM: «canale sviluppo»): build di sviluppo.
# Si aggiorna da sola solo dal canale «sviluppo» (release con suffisso -dev, es. 1.5.1-rc2-dev), mai
# dalle versioni di collaudo o pubbliche; la marca della build diventa «sviluppo».
# Si accende con NBM_EXTRA_CMAKE="-DNBM_SVILUPPO=ON" in build-local.sh configure.
option (NBM_SVILUPPO "Build di sviluppo: aggiornamenti solo dal canale sviluppo (release -dev)" OFF)
if (NBM_SVILUPPO)
  set (NBM_SVILUPPO_DEFINE "#define NBM_SVILUPPO 1")
else ()
  set (NBM_SVILUPPO_DEFINE "/* non di sviluppo */")
endif ()

# NBMODES-IC8TEM: marca di provenienza della build (commit, ramo, data, CI, ufficiale/modificata)
include (${CMAKE_SOURCE_DIR}/CMake/NbmBuildInfo.cmake)
include_directories (${CMAKE_BINARY_DIR}/generated)

# IC8TEM-Claude (4/12): build di «collaudo mirato» (Multi Answer + MAP) installabile accanto alla
# normale: nome applicazione diverso (ini, AppData, lock, memoria condivisa), installatore e chiave
# di registro diversi, niente aggiornamento automatico, finestra Collaudo con la checklist.
# Il nome sta in nbm_variant.h, incluso solo dai file che servono (ccache riusa il resto).
option (NBM_COLLAUDO "Build di collaudo mirato Multi Answer + MAP (installabile accanto)" OFF)
# IC8TEM-Claude (voce 135, 10/12): collaudo in aria RX/TX guidato (IC-7300 + microHAM), con nome suo
# (NBMODES-COLLAUDO-ARIA: ini e cartella dati nuovi anche se c'e' ancora la vecchia build MA-MAP).
option (NBM_COLLAUDO_ARIA "Build di collaudo in aria RX/TX guidato (installabile accanto)" OFF)
if (NBM_COLLAUDO_ARIA)
  set (NBM_APP_NAME "NBMODES-COLLAUDO-ARIA")
  set (NBM_APP_LABEL "NBMODES-IC8TEM COLLAUDO IN ARIA")
  set (NBM_COLLAUDO_DEFINE "#define NBM_COLLAUDO 1\n#define NBM_COLLAUDO_ARIA 1")
elseif (NBM_COLLAUDO)
  set (NBM_APP_NAME "NBMODES-COLLAUDO")
  set (NBM_APP_LABEL "NBMODES-IC8TEM COLLAUDO MA-MAP")
  set (NBM_COLLAUDO_DEFINE "#define NBM_COLLAUDO 1")
else ()
  set (NBM_APP_NAME "NBMODES-IC8TEM")
  set (NBM_APP_LABEL "NBMODES-IC8TEM")
  set (NBM_COLLAUDO_DEFINE "/* build normale */")
endif ()
configure_file ("${CMAKE_SOURCE_DIR}/CMake/nbm_variant.h.in"
                "${CMAKE_BINARY_DIR}/generated/nbm_variant.h" @ONLY)
message (STATUS "Variante NBMODES: ${NBM_APP_LABEL}")

# NBMODES-IC8TEM: nomi degli eseguibili lanciati dal programma (vedi in fondo OUTPUT_NAME)
if (APPLE)
  set (NBM_DECODER_OUTPUT_NAME jt9)
  add_compile_definitions (NBM_DECODER_EXE="jt9" NBM_WSPRD_EXE="wsprd")
else ()
  set (NBM_DECODER_OUTPUT_NAME nbmodes-decoder)
  add_compile_definitions (NBM_DECODER_EXE="nbmodes-decoder" NBM_WSPRD_EXE="nbmodes-wsprd")
endif ()

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_EXTENSIONS ON)

set (PROJECT_DESCRIPTION "NBMODES-IC8TEM: narrow band digital modes for Amateur Radio, based on WSJT-X")
set (CMAKE_PROJECT_DESCRIPTION ${PROJECT_DESCRIPTION})
set (CMAKE_AUTOMOC OFF)
set (CMAKE_AUTOUIC OFF)
set (CMAKE_AUTORCC OFF)

function (wsjt_enable_qt_automoc target)
  set_target_properties (${target} PROPERTIES AUTOMOC ON)
endfunction ()

# Align windres with the active MinGW gcc to prevent MSYS path mangling
if(MINGW)
  # Derive windres.exe from the C compiler's directory (Qt MinGW toolchain)
  get_filename_component(_CC_DIR "${CMAKE_C_COMPILER}" DIRECTORY)
  find_program(WINDRES_EXECUTABLE NAMES windres.exe windres PATHS "${_CC_DIR}" NO_DEFAULT_PATH)
  if(NOT WINDRES_EXECUTABLE)
    # Fallback to normal PATH if not found beside gcc
    find_program(WINDRES_EXECUTABLE NAMES windres.exe windres)
  endif()
  if(NOT WINDRES_EXECUTABLE)
    message(FATAL_ERROR "windres not found; ensure MinGW bin dir is on PATH")
  endif()

  # Use MinGW windres directly; feed it forward-slash paths; avoid bash and MSYS gcc
  set(CMAKE_RC_COMPILER "${WINDRES_EXECUTABLE}")
  set(CMAKE_RC_COMPILE_OBJECT
    "<CMAKE_COMMAND> -E env MSYS2_ARG_CONV_EXCL='*' \"<CMAKE_RC_COMPILER>\" -O coff <DEFINES> <INCLUDES> <FLAGS> \"<SOURCE>\" \"<OBJECT>\""
  )
endif()

#
# Local CMake modules and support files
#
set (CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/CMake/Modules ${CMAKE_MODULE_PATH})

set (PROJECT_ARCHITECTURE "${CMAKE_SYSTEM_PROCESSOR}")
if (NOT PROJECT_ARCHITECTURE)
  # This is supposed to happen already on Windows
  if (CMAKE_SIZEOF_VOID_P MATCHES 8)
    set (PROJECT_ARCHITECTURE "x64")
  else ()
    set (PROJECT_ARCHITECTURE "$ENV{PROCESSOR_ARCHITECTURE}")
  endif ()
endif ()
message (STATUS "******************************************************")
message (STATUS "Building for for: ${CMAKE_SYSTEM_NAME}-${PROJECT_ARCHITECTURE}")
message (STATUS "******************************************************")

include (set_build_type)
wsjt_set_release_channel_cache ("${WSJT_SOURCE_RELEASE_CHANNEL}" "${WSJT_SOURCE_PRERELEASE_NUMBER}")
set_build_type ()
set (wsjtx_VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}${BUILD_TYPE_REVISION}")
set (wsjtx_PACKAGE_VERSION "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}${BUILD_TYPE_PACKAGE_REVISION}")

#
# project information
#
set (PROJECT_BUNDLE_NAME "NBMODES-IC8TEM")
set (PROJECT_VENDOR "Costantino Cerrotta, IC8TEM")
set (PROJECT_CONTACT "ccerrotta@gmail.com")
set (PROJECT_COPYRIGHT "Copyright (C) 2001-2026 by Joe Taylor, K1JT, and the WSJT Development Group; NBMODES-IC8TEM changes (C) 2026 Costantino Cerrotta, IC8TEM")
set (PROJECT_HOMEPAGE https://github.com/ic8tem/NBMODES-IC8TEM)
set (PROJECT_MANUAL wsjtx-main)
set (PROJECT_ONLINE_MANUAL_URL https://wsjtx.github.io/wsjtx/guide-full.html)
set (PROJECT_SAMPLES_URL https://wsjtx.github.io/wsjtx/)

# make sure that the default configuration is a RELEASE
if (NOT CMAKE_BUILD_TYPE)
  set (CMAKE_BUILD_TYPE RELEASE CACHE STRING
    "Choose the type of build, options are: None Debug Release."
    FORCE)
endif (NOT CMAKE_BUILD_TYPE)
if (CMAKE_BUILD_TYPE MATCHES "[Dd][Ee][Bb][Uu][Gg]")
  set (is_debug_build 1)
endif ()

# Uncomment locally to catch uses of Qt APIs deprecated through 5.15.
#add_definitions(-DQT_DISABLE_DEPRECATED_BEFORE=0x050F00)

#
# Options & features
#
#	Some of these directly effect compilation by being defined in
#	wsjtx_config.h.in which makes them available to the C/C++
#	pre-processor.
#
include (CMakeDependentOption)

# Allow the developer to select if Dynamic or Static libraries are built
OPTION (BUILD_SHARED_LIBS "Build Shared Libraries" OFF)
# Set the LIB_TYPE variable to STATIC
SET (LIB_TYPE STATIC)
wsjt_set_source_default_cache (WSJT_SOURCE_REVISION "${WSJT_ARCHIVE_SOURCE_REVISION}" "Source revision associated with this build")
if (WSJT_SOURCE_REVISION)
  string (LENGTH "${WSJT_SOURCE_REVISION}" _WSJT_SOURCE_REVISION_LENGTH)
  if (NOT WSJT_SOURCE_REVISION MATCHES "^[0-9a-fA-F]+$"
      OR (NOT _WSJT_SOURCE_REVISION_LENGTH EQUAL 40
          AND NOT _WSJT_SOURCE_REVISION_LENGTH EQUAL 64))
    message (FATAL_ERROR "WSJT_SOURCE_REVISION must be a full Git object ID")
  endif ()
  string (TOLOWER "${WSJT_SOURCE_REVISION}" WSJT_SOURCE_REVISION)
endif ()
if (BUILD_SHARED_LIBS)
  # User wants to build Dynamic Libraries, so change the LIB_TYPE variable to CMake keyword 'SHARED'
  set (LIB_TYPE SHARED)
endif (BUILD_SHARED_LIBS)

option (UPDATE_TRANSLATIONS "Update source translation translations/*.ts
files (WARNING: make clean will delete the source .ts files! Danger!)")
option (WSJT_SHARED_RUNTIME "Debugging option that allows running from a shared Cloud directory.")
option (WSJT_QDEBUG_TO_FILE "Redirect Qt debuging messages to a trace file.")
option (WSJT_TRACE_CAT "Debugging option that turns on CAT diagnostics.")
option (WSJT_TRACE_CAT_POLLS "Debugging option that turns on CAT diagnostics during polling.")
option (WSJT_SOFT_KEYING "Apply a ramp to CW keying envelope to reduce transients." ON)
option (WSJT_SKIP_MANPAGES "Skip *nix manpage generation.")
option (WSJT_GENERATE_DOCS "Generate documentation files." ON)
option (WSJT_RIG_NONE_CAN_SPLIT "Allow split operation with \"None\" as rig.")
option (WSJT_TRACE_UDP "Debugging option that turns on UDP message protocol diagnostics.")
option (WSJT_BUILD_UTILS "Build simulators and code demonstrators." ON)
option (WSJT_FOX_OTP "Enable Fox OTP Verification Messages." ON)
option (WSJT_SKIP_BUNDLE_FIXUP "Skip install-time bundle dependency fixup." OFF)
option (WSJT_MACOS_INSTALL_TIME_FIXUP
  "Run legacy install-time BundleUtilities fixup for macOS bundles." OFF)
option (WSJT_SKIP_QMAP "Skip building QMAP." OFF)
# IC8TEM-Claude (11/12, voce 290, IC8TEM: «mi servono almeno due pacchetti per mac, pacchetti win 7, win 32-64,
# pacchetti linux»): la build Windows 32 bit si fa in incrocio
# con MXE su Linux, dove dumpcpp (ActiveQt, solo Windows) non gira e OmniRig non e' registrato: si usano
# OmniRig.h/.cpp gia' generati da dumpcpp (packaging/win32/omnirig).
set (NBM_OMNIRIG_PREGEN_DIR "" CACHE PATH
  "Directory with OmniRig.h and OmniRig.cpp pre-generated by dumpcpp (cross builds without dumpcpp).")
option (WSJT_ENABLE_TESTS "Enable developer tests." ON)
option (WSJT_ENABLE_GUI_SMOKE_TESTS
  "Register GUI-driven smoke tests with CTest." OFF)
option (WSJT_ENABLE_STREAM_TIMING_TESTS
  "Register the stream codec's timing and measurement tests with CTest." OFF)
option (WSJT_ENABLE_ASAN_UBSAN "Instrument in-tree code with AddressSanitizer and UndefinedBehaviorSanitizer." OFF)
option (WSJT_ENABLE_TSAN "Instrument in-tree code with ThreadSanitizer." OFF)
set (WSJT_FORTRAN_LIBRARY_VARIANTS "AUTO" CACHE STRING
  "Fortran library variants to build: AUTO, BOTH, OPENMP_ONLY, or NON_OPENMP_ONLY.")
set_property (CACHE WSJT_FORTRAN_LIBRARY_VARIANTS PROPERTY STRINGS
  AUTO BOTH OPENMP_ONLY NON_OPENMP_ONLY)
CMAKE_DEPENDENT_OPTION (WSJT_QDEBUG_IN_RELEASE "Leave Qt debugging statements in Release configuration." OFF
  "NOT is_debug_build" OFF)
CMAKE_DEPENDENT_OPTION (WSJT_ENABLE_EXPERIMENTAL_FEATURES "Enable features not fully ready for public releases." ON
  is_debug_build OFF)
CMAKE_DEPENDENT_OPTION (WSJT_CREATE_WINMAIN
  "The wsjtx target is normally built as GUI executable with a WinMain entry point on Windows,
if you want a console application instead then set this option to OFF.

If you just want to see the debug output from the application then the easiest way is to
attach a debugger which will then receive the console output inside its console." ON
  "WIN32" OFF)

#
# install locations
#

if (APPLE)
  set (CMAKE_INSTALL_BINDIR ${CMAKE_PROJECT_NAME}.app/Contents/MacOS)
  set (CMAKE_INSTALL_DATAROOTDIR ${CMAKE_PROJECT_NAME}.app/Contents/Resources)
endif ()

include (GNUInstallDirs)

# IC8TEM-Claude (22/12, voce 565): nbm-extio32.exe, il ponte per le DLL ExtIO a 32 bit (solo Windows a 64 bit)
include (CMake/NbmExtIoBridge.cmake)

set (WSJT_DATA_DESTINATION "${CMAKE_INSTALL_DATADIR}/${CMAKE_PROJECT_NAME}")

set (PLUGIN_DESTINATION ${CMAKE_INSTALL_LIBDIR}/plugins)
set (QT_CONF_DESTINATION ${CMAKE_INSTALL_BINDIR})
if (WIN32)
  set (PLUGIN_DESTINATION plugins)
elseif (APPLE)
  set (PLUGIN_DESTINATION ${CMAKE_INSTALL_BINDIR}/../PlugIns)
  set (QT_CONF_DESTINATION ${CMAKE_INSTALL_DATAROOTDIR})
endif ()

set (WSJT_PLUGIN_DESTINATION ${PLUGIN_DESTINATION} CACHE PATH "Path for plugins")
set (WSJT_QT_CONF_DESTINATION ${QT_CONF_DESTINATION} CACHE PATH "Path for the qt.conf file")

if (WSJT_FOX_OTP)
  set (wsjt_fox_CXXSRCS
  )
  message (STATUS "Including Fox verification code feature")
endif ()

if (WSJT_ENABLE_TESTS)
     enable_testing ()
     message (STATUS "Including tests")
 endif()

# Fresh build trees have no timing history. Give stable tests taking roughly
# 10 seconds or longer a representative COST so parallel CTest runs start them
# early; relative ordering matters more than an exact duration.

include (CMake/Sources.cmake)
#
# decide on platform specifc packing and fixing up
#
if (APPLE)
  set (WSJTX_BUNDLE_VERSION ${wsjtx_VERSION})

  # make sure CMAKE_INSTALL_PREFIX ends in /
  string (LENGTH "${CMAKE_INSTALL_PREFIX}" LEN)
  math (EXPR LEN "${LEN} -1" )
  string (SUBSTRING "${CMAKE_INSTALL_PREFIX}" ${LEN} 1 ENDCH)
  if (NOT "${ENDCH}" STREQUAL "/")
    set (CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}/")
  endif ()
endif (APPLE)


include (CMake/Dependencies.cmake)

if (WSJT_ENABLE_TSAN)
  # CTest ENVIRONMENT replaces inherited TSAN_OPTIONS, so every scoped file
  # must include the baseline dependency suppressions.
  set (wsjt_tsan_suppression_directory
    "${CMAKE_BINARY_DIR}/tsan-suppressions")
  file (MAKE_DIRECTORY "${wsjt_tsan_suppression_directory}")
  file (READ "${CMAKE_SOURCE_DIR}/tests/sanitizers/tsan.supp"
    wsjt_tsan_base_suppressions)
  file (GENERATE
    OUTPUT "${wsjt_tsan_suppression_directory}/tsan.supp"
    CONTENT "${wsjt_tsan_base_suppressions}")
  foreach (wsjt_tsan_scope IN ITEMS fortran network gui)
    file (READ
      "${CMAKE_SOURCE_DIR}/tests/sanitizers/tsan-${wsjt_tsan_scope}.supp"
      wsjt_tsan_scope_suppressions)
    file (GENERATE
      OUTPUT "${wsjt_tsan_suppression_directory}/tsan-${wsjt_tsan_scope}.supp"
      CONTENT "${wsjt_tsan_base_suppressions}\n${wsjt_tsan_scope_suppressions}")
    set (wsjt_tsan_${wsjt_tsan_scope}_options
      "halt_on_error=0:second_deadlock_stack=1:suppressions=${wsjt_tsan_suppression_directory}/tsan-${wsjt_tsan_scope}.supp")
  endforeach ()
endif ()

include (CMake/CompilerFlags.cmake)

# project definitions
add_definitions (-DQT5 -DCMAKE_BUILD -DBIGSYM=1)
if (NOT Boost_USE_STATIC_LIBS)
  add_definitions (-DBOOST_ALL_DYN_LINK)
endif ()
if (CMAKE_HOST_UNIX)
  add_definitions (-DUNIX)
elseif (CMAKE_HOST_WIN32)
  add_definitions (-DWIN32)
endif ()

#
# sub-directories
#
if (EXISTS ${CMAKE_SOURCE_DIR}/samples AND IS_DIRECTORY ${CMAKE_SOURCE_DIR}/samples)
  add_subdirectory (samples)
endif ()
if (WSJT_GENERATE_DOCS)
  add_subdirectory (doc)
endif (WSJT_GENERATE_DOCS)
set (WSJT_OPENMP_FORTRAN_AVAILABLE FALSE)
set (WSJT_OPENMP_FORTRAN_FLAGS "")
# C/C++ OpenMP and Fortran OpenMP can resolve to different runtimes,
# especially on macOS where Apple Clang and GNU Fortran are mixed.
if (OpenMP_Fortran_FOUND)
  set (WSJT_OPENMP_FORTRAN_AVAILABLE TRUE)
  set (WSJT_OPENMP_FORTRAN_FLAGS "${OpenMP_Fortran_FLAGS}")
elseif (CMAKE_Fortran_COMPILER_ID STREQUAL "GNU")
  set (WSJT_OPENMP_FORTRAN_AVAILABLE TRUE)
  set (WSJT_OPENMP_FORTRAN_FLAGS "-fopenmp")
endif ()

string (TOUPPER "${WSJT_FORTRAN_LIBRARY_VARIANTS}" WSJT_FORTRAN_LIBRARY_VARIANTS)
if (NOT WSJT_FORTRAN_LIBRARY_VARIANTS MATCHES "^(AUTO|BOTH|OPENMP_ONLY|NON_OPENMP_ONLY)$")
  message (FATAL_ERROR
    "WSJT_FORTRAN_LIBRARY_VARIANTS must be AUTO, BOTH, OPENMP_ONLY, or NON_OPENMP_ONLY")
endif ()

set (WSJT_EFFECTIVE_FORTRAN_LIBRARY_VARIANTS ${WSJT_FORTRAN_LIBRARY_VARIANTS})
if (WSJT_EFFECTIVE_FORTRAN_LIBRARY_VARIANTS STREQUAL "AUTO")
  if (APPLE)
    set (WSJT_EFFECTIVE_FORTRAN_LIBRARY_VARIANTS BOTH)
  elseif (WSJT_OPENMP_FORTRAN_AVAILABLE)
    set (WSJT_EFFECTIVE_FORTRAN_LIBRARY_VARIANTS BOTH)
  else ()
    set (WSJT_EFFECTIVE_FORTRAN_LIBRARY_VARIANTS NON_OPENMP_ONLY)
  endif ()
endif ()

if (APPLE AND WSJT_EFFECTIVE_FORTRAN_LIBRARY_VARIANTS STREQUAL "OPENMP_ONLY")
  # The macOS app links the non-OpenMP Fortran library while jt9 carries
  # the GNU OpenMP runtime separately, so OPENMP_ONLY would change the
  # runtime boundary that keeps Apple Clang libomp out of the bundle.
  message (FATAL_ERROR "WSJT_FORTRAN_LIBRARY_VARIANTS=OPENMP_ONLY is not supported on macOS")
endif ()
if (WSJT_EFFECTIVE_FORTRAN_LIBRARY_VARIANTS MATCHES "^(BOTH|OPENMP_ONLY)$"
    AND NOT WSJT_OPENMP_FORTRAN_AVAILABLE)
  message (FATAL_ERROR
    "WSJT_FORTRAN_LIBRARY_VARIANTS=${WSJT_FORTRAN_LIBRARY_VARIANTS} requires OpenMP support")
endif ()

set (WSJT_BUILD_FORTRAN_NON_OPENMP FALSE)
set (WSJT_BUILD_FORTRAN_OPENMP FALSE)
if (WSJT_EFFECTIVE_FORTRAN_LIBRARY_VARIANTS MATCHES "^(BOTH|NON_OPENMP_ONLY)$")
  set (WSJT_BUILD_FORTRAN_NON_OPENMP TRUE)
endif ()
if (WSJT_EFFECTIVE_FORTRAN_LIBRARY_VARIANTS MATCHES "^(BOTH|OPENMP_ONLY)$")
  set (WSJT_BUILD_FORTRAN_OPENMP TRUE)
endif ()

# The concrete Fortran library that non-app consumers (utilities, qmap_impl,
# m65impl, tests) should link. These consumers use the non-OpenMP library when
# it exists and the OpenMP one only when it is the single variant built.
# Consumers link the wsjt_fort_common interface target (created once both
# libraries exist) rather than naming this.
set (WSJT_COMMON_FORT_TARGET wsjt_fort)
if (WSJT_EFFECTIVE_FORTRAN_LIBRARY_VARIANTS STREQUAL "OPENMP_ONLY")
  set (WSJT_COMMON_FORT_TARGET wsjt_fort_omp)
endif ()
message (STATUS "Fortran library variants: requested=${WSJT_FORTRAN_LIBRARY_VARIANTS}, effective=${WSJT_EFFECTIVE_FORTRAN_LIBRARY_VARIANTS}")
message (STATUS "Common Fortran target: ${WSJT_COMMON_FORT_TARGET}")
message (STATUS "QMAP: skip=${WSJT_SKIP_QMAP}")

# Internal usage requirements for targets whose own Fortran sources contain
# OpenMP directives. Static libraries keep the runtime dependency link-
# transitive without exporting the compile option to their consumers.
if (WSJT_OPENMP_FORTRAN_AVAILABLE)
  add_library (wsjt_fortran_openmp INTERFACE)
  if (TARGET OpenMP::OpenMP_Fortran AND NOT APPLE)
    target_link_libraries (wsjt_fortran_openmp
      INTERFACE OpenMP::OpenMP_Fortran)
  elseif (WSJT_OPENMP_FORTRAN_FLAGS)
    target_compile_options (wsjt_fortran_openmp INTERFACE
      $<$<COMPILE_LANGUAGE:Fortran>:${WSJT_OPENMP_FORTRAN_FLAGS}>)
    if (APPLE)
      target_link_libraries (wsjt_fortran_openmp INTERFACE
        "${WSJT_MACOS_LIBGOMP_LIBRARY}")
    else ()
      target_link_libraries (wsjt_fortran_openmp INTERFACE
        ${WSJT_OPENMP_FORTRAN_FLAGS})
    endif ()
  endif ()
endif ()

# IC8TEM-Claude (11/12, voce 290, IC8TEM: «mi servono almeno due pacchetti per mac, pacchetti win 7, win 32-64,
# pacchetti linux»): Windows 32 bit (MXE i686). Senza -msse2 -mfpmath=sse gcc a 32 bit usa
# la FPU x87 (precisione a 80 bit, risultati diversi dal 64 bit nei decoder) e niente SSE2 per i vettori. Non a RC:
# windres non conosce queste opzioni.
if (MINGW AND CMAKE_SIZEOF_VOID_P EQUAL 4)
  add_compile_options ("$<$<NOT:$<COMPILE_LANGUAGE:RC>>:-msse2>" "$<$<NOT:$<COMPILE_LANGUAGE:RC>>:-mfpmath=sse>")
endif ()

# IC8TEM-Claude (29/12, voce 816, IC8TEM: «per la 1.18 voglio queste distribuzioni»): su Linux ARM «char» e' senza segno, su
# x86, Windows e Mac (anche Apple Silicon) ha il segno. Il codice nato sui PC (MSHV, WSJT-X, NBMODES) conta sul segno: stessa
# regola dappertutto, cosi' i decoder non cambiano su Raspberry Pi
if (NOT APPLE AND NOT WIN32 AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm)")
  add_compile_options ("$<$<COMPILE_LANGUAGE:C>:-fsigned-char>" "$<$<COMPILE_LANGUAGE:CXX>:-fsigned-char>")
endif ()

# build a library of package functionality (without and optionally with OpenMP support)
add_library (wsjt_cxx STATIC ${wsjt_CSRCS} ${wsjt_CXXSRCS})
target_link_libraries (wsjt_cxx Boost::log_setup ${LIBM_LIBRARIES})
if (UNIX)
  include (CheckCXXSymbolExists)
  check_cxx_symbol_exists (shm_open "sys/mman.h" WSJT_SHM_OPEN_IN_LIBC)
  if (NOT WSJT_SHM_OPEN_IN_LIBC)
    include (CheckLibraryExists)
    check_library_exists (rt shm_open "" WSJT_SHM_OPEN_IN_LIBRT)
    if (NOT WSJT_SHM_OPEN_IN_LIBRT)
      message (FATAL_ERROR "POSIX shared memory requires shm_open in libc or librt")
    endif ()
    target_link_libraries (wsjt_cxx rt)
  endif ()
endif ()

# The same C decoder objects serve the standalone host and both engine archives.
# Keeping them with their Fortran callees avoids cyclic static-library links.
add_library (wsjt_wspr OBJECT ${wspr_decoder_CSRCS})
target_include_directories (wsjt_wspr PRIVATE ${FFTW3_INCLUDE_DIRS})

# build Fortran library routines without and optionally with OpenMP support
if (WSJT_BUILD_FORTRAN_NON_OPENMP)
  set (WSJT_FORTRAN_MODULE_DIR ${CMAKE_BINARY_DIR}/fortran_modules)
  file (MAKE_DIRECTORY ${WSJT_FORTRAN_MODULE_DIR})
  add_library (wsjt_fort STATIC ${wsjt_FSRCS} ${wsjt_jtty_CXXSRCS}
    $<TARGET_OBJECTS:wsjt_wspr>)
  set_target_properties (wsjt_fort
    PROPERTIES
    Fortran_MODULE_DIRECTORY ${WSJT_FORTRAN_MODULE_DIR}
    )
  target_include_directories (wsjt_fort INTERFACE
    $<BUILD_INTERFACE:${WSJT_FORTRAN_MODULE_DIR}>
    )
  target_link_libraries (wsjt_fort PUBLIC wsjt_cxx ${FFTW3_LIBRARIES})
endif ()
if (WSJT_BUILD_FORTRAN_OPENMP)
  set (WSJT_FORTRAN_OPENMP_MODULE_DIR ${CMAKE_BINARY_DIR}/fortran_modules_omp)
  file (MAKE_DIRECTORY ${WSJT_FORTRAN_OPENMP_MODULE_DIR})
  add_library (wsjt_fort_omp STATIC ${wsjt_FSRCS} ${wsjt_jtty_CXXSRCS}
    $<TARGET_OBJECTS:wsjt_wspr>)
  set_target_properties (wsjt_fort_omp
    PROPERTIES
    Fortran_MODULE_DIRECTORY ${WSJT_FORTRAN_OPENMP_MODULE_DIR}
    )
  target_include_directories (wsjt_fort_omp INTERFACE
    $<BUILD_INTERFACE:${WSJT_FORTRAN_OPENMP_MODULE_DIR}>
    )
  target_link_libraries (wsjt_fort_omp
    PUBLIC wsjt_cxx ${FFTW3_LIBRARIES}
    PRIVATE wsjt_fortran_openmp)
endif ()

# Naming a missing target in target_link_libraries does not fail at configure
# time — CMake passes -l<name> to the linker and the failure surfaces later as
# a cryptic link error. Fail loudly here instead, naming the cause.
if (NOT TARGET wsjt_fort AND NOT TARGET wsjt_fort_omp)
  message (FATAL_ERROR
    "No Fortran variant was built (WSJT_FORTRAN_LIBRARY_VARIANTS='${WSJT_FORTRAN_LIBRARY_VARIANTS}', "
    "effective='${WSJT_EFFECTIVE_FORTRAN_LIBRARY_VARIANTS}'). This is an internal build "
    "configuration error.")
endif ()
if (NOT TARGET ${WSJT_COMMON_FORT_TARGET})
  message (FATAL_ERROR
    "Selected common Fortran target '${WSJT_COMMON_FORT_TARGET}' was not built. "
    "This is an internal build configuration error.")
endif ()

# Interface target for non-app consumers. The concrete Fortran archive carries
# its module path plus the C/C++ helper archive it calls into, preserving static
# link order without every consumer repeating wsjt_cxx.
add_library (wsjt_fort_common INTERFACE)
target_link_libraries (wsjt_fort_common INTERFACE ${WSJT_COMMON_FORT_TARGET})

function (wsjt_link_common_fortran tgt)
  target_link_libraries (${tgt} PUBLIC wsjt_fort_common)
endfunction ()

function (wsjt_add_simulator_usage_test tgt usage_pattern)
  if (WSJT_ENABLE_TESTS)
    string (TOLOWER "${tgt}" test_target)
    add_test (
      NAME test_${test_target}_usage
      COMMAND $<TARGET_FILE:${tgt}>
    )
    set_tests_properties (test_${test_target}_usage PROPERTIES
      PASS_REGULAR_EXPRESSION "${usage_pattern}"
      TIMEOUT 10
    )
  endif ()
endfunction ()

# Link the OpenMP Fortran variant onto an app target (jt9, wsjtx).
# Per-app stack/heap sizing stays at the call site.
function (wsjt_link_fortran_openmp tgt)
  target_link_libraries (${tgt} wsjt_fort_omp)
  set_target_properties (${tgt} PROPERTIES
    Fortran_MODULE_DIRECTORY ${WSJT_FORTRAN_OPENMP_MODULE_DIR})
endfunction ()

if (WSJT_ENABLE_TESTS AND EXISTS ${CMAKE_SOURCE_DIR}/tests AND IS_DIRECTORY ${CMAKE_SOURCE_DIR}/tests)
  add_subdirectory (tests)
endif ()

include (CMake/Utils.cmake)
include (CMake/Mshv.cmake)



add_executable (fmtave lib/fmtave.f90)

add_executable (fcal lib/fcal.f90)

add_executable (fmeasure lib/fmeasure.f90)

# build the wsprd WSPR mode decoder driver
generate_version_info (wsprd_VERSION_RESOURCES
  NAME wsprd
  BUNDLE ${PROJECT_BUNDLE_NAME}
  ICON ${WSJTX_ICON_FILE}
  FILE_DESCRIPTION "WSPR mode decoder"
)
# message(STATUS "RC compiler: ${CMAKE_RC_COMPILER}")
#  message(STATUS "RC rule: ${CMAKE_RC_COMPILE_OBJECT}")
#  message(STATUS "wsprd_VERSION_RESOURCES: ${wsprd_VERSION_RESOURCES}")

# wsprd's run over a file and the codec's WSPR calls, over wsjt_wspr's decoder.
# An object library, so its objects precede the archives that resolve its
# references on any link line (wsjt-codec's included).
add_library (wsprd_decode OBJECT ${wsprd_decode_CSRCS})
target_include_directories (wsprd_decode PRIVATE ${FFTW3_INCLUDE_DIRS})

add_executable(wsprd
  ${wsprd_CSRCS}
  $<TARGET_OBJECTS:wsprd_decode>
  $<TARGET_OBJECTS:wsjt_wspr>
  lib/indexx.f90
  lib/wsprd/osdwspr.f90
)

if(WIN32)
  # Attach the generated rc file; the RC rule above will compile it
  target_sources(wsprd PRIVATE ${wsprd_VERSION_RESOURCES})
endif()


target_include_directories (wsprd PRIVATE ${FFTW3_INCLUDE_DIRS})
target_link_libraries (wsprd ${FFTW3_LIBRARIES} ${LIBM_LIBRARIES})



include_directories (${CMAKE_CURRENT_BINARY_DIR})

# As moc files are generated in the binary dir, tell CMake to always
# look for includes there:
set (CMAKE_INCLUDE_CURRENT_DIR ON)

#
# source navigation
#
include (CMake/SourceNavigation.cmake)


# Qt i18n - always include the country generic if any regional variant is included
set (LANGUAGES
  ca				# Catalan
  da				# Danish
  de				# German
  en				# English (we need this to stop
				# translation loaders loading the
				# second preference UI languge, it
				# doesn't need to be populated)
  en_GB				# English UK
  es				# Spanish
  hu				# Hungarian
  it				# Italian
  ja				# Japanese
  #no				# Norwegian
  pl				# Polish
  ru				# Russian
  uk				# Ukrainian
  zh				# Chinese
  zh_TW				# Chinese traditional
  # NBMODES-IC8TEM (L2a, 4/12): lingue nuove dalle traduzioni di JTDX 2.2.160-rc9
  # (tools/import-jtdx-translations.py): parziali, il resto resta in inglese
  et				# Estonian
  fr				# French
  hr				# Croatian
  lv				# Latvian
  pt				# Portuguese
  pt_BR				# Portuguese (Brazil)
  sv				# Swedish
  tr				# Turkish
  # NBMODES-IC8TEM (L2b, voce 45, 9/12): primo gruppo di lingue nuove (set YA-NEC), cataloghi
  # creati con lupdate-qt5; tradotti i menu principali e la vista compatta, il resto in inglese
  cs				# Czech
  el				# Greek
  ko				# Korean
  lt				# Lithuanian
  nb				# Norwegian Bokmål
  nl				# Dutch
  ro				# Romanian
  sk				# Slovak
  # NBMODES-IC8TEM (L2b, voce 45, 9/12): secondo gruppo, si arriva a 37 lingue; ar, he, ur da
  # destra a sinistra (L10nLoader)
  ar				# Arabic
  he				# Hebrew
  hi				# Hindi
  id				# Indonesian
  is				# Icelandic
  th				# Thai
  ur				# Urdu
  # IC8TEM-Claude (23/12, voce 751, IC8TEM: «abbiamo lo sloveno? mi sa di no»): 38 file; plurale con 4 forme
  sl				# Slovenian
  )
foreach (lang_ ${LANGUAGES})
  file (TO_NATIVE_PATH ${CMAKE_SOURCE_DIR}/translations/wsjtx_${lang_}.ts ts_)
  list (APPEND TS_FILES ${ts_})
  # IC8TEM-Claude (4/12, L2a): Qt non ha qtbase_zh.qm ma qtbase_zh_CN.qm (cinese semplificato):
  # si legge quello e si produce comunque qt_zh.qm, il nome che L10nLoader cerca per «zh».
  # zh_TW resta qtbase_zh_TW (mai il semplificato); sv, et, nb, ro, el, lt, hi, id, is, th, ur, sl non hanno qtbase
  # (Qt 5.15 non li traduce): i pulsanti standard stanno nel contesto QPlatformTheme dei loro wsjtx_*.ts (voce 751).
  # I qtbase_*.qm arrivano dal pacchetto MSYS2 mingw-w64-ucrt-x86_64-qt5-translations: se manca,
  # questo ciclo non aggiunge nulla (dialoghi e pulsanti standard di Qt in inglese).
  set (qt_lang_ ${lang_})
  if ("${lang_}" STREQUAL "zh")
    set (qt_lang_ zh_CN)
  endif ()
  # IC8TEM-Claude (9/12, voce 45, L2a): Qt non ha qtbase_pt.qm; per il portoghese europeo si usa il
  # brasiliano (OK, Annulla, Si'/No coincidono quasi sempre) invece di lasciare i pulsanti in inglese.
  if ("${lang_}" STREQUAL "pt")
    set (qt_lang_ pt_BR)
  endif ()
  set (qt_translations_ "${QT_TRANSLATIONS_DIR}/qtbase_${qt_lang_}.qm")
  # IC8TEM-Claude (9/12, voce 45, L2a): se il pacchetto MSYS2 delle traduzioni di Qt non c'e', si
  # prendono i qtbase_*.qm di Qt 5.15 copiati in translations/qtbase (vedi il LEGGIMI li' dentro).
  if (NOT EXISTS "${qt_translations_}")
    set (qt_translations_ "${CMAKE_SOURCE_DIR}/translations/qtbase/qtbase_${qt_lang_}.qm")
  endif ()
  if (EXISTS "${qt_translations_}")
    add_custom_command (
      OUTPUT "${CMAKE_BINARY_DIR}/qt_${lang_}.qm"
      COMMAND ${LCONVERT_EXECUTABLE} -o "${CMAKE_BINARY_DIR}/qt_${lang_}.qm" ${qt_translations_}
      DEPENDS "${qt_translations_}"
      COMMENT "Building required Qt translations for language ${lang_}"
      )
    list (APPEND QM_FILES "${CMAKE_BINARY_DIR}/qt_${lang_}.qm")
  endif ()
endforeach ()
if (UPDATE_TRANSLATIONS)
  message (STATUS "UPDATE_TRANSLATIONS option is set.")
  qt5_create_translation (
    QM_FILES ${wsjt_qt_UISRCS} ${wsjtx_UISRCS} ${wsjt_qt_CXXSRCS} ${wsjtx_CXXSRCS}
    # IC8TEM-Claude (4/12, L2a): anche il file aggiunto sotto con target_sources (testi della scheda QSO)
    widgets/mainwindow_qso.cpp
    widgets/NbmIqSource.cpp widgets/NbmIqPrograms.cpp   # voce 709: libreria nbm_iq_source
    ${TS_FILES}
    OPTIONS -I${CMAKE_CURRENT_SOURCE_DIR}
    )
else ()
  qt5_add_translation (QM_FILES ${TS_FILES})
endif ()
add_custom_target (translations DEPENDS ${QM_FILES})
set_property (DIRECTORY PROPERTY CLEAN_NO_CUSTOM TRUE)

# embedded resources
function (add_resources resources path)
  foreach (resource_file_ ${ARGN})
    get_filename_component (name_ ${resource_file_} NAME)
    if (IS_ABSOLUTE "${resource_file_}")
      file (TO_NATIVE_PATH ${resource_file_} source_)
    else ()
      file (TO_NATIVE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/${resource_file_} source_)
    endif ()
    file (TO_NATIVE_PATH ${path}/${name_} dest_)
    set (resources_ "${resources_}\n    <file alias=\"${dest_}\">${source_}</file>")
    set (${resources} ${${resources}}${resources_} PARENT_SCOPE)
  endforeach (resource_file_ ${ARGN})
endfunction (add_resources resources path)

add_resources (wsjtx_RESOURCES "" ${TOP_LEVEL_RESOURCES})
add_resources (wsjtx_RESOURCES /Palettes ${PALETTE_FILES})
add_resources (wsjtx_RESOURCES /Translations ${QM_FILES})

configure_file (wsjtx.qrc.in wsjtx.qrc @ONLY)

# UI generation
qt5_wrap_ui (wsjt_qt_GENUISRCS ${wsjt_qt_UISRCS})
qt5_wrap_ui (wsjtx_GENUISRCS ${wsjtx_UISRCS})

# Resource generation
qt5_add_resources (wsjtx_RESOURCES_RCC
  ${CMAKE_BINARY_DIR}/wsjtx.qrc
  contrib/QDarkStyleSheet/qdarkstyle/style.qrc
  fonts/nbm_fonts.qrc
  style/nbm_style.qrc
  manual/nbm_manual.qrc
  defaults/nbm_defaults.qrc
  )

# AX COM servers
if (WIN32)
  if (NBM_OMNIRIG_PREGEN_DIR)
    # IC8TEM-Claude (11/12, voce 290, IC8TEM: «mi servono almeno due pacchetti per mac, pacchetti win 7, win 32-64,
    # pacchetti linux»): stessi nomi e stessa
    # cartella che darebbe wrap_ax_server, cosi' #include "OmniRig.h" in OmniRigTransceiver.hpp non cambia.
    foreach (_nbm_ax OmniRig.h OmniRig.cpp)
      if (NOT EXISTS "${NBM_OMNIRIG_PREGEN_DIR}/${_nbm_ax}")
        message (FATAL_ERROR "NBM_OMNIRIG_PREGEN_DIR: ${NBM_OMNIRIG_PREGEN_DIR}/${_nbm_ax} not found")
      endif ()
      configure_file ("${NBM_OMNIRIG_PREGEN_DIR}/${_nbm_ax}" "${CMAKE_CURRENT_BINARY_DIR}/${_nbm_ax}" COPYONLY)
    endforeach ()
    set (GENAXSRCS "${CMAKE_CURRENT_BINARY_DIR}/OmniRig.cpp")
    message (STATUS "Using pre-generated OmniRig sources from ${NBM_OMNIRIG_PREGEN_DIR}")
  else ()
    include (QtAxMacros)
    wrap_ax_server (GENAXSRCS ${AXSERVERSRCS})
  endif ()
endif (WIN32)

#
# targets dependent on Qt
#

# build a library for the QCustomPlot widget
add_library (qcp STATIC ${qcp_CXXSRCS})
wsjt_enable_qt_automoc (qcp)
target_include_directories (qcp PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/qcustomplot-source>)
target_link_libraries (qcp Qt5::Widgets Qt5::PrintSupport)

# build a library of package Qt functionality
add_library (wsjt_qt STATIC ${wsjt_qt_CXXSRCS} ${wsjt_qt_GENUISRCS} ${GENAXSRCS}
  DecoderDiagnostics.cpp)
wsjt_enable_qt_automoc (wsjt_qt)
# set wsjtx_udp exports to static variants
target_compile_definitions (wsjt_qt PUBLIC UDP_STATIC_DEFINE)
target_link_libraries (wsjt_qt Hamlib::Hamlib Boost::log qcp Qt5::Widgets Qt5::Network Qt5::Multimedia Qt5::SerialPort Qt5::Sql Qt5::WebSockets Qt5::Concurrent)
if (WIN32)
  target_link_libraries (wsjt_qt Qt5::AxContainer Qt5::AxBase)
endif (WIN32)

# build a library of WSJT Qt multimedia components
add_library (wsjt_qtmm STATIC ${wsjt_qtmm_CXXSRCS} ${wsjt_qtmm_GENUISRCS})
wsjt_enable_qt_automoc (wsjt_qtmm)
target_link_libraries (wsjt_qtmm Qt5::Multimedia)

# build the jt9 slow mode decoder driver
generate_version_info (jt9_VERSION_RESOURCES
  NAME jt9
  BUNDLE ${PROJECT_BUNDLE_NAME}
  ICON ${WSJTX_ICON_FILE}
  FILE_DESCRIPTION "jt9 - NBMODES-IC8TEM slow mode decoder"
  )

add_executable (record_time_signal Audio/tools/record_time_signal.cpp)
wsjt_enable_qt_automoc (record_time_signal)
target_link_libraries (record_time_signal wsjt_cxx wsjt_qtmm wsjt_qt)

add_executable (jt9 ${jt9_FSRCS} ${jt9_VERSION_RESOURCES})

if (TARGET test_streaming_consumers)
  add_dependencies (test_streaming_consumers wsjt-codec)
endif ()

# IC8TEM-Claude (5/12, S4): il collaudo rtl_tcp decodifica con jt9 (NBM_DECODER), che va costruito prima
if (TARGET test_nbm_rtltcp_collaudo)
  add_dependencies (test_nbm_rtltcp_collaudo jt9)
endif ()

if (WSJT_BUILD_UTILS)
  add_executable (ft8sim lib/ft8/ft8sim.f90 lib/print_version.c ${jt9_VERSION_RESOURCES})
  wsjt_link_common_fortran (ft8sim)
  wsjt_add_simulator_usage_test (ft8sim "Usage:[ ]+ft8sim")
endif ()

if (WSJT_ENABLE_TESTS)
  string (REPLACE "." "\\." wsjtx_version_pattern "${wsjtx_VERSION}")
  foreach (program jt9 wsjt-codec)
    add_test (NAME test_${program}_version COMMAND $<TARGET_FILE:${program}> --version)
    set (shown_name ${program})
    if (program STREQUAL "jt9")
      set (shown_name ${NBM_DECODER_OUTPUT_NAME})   # NBMODES-IC8TEM
    endif ()
    set_tests_properties (test_${program}_version PROPERTIES
      PASS_REGULAR_EXPRESSION "^${shown_name} ${wsjtx_version_pattern} \\(revision ([0-9a-f]+(-dirty)?|unavailable)\\)"
      )
  endforeach ()
  add_test (NAME test_jt9_cli_validation
    COMMAND ${CMAKE_COMMAND} -DJT9=$<TARGET_FILE:jt9>
            -DWSJT_CODEC=$<TARGET_FILE:wsjt-codec>
            -P ${CMAKE_SOURCE_DIR}/tests/unit/jt9/test_jt9_cli_validation.cmake)
  add_test (NAME test_jt9_stream_option
    COMMAND ${CMAKE_COMMAND} -DJT9=$<TARGET_FILE:jt9> -DWSJT_CODEC=$<TARGET_FILE:wsjt-codec>
            -DWORK_DIR=${CMAKE_BINARY_DIR}/Testing/StreamOption
            -P ${CMAKE_SOURCE_DIR}/tests/unit/jt9/test_jt9_stream_option.cmake)
  # Source archives omit samples/.
  if (EXISTS "${CMAKE_SOURCE_DIR}/samples/FT8/210703_133430.wav")
    add_test (NAME test_jt9_partner_default
      COMMAND ${CMAKE_COMMAND} -DJT9=$<TARGET_FILE:jt9> -DWSJT_CODEC=$<TARGET_FILE:wsjt-codec>
              -DSAMPLE=${CMAKE_SOURCE_DIR}/samples/FT8/210703_133430.wav
              -DWORK_DIR=${CMAKE_BINARY_DIR}/Testing/PartnerDefault
              -P ${CMAKE_SOURCE_DIR}/tests/unit/jt9/test_jt9_partner_default.cmake)
    set_tests_properties (test_jt9_partner_default PROPERTIES
      LABELS "decoder;ft8;integration" TIMEOUT 120)
    if (WSJT_ENABLE_TSAN)
      set_tests_properties (test_jt9_partner_default PROPERTIES
        ENVIRONMENT "TSAN_OPTIONS=${wsjt_tsan_fortran_options}")
    endif ()
  endif ()

  if (EXISTS "${CMAKE_SOURCE_DIR}/samples/MSK144/181211_120800.wav" AND
      EXISTS "${CMAKE_SOURCE_DIR}/samples/MSK144/181211_120500.wav")
    add_test (NAME test_jt9_msk144_wav
      COMMAND ${CMAKE_COMMAND} -DJT9=$<TARGET_FILE:jt9> -DWSJT_CODEC=$<TARGET_FILE:wsjt-codec>
              -DSOURCE_DIR=${CMAKE_SOURCE_DIR}
              -DWORK_DIR=${CMAKE_BINARY_DIR}/Testing/Msk144Wav
              -DSAMPLE=${CMAKE_SOURCE_DIR}/samples/MSK144/181211_120800.wav
              -DSECOND_SAMPLE=${CMAKE_SOURCE_DIR}/samples/MSK144/181211_120500.wav
              -P ${CMAKE_SOURCE_DIR}/tests/integration/jt9/test_msk144_wav.cmake)
    set_tests_properties (test_jt9_msk144_wav PROPERTIES
      LABELS "decoder;msk144;integration" TIMEOUT 400)
    if (WSJT_ENABLE_TSAN)
      set_tests_properties (test_jt9_msk144_wav PROPERTIES
        ENVIRONMENT "TSAN_OPTIONS=${wsjt_tsan_fortran_options}")
    endif ()
  else ()
    set (missing_msk144_samples)
    foreach (msk144_sample IN ITEMS 181211_120800.wav 181211_120500.wav)
      if (NOT EXISTS "${CMAKE_SOURCE_DIR}/samples/MSK144/${msk144_sample}")
        list (APPEND missing_msk144_samples "samples/MSK144/${msk144_sample}")
      endif ()
    endforeach ()
    list (JOIN missing_msk144_samples ", " missing_msk144_samples)
    message (STATUS "Skipping test_jt9_msk144_wav: missing optional recordings: ${missing_msk144_samples}")
  endif ()

  find_package (Python3 COMPONENTS Interpreter QUIET)
  if (Python3_Interpreter_FOUND)
    add_test (NAME test_jt65_stream
      COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_SOURCE_DIR}/tests/integration/jt65/check_stream.py
        $<TARGET_FILE:wsjt-codec>
        ${CMAKE_SOURCE_DIR}/test/wav_to_stream_harness.py
        ${CMAKE_BINARY_DIR}/tests/unit/decoder_engine/jt65-engine.wav
        ${CMAKE_BINARY_DIR}/Testing/Jt65Stream)
    set_tests_properties (test_jt65_stream PROPERTIES
      FIXTURES_REQUIRED jt65_engine_wav TIMEOUT 75 LABELS "decoder;jt65;integration")
    # A pseudo-terminal on stdin; the WAV cases need samples/, which source archives omit.
    if (APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
      set (codec_terminal_sample "")
      if (EXISTS "${CMAKE_SOURCE_DIR}/samples/FT8/210703_133430.wav")
        set (codec_terminal_sample "${CMAKE_SOURCE_DIR}/samples/FT8/210703_133430.wav")
      endif ()
      add_test (NAME test_wsjt_codec_terminal
        COMMAND ${Python3_EXECUTABLE}
          ${CMAKE_SOURCE_DIR}/tests/unit/jt9/test_wsjt_codec_terminal.py
          $<TARGET_FILE:wsjt-codec>
          $<TARGET_FILE:jt9>
          ${CMAKE_BINARY_DIR}/Testing/CodecTerminal
          ${codec_terminal_sample})
      set_tests_properties (test_wsjt_codec_terminal PROPERTIES
        LABELS "streaming;integration" TIMEOUT 300)
      if (WSJT_ENABLE_TSAN)
        set_tests_properties (test_wsjt_codec_terminal PROPERTIES
          ENVIRONMENT "TSAN_OPTIONS=${wsjt_tsan_fortran_options}")
      endif ()
    endif ()
  endif ()
  add_subdirectory (tests/integration/codec_examples)

  # Golden output is pinned to the required GNU/Linux x86-64 decoder path.
  if (EXISTS "${CMAKE_SOURCE_DIR}/samples" AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND
      CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")
    # mode_args is one or more jt9 flags (e.g. -8, or --q65 -p 30 -f 1000 -d 3).
    # $<SEMICOLON> protects the list separators through the single -DMODE=...
    # COMMAND argument; compare_decoder_output.cmake expands ${MODE} unquoted
    # so it splits back into separate jt9 arguments on the far side.
    function (wsjt_add_jt9_golden_test test_name sample expected)
      set (mode_args ${ARGN})
      string (REPLACE ";" "$<SEMICOLON>" mode_args "${mode_args}")
      set (work_dir "${CMAKE_BINARY_DIR}/Testing/Golden/${test_name}")
      file (MAKE_DIRECTORY "${work_dir}")
      add_test (NAME ${test_name}
        COMMAND ${CMAKE_COMMAND}
          -DJT9=$<TARGET_FILE:jt9>
          "-DMODE=${mode_args}"
          -DSAMPLE=${CMAKE_SOURCE_DIR}/${sample}
          -DEXPECTED=${CMAKE_SOURCE_DIR}/${expected}
          -DWORK_DIR=${work_dir}
          -DSOURCE_DIR=${CMAKE_SOURCE_DIR}
          -P ${CMAKE_SOURCE_DIR}/tests/integration/jt9/compare_decoder_output.cmake)
      set_tests_properties (${test_name} PROPERTIES
        LABELS "decoder;golden;integration"
        TIMEOUT 120)
      if (WSJT_ENABLE_TSAN)
        set_tests_properties (${test_name} PROPERTIES
          ENVIRONMENT "TSAN_OPTIONS=${wsjt_tsan_fortran_options}")
      endif ()
    endfunction ()

    wsjt_add_jt9_golden_test (
      test_jt9_golden_ft8_210703_133430
      samples/FT8/210703_133430.wav
      test/fixtures/ft8_210703_133430.expected.txt
      -8)
    if (WSJT_BUILD_FORTRAN_OPENMP)
      function (wsjt_add_jt9_mtd_golden_test test_name processors mtd_workers
          decode_cycles fft_threads)
        set (options CONSECUTIVE_PERIODS)
        set (one_value_args MY_CALL DX_CALL QSO_FREQUENCY QSO_PROGRESS)
        cmake_parse_arguments (MTD_TEST "${options}" "${one_value_args}" "" ${ARGN})
        set (work_dir "${CMAKE_BINARY_DIR}/Testing/Golden/${test_name}")
        file (MAKE_DIRECTORY "${work_dir}")
        add_test (NAME ${test_name}
          COMMAND ${CMAKE_COMMAND}
            -DJT9=$<TARGET_FILE:jt9>
            -DSAMPLE=${CMAKE_SOURCE_DIR}/samples/FT8/210703_133430.wav
            -DEXPECTED=${CMAKE_SOURCE_DIR}/test/fixtures/ft8_210703_133430_mtd.expected.txt
            -DWORK_DIR=${work_dir}
            -DSOURCE_DIR=${CMAKE_SOURCE_DIR}
            -DMTD_WORKERS=${mtd_workers}
            -DDECODE_CYCLES=${decode_cycles}
            -DFFT_THREADS=${fft_threads}
            -DCONSECUTIVE_PERIODS=${MTD_TEST_CONSECUTIVE_PERIODS}
            -DMY_CALL=${MTD_TEST_MY_CALL}
            -DDX_CALL=${MTD_TEST_DX_CALL}
            -DQSO_FREQUENCY=${MTD_TEST_QSO_FREQUENCY}
            -DQSO_PROGRESS=${MTD_TEST_QSO_PROGRESS}
            -P ${CMAKE_SOURCE_DIR}/tests/integration/jt9/compare_mtd_messages.cmake)
        set_tests_properties (${test_name} PROPERTIES
          LABELS "decoder;golden;integration;mtd"
          PROCESSORS ${processors}
          TIMEOUT 120)
        if (WSJT_ENABLE_TSAN)
          set_tests_properties (${test_name} PROPERTIES
            ENVIRONMENT "TSAN_OPTIONS=${wsjt_tsan_fortran_options}")
        endif ()
      endfunction ()

      if (WSJT_ENABLE_TSAN)
        # One decode cycle covers the same full sample and golden message set
        # while keeping the instrumented two-worker synchronization bounded.
        wsjt_add_jt9_mtd_golden_test (
          test_jt9_mtd_ft8_210703_133430_tsan 2 2 1 1)
        # Reusing the sample in one process carries decoded messages into the
        # next period and exercises signal-directed and QSO-state concurrency.
        wsjt_add_jt9_mtd_golden_test (
          test_jt9_mtd_ft8_prior_period_qso_tsan 2 2 1 1
          CONSECUTIVE_PERIODS
          MY_CALL K1JT
          DX_CALL HA0DU
          QSO_FREQUENCY 590
          QSO_PROGRESS 1)
        set_tests_properties (test_jt9_mtd_ft8_prior_period_qso_tsan PROPERTIES
          TIMEOUT 360)
      else ()
        wsjt_add_jt9_mtd_golden_test (
          test_jt9_mtd_ft8_210703_133430 4 4 3 3)
        # Keep the stateful path covered in ordinary OpenMP builds as well as
        # sanitizer builds.
        wsjt_add_jt9_mtd_golden_test (
          test_jt9_mtd_ft8_prior_period_qso 4 4 1 1
          CONSECUTIVE_PERIODS
          MY_CALL K1JT
          DX_CALL HA0DU
          QSO_FREQUENCY 590
          QSO_PROGRESS 1)
        wsjt_add_jt9_mtd_golden_test (
          test_jt9_mtd_ft8_210703_133430_limited_team 2 4 3 3)
        # The -N 4 request requires at least three visible processors for this
        # limit to reduce the runtime team.
        set_tests_properties (test_jt9_mtd_ft8_210703_133430_limited_team PROPERTIES
          ENVIRONMENT "OMP_THREAD_LIMIT=2")
      endif ()
    endif ()
    wsjt_add_jt9_golden_test (
      test_jt9_golden_jt9_130418_1742
      samples/JT9/130418_1742.wav
      test/fixtures/jt9_130418_1742.expected.txt
      -9)
    wsjt_add_jt9_golden_test (
      test_jt9_golden_q65_30a_201203_024000
      samples/Q65/30A_Ionoscatter_6m/201203_024000.wav
      test/fixtures/q65_30a_201203_024000.expected.txt
      --q65 -p 30 -f 1000 -d 3)
    wsjt_add_jt9_golden_test (
      test_jt9_golden_q65_300a_201210_0505
      samples/Q65/300A_Optical_Scatter/201210_0505.wav
      test/fixtures/q65_300a_201210_0505.expected.txt
      --q65 -p 300 -f 1000 -d 3)
    set_tests_properties (test_jt9_golden_q65_300a_201210_0505 PROPERTIES
      COST 18)
    wsjt_add_jt9_golden_test (
      test_jt9_golden_q65_60d_201212_1838
      samples/Q65/60D_EME_10GHz/201212_1838.wav
      test/fixtures/q65_60d_201212_1838.expected.txt
      --q65 -b D -p 60 -f 1000 -d 3)
    wsjt_add_jt9_golden_test (
      test_jt9_golden_msk144_181211_120800
      samples/MSK144/181211_120800.wav
      test/fixtures/msk144_181211_120800.expected.txt
      --msk144 -p 15 -f 1500 -F 50 -d 3)
    wsjt_add_jt9_golden_test (
      test_jt9_golden_fst4_210115_0058
      samples/FST4+FST4W/210115_0058.wav
      test/fixtures/fst4_210115_0058.expected.txt
      --fst4 -p 60 -f 1331 -L 1000 -H 1400 -d 3)
    wsjt_add_jt9_golden_test (
      test_jt9_golden_fst4w_201230_0300
      samples/FST4+FST4W/201230_0300.wav
      test/fixtures/fst4w_201230_0300.expected.txt
      --fst4w -p 1800 -f 1433 -F 100 -d 3)
    wsjt_add_jt9_golden_test (
      test_jt9_golden_ft4_000000_000002
      samples/FT4/000000_000002.wav
      test/fixtures/ft4_000000_000002.expected.txt
      --ft4 -d 3)
    # IC8TEM-Claude (29/12, voce 814): segnale FT4 con DT +1,3 s, prima fuori dalla ricerca
    wsjt_add_jt9_golden_test (
      test_jt9_golden_ft4_ritardo
      test/fixtures/ft4_ritardo_000000_000003.wav
      test/fixtures/ft4_ritardo_000000_000003.expected.txt
      --ft4 -d 3)
    wsjt_add_jt9_golden_test (
      test_jt9_golden_jt65_000000_0004
      samples/JT65/JT65B/000000_0004.wav
      test/fixtures/jt65_000000_0004.expected.txt
      --jt65 -b B -f 1700 -d 3)
    wsjt_add_jt9_golden_test (
      test_jt9_golden_jt4_OK1KIR_141105_175700
      samples/JT4/JT4F/OK1KIR_141105_175700.WAV
      test/fixtures/jt4_OK1KIR_141105_175700.expected.txt
      --jt4 -b F -f 1200 -d 3)

    # WSPR decodes via the standalone wsprd binary, not jt9. -a isolates its
    # writable side files (wspr_wisdom.dat, ALL_WSPR.TXT, wspr_spots.txt,
    # wspr_timer.out, hashtable.txt) in the per-test work dir; confirmed this
    # doesn't affect stdout.
    # [OPTIONS <option>...] are wsprd's options before -a and [DIAL <MHz>] its -f
    # after -a, as WSJT-X gives them. SIDE_FILES runs wsprd in a fresh data
    # directory and compares ALL_WSPR.TXT, wspr_spots.txt and hashtable.txt as
    # well. [GENERATE <seed> <message> <Hz> <snr> <start> SHA256 <hex>]:
    # wspr_test_audio writes <sample>, a file name in the work dir, which must
    # have that SHA-256.
    function (wsjt_add_wsprd_golden_test test_name sample expected)
      cmake_parse_arguments (WSPRD_TEST "SIDE_FILES" "DIAL;SHA256" "OPTIONS;GENERATE" ${ARGN})
      set (work_dir "${CMAKE_BINARY_DIR}/Testing/Golden/${test_name}")
      file (MAKE_DIRECTORY "${work_dir}")
      set (sample_path "${CMAKE_SOURCE_DIR}/${sample}")
      set (extra_args "")
      if (WSPRD_TEST_OPTIONS)
        string (REPLACE ";" "$<SEMICOLON>" options "${WSPRD_TEST_OPTIONS}")
        list (APPEND extra_args "-DOPTIONS=${options}")
      endif ()
      if (WSPRD_TEST_DIAL)
        list (APPEND extra_args -DDIAL=${WSPRD_TEST_DIAL})
      endif ()
      if (WSPRD_TEST_SIDE_FILES)
        list (APPEND extra_args -DSIDE_FILES=ON)
      endif ()
      if (WSPRD_TEST_GENERATE)
        set (sample_path "${work_dir}/${sample}")
        string (REPLACE ";" "$<SEMICOLON>" audio_args "${WSPRD_TEST_GENERATE}")
        list (APPEND extra_args
          -DAUDIO=$<TARGET_FILE:wspr_test_audio>
          "-DAUDIO_ARGS=${audio_args}"
          -DAUDIO_SHA256=${WSPRD_TEST_SHA256})
      endif ()
      add_test (NAME ${test_name}
        COMMAND ${CMAKE_COMMAND}
          -DWSPRD=$<TARGET_FILE:wsprd>
          -DSAMPLE=${sample_path}
          -DEXPECTED=${CMAKE_SOURCE_DIR}/${expected}
          -DWORK_DIR=${work_dir}
          ${extra_args}
          -P ${CMAKE_SOURCE_DIR}/tests/integration/wsprd/compare_wsprd_output.cmake)
      set_tests_properties (${test_name} PROPERTIES
        LABELS "decoder;golden;integration"
        TIMEOUT 120)
      if (WSPRD_TEST_GENERATE AND WSJT_ENABLE_TSAN)
        set_tests_properties (${test_name} PROPERTIES
          ENVIRONMENT "TSAN_OPTIONS=${wsjt_tsan_fortran_options}")
      endif ()
    endfunction ()

    wsjt_add_wsprd_golden_test (
      test_wsprd_golden_150426_0918
      samples/WSPR/150426_0918.wav
      test/fixtures/wspr_150426_0918.expected.txt)
    # WSJT-X's three depths (widgets/mainwindow.cpp) on the sample, and on a
    # generated type 2 period that -qB does not decode because -q tries one time
    # offset per candidate; more would decode it.
    foreach (depth 1 2 3)
      if (depth EQUAL 1)
        set (depth_options -qB)
      elseif (depth EQUAL 2)
        set (depth_options -C 500 -o 4)
      else ()
        set (depth_options -C 500 -o 4 -d)
      endif ()
      wsjt_add_wsprd_golden_test (
        test_wsprd_golden_150426_0918_d${depth}
        samples/WSPR/150426_0918.wav
        test/fixtures/wspr_150426_0918_d${depth}.expected.txt
        SIDE_FILES DIAL 14.0956 OPTIONS ${depth_options})
      if (TARGET wspr_test_audio)
        wsjt_add_wsprd_golden_test (
          test_wsprd_golden_generated_261116_0016_d${depth}
          261116_0016.wav
          test/fixtures/wspr_generated_261116_0016_d${depth}.expected.txt
          SIDE_FILES DIAL 14.0956 OPTIONS ${depth_options}
          GENERATE 4 "PJ4/W9XYZ 23" 1500 -29 1
          SHA256 d43d243f65b7cafefaa3be5f6da3bd0310f8e959fc7c8e76cc8455cdc204d824)
      endif ()
    endforeach ()
  # Source archives omit samples/ (export-ignore), so decoder tests need a checkout.
  elseif (EXISTS "${CMAKE_SOURCE_DIR}/samples")
    set (jt9_smoke_work_dir
      "${CMAKE_BINARY_DIR}/Testing/Smoke/test_jt9_ft8_callback_smoke")
    file (MAKE_DIRECTORY "${jt9_smoke_work_dir}")
    add_test (NAME test_jt9_ft8_callback_smoke
      COMMAND ${CMAKE_COMMAND}
        -DJT9=$<TARGET_FILE:jt9>
        -DSAMPLE=${CMAKE_SOURCE_DIR}/samples/FT8/210703_133430.wav
        -DEXPECTED_MESSAGE=CQ\ F5RXL\ IN94
        -DWORK_DIR=${jt9_smoke_work_dir}
        -DSOURCE_DIR=${CMAKE_SOURCE_DIR}
        -P ${CMAKE_SOURCE_DIR}/tests/integration/jt9/smoke_decoder_callback.cmake)
    set_tests_properties (test_jt9_ft8_callback_smoke PROPERTIES
      LABELS "decoder;ft8;integration"
      TIMEOUT 120)
  endif ()

  if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set (WSJT_READELF "${CMAKE_READELF}")
    if (NOT WSJT_READELF)
      find_program (WSJT_READELF NAMES readelf llvm-readelf)
    endif ()
    if (NOT WSJT_READELF)
      message (FATAL_ERROR
        "readelf is required to verify that jt9 has a non-executable stack")
    endif ()
    add_test (NAME test_jt9_non_executable_stack
      COMMAND ${CMAKE_COMMAND}
        -DREADELF=${WSJT_READELF}
        -DEXECUTABLE=$<TARGET_FILE:jt9>
        -P ${CMAKE_SOURCE_DIR}/tests/integration/jt9/verify_elf_stack.cmake)
    set_tests_properties (test_jt9_non_executable_stack PROPERTIES
      LABELS "build;elf;security"
      TIMEOUT 30)
  endif ()
endif ()

if (WSJT_BUILD_FORTRAN_OPENMP)
  wsjt_link_fortran_openmp (jt9)
  target_link_libraries (jt9 wsjt_cxx)
  if (WIN32)
    set_property (TARGET jt9 APPEND_STRING PROPERTY
      LINK_FLAGS " -Wl,--stack,16777216")
  endif ()
else ()
  target_link_libraries (jt9 wsjt_fort wsjt_cxx)
endif ()

# Build wsjt-codec with shared-memory worker mode disabled.
generate_version_info (wsjt_codec_VERSION_RESOURCES
  NAME wsjt-codec
  BUNDLE ${PROJECT_BUNDLE_NAME}
  ICON ${WSJTX_ICON_FILE}
  FILE_DESCRIPTION "wsjt-codec - NBMODES-IC8TEM Qt-free stream codec"
  )
add_executable (wsjt-codec ${wsjt_codec_FSRCS} ${wsjt_codec_VERSION_RESOURCES})
target_compile_definitions (wsjt-codec PRIVATE JT9_PROGRAM_NAME=\"wsjt-codec\")
# wsjt-codec shares jt9's Fortran module directory (fortran_modules_omp) so it
# can READ the modules emitted by wsjt_fort_omp (streaming_emit, etc.). Of its
# own sources only streaming_decode.f90, streaming_jtty_review.f90 and
# streaming_wspr.f90 are modules, names no library module has, so sharing the
# dir is collision-free.
if (WSJT_BUILD_FORTRAN_OPENMP)
  wsjt_link_fortran_openmp (wsjt-codec)
  if (WIN32)
    set_property (TARGET wsjt-codec APPEND_STRING PROPERTY
      LINK_FLAGS " -Wl,--stack,16777216")
  endif ()
  target_link_libraries (wsjt-codec wsjt_cxx)
else ()
  target_link_libraries (wsjt-codec wsjt_fort wsjt_cxx)
endif ()
# lib/stream_stdin.c reads stdin on its own thread.
find_package (Threads REQUIRED)
target_link_libraries (wsjt-codec Threads::Threads)
# WSPR decodes through wsprd_decode (lib/wsprd/wsprd_decode.h), over the
# decoder the Fortran archive holds (wsjt_wspr).
target_link_libraries (wsjt-codec wsprd_decode)

if (WSJT_ENABLE_TESTS AND (APPLE OR CMAKE_SYSTEM_NAME STREQUAL "Linux"))
  if (APPLE)
    find_program (WSJT_OTOOL NAMES otool)
    set (wsjt_library_lister "${WSJT_OTOOL}")
  else ()
    set (wsjt_library_lister "${WSJT_READELF}")
  endif ()
  if (NOT wsjt_library_lister)
    message (FATAL_ERROR "otool or readelf is required to verify the libraries programs load")
  endif ()
  foreach (program wsjt-codec ft4sim)
    if (TARGET ${program})
      add_test (NAME test_${program}_loads_only_used_libraries
        COMMAND ${CMAKE_COMMAND}
          -DLISTER=${wsjt_library_lister}
          -DEXECUTABLE=$<TARGET_FILE:${program}>
          -P ${CMAKE_SOURCE_DIR}/tests/integration/jt9/verify_loaded_libraries.cmake)
      set_tests_properties (test_${program}_loads_only_used_libraries PROPERTIES
        LABELS "build;linking"
        TIMEOUT 30)
    endif ()
  endforeach ()
endif ()

find_package (Portaudio REQUIRED)
# IC8TEM-Claude (29/12, voce 813, IC8TEM: «sia in map65, sia in qmap deve partire un popup»): fonte e polarizzazione, una volta
# sola per i due programmi. MAP65 e' in C++14: qui serve il 17, percio' una libreria
add_library (nbm_iq_source STATIC widgets/NbmIqSource.cpp widgets/NbmIqSource.hpp widgets/NbmIqPrograms.cpp)
wsjt_enable_qt_automoc (nbm_iq_source)
target_include_directories (nbm_iq_source PUBLIC ${CMAKE_SOURCE_DIR})
target_link_libraries (nbm_iq_source Qt5::Widgets Qt5::Network)
if (WIN32)
  target_link_libraries (nbm_iq_source iphlpapi ws2_32)
endif ()
add_subdirectory (map65)
if (TARGET map65)
  wsjt_enable_qt_automoc (map65)
endif ()

add_subdirectory (mskmap)   # IC8TEM-Claude (29/12, voce 820)

if (NOT WSJT_SKIP_QMAP)
  add_subdirectory (qmap)
endif ()
if (TARGET qmap)
  wsjt_enable_qt_automoc (qmap)
endif ()

# build the main application
generate_version_info (wsjtx_VERSION_RESOURCES
  NAME wsjtx
  BUNDLE ${PROJECT_BUNDLE_NAME}
  ICON ${WSJTX_ICON_FILE}
  FILE_DESCRIPTION "NBMODES-IC8TEM"
  )

# Embed a Windows application manifest declaring per-monitor V2 DPI
# awareness. Without it, Windows treats wsjtx.exe as DPI-unaware and
# applies legacy bitmap-stretching scaling on high-DPI displays —
# fonts/widgets appear larger than locally-built (MSVC) executables
# which auto-embed a manifest. Resource ID 1, type RT_MANIFEST (24).
set (wsjtx_PLATFORM_RESOURCES)
if (WIN32)
  set (WSJTX_MANIFEST_PATH "${CMAKE_CURRENT_SOURCE_DIR}/wsjtx.exe.manifest")
  configure_file (
    "${CMAKE_CURRENT_SOURCE_DIR}/CMake/Modules/wsjtx-manifest.rc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/wsjtx-manifest.rc"
    @ONLY
    )
  list (APPEND wsjtx_PLATFORM_RESOURCES
    "${CMAKE_CURRENT_BINARY_DIR}/wsjtx-manifest.rc")
endif (WIN32)

add_executable (wsjtx MACOSX_BUNDLE
  ${wsjtx_CXXSRCS}
  ${wsjtx_GENUISRCS}
  ${WSJTX_ICON_FILE}
  ${wsjtx_RESOURCES_RCC}
  ${wsjtx_VERSION_RESOURCES}
  ${wsjtx_PLATFORM_RESOURCES}
  ${wsjtx_BUNDLE_DATA_FILES}
  )

add_dependencies (wsjtx jt9 wsprd)
wsjt_enable_qt_automoc (wsjtx)
target_sources (wsjtx PRIVATE widgets/mainwindow_qso.cpp)

if (WSJT_ENABLE_TESTS)
  target_sources (wsjtx PRIVATE widgets/mainwindow_qso_test.cpp WaitFeaturesApplicationTestController.cpp
    OperatingBandApplicationTestController.cpp)
  target_compile_definitions (wsjtx PRIVATE WSJT_ENABLE_LIVE_AUDIO_TEST=1)
  add_test (NAME test_wsjtx_best_sp
    COMMAND $<TARGET_FILE:wsjtx> --best-sp-test --rig-name CTEST-BEST-SP)
  set_tests_properties (test_wsjtx_best_sp PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_best_sp"
    LABELS "gui;ft4;integration"
    PROCESSORS 1
    TIMEOUT 30)
  add_test (NAME test_wsjtx_wait_features
    COMMAND $<TARGET_FILE:wsjtx> --wait-features-test --rig-name CTEST-WAIT-FEATURES)
  set_tests_properties (test_wsjtx_wait_features PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_wait_features"
    LABELS "gui;qso;integration"
    PROCESSORS 1
    TIMEOUT 30)
  # IC8TEM-Claude (17/12, voce 412): ogni voce di menu ha un fumetto diverso dal nome
  add_test (NAME test_wsjtx_menu_tips
    COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-MENU-TIPS)
  set_tests_properties (test_wsjtx_menu_tips PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_MENU_TIPS_CHECK=${CMAKE_BINARY_DIR}/menu-tips.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_menu_tips"
    LABELS "gui;integration"
    PROCESSORS 1
    TIMEOUT 60)
  add_subdirectory (tests/integration/audio_card)   # IC8TEM-Claude (22/12, voci 571 e 593): scheda audio finta
  add_subdirectory (tests/integration/profiles)     # IC8TEM-Claude (22/12, voce 650): profili completi, dopo audio_card (usa il suo plugin)
  add_subdirectory (tests/integration/import_qso)   # IC8TEM-Claude (30/12, voce 846): importazione QSO dalla finestra, usa il plugin di audio_card
  # IC8TEM-Claude (19/12, voce 539): il rapporto delle decodifiche (numero, consegna, DT medio) visibile e intero nella
  # testata di Attivita' di banda in ogni vista, a 1024x768 e 1366x768 (schermo piccolo) e a 1920x1080
  foreach (_nbm_stat IN ITEMS "1024x768;1" "1366x768;1" "1920x1080;0")
    list (GET _nbm_stat 0 _nbm_stat_size)
    list (GET _nbm_stat 1 _nbm_stat_small)
    add_test (NAME test_wsjtx_stat_label_${_nbm_stat_size}
      COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-STAT-LABEL-${_nbm_stat_size})
    set_tests_properties (test_wsjtx_stat_label_${_nbm_stat_size} PROPERTIES
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=${_nbm_stat_small};NBM_STAT_CHECK_SIZE=${_nbm_stat_size};NBM_STAT_CHECK=${CMAKE_BINARY_DIR}/stat-label-${_nbm_stat_size}.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_stat_label_${_nbm_stat_size}"
      LABELS "gui;integration"
      PROCESSORS 1
      TIMEOUT 90)
  endforeach ()
  # IC8TEM-Claude (22/12, voce 562, IK5AEQ): Vista 1024 a 1024x705 (1024x768 meno barra delle applicazioni e titolo), in
  # italiano e in tedesco, e in scala 125% (819x558 punti: li' le 30 righe non ci possono stare)
  foreach (_nbm_1024 IN ITEMS "it;1024x705;30;1;it;1" "de;1024x705;30;1;de;1" "125;819x558;22;1.25;it;1" "grande;1024x768;30;1;it;0")   # l'ultimo: schermo piccolo si' o no
    list (GET _nbm_1024 0 _nbm_1024_name)
    list (GET _nbm_1024 1 _nbm_1024_size)
    list (GET _nbm_1024 2 _nbm_1024_rows)
    list (GET _nbm_1024 3 _nbm_1024_scale)
    list (GET _nbm_1024 4 _nbm_1024_lang)
    list (GET _nbm_1024 5 _nbm_1024_small)
    add_test (NAME test_wsjtx_view1024_${_nbm_1024_name}
      COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-VIEW1024-${_nbm_1024_name} --language ${_nbm_1024_lang})
    set_tests_properties (test_wsjtx_view1024_${_nbm_1024_name} PROPERTIES
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=${_nbm_1024_scale};NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_GRAB_AUDIO_OK=1;NBM_SMALL_SCREEN=${_nbm_1024_small};NBM_V1024_SIZE=${_nbm_1024_size};NBM_V1024_ROWS=${_nbm_1024_rows};NBM_V1024_CHECK=${CMAKE_BINARY_DIR}/view1024-${_nbm_1024_name}.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_view1024_${_nbm_1024_name}"
      LABELS "gui;integration"
      PROCESSORS 1
      TIMEOUT 180)
    if (WIN32)   # senza caratteri le misure offscreen non valgono (test_nbm_compact_bar_fit, voce 562)
      set_property (TEST test_wsjtx_view1024_${_nbm_1024_name} APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
    endif ()
  endforeach ()
  # IC8TEM-Claude (23/12, voce 678): la larghezza salvata di Attivita' di banda resta partendo da un'altra vista
  foreach (_nbm_sk IN ITEMS normal mshv compact jtdx normal-alta mshv-alta)
    add_test (NAME test_wsjtx_split_keep_${_nbm_sk}
      COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-SPLIT-KEEP-${_nbm_sk})
    set_tests_properties (test_wsjtx_split_keep_${_nbm_sk} PROPERTIES
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=0;NBM_V678_START=${_nbm_sk};NBM_V678_CHECK=${CMAKE_BINARY_DIR}/split-keep-${_nbm_sk}.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_split_keep_${_nbm_sk}"
      LABELS "gui;integration"
      PROCESSORS 1
      TIMEOUT 120)
    if (WIN32)
      set_property (TEST test_wsjtx_split_keep_${_nbm_sk} APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
    endif ()
  endforeach ()
  # IC8TEM-Claude (29/12, voce 819): ogni vista, stringendo e allargando la finestra, in italiano e in tedesco: niente esce, si
  # copre o si taglia, i comandi TX, H e SH restano visibili e alla stessa misura si torna allo stesso aspetto
  # it e de: regole dello schermo piccolo; grande: le altre
  foreach (_nbm_pv IN ITEMS Normal Band Classic Compact 1024 Jtdx Mshv)
    foreach (_nbm_pk IN ITEMS it de grande)
      set (_nbm_pn test_wsjtx_percent_${_nbm_pv}_${_nbm_pk})
      set (_nbm_pl ${_nbm_pk})
      set (_nbm_ps 1)
      if (_nbm_pk STREQUAL grande)
        set (_nbm_pl it)
        set (_nbm_ps 0)
      endif ()
      add_test (NAME ${_nbm_pn}
        COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-PERCENT-${_nbm_pv}-${_nbm_pk} --language ${_nbm_pl})
      set_tests_properties (${_nbm_pn} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=${_nbm_ps};NBM_V819_VIEW=${_nbm_pv};NBM_V819_MODES=FT8,MSK144,Q65;NBM_V819_CHECK=${CMAKE_BINARY_DIR}/percent-${_nbm_pv}-${_nbm_pk}.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-${_nbm_pn}"
        LABELS "gui;integration"
        PROCESSORS 1
        TIMEOUT 480)
      if (_nbm_pv STREQUAL Jtdx AND _nbm_pk STREQUAL grande)   # con le regole dello schermo grande sotto ~690 px i comandi non sarebbero leggibili
        set_property (TEST ${_nbm_pn} APPEND PROPERTY ENVIRONMENT "NBM_V819_SIZES=1920x1080,1366x705,1024x705,800x705")
      endif ()
      if (WIN32)   # senza caratteri le misure offscreen non valgono
        set_property (TEST ${_nbm_pn} APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
      endif ()
    endforeach ()
  endforeach ()
  # IC8TEM-Claude (30/12, voce 852, IZ7NLJ): vista JTDX con la barra fra le decodifiche tirata tutta a destra: stesse regole
  foreach (_nbm_pk IN ITEMS it de)
    set (_nbm_pn test_wsjtx_percent_Jtdx_tirata_${_nbm_pk})
    add_test (NAME ${_nbm_pn}
      COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-PERCENT-Jtdx-tirata-${_nbm_pk} --language ${_nbm_pk})
    set_tests_properties (${_nbm_pn} PROPERTIES
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=0;NBM_V852_SHARE=850;NBM_V819_VIEW=Jtdx;NBM_V819_MODES=FT8,MSK144,Q65;NBM_V819_SIZES=1920x1080,1366x768,1024x705;NBM_V819_CHECK=${CMAKE_BINARY_DIR}/percent-Jtdx-tirata-${_nbm_pk}.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-${_nbm_pn}"
      LABELS "gui;integration"
      PROCESSORS 1
      TIMEOUT 480)
    if (WIN32)
      set_property (TEST ${_nbm_pn} APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
    endif ()
  endforeach ()
  # IC8TEM-Claude (22/12, voce 583): vista compatta con la finestra bassa, a 1024x705, 1024x768, 1280x720 e 1366x768, al 100% e
  # al 125% (stesse finestre divise per 1,25), in italiano e in tedesco
  foreach (_nbm_clow IN ITEMS "it;1;it" "de;1;de" "it125;1.25;it" "de125;1.25;de")
    list (GET _nbm_clow 0 _nbm_clow_name)
    list (GET _nbm_clow 1 _nbm_clow_scale)
    list (GET _nbm_clow 2 _nbm_clow_lang)
    if (_nbm_clow_scale EQUAL 1)
      set (_nbm_clow_sizes "1024x705,1024x768,1280x720,1366x768")
    else ()
      set (_nbm_clow_sizes "819x564,819x614,1024x576,1093x614")
    endif ()
    add_test (NAME test_wsjtx_compact_low_${_nbm_clow_name}
      COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-CLOW-${_nbm_clow_name} --language ${_nbm_clow_lang})
    set_tests_properties (test_wsjtx_compact_low_${_nbm_clow_name} PROPERTIES
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=${_nbm_clow_scale};NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=1;NBM_CLOW_SIZES=${_nbm_clow_sizes};NBM_CLOW_CHECK=${CMAKE_BINARY_DIR}/compact-low-${_nbm_clow_name}.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_compact_low_${_nbm_clow_name}"
      LABELS "gui;integration"
      PROCESSORS 1
      TIMEOUT 240)
    if (WIN32)
      set_property (TEST test_wsjtx_compact_low_${_nbm_clow_name} APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
    endif ()
  endforeach ()
  # IC8TEM-Claude (28/12, voce 810): paracadute della radio nel programma vero: blocco, avviso, ritorno e pacchetto
  add_test (NAME test_wsjtx_radio_guard
    COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-GUARD)
  set_tests_properties (test_wsjtx_radio_guard PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SUPPORT_BUNDLE_DIR=${CMAKE_BINARY_DIR};NBM_GUARD_CHECK=${CMAKE_BINARY_DIR}/radio-guard.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_radio_guard"
    LABELS "gui;integration"
    PROCESSORS 1
    TIMEOUT 120)
  if (WIN32)
    set_property (TEST test_wsjtx_radio_guard APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
  endif ()
  # IC8TEM-Claude (29/12, voce 820): la richiesta di MSKMAP nel programma vero con la radio finta: frequenza e modo si', TX mai
  add_test (NAME test_wsjtx_mskmap_qsy
    COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-MSKQSY)
  set_tests_properties (test_wsjtx_mskmap_qsy PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_QSY_CHECK=${CMAKE_BINARY_DIR}/mskmap-qsy.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_mskmap_qsy"
    LABELS "gui;integration"
    PROCESSORS 1
    TIMEOUT 120)
  if (WIN32)
    set_property (TEST test_wsjtx_mskmap_qsy APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
  endif ()
  # IC8TEM-Claude (29/12, voce 817): avviso con l'Hound sulla frequenza di chiamata, nel programma vero con la radio finta
  add_test (NAME test_wsjtx_hound_freq
    COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-HOUNDFREQ)
  set_tests_properties (test_wsjtx_hound_freq PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_HOUNDFREQ_CHECK=${CMAKE_BINARY_DIR}/hound-freq.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_hound_freq"
    LABELS "gui;integration"
    PROCESSORS 1
    TIMEOUT 180)
  if (WIN32)
    set_property (TEST test_wsjtx_hound_freq APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
  endif ()
  # IC8TEM-Claude (22/12, voce 658, CE3SX): Tx1 saltato resta saltato (Esc, Hound, modi, Multi Answer, ogni vista e tema) e
  # c'e' ancora al riavvio, con le stesse impostazioni
  foreach (_nbm_tx1 IN ITEMS tx1 riavvio)
    add_test (NAME test_wsjtx_tx1_${_nbm_tx1}
      COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-TX1)
    set_tests_properties (test_wsjtx_tx1_${_nbm_tx1} PROPERTIES
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=1;NBM_V655_PART=${_nbm_tx1};NBM_V655_CHECK=${CMAKE_BINARY_DIR}/tx1-${_nbm_tx1}.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_tx1"
      LABELS "gui;integration"
      PROCESSORS 1
      TIMEOUT 300)
    if (WIN32)
      set_property (TEST test_wsjtx_tx1_${_nbm_tx1} APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
    endif ()
  endforeach ()
  set_tests_properties (test_wsjtx_tx1_tx1 PROPERTIES FIXTURES_SETUP tx1_saltato)
  set_tests_properties (test_wsjtx_tx1_riavvio PROPERTIES FIXTURES_REQUIRED tx1_saltato)
  # IC8TEM-Claude (22/12, voce 655, CE3SX; 24/12, voce 767): la «×» del DX in ogni vista e tema, con le misure di ogni vista, a 1024x705
  # (1024x768 meno barra delle applicazioni e titolo) in tedesco e in scala 125%; trasmissione in corso e Multi Answer
  foreach (_nbm_cdx IN ITEMS "viste;;1;it" "1024;1024x705;1;de" "125;819x564;1.25;it")
    list (GET _nbm_cdx 0 _nbm_cdx_name)
    list (GET _nbm_cdx 1 _nbm_cdx_size)
    list (GET _nbm_cdx 2 _nbm_cdx_scale)
    list (GET _nbm_cdx 3 _nbm_cdx_lang)
    add_test (NAME test_wsjtx_clear_dx_${_nbm_cdx_name}
      COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-CLEARDX-${_nbm_cdx_name} --language ${_nbm_cdx_lang})
    set_tests_properties (test_wsjtx_clear_dx_${_nbm_cdx_name} PROPERTIES
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=${_nbm_cdx_scale};NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=1;NBM_V655_PART=dx;NBM_V655_SIZE=${_nbm_cdx_size};NBM_V655_CHECK=${CMAKE_BINARY_DIR}/clear-dx-${_nbm_cdx_name}.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_clear_dx_${_nbm_cdx_name}"
      LABELS "gui;integration"
      PROCESSORS 1
      TIMEOUT 300)
    if (WIN32)
      set_property (TEST test_wsjtx_clear_dx_${_nbm_cdx_name} APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
    endif ()
  endforeach ()
  # IC8TEM-Claude (22/12, CE3SX), in ogni vista, chiara e scura. Voce 657: linee RX e TX e ora della cascata si scelgono da li'.
  # Voce 656: una banda tolta con la sua pillola, QO-100 compresa, sparisce da pulsanti e tendine; messa si vede
  foreach (_nbm_ce3sx IN ITEMS "waterfall_lines;cascata" "band_pills;bande")
    list (GET _nbm_ce3sx 0 _nbm_ce3sx_name)
    list (GET _nbm_ce3sx 1 _nbm_ce3sx_part)
    add_test (NAME test_wsjtx_${_nbm_ce3sx_name}
      COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-VISTE-${_nbm_ce3sx_part})
    set_tests_properties (test_wsjtx_${_nbm_ce3sx_name} PROPERTIES
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=1;NBM_V655_PART=${_nbm_ce3sx_part};NBM_V655_CHECK=${CMAKE_BINARY_DIR}/viste-${_nbm_ce3sx_part}.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_${_nbm_ce3sx_name}"
      LABELS "gui;integration"
      PROCESSORS 1
      TIMEOUT 300)
    if (WIN32)
      set_property (TEST test_wsjtx_${_nbm_ce3sx_name} APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
    endif ()
  endforeach ()
  # IC8TEM-Claude (24/12, voce 748): DX in FT4 mentre si e' in FT8: la riga in ogni vista, un clic cambia modo e frequenza, mai la TX
  add_test (NAME test_wsjtx_ft4_alert COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-FT4)
  set_tests_properties (test_wsjtx_ft4_alert PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=1;NBM_FT4_CHECK=${CMAKE_BINARY_DIR}/ft4-avviso.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_ft4_alert"
    LABELS "gui;integration"
    PROCESSORS 1
    TIMEOUT 300)
  if (WIN32)
    set_property (TEST test_wsjtx_ft4_alert APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
  endif ()
  # IC8TEM-Claude (24/12, voce 741): i 12 comandi portati nelle viste compatta, 1024 e JTDX: si vedono interi, le copie seguono
  # il comando vero nei due versi, tornano al loro posto e non accendono mai la TX. Voce 801: H e SH in ogni vista, d'accordo con lo stato
  add_test (NAME test_wsjtx_comandi_viste COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-VISTE)
  set_tests_properties (test_wsjtx_comandi_viste PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=1;NBM_V741_CHECK=${CMAKE_BINARY_DIR}/comandi-viste.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_comandi_viste"
    LABELS "gui;integration"
    PROCESSORS 1
    TIMEOUT 420)
  if (WIN32)
    set_property (TEST test_wsjtx_comandi_viste APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
  endif ()
  # IC8TEM-Claude (31/12, voci 862-872): carattere, righe alterne, UDP, Kiwi, Q65 e Luna, nelle cinque viste
  add_test (NAME test_wsjtx_finestre_viste COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-FINESTRE)
  set_tests_properties (test_wsjtx_finestre_viste PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=1;NBM_V862_CHECK=${CMAKE_BINARY_DIR}/finestre-viste.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_finestre_viste"
    LABELS "gui;integration"
    PROCESSORS 1
    TIMEOUT 180)
  if (WIN32)
    set_property (TEST test_wsjtx_finestre_viste APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
  endif ()
  # IC8TEM-Claude (29/12, voce 827): il rimando alle opzioni LoTW accanto ai Filtri, in ogni vista a 1024x768, in italiano e tedesco
  foreach (_nbm_lang IN ITEMS it de)
    add_test (NAME test_wsjtx_lotw_rimandi_${_nbm_lang}
      COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-LOTW-${_nbm_lang} --language ${_nbm_lang})
    set_tests_properties (test_wsjtx_lotw_rimandi_${_nbm_lang} PROPERTIES
      ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=1;NBM_V827_CHECK=${CMAKE_BINARY_DIR}/lotw-rimandi-${_nbm_lang}.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_lotw_${_nbm_lang}"
      LABELS "gui;integration"
      PROCESSORS 1
      TIMEOUT 240)
    if (WIN32)
      set_property (TEST test_wsjtx_lotw_rimandi_${_nbm_lang} APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
    endif ()
  endforeach ()
  # IC8TEM-Claude (29/12, voce 815): tutti i comandi in tutte le viste, quelli di un modo (Q65, JT65, FT4, FSK441, WSPR) solo li'
  add_test (NAME test_wsjtx_comandi_ovunque COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-OVUNQUE)
  set_tests_properties (test_wsjtx_comandi_ovunque PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=1;NBM_V815_CHECK=${CMAKE_BINARY_DIR}/comandi-ovunque.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_comandi_ovunque"
    LABELS "gui;integration"
    PROCESSORS 1
    TIMEOUT 600)
  if (WIN32)
    set_property (TEST test_wsjtx_comandi_ovunque APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
  endif ()
  # IC8TEM-Claude (24/12, voce 765): spot FT4 preso in FT8 e il contrario (tabella del cluster, POTA, Telnet), mai la TX nel modo sbagliato
  add_test (NAME test_wsjtx_spot_mode COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-SPOT)
  set_tests_properties (test_wsjtx_spot_mode PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=1;NBM_SPOT_CHECK=${CMAKE_BINARY_DIR}/spot-modo.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_spot_mode"
    LABELS "gui;integration"
    PROCESSORS 1
    TIMEOUT 300)
  if (WIN32)
    set_property (TEST test_wsjtx_spot_mode APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
  endif ()
  # IC8TEM-Claude (30/12, voce 843, IZ0BTV): Multi Answer a uno slot, dopo un QSO la TX torna sul CQ
  add_test (NAME test_wsjtx_ma_tx COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-MATX)
  set_tests_properties (test_wsjtx_ma_tx PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=1;NBM_MATX_CHECK=${CMAKE_BINARY_DIR}/ma-tx.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_ma_tx"
    LABELS "gui;integration"
    PROCESSORS 1
    TIMEOUT 300)
  if (WIN32)
    set_property (TEST test_wsjtx_ma_tx APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
  endif ()
  # IC8TEM-Claude (24/12, voci 768-770, DK5EW): QSO in Q65 con righe come le scrive il decoder: risposta automatica, fine del QSO
  add_test (NAME test_wsjtx_q65_qso COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-Q65QSO)
  set_tests_properties (test_wsjtx_q65_qso PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=1;NBM_Q65_CHECK=${CMAKE_BINARY_DIR}/q65-qso.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_q65_qso"
    LABELS "gui;integration"
    PROCESSORS 1
    TIMEOUT 300)
  if (WIN32)
    set_property (TEST test_wsjtx_q65_qso APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
  endif ()
  # IC8TEM-Claude (25/12, voce 789): QSO di altri programmi via UDP nel log, e uscita ADIF con la somma
  add_test (NAME test_wsjtx_udp_log COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CTEST-UDPLOG)
  set_tests_properties (test_wsjtx_udp_log PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_SMALL_SCREEN=1;NBM_UDPLOG_CHECK=${CMAKE_BINARY_DIR}/udp-log.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_udp_log"
    LABELS "gui;integration"
    PROCESSORS 1
    TIMEOUT 90)
  if (WIN32)
    set_property (TEST test_wsjtx_udp_log APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=C:/Windows/Fonts")
  endif ()
  # IC8TEM-Claude (22/12, voce 554, IW1ACL): spazio nella vista normale con le misure di Linux (Breeze) e del Mac, simulate
  # con NBM_UI_LIKE, e con quelle di Windows: niente riga delle bande vuota, campi schiacciati, comandi tagliati, barre di
  # scorrimento o vuoti nella scheda, e un minimo di righe in Frequenza RX
  # (le misure degli altri sistemi si simulano solo su Windows; su Linux e Mac c'e' lo stile vero: una prova sola)
  set (_nbm_space_fonts "")
  set (_nbm_space_like native)
  if (WIN32)
    set (_nbm_space_like linux mac windows)
    set (_nbm_space_fonts "QT_QPA_FONTDIR=C:/Windows/Fonts;")
  endif ()
  foreach (_nbm_like IN LISTS _nbm_space_like)
    foreach (_nbm_space IN ITEMS "1024x768;1;5" "1366x768;1;6" "1600x900;0;12" "1920x1080;0;28" "2560x1440;0;48")
      list (GET _nbm_space 0 _nbm_size)
      list (GET _nbm_space 1 _nbm_small)
      list (GET _nbm_space 2 _nbm_rows)
      set (_nbm_space_name test_wsjtx_space_${_nbm_like}_${_nbm_size})
      add_test (NAME ${_nbm_space_name}
        COMMAND $<TARGET_FILE:wsjtx> --test-mode --rig-name CT-SP-${_nbm_like}-${_nbm_size})
      set_tests_properties (${_nbm_space_name} PROPERTIES
        ENVIRONMENT "${_nbm_space_fonts}QT_QPA_PLATFORM=offscreen;NBM_TEST_GUI=1;NBM_TEST_NO_TX=1;NBM_UI_LIKE=${_nbm_like};NBM_SMALL_SCREEN=${_nbm_small};NBM_SPACE_CHECK_SIZE=${_nbm_size};NBM_SPACE_CHECK_ROWS=${_nbm_rows};NBM_GRAB_AUDIO_OK=1;NBM_SPACE_CHECK=${CMAKE_BINARY_DIR}/space-${_nbm_like}-${_nbm_size}.txt;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-${_nbm_space_name}"
        LABELS "gui;integration"
        PROCESSORS 1
        TIMEOUT 90)
    endforeach ()
  endforeach ()
  add_test (NAME test_wsjtx_operating_band
    COMMAND $<TARGET_FILE:wsjtx> --operating-band-test --rig-name CTEST-OPERATING-BAND)
  set_tests_properties (test_wsjtx_operating_band PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_operating_band"
    LABELS "gui;frequency-control;integration"
    PROCESSORS 1
    TIMEOUT 150)
  add_test (NAME test_wsjtx_operating_band_echo_startup
    COMMAND $<TARGET_FILE:wsjtx> --operating-band-test --rig-name CTEST-OPERATING-BAND-ECHO)
  set_tests_properties (test_wsjtx_operating_band_echo_startup PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_operating_band_echo_startup;WSJT_OPERATING_BAND_START_ECHO=1"
    LABELS "gui;frequency-control;integration"
    PROCESSORS 1
    TIMEOUT 90)
endif ()

if (APPLE)
  add_custom_command(
      TARGET wsjtx
      POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different 
      "${CMAKE_BINARY_DIR}/jt9"
      "$<TARGET_FILE_DIR:wsjtx>"
      COMMENT "Copying $<TARGET_FILE_DIR:jt9> into the Contents/MacOS/ directory"
  )
endif (APPLE)

if (WSJT_CREATE_WINMAIN)
  set_target_properties (wsjtx PROPERTIES WIN32_EXECUTABLE ON)
endif (WSJT_CREATE_WINMAIN)

set_target_properties (wsjtx PROPERTIES
  MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Darwin/Info.plist.in"
  MACOSX_BUNDLE_INFO_STRING "${PROJECT_DESCRIPTION}"
  MACOSX_BUNDLE_ICON_FILE "${WSJTX_ICON_FILE}"
  MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH}
  MACOSX_BUNDLE_SHORT_VERSION_STRING "v${wsjtx_VERSION}"
  MACOSX_BUNDLE_LONG_VERSION_STRING "Version ${wsjtx_VERSION}"
  MACOSX_BUNDLE_BUNDLE_NAME "${PROJECT_BUNDLE_NAME}"
  MACOSX_BUNDLE_BUNDLE_EXECUTABLE_NAME "${PROJECT_NAME}"
  MACOSX_BUNDLE_COPYRIGHT "${PROJECT_COPYRIGHT}"
  MACOSX_BUNDLE_GUI_IDENTIFIER "org.k1jt.wsjtx"
  )

target_include_directories (wsjtx PRIVATE ${FFTW3_INCLUDE_DIRS})
# On macOS the app links the non-OpenMP variant while jt9 carries the GNU
# OpenMP runtime separately; this keeps Apple Clang libomp out of the bundle.
if ((NOT WSJT_BUILD_FORTRAN_OPENMP) OR APPLE)
  target_link_libraries (wsjtx wsjt_fort)
else ()
  wsjt_link_fortran_openmp (wsjtx)
  if (WIN32)
    if (CMAKE_SIZEOF_VOID_P EQUAL 8)
      set_property (TARGET wsjtx APPEND_STRING PROPERTY
        LINK_FLAGS " -Wl,--stack,0x1000000,--heap,0x20000000")
    else ()
      # IC8TEM-Claude (22/12, voce 566): a 32 bit 512 MB prenotati per l'heap toglievano un quarto degli indirizzi (2 GB)
      # a tutto il resto; senza, l'heap cresce a pezzi secondo il bisogno
      set_property (TARGET wsjtx APPEND_STRING PROPERTY
        LINK_FLAGS " -Wl,--stack,0x1000000")
    endif ()
  endif ()
endif ()
target_link_libraries (wsjtx Qt5::SerialPort Qt5::Network wsjt_cxx wsjt_qt wsjt_qtmm mshvms ${FFTW3_LIBRARIES} ${LIBM_LIBRARIES})
if (WIN32)
  # NBMODES: portachiavi, misura delle risorse, driver USB dell'IC-7610, porte in uso da MAP65 e QMAP (voce 565), numeri delle
  # schede audio (voce 593)
  target_link_libraries (wsjtx advapi32 psapi setupapi iphlpapi ws2_32 winmm)
endif ()
if (APPLE)
  # IC8TEM-Claude (20/12, voce 551): avvisi di stop e risveglio del Mac (widgets/NbmPowerEvents.cpp, IORegisterForSystemPower)
  target_link_libraries (wsjtx "-framework IOKit" "-framework CoreFoundation")
endif ()

if (WSJT_ENABLE_TSAN)
  target_compile_definitions (wsjtx PRIVATE WSJT_TSAN_TEST_PROFILE)
endif ()

if (APPLE AND WSJT_ENABLE_TESTS)
  add_subdirectory (tests/macos)
endif ()

if (WSJT_ENABLE_TESTS AND NOT WIN32)
  foreach (startup_scenario IN ITEMS default mmtty_port_only mmtty_ft8 mmtty_ft4 mmtty_jtty)
    set (startup_test test_wsjtx_startup)
    set (startup_arguments)
    if (NOT startup_scenario STREQUAL "default")
      set (startup_test "test_wsjtx_startup_${startup_scenario}")
      # Port zero exercises command-line locking without opening an MMTTY connection.
      list (APPEND startup_arguments --n1mm-tcp-port 0)
      if (NOT startup_scenario STREQUAL "mmtty_port_only")
        string (REPLACE "mmtty_" "" startup_mode "${startup_scenario}")
        list (APPEND startup_arguments --mode "${startup_mode}")
      endif ()
    endif ()
    set (wsjtx_startup_test_root
      "${CMAKE_BINARY_DIR}/Testing/Startup/${startup_test}")
    file (MAKE_DIRECTORY
      "${wsjtx_startup_test_root}/config"
      "${wsjtx_startup_test_root}/data"
      "${wsjtx_startup_test_root}/cache"
      "${wsjtx_startup_test_root}/tmp")
    set (wsjtx_startup_test_environment
      "XDG_CONFIG_HOME=${wsjtx_startup_test_root}/config"
      "XDG_DATA_HOME=${wsjtx_startup_test_root}/data"
      "XDG_CACHE_HOME=${wsjtx_startup_test_root}/cache"
      "WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-${startup_test}")
    if (NOT APPLE)
      list (APPEND wsjtx_startup_test_environment
        "TMPDIR=${wsjtx_startup_test_root}/tmp")
    endif ()
    if (APPLE)
      add_test (
        NAME ${startup_test}
        COMMAND /bin/bash "${CMAKE_SOURCE_DIR}/test/run-wsjtx-startup-macos.sh"
          "${CMAKE_BINARY_DIR}/startup-smoke-diagnostics/${startup_test}"
          "$<TARGET_FILE:wsjtx>" --startup-smoke-test --rig-name "CTEST-${startup_scenario}"
          ${startup_arguments}
      )
      set (wsjtx_startup_test_timeout 45)
    else ()
      add_test (
        NAME ${startup_test}
        COMMAND $<TARGET_FILE:wsjtx> --startup-smoke-test --rig-name "CTEST-${startup_scenario}"
          ${startup_arguments}
      )
      set (wsjtx_startup_test_timeout 20)
    endif ()
    if (WSJT_ENABLE_TSAN)
      list (APPEND wsjtx_startup_test_environment "TSAN_OPTIONS=${wsjt_tsan_gui_options}")
    endif ()
    set_tests_properties (${startup_test} PROPERTIES
      ENVIRONMENT "${wsjtx_startup_test_environment}"
      PROCESSORS 1
      TIMEOUT ${wsjtx_startup_test_timeout}
    )
  endforeach ()
endif ()

# IC8TEM-Claude (24/12, voce 777): il Q65-120F deve leggere i segnali molto larghi (300 Hz).
# Solo se c'e' il simulatore: il pacchetto Mac si compila con WSJT_BUILD_UTILS=OFF, q65sim non esiste e la
# configurazione si fermava, con tutte le prove del Mac (run 51614943130)
if (WSJT_ENABLE_TESTS AND NOT CMAKE_CROSSCOMPILING AND TARGET q65sim)
  add_test (NAME test_q65_120f_wide
    COMMAND ${CMAKE_COMMAND}
      -DSIMULATOR=$<TARGET_FILE:q65sim>
      -DDECODER=$<TARGET_FILE:jt9>
      -DWORK_DIR=${CMAKE_BINARY_DIR}/Testing/Q65Wide120F
      -P ${CMAKE_SOURCE_DIR}/tests/integration/q65/test_120f_wide.cmake)
  set_tests_properties (test_q65_120f_wide PROPERTIES TIMEOUT 120)
  # IC8TEM-Claude (25/12, voce 780): segnali coi toni sopra i 3000 Hz, lontani da RX
  add_test (NAME test_q65_above_3000
    COMMAND ${CMAKE_COMMAND}
      -DSIMULATOR=$<TARGET_FILE:q65sim>
      -DDECODER=$<TARGET_FILE:jt9>
      -DWORK_DIR=${CMAKE_BINARY_DIR}/Testing/Q65Above3000
      -P ${CMAKE_SOURCE_DIR}/tests/integration/q65/test_above_3000.cmake)
  set_tests_properties (test_q65_above_3000 PROPERTIES TIMEOUT 120)
endif ()

if (WSJT_ENABLE_TESTS AND CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT CMAKE_CROSSCOMPILING)
  add_test (NAME test_q65_submode_startup
    COMMAND ${CMAKE_COMMAND}
      -DAPPLICATION=$<TARGET_FILE:wsjtx>
      -DWORK_DIR=${CMAKE_BINARY_DIR}/Testing/Q65Submode
      -P ${CMAKE_SOURCE_DIR}/tests/integration/q65/test_submode_startup.cmake)
  set_tests_properties (test_q65_submode_startup PROPERTIES TIMEOUT 30)
  if (WSJT_ENABLE_TSAN)
    set_tests_properties (test_q65_submode_startup PROPERTIES
      ENVIRONMENT "TSAN_OPTIONS=${wsjt_tsan_gui_options}")
  endif ()
endif ()

if (WSJT_ENABLE_TESTS AND WSJT_ENABLE_GUI_SMOKE_TESTS)
  foreach (profile IN ITEMS automatic prompt disabled automatic-keep prompt-keep disabled-keep
      automatic-keep-call automatic-keep-grid)
    set (qso_test_root "${CMAKE_BINARY_DIR}/Testing/QsoCompletion/${profile}")
    file (MAKE_DIRECTORY
      "${qso_test_root}/config" "${qso_test_root}/data"
      "${qso_test_root}/cache" "${qso_test_root}/tmp")
    set (qso_test_environment
      "XDG_CONFIG_HOME=${qso_test_root}/config"
      "XDG_DATA_HOME=${qso_test_root}/data"
      "XDG_CACHE_HOME=${qso_test_root}/cache"
      "QT_QPA_PLATFORM=offscreen"
      "WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-qso-completion-${profile}")
    if (NOT APPLE)
      list (APPEND qso_test_environment "TMPDIR=${qso_test_root}/tmp")
    endif ()
    if (WSJT_ENABLE_TSAN)
      list (APPEND qso_test_environment "TSAN_OPTIONS=${wsjt_tsan_gui_options}")
    endif ()
    add_test (NAME test_wsjtx_qso_completion_${profile}
      COMMAND $<TARGET_FILE:wsjtx> --test-mode --qso-completion-test ${profile}
        --rig-name CTEST-QSO-COMPLETION-${profile})
    set_tests_properties (test_wsjtx_qso_completion_${profile} PROPERTIES
      ENVIRONMENT "${qso_test_environment}" LABELS "gui;qso;integration"
      PROCESSORS 1 TIMEOUT 30)
  endforeach ()
endif ()

# Windows shows message boxes instead; the macOS bundle is not covered here.
if (WSJT_ENABLE_TESTS AND NOT WIN32 AND NOT APPLE)
  set (wsjtx_cli_help_test_root "${CMAKE_BINARY_DIR}/Testing/Startup/test_wsjtx_cli_help")
  file (MAKE_DIRECTORY
    "${wsjtx_cli_help_test_root}/config"
    "${wsjtx_cli_help_test_root}/data"
    "${wsjtx_cli_help_test_root}/cache"
    "${wsjtx_cli_help_test_root}/tmp")
  set (wsjtx_cli_help_test_environment
    "QT_QPA_PLATFORM=offscreen"
    "XDG_CONFIG_HOME=${wsjtx_cli_help_test_root}/config"
    "XDG_DATA_HOME=${wsjtx_cli_help_test_root}/data"
    "XDG_CACHE_HOME=${wsjtx_cli_help_test_root}/cache"
    "TMPDIR=${wsjtx_cli_help_test_root}/tmp"
    "WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_cli_help")
  if (WSJT_ENABLE_TSAN)
    list (APPEND wsjtx_cli_help_test_environment "TSAN_OPTIONS=${wsjt_tsan_gui_options}")
  endif ()
  add_test (
    NAME test_wsjtx_cli_help
    COMMAND ${CMAKE_COMMAND} -DWSJTX=$<TARGET_FILE:wsjtx>
      -P "${CMAKE_SOURCE_DIR}/test/wsjtx-cli-help.cmake"
  )
  set_tests_properties (test_wsjtx_cli_help PROPERTIES
    ENVIRONMENT "${wsjtx_cli_help_test_environment}"
    PROCESSORS 1
    TIMEOUT 90
  )
endif ()

if (WSJT_ENABLE_TESTS AND WSJT_ENABLE_GUI_SMOKE_TESTS
    AND WSJT_BUILD_FORTRAN_OPENMP
    AND (APPLE OR
      (CMAKE_SYSTEM_NAME STREQUAL "Linux"
        AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")))

  # Keep GUI concurrency within the macOS CI pool's three-instance capacity.

  foreach (ft8_scenario IN ITEMS ownership two_stage three_stage)
    if (NOT ft8_scenario STREQUAL "ownership"
        AND (WSJT_ENABLE_ASAN_UBSAN OR WSJT_ENABLE_TSAN))
      continue ()
    endif ()
    set (ft8_scheduling_arguments)
    set (ft8_expected "ft8_210703_133430_mtd.expected.txt")
    set (ft8_test test_wsjtx_live_audio_ft8)
    if (NOT ft8_scenario STREQUAL "ownership")
      set (ft8_test "test_wsjtx_live_audio_ft8_${ft8_scenario}")
      set (ft8_expected "ft8_210703_133430_live.expected.txt")
      if (ft8_scenario STREQUAL "two_stage")
        set (ft8_scheduling_arguments --live-audio-ft8-stages 2)
      else ()
        set (ft8_scheduling_arguments --live-audio-ft8-stages 3)
      endif ()
    endif ()
    set (wsjtx_live_audio_test_root
      "${CMAKE_BINARY_DIR}/Testing/LiveAudio/${ft8_test}")
    file (MAKE_DIRECTORY
      "${wsjtx_live_audio_test_root}/config"
      "${wsjtx_live_audio_test_root}/data"
      "${wsjtx_live_audio_test_root}/cache"
      "${wsjtx_live_audio_test_root}/tmp")
    set (wsjtx_live_audio_test_environment
      "XDG_CONFIG_HOME=${wsjtx_live_audio_test_root}/config"
      "XDG_DATA_HOME=${wsjtx_live_audio_test_root}/data"
      "XDG_CACHE_HOME=${wsjtx_live_audio_test_root}/cache"
      "WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-${ft8_test}")
    if (NOT APPLE)
      list (APPEND wsjtx_live_audio_test_environment
        "TMPDIR=${wsjtx_live_audio_test_root}/tmp")
    endif ()
    if (WSJT_ENABLE_TSAN)
      list (APPEND wsjtx_live_audio_test_environment
        "TSAN_OPTIONS=${wsjt_tsan_gui_options}")
    endif ()
    add_test (
      NAME ${ft8_test}
      COMMAND $<TARGET_FILE:wsjtx>
        --live-audio-test
        "${CMAKE_SOURCE_DIR}/samples/FT8/210703_133430.wav"
        --live-audio-expected
        "${CMAKE_SOURCE_DIR}/test/fixtures/${ft8_expected}"
        --live-audio-data-dir
        "${CMAKE_SOURCE_DIR}"
        ${ft8_scheduling_arguments}
        --rig-name "CTEST-FT8-${ft8_scenario}")
    set_tests_properties (${ft8_test} PROPERTIES
      COST 25
      ENVIRONMENT "${wsjtx_live_audio_test_environment}"
      LABELS "gui;audio;decoder;integration"
      PROCESSORS 1
      TIMEOUT 120)
  endforeach ()

  set (wsjtx_receive_handoff_test_root
    "${CMAKE_BINARY_DIR}/Testing/LiveAudio/test_wsjtx_receive_handoff")
  file (MAKE_DIRECTORY
    "${wsjtx_receive_handoff_test_root}/config"
    "${wsjtx_receive_handoff_test_root}/data"
    "${wsjtx_receive_handoff_test_root}/cache"
    "${wsjtx_receive_handoff_test_root}/tmp")
  set (wsjtx_receive_handoff_test_environment
    "XDG_CONFIG_HOME=${wsjtx_receive_handoff_test_root}/config"
    "XDG_DATA_HOME=${wsjtx_receive_handoff_test_root}/data"
    "XDG_CACHE_HOME=${wsjtx_receive_handoff_test_root}/cache"
    "WSJT_QMAP_SHARED_MEMORY_KEY=mem_qmap-test_wsjtx_receive_handoff")
  if (NOT APPLE)
    list (APPEND wsjtx_receive_handoff_test_environment
      "TMPDIR=${wsjtx_receive_handoff_test_root}/tmp")
  endif ()
  if (WSJT_ENABLE_TSAN)
    list (APPEND wsjtx_receive_handoff_test_environment
      "TSAN_OPTIONS=${wsjt_tsan_gui_options}")
  endif ()
  add_test (
    NAME test_wsjtx_receive_handoff
    COMMAND $<TARGET_FILE:wsjtx>
      --receive-handoff-test
      --rig-name CTEST-RECEIVE-HANDOFF)
  set_tests_properties (test_wsjtx_receive_handoff PROPERTIES
    ENVIRONMENT "${wsjtx_receive_handoff_test_environment}"
    LABELS "gui;audio;integration;receive-handoff"
    PROCESSORS 1
    TIMEOUT 30)
  set (wsjtx_ft8_tx_loopback_test_root
    "${CMAKE_BINARY_DIR}/Testing/LiveAudio/test_wsjtx_ft8_tx_loopback")
  add_test (
    NAME test_wsjtx_ft8_tx_loopback
    COMMAND ${CMAKE_COMMAND}
      "-DWSJTX=$<TARGET_FILE:wsjtx>"
      "-DWORK_DIR=${wsjtx_ft8_tx_loopback_test_root}"
      "-DEXPECTED=${CMAKE_SOURCE_DIR}/tests/integration/ft8/tx_loopback.expected.txt"
      "-DDATA_DIR=${CMAKE_SOURCE_DIR}"
      -P ${CMAKE_SOURCE_DIR}/tests/integration/ft8/run_tx_loopback.cmake)
  set_tests_properties (test_wsjtx_ft8_tx_loopback PROPERTIES
    COST 43
    LABELS "gui;audio;decoder;ft8;integration"
    PROCESSORS 2
    TIMEOUT 150)
  if (WSJT_ENABLE_TSAN)
    set_tests_properties (
      test_wsjtx_ft8_tx_loopback
      PROPERTIES ENVIRONMENT "TSAN_OPTIONS=${wsjt_tsan_gui_options}")
  endif ()
endif ()

if (WSJT_ENABLE_TESTS AND WSJT_ENABLE_GUI_SMOKE_TESTS
    AND WSJT_BUILD_FORTRAN_OPENMP
    AND (APPLE OR WIN32 OR
      (CMAKE_SYSTEM_NAME STREQUAL "Linux"
        AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")))
  add_dependencies (wsjtx sjtty)

  add_test (
    NAME test_wsjtx_jt9_wav
    COMMAND ${CMAKE_COMMAND}
      "-DWSJTX=$<TARGET_FILE:wsjtx>"
      "-DSAMPLE=${CMAKE_SOURCE_DIR}/samples/JT9/130418_1742.wav"
      "-DEXPECTED_MESSAGE=JA1KAU PD0JAC -23"
      "-DWORK_DIR=${CMAKE_BINARY_DIR}/Testing/Jt9Wav"
      -P ${CMAKE_SOURCE_DIR}/tests/integration/decoder_engine/run_wav_gui.cmake)
  set_tests_properties (test_wsjtx_jt9_wav PROPERTIES
    LABELS "gui;decoder;jt9;integration"
    PROCESSORS 1
    TIMEOUT 90)
  add_test (
    NAME test_wsjtx_jt4_wav
    COMMAND ${CMAKE_COMMAND}
      "-DWSJTX=$<TARGET_FILE:wsjtx>"
      "-DMODE=JT4"
      "-DSAMPLE=${CMAKE_BINARY_DIR}/tests/unit/decoder_engine/jt4-engine.wav"
      "-DEXPECTED_MESSAGE=K1ABC W9XYZ FN42"
      "-DWORK_DIR=${CMAKE_BINARY_DIR}/Testing/Jt4Wav"
      -P ${CMAKE_SOURCE_DIR}/tests/integration/decoder_engine/run_wav_gui.cmake)
  set_tests_properties (test_wsjtx_jt4_wav PROPERTIES
    FIXTURES_REQUIRED jt4_engine_wav
    LABELS "gui;decoder;jt4;integration"
    PROCESSORS 1
    TIMEOUT 90)
  add_test (
    NAME test_wsjtx_jt65_wav
    COMMAND ${CMAKE_COMMAND}
      "-DWSJTX=$<TARGET_FILE:wsjtx>"
      "-DMODE=JT65"
      "-DSAMPLE=${CMAKE_BINARY_DIR}/tests/unit/decoder_engine/jt65-engine.wav"
      "-DEXPECTED_MESSAGE=K1ABC W9XYZ FN42"
      "-DWORK_DIR=${CMAKE_BINARY_DIR}/Testing/Jt65Wav"
      -P ${CMAKE_SOURCE_DIR}/tests/integration/decoder_engine/run_wav_gui.cmake)
  set_tests_properties (test_wsjtx_jt65_wav PROPERTIES
    FIXTURES_REQUIRED jt65_engine_wav
    LABELS "gui;decoder;jt65;integration"
    PROCESSORS 1
    TIMEOUT 90)
  add_test (
    NAME test_wsjtx_q65_wav
    COMMAND ${CMAKE_COMMAND}
      "-DWSJTX=$<TARGET_FILE:wsjtx>"
      "-DMODE=Q65"
      "-DSAMPLE=${CMAKE_BINARY_DIR}/tests/unit/decoder_engine/261003_001500.wav"
      "-DEXPECTED_MESSAGE=K1ABC W9XYZ FN42"
      "-DWORK_DIR=${CMAKE_BINARY_DIR}/Testing/Q65Wav"
      -P ${CMAKE_SOURCE_DIR}/tests/integration/decoder_engine/run_wav_gui.cmake)
  set_tests_properties (test_wsjtx_q65_wav PROPERTIES
    FIXTURES_REQUIRED q65_engine_60s_wav
    LABELS "gui;decoder;q65;integration"
    PROCESSORS 1
    TIMEOUT 90)
  foreach (fst4_mode FST4 FST4W)
    string (TOLOWER "${fst4_mode}" fst4_mode_lower)
    if (fst4_mode STREQUAL "FST4")
      set (fst4_message "K1ABC W9XYZ FN42")
    else ()
      set (fst4_message "K1ABC FN42 37")
    endif ()
    add_test (
      NAME test_wsjtx_${fst4_mode_lower}_wav
      COMMAND ${CMAKE_COMMAND}
        "-DWSJTX=$<TARGET_FILE:wsjtx>"
        "-DMODE=${fst4_mode}"
        "-DSAMPLE=${CMAKE_BINARY_DIR}/tests/unit/decoder_engine/${fst4_mode_lower}-engine.wav"
        "-DEXPECTED_MESSAGE=${fst4_message}"
        "-DWORK_DIR=${CMAKE_BINARY_DIR}/Testing/${fst4_mode}Wav"
        -P ${CMAKE_SOURCE_DIR}/tests/integration/decoder_engine/run_wav_gui.cmake)
    set_tests_properties (test_wsjtx_${fst4_mode_lower}_wav PROPERTIES
      FIXTURES_REQUIRED ${fst4_mode_lower}_engine_wav
      LABELS "gui;decoder;${fst4_mode_lower};integration"
      PROCESSORS 1
      TIMEOUT 390)
  endforeach ()
  if (WSJT_ENABLE_TSAN)
    set_tests_properties (test_wsjtx_jt4_wav test_wsjtx_jt9_wav test_wsjtx_jt65_wav test_wsjtx_q65_wav
      test_wsjtx_fst4_wav test_wsjtx_fst4w_wav PROPERTIES
      ENVIRONMENT "TSAN_OPTIONS=${wsjt_tsan_gui_options}")
  endif ()

  set (live_test "test_wsjtx_live_audio_jtty")
  set (loopback_test "test_wsjtx_jtty_tx_loopback")
  set (wsjtx_jtty_tests ${live_test} ${loopback_test})
  add_test (
    NAME ${live_test}
    COMMAND ${CMAKE_COMMAND}
      "-DSJTTY=$<TARGET_FILE:sjtty>"
      "-DWSJTX=$<TARGET_FILE:wsjtx>"
      "-DWORK_DIR=${CMAKE_BINARY_DIR}/Testing/LiveAudio/${live_test}"
      "-DTEST_ID=${live_test}"
      "-DAUDIO_SPEED=4"
      "-DEXPECTED=${CMAKE_SOURCE_DIR}/tests/integration/jtty/live_audio.expected.txt"
      -P ${CMAKE_SOURCE_DIR}/tests/integration/jtty/run_live_audio.cmake)
  set_tests_properties (${live_test} PROPERTIES
    COST 21
    LABELS "gui;audio;jtty;integration;accelerated"
    PROCESSORS 1
    TIMEOUT 120)
  if (WIN32)
    set_tests_properties (${live_test} PROPERTIES TIMEOUT 210)
  endif ()

  add_test (
    NAME ${loopback_test}
    COMMAND ${CMAKE_COMMAND}
      "-DWSJTX=$<TARGET_FILE:wsjtx>"
      "-DWORK_DIR=${CMAKE_BINARY_DIR}/Testing/LiveAudio/${loopback_test}"
      "-DTEST_ID=${loopback_test}"
      "-DAUDIO_SPEED=4"
      "-DEXPECTED=${CMAKE_SOURCE_DIR}/tests/integration/jtty/tx_loopback.expected.txt"
      -P ${CMAKE_SOURCE_DIR}/tests/integration/jtty/run_tx_loopback.cmake)
  set_tests_properties (${loopback_test} PROPERTIES
    COST 37
    LABELS "gui;audio;jtty;integration;accelerated"
    PROCESSORS 1
    TIMEOUT 600)
  # NBMODES-IC8TEM: FST4, FST4W, JT4 e JTTY non sono tra i modi del programma (tolti dai menu): le prove
  # grafiche dei tre modi restano definite ma disattivate. Le prove sul codice dei decoder restano attive.
  set_tests_properties (test_wsjtx_fst4_wav test_wsjtx_fst4w_wav test_wsjtx_jt4_wav ${live_test} ${loopback_test}
    PROPERTIES DISABLED TRUE)

  if (WSJT_ENABLE_TSAN)
    set_tests_properties (
      ${wsjtx_jtty_tests}
      PROPERTIES ENVIRONMENT "TSAN_OPTIONS=${wsjt_tsan_gui_options}")
  endif ()
endif ()

# These GUI tests read samples/, which source archives omit.
if (NOT EXISTS "${CMAKE_SOURCE_DIR}/samples")
  foreach (sample_test test_wsjtx_live_audio_ft8
      test_wsjtx_live_audio_ft8_two_stage test_wsjtx_live_audio_ft8_three_stage
      test_wsjtx_jt9_wav)
    if (TEST ${sample_test})
      set_tests_properties (${sample_test} PROPERTIES DISABLED TRUE)
    endif ()
  endforeach ()
endif ()

# make a library for WSJT-X UDP servers
# add_library (wsjtx_udp SHARED ${UDP_library_CXXSRCS})
add_library (wsjtx_udp-static STATIC ${UDP_library_CXXSRCS})
wsjt_enable_qt_automoc (wsjtx_udp-static)
#target_include_directories (wsjtx_udp
#  INTERFACE
#  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/wsjtx>
#  )
target_include_directories (wsjtx_udp-static
  INTERFACE
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/wsjtx>
  )
#set_target_properties (wsjtx_udp PROPERTIES
#  PUBLIC_HEADER "${UDP_library_HEADERS}"
#  )
set_target_properties (wsjtx_udp-static PROPERTIES
  OUTPUT_NAME wsjtx_udp
  )
target_compile_definitions (wsjtx_udp-static PUBLIC UDP_STATIC_DEFINE)
target_link_libraries (wsjtx_udp-static Qt5::Network Qt5::Gui)
generate_export_header (wsjtx_udp-static BASE_NAME udp)

generate_version_info (udp_daemon_VERSION_RESOURCES
  NAME udp_daemon
  BUNDLE ${PROJECT_BUNDLE_NAME}
  ICON ${WSJTX_ICON_FILE}
  FILE_DESCRIPTION "Example WSJT-X UDP Message Protocol daemon"
  )
add_executable (udp_daemon UDPExamples/UDPDaemon.cpp ${udp_daemon_VERSION_RESOURCES})
wsjt_enable_qt_automoc (udp_daemon)
target_link_libraries (udp_daemon wsjtx_udp-static)

generate_version_info (wsjtx_app_version_VERSION_RESOURCES
  NAME wsjtx_app_version
  BUNDLE ${PROJECT_BUNDLE_NAME}
  ICON ${WSJTX_ICON_FILE}
  FILE_DESCRIPTION "Display WSJT-X Application Version on console"
  )
add_executable (wsjtx_app_version AppVersion/AppVersion.cpp ${wsjtx_app_version_VERSION_RESOURCES})
target_link_libraries (wsjtx_app_version wsjt_qt)

# IC8TEM-Claude (1/1/2027, voce 926, IC8TEM: «Sì, nella 1.19»): guardiano del PTT, un processo minimo che riporta la radio in
# ricezione se NBMODES sparisce in TX. Di Hamlib usa solo i tipi: la DLL la carica quando serve
if (WIN32)
  generate_version_info (nbm_ptt_guard_VERSION_RESOURCES
    NAME nbm-ptt-guard
    BUNDLE ${PROJECT_BUNDLE_NAME}
    ICON ${WSJTX_ICON_FILE}
    FILE_DESCRIPTION "NBMODES-IC8TEM PTT guard"
    )
  add_executable (nbm-ptt-guard WIN32 Transceiver/ptt-guard/nbm-ptt-guard.cpp ${nbm_ptt_guard_VERSION_RESOURCES})
  target_include_directories (nbm-ptt-guard PRIVATE ${CMAKE_SOURCE_DIR} ${Hamlib_INCLUDE_DIR})
  target_compile_options (nbm-ptt-guard PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Os -fno-exceptions -fno-rtti>)
  target_link_libraries (nbm-ptt-guard -static-libgcc -static-libstdc++ ws2_32)
  add_dependencies (wsjtx nbm-ptt-guard)
endif ()

generate_version_info (message_aggregator_VERSION_RESOURCES
  NAME message_aggregator
  BUNDLE ${PROJECT_BUNDLE_NAME}
  ICON ${WSJTX_ICON_FILE}
  FILE_DESCRIPTION "Example WSJT-X UDP Message Protocol application"
  )
add_resources (message_aggregator_RESOURCES /qss ${message_aggregator_STYLESHEETS})
configure_file (UDPExamples/message_aggregator.qrc.in message_aggregator.qrc @ONLY)
qt5_add_resources (message_aggregator_RESOURCES_RCC
  ${CMAKE_CURRENT_BINARY_DIR}/message_aggregator.qrc
  contrib/QDarkStyleSheet/qdarkstyle/style.qrc
  )
add_executable (message_aggregator
  ${message_aggregator_CXXSRCS}
  ${message_aggregator_RESOURCES_RCC}
  ${message_aggregator_VERSION_RESOURCES}
  )
wsjt_enable_qt_automoc (message_aggregator)
target_link_libraries (message_aggregator wsjt_qt Qt5::Widgets wsjtx_udp-static)

if (WSJT_CREATE_WINMAIN)
  set_target_properties (message_aggregator PROPERTIES WIN32_EXECUTABLE ON)
endif (WSJT_CREATE_WINMAIN)

if (UNIX)
  if (NOT WSJT_SKIP_MANPAGES)
    add_subdirectory (manpages)
    add_dependencies (wsjtx manpages)
  endif (NOT WSJT_SKIP_MANPAGES)
  if (NOT APPLE)
    add_subdirectory (debian)
    add_dependencies (wsjtx debian)
  endif (NOT APPLE)
endif (UNIX)

include (CMake/Install.cmake)


find_package (Git QUIET)
# Without SOURCE_DATE_EPOCH or Git the expiry is fixed at configure time,
# so a later install does not rebuild main.cpp.
string (TIMESTAMP wsjtx_CONFIGURE_EPOCH "%s" UTC)
# creates or updates ${PROJECT_BINARY_DIR}/scs_version.h and
# prerelease_expiry.h using cmake scripts
add_custom_target (revisiontag
  COMMAND ${CMAKE_COMMAND}
  -D SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}
  -D BINARY_DIR=${CMAKE_CURRENT_BINARY_DIR}
  -D OUTPUT_DIR=${PROJECT_BINARY_DIR}
  -D SOURCE_REVISION=${WSJT_SOURCE_REVISION}
  -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/getsvn.cmake
  COMMAND ${CMAKE_COMMAND}
  -D CHANNEL=${WSJT_RELEASE_CHANNEL}
  -D SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}
  -D OUTPUT_DIR=${PROJECT_BINARY_DIR}
  -D GIT_EXECUTABLE=${GIT_EXECUTABLE}
  -D CONFIGURE_EPOCH=${wsjtx_CONFIGURE_EPOCH}
  -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/prerelease_expiry.cmake
  VERBATIM
  BYPRODUCTS scs_version.h prerelease_expiry.h
  COMMENT "Getting source control system revision and prerelease expiry information"
  )
# explicitly say that the wsjt_qt depends on custom target, this is
# done indirectly so that the revisiontag target gets built exactly
# once per build
add_dependencies (wsjt_qt revisiontag)
add_dependencies (wsjtx revisiontag)
add_dependencies (jt9 revisiontag)
add_dependencies (wsjt-codec revisiontag)
add_dependencies (wsprd revisiontag)
if (WIN32)
  add_dependencies (nbm-ptt-guard revisiontag)
endif ()
# IC8TEM-Claude (23/12, voce 731, da WSJT-X 5141891f1): anche questi leggono scs_version.h
add_dependencies (udp_daemon revisiontag)
if (TARGET ft8sim)
  add_dependencies (ft8sim revisiontag)
endif ()


#
# versioning and configuration
#
configure_file (
  "${CMAKE_CURRENT_SOURCE_DIR}/wsjtx_config.h.in"
  "${CMAKE_CURRENT_BINARY_DIR}/wsjtx_config.h"
  )


if (NOT WIN32 AND NOT APPLE)
  # install a desktop file so wsjtx appears in the application start
  # menu with an icon
  install (
    FILES wsjtx.desktop message_aggregator.desktop
    DESTINATION share/applications
    #COMPONENT runtime
    )
  install (
    FILES icons/Unix/wsjtx_icon.png
    DESTINATION share/pixmaps
    #COMPONENT runtime
    )
endif (NOT WIN32 AND NOT APPLE)

if (APPLE)
  set (CMAKE_POSTFLIGHT_SCRIPT
    "${wsjtx_BINARY_DIR}/postflight.sh")
  set (CMAKE_POSTUPGRADE_SCRIPT
    "${wsjtx_BINARY_DIR}/postupgrade.sh")
  configure_file ("${wsjtx_SOURCE_DIR}/Darwin/postflight.sh.in"
    "${CMAKE_POSTFLIGHT_SCRIPT}")
  configure_file ("${wsjtx_SOURCE_DIR}/Darwin/postupgrade.sh.in"
    "${CMAKE_POSTUPGRADE_SCRIPT}")
  add_custom_command(
          TARGET wsjtx POST_BUILD
          COMMAND ${CMAKE_COMMAND} -E copy
          $<TARGET_FILE:jt9>
          $<TARGET_BUNDLE_CONTENT_DIR:wsjtx>/MacOS/
          COMMENT "Copying jt9 into WSJT-X bundle"
  )
endif ()


set (wsjt_enable_bundle_fixup FALSE)
if (NOT is_debug_build)
  if (WIN32 AND NOT WSJT_SKIP_BUNDLE_FIXUP)
    set (wsjt_enable_bundle_fixup TRUE)
  elseif (APPLE AND WSJT_MACOS_INSTALL_TIME_FIXUP AND NOT WSJT_SKIP_BUNDLE_FIXUP)
    set (wsjt_enable_bundle_fixup TRUE)
  endif ()
endif ()

if (wsjt_enable_bundle_fixup)
  # add this sub-sirectory after all install steps and other
  # sub-directories to ensure that all executables are in-place before
  # any fixup is done
  add_subdirectory (bundle_fixup)
endif ()


#
# packaging
#
set (CPACK_PACKAGE_DESCRIPTION_FILE "${CMAKE_SOURCE_DIR}/package_description.txt")
set (CPACK_MONOLITHIC_INSTALL 1)
# NBMODES-IC8TEM (IC8TEM 3/12): il nome del pacchetto non deve piu' dire "wsjtx". Era
# ${CMAKE_PROJECT_NAME} (= "wsjtx" da project(wsjtx)), che compariva nel nome del file
# dell'installatore e nelle stringhe NSIS/DEB/RPM che ne derivano. Non rinomino project()
# (toccherebbe nomi binari, target e cartelle dati): cambio solo la dicitura del pacchetto.
# La versione base resta accreditata a parte come "(WSJT-X x.y.z)" nei metadati.
set (CPACK_PACKAGE_NAME "${NBM_APP_NAME}")   # IC8TEM-Claude 4/12: NBMODES-COLLAUDO nella build di collaudo
set (CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set (CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set (CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION_PATCH}${BUILD_TYPE_REVISION}")

if (WIN32)
  set (CPACK_GENERATOR "NSIS")
  add_subdirectory (CMake/NSIS)
  add_dependencies (wsjtx wsjtx-launch-user)
elseif (APPLE)
  set (CPACK_GENERATOR "DragNDrop")
else ()
  find_program (DPKG_BUILDER dpkg-buildpackage DOC "Debian package builder")
  if (DPKG_BUILDER)
    #
    # Derive the correct filename for a Debian package because the DEB
    # generator doesn't do this correctly at present.
    #
    if (NOT CPACK_DEBIAN_PACKAGE_ARCHITECTURE)
      find_program (DPKG_PROGRAM dpkg DOC "dpkg program of Debian-based systems")
      if (DPKG_PROGRAM)
        execute_process (
	  COMMAND ${DPKG_PROGRAM} --print-architecture
	  OUTPUT_VARIABLE CPACK_DEBIAN_PACKAGE_ARCHITECTURE
	  OUTPUT_STRIP_TRAILING_WHITESPACE
	  )
      else (DPKG_PROGRAM)
        set (CPACK_DEBIAN_PACKAGE_ARCHITECTURE noarch)
      endif (DPKG_PROGRAM)
    endif ()

    list (APPEND CPACK_GENERATOR "DEB")
  endif (DPKG_BUILDER)

  find_program (RPMBUILDER rpmbuild DOC "RPM package builder")
  if (RPMBUILDER)
    list (APPEND CPACK_GENERATOR "RPM")
  endif (RPMBUILDER)
endif ()

set (CPACK_DEBIAN_PACKAGE_VERSION "${wsjtx_PACKAGE_VERSION}")
set (CPACK_DEBIAN_PACKAGE_HOMEPAGE "${PROJECT_HOMEPAGE}")
set (CPACK_DEBIAN_PACKAGE_SECTION "hamradio")
set (CPACK_DEBIAN_PACKAGE_DEPENDS "libgfortran5 (>=8.3) | libgfortran4 (>=7.3) | libgfortran3 (>=6.3), libfftw3-single3 (>=3.3), libgomp1 (>=6), libqt5serialport5 (>=5.7), libqt5multimedia5-plugins (>=5.7), libqt5widgets5 (>=5.7), libqt5network5 (>=5.7), libqt5printsupport5 (>=5.7), libqt5websockets5 (>=5.7),  libqt5sql5-sqlite (>=5.7), libusb-1.0-0 (>=1.0.21)")
if (NOT Boost_USE_STATIC_LIBS)
  string (APPEND CPACK_DEBIAN_PACKAGE_DEPENDS ", libboost-log1.62.0 (>=1.62.0) | libboost-log1.65.1 (>=1.65.1) | libboost-log1.67.0 (>=1.67.0) | libboost-log1.71.0 (>=1.71.0) | libboost-log1.74.0 (>=1.74.0) | libboost-log1.81.0 (>=1.81.0) | libboost-log1.83.0 (>=1.83.0) | libboost-log1.85.0 (>=1.85.0)")
endif ()
set (CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
if (CPACK_DEBIAN_PACKAGE_ARCHITECTURE STREQUAL "armhf")
  # Private-prefix FFTW and runtime-loaded plugins need explicit dependencies.
  set (CPACK_DEBIAN_PACKAGE_DEPENDS "libfftw3-single3 (>=3.3), libqt5multimedia5-plugins (>=5.7), libqt5sql5-sqlite (>=5.7)")
endif ()
# The downstream WSJT-X Improved fork uses the same executable, data, and doc
# paths as mainline. Replace its packages so the installations cannot mix,
# while preserving dependencies such as `js8call` through virtual packages.
set (CPACK_DEBIAN_PACKAGE_PROVIDES "wsjtx-data (= ${wsjtx_PACKAGE_VERSION}), wsjtx-doc (= ${wsjtx_PACKAGE_VERSION}), wsjtx-improved-data (= ${wsjtx_PACKAGE_VERSION}), wsjtx-improved-doc (= ${wsjtx_PACKAGE_VERSION})")
set (CPACK_DEBIAN_PACKAGE_REPLACES "wsjtx-improved, wsjtx-data, wsjtx-doc, wsjtx-improved-data, wsjtx-improved-doc")
# WSJT-X Improved is a downstream fork, not a versioned upgrade.
# Its packages can compare newer than mainline despite incompatible binaries
# and shared files, so these relationships must not be version-qualified.
set (CPACK_DEBIAN_PACKAGE_BREAKS "wsjtx-improved, wsjtx-improved-data, wsjtx-improved-doc")
set (CPACK_DEBIAN_PACKAGE_CONFLICTS "wsjtx-data (<< ${wsjtx_PACKAGE_VERSION}), wsjtx-doc (<< ${wsjtx_PACKAGE_VERSION})")

if (NOT CPACK_RPM_PACKAGE_ARCHITECTURE)
  set (CPACK_RPM_PACKAGE_ARCHITECTURE ${CMAKE_SYSTEM_PROCESSOR})
endif ()
set (CPACK_RPM_PACKAGE_VERSION "${wsjtx_PACKAGE_VERSION}")
set (CPACK_RPM_PACKAGE_REQUIRES "qt5-qtbase >= 5.9, qt5-qtserialport >= 5.9, qt5-qtmultimedia >= 5.9, qt5-qtwebsockets >= 5.9, qt5-qtsvg >= 5.9, libusbx >= 1.0.22, libgfortran >= 7, libgomp >= 7, fftw-libs-single >= 3.3")
if (NOT Boost_USE_STATIC_LIBS)
  string (APPEND CPACK_RPM_PACKAGE_REQUIRES ", boost-log >= 1.62")
endif ()
set (CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION /usr/share/pixmaps /usr/share/applications /usr/share/man /usr/share/man1)

# IC8TEM-Claude (11/12, voce 290, IC8TEM: «mi servono almeno due pacchetti per mac, pacchetti win 7, win 32-64,
# pacchetti linux»): l'installatore Windows controlla ucrtbase.dll (KB2999226 su Windows 7) solo se il
# compilatore usa davvero la UCRT (MSYS2 ucrt64). La build a 32 bit con MXE usa msvcrt.dll e non ne ha bisogno.
set (NBM_NEEDS_UCRT OFF)
if (WIN32)
  include (CheckCSourceCompiles)
  check_c_source_compiles ("#include <stdio.h>
#ifndef _UCRT
#error msvcrt
#endif
int main (void) { return 0; }" NBM_TOOLCHAIN_IS_UCRT)
  if (NBM_TOOLCHAIN_IS_UCRT)
    set (NBM_NEEDS_UCRT ON)
  endif ()
endif ()

configure_file ("${PROJECT_SOURCE_DIR}/CMakeCPackOptions.cmake.in"
  "${PROJECT_BINARY_DIR}/CMakeCPackOptions.cmake" @ONLY)
set (CPACK_PROJECT_CONFIG_FILE "${PROJECT_BINARY_DIR}/CMakeCPackOptions.cmake")

include (CPack)


# NBMODES-IC8TEM: eseguibili con nomi propri, diversi da quelli di WSJT-X (macOS resta com'e' per ora:
# il nome del bundle segue il progetto).
if (NOT APPLE)
  set_target_properties (wsjtx PROPERTIES OUTPUT_NAME nbmodes)
  set_target_properties (jt9 PROPERTIES OUTPUT_NAME nbmodes-decoder)
  target_compile_definitions (jt9 PRIVATE JT9_PROGRAM_NAME=\"nbmodes-decoder\")
  set_target_properties (wsprd PROPERTIES OUTPUT_NAME nbmodes-wsprd)
  set_target_properties (message_aggregator PROPERTIES OUTPUT_NAME nbmodes-message-aggregator)
endif ()

