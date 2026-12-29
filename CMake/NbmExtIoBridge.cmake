# IC8TEM-Claude (22/12, voce 565, IC8TEM: «sdrplay, le extio, ic7610 per uso di map65 e qmap»): nbm-extio32.exe, il ponte per
# le DLL ExtIO a 32 bit (Audio/extio32/nbm-extio32.c).
# IC8TEM-Claude (29/12, voce 813, IC8TEM: «Sì, preparale»): e nbm-extio64.exe, dallo stesso sorgente, per quelle a 64 bit: una DLL
# che si pianta o chiude il programma (ExtIO_sddc per l'RX888) non deve chiudere NBMODES. NBMODES a 64 bit li ha tutti e due,
# quello a 32 bit solo nbm-extio32.exe, fatto dal suo compilatore. Senza ponte la DLL della stessa architettura gira dentro
# NBMODES, come prima.
#
# Quello a 32 bit lo compila il gcc a 64 della build: sa fare codice a 32 bit, ma senza la libreria C. CMake non cambia compilatore da un programma
# all'altro, percio' qui ci sono comandi scritti a mano al posto di add_executable; le funzioni di kernel32 e user32 vengono da
# due elenchi (.def). Se il compilatore non sa fare i 32 bit la configurazione si ferma subito, invece di lasciar uscire un
# NBMODES che non apre quasi nessuna DLL ExtIO.
#
# Si include dopo GNUInstallDirs e prima di tests/, che con nbm_extio32_build fa le DLL finte di test_nbm_extio_bridge.
if (NOT WIN32 OR NOT CMAKE_C_COMPILER_ID STREQUAL "GNU")
  return ()
endif ()
# le DLL fatte con gcc vogliono la pila allineata a 16 byte, ma a 32 bit senza SSE gcc la tiene a 4: cosi' ogni funzione la
# riallinea da se'. Vale anche per NBMODES a 32 bit, quando carica le DLL direttamente
set (NBM_EXTIO32_STACK -mpreferred-stack-boundary=4 -mincoming-stack-boundary=2)
if (NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  set_property (SOURCE "${CMAKE_SOURCE_DIR}/Audio/NbmSdrExtIo.cpp" APPEND PROPERTY COMPILE_OPTIONS ${NBM_EXTIO32_STACK})
endif ()
option (NBM_EXTIO_BRIDGE "Programmi ponte per le DLL ExtIO (nbm-extio32.exe, nbm-extio64.exe)" ON)
if (NOT NBM_EXTIO_BRIDGE)
  return ()
endif ()

set (NBM_EXTIO32_SOURCE_DIR "${CMAKE_SOURCE_DIR}/Audio/extio32")
set (NBM_EXTIO32_WORK_DIR "${CMAKE_BINARY_DIR}/CMakeFiles/nbm-extio32")
set (_nbm_cflags -O2 -ffreestanding -fno-builtin -fno-stack-protector -fno-ident -Wall -Wextra)
set (NBM_EXTIO32_CFLAGS -m32 -march=i686 -mno-sse ${NBM_EXTIO32_STACK} ${_nbm_cflags} -fno-asynchronous-unwind-tables)
# a 64 bit le tabelle per risalire la pila servono: senza, Windows non arriva al nostro gestore degli errori della DLL
set (NBM_EXTIO64_CFLAGS -m64 ${_nbm_cflags})
get_filename_component (_nbm_cc_dir "${CMAKE_C_COMPILER}" DIRECTORY)
find_program (NBM_DLLTOOL NAMES dlltool HINTS "${_nbm_cc_dir}")
find_program (NBM_WINDRES NAMES windres HINTS "${_nbm_cc_dir}")
if (CMAKE_CROSSCOMPILING OR NOT NBM_WINDRES)                    # in incrocio (MXE) ha il nome del bersaglio davanti: CMakeLists.txt lo sa gia'
  set (NBM_WINDRES "${CMAKE_RC_COMPILER}")
endif ()
mark_as_advanced (NBM_DLLTOOL NBM_WINDRES)

if (CMAKE_SIZEOF_VOID_P EQUAL 8)
# prova in configurazione: elenco di funzioni, compilazione e collegamento a 32 bit
if (NOT NBM_EXTIO32_CHECKED STREQUAL "${CMAKE_C_COMPILER} ${CMAKE_C_COMPILER_VERSION} ${NBM_DLLTOOL}")
  set (_nbm_check "${NBM_EXTIO32_WORK_DIR}/prova")
  file (MAKE_DIRECTORY "${_nbm_check}")
  file (WRITE "${_nbm_check}/prova.c"
    "__declspec (dllimport) void __stdcall ExitProcess (unsigned);\nvoid __stdcall start (void) {ExitProcess (0);}\n")
  execute_process (
    COMMAND "${NBM_DLLTOOL}" -m i386 --as-flags=--32 -k -d "${NBM_EXTIO32_SOURCE_DIR}/kernel32.def" -l libkernel32.a
    WORKING_DIRECTORY "${_nbm_check}" RESULT_VARIABLE _nbm_result OUTPUT_VARIABLE _nbm_text ERROR_VARIABLE _nbm_text)
  if (_nbm_result EQUAL 0)
    execute_process (
      COMMAND "${CMAKE_C_COMPILER}" ${NBM_EXTIO32_CFLAGS} -nostdlib -Wl,-e,_start@0 prova.c -L. -lkernel32 -o prova.exe
      WORKING_DIRECTORY "${_nbm_check}" RESULT_VARIABLE _nbm_result OUTPUT_VARIABLE _nbm_text ERROR_VARIABLE _nbm_text)
  endif ()
  if (NOT _nbm_result EQUAL 0)
    message (FATAL_ERROR "Il ponte a 32 bit per le DLL ExtIO (Audio/extio32) non si compila con ${CMAKE_C_COMPILER}: "
      "serve un gcc che accetti -m32, come quello di MSYS2 ucrt64, con dlltool accanto.\n${_nbm_result}\n${_nbm_text}\n"
      "Per fare NBMODES senza il ponte: -DNBM_EXTIO_BRIDGE=OFF (le DLL ExtIO a 32 bit non si apriranno).")
  endif ()
  set (NBM_EXTIO32_CHECKED "${CMAKE_C_COMPILER} ${CMAKE_C_COMPILER_VERSION} ${NBM_DLLTOOL}" CACHE INTERNAL "")
endif ()

# librerie di importazione a 32 bit
set (NBM_EXTIO32_LIBS)
foreach (_nbm_lib kernel32 user32)
  add_custom_command (OUTPUT "${NBM_EXTIO32_WORK_DIR}/lib${_nbm_lib}.a"
    COMMAND "${NBM_DLLTOOL}" -m i386 --as-flags=--32 -k -d "${NBM_EXTIO32_SOURCE_DIR}/${_nbm_lib}.def" -l lib${_nbm_lib}.a
    DEPENDS "${NBM_EXTIO32_SOURCE_DIR}/${_nbm_lib}.def"
    WORKING_DIRECTORY "${NBM_EXTIO32_WORK_DIR}"
    COMMENT "Funzioni di ${_nbm_lib}.dll a 32 bit"
    VERBATIM)
  list (APPEND NBM_EXTIO32_LIBS "${NBM_EXTIO32_WORK_DIR}/lib${_nbm_lib}.a")
endforeach ()

# nbm_extio32_build (<uscita> <sorgente.c> [RC <file.rc>] [CFLAGS …] LINK … [DEPENDS …]): un exe o una DLL a 32 bit senza
# libreria C, solo da NBMODES a 64 bit. Il target che ne usa l'uscita da un'altra cartella deve dipendere da nbm-extio32 (le
# librerie le fa lui)
function (nbm_extio32_build output source)
  cmake_parse_arguments (PARSE_ARGV 2 arg "" "RC" "CFLAGS;LINK;DEPENDS")
  get_filename_component (name "${output}" NAME_WE)
  get_filename_component (folder "${output}" DIRECTORY)
  set (objects ${name}.o)
  set (resources)
  if (arg_RC)
    list (APPEND objects ${name}.res.o)
    set (resources COMMAND "${NBM_WINDRES}" -F pe-i386 "${arg_RC}" -o ${name}.res.o)
  endif ()
  add_custom_command (OUTPUT "${output}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${folder}"
    COMMAND "${CMAKE_C_COMPILER}" ${NBM_EXTIO32_CFLAGS} ${arg_CFLAGS} -c "${source}" -o ${name}.o
    ${resources}
    COMMAND "${CMAKE_C_COMPILER}" -m32 -nostdlib -s ${objects} ${arg_LINK} ${NBM_EXTIO32_LIBS} -o "${output}"
    DEPENDS "${source}" ${arg_RC} ${arg_DEPENDS} ${NBM_EXTIO32_LIBS}
    WORKING_DIRECTORY "${NBM_EXTIO32_WORK_DIR}"
    COMMENT "Compilo ${name} a 32 bit"
    VERBATIM)
endfunction ()
endif ()   # NBMODES a 64 bit

# Ognuno in una cartella sua accanto a nbmodes.exe, nella build e nell'installazione: una DLL ExtIO che ne carica un'altra per
# nome (libusb-1.0.dll) la cerca per prima accanto all'eseguibile, e in quella di NBMODES c'e' la copia di NBMODES
string (REPLACE "." "," NBM_EXTIO32_VERSION "${NBM_VERSION_NUMERIC}.0")
set (NBM_EXTIO32_EXE "${CMAKE_BINARY_DIR}/extio32/nbm-extio32.exe")
set (NBM_EXTIO64_EXE "${CMAKE_BINARY_DIR}/extio64/nbm-extio64.exe")
set (_nbm_headers "${NBM_EXTIO32_SOURCE_DIR}/nbm-extio-host.h" "${CMAKE_SOURCE_DIR}/Audio/NbmExtIoBridge.h")
set (_nbm_link -Wl,--subsystem,windows)

macro (nbm_extio_resource bits arch)
  set (NBM_EXTIO_BITS ${bits})
  set (NBM_EXTIO_ARCH ${arch})
  configure_file ("${NBM_EXTIO32_SOURCE_DIR}/nbm-extio32.rc.in" "${NBM_EXTIO32_WORK_DIR}/nbm-extio${bits}.rc" @ONLY)
endmacro ()

# Il ponte della stessa architettura di NBMODES: senza libreria C anche lui, cosi' non gli serve nessuna DLL di MinGW, ma con le
# librerie di importazione del compilatore
function (nbm_extio_own_bridge bits format entry)
  set (exe "${NBM_EXTIO${bits}_EXE}")
  get_filename_component (folder "${exe}" DIRECTORY)
  add_custom_command (OUTPUT "${exe}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${folder}"
    COMMAND "${CMAKE_C_COMPILER}" ${NBM_EXTIO${bits}_CFLAGS} -c "${NBM_EXTIO32_SOURCE_DIR}/nbm-extio32.c" -o nbm-extio${bits}.o
    COMMAND "${NBM_WINDRES}" -F ${format} nbm-extio${bits}.rc -o nbm-extio${bits}.res.o
    COMMAND "${CMAKE_C_COMPILER}" -m${bits} -nostdlib -s nbm-extio${bits}.o nbm-extio${bits}.res.o ${_nbm_link} -Wl,-e,${entry}
      -lkernel32 -luser32 -o "${exe}"
    DEPENDS "${NBM_EXTIO32_SOURCE_DIR}/nbm-extio32.c" "${NBM_EXTIO32_WORK_DIR}/nbm-extio${bits}.rc" ${_nbm_headers}
    WORKING_DIRECTORY "${NBM_EXTIO32_WORK_DIR}"
    COMMENT "Compilo nbm-extio${bits} a ${bits} bit"
    VERBATIM)
endfunction ()

nbm_extio_resource (32 x86)
if (CMAKE_SIZEOF_VOID_P EQUAL 8)
  nbm_extio32_build ("${NBM_EXTIO32_EXE}" "${NBM_EXTIO32_SOURCE_DIR}/nbm-extio32.c"
    RC "${NBM_EXTIO32_WORK_DIR}/nbm-extio32.rc"
    LINK ${_nbm_link} -Wl,-e,_start@0 -Wl,--stack,1048576
    DEPENDS ${_nbm_headers})
  nbm_extio_resource (64 amd64)
  nbm_extio_own_bridge (64 pe-x86-64 start)
  add_custom_target (nbm-extio64 ALL DEPENDS "${NBM_EXTIO64_EXE}")
  install (PROGRAMS "${NBM_EXTIO64_EXE}" DESTINATION ${CMAKE_INSTALL_BINDIR}/extio64)
else ()
  nbm_extio_own_bridge (32 pe-i386 _start@0)
endif ()
add_custom_target (nbm-extio32 ALL DEPENDS "${NBM_EXTIO32_EXE}")
install (PROGRAMS "${NBM_EXTIO32_EXE}" DESTINATION ${CMAKE_INSTALL_BINDIR}/extio32)
