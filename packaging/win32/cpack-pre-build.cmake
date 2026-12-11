# IC8TEM-Claude (11/12, voce 290, IC8TEM: «mi servono almeno due pacchetti per mac, pacchetti win 7, win 32-64,
# pacchetti linux»): script CPACK_PRE_BUILD_SCRIPTS della build Windows 32 bit (MXE). CPack ha gia' installato
# i file nella cartella di lavoro; qui si aggiungono DLL e plugin Qt (niente fixup_bundle in incrocio) e si
# controlla che nulla importi API di Windows 8+, prima che makensis crei l'installatore.
# Variabili d'ambiente: NBM_MXE_SYSROOT (obbligatoria), NBM_HAMLIB_PREFIX (facoltativa), OBJDUMP.
set (_nbm_dir "${CPACK_TEMPORARY_INSTALL_DIRECTORY}")
if (NOT _nbm_dir)
  set (_nbm_dir "${CPACK_TEMPORARY_DIRECTORY}")
endif ()
if (NOT _nbm_dir OR NOT IS_DIRECTORY "${_nbm_dir}")
  message (FATAL_ERROR "cpack-pre-build: cartella di lavoro di CPack non trovata")
endif ()
if (NOT DEFINED ENV{NBM_MXE_SYSROOT})
  message (FATAL_ERROR "cpack-pre-build: manca NBM_MXE_SYSROOT")
endif ()
get_filename_component (_nbm_here "${CMAKE_CURRENT_LIST_FILE}" DIRECTORY)
execute_process (COMMAND bash "${_nbm_here}/copia-dll.sh" "${_nbm_dir}" "$ENV{NBM_MXE_SYSROOT}" "$ENV{NBM_HAMLIB_PREFIX}"
  RESULT_VARIABLE _nbm_rc)
if (NOT _nbm_rc EQUAL 0)
  message (FATAL_ERROR "copia-dll.sh fallito (${_nbm_rc})")
endif ()
execute_process (COMMAND bash "${_nbm_here}/controlla-win7.sh" "${_nbm_dir}" RESULT_VARIABLE _nbm_rc)
if (NOT _nbm_rc EQUAL 0)
  message (FATAL_ERROR "controlla-win7.sh: il pacchetto importa API che Windows 7 non ha")
endif ()
