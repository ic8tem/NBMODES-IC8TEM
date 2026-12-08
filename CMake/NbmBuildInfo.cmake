# NBMODES-IC8TEM: marca di provenienza della build (commit, ramo, data, CI, ufficiale/modificata).
# Tutto a tempo di compilazione, nessun dato dell'utente. Il risultato va in nbm_build_info.h.
find_package (Git QUIET)
set (NBM_GIT_COMMIT "sconosciuto")
set (NBM_GIT_BRANCH "")
set (NBM_GIT_DIRTY "")
if (GIT_FOUND AND EXISTS "${CMAKE_SOURCE_DIR}/.git")
  execute_process (COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" OUTPUT_VARIABLE NBM_GIT_COMMIT
    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  execute_process (COMMAND "${GIT_EXECUTABLE}" rev-parse --abbrev-ref HEAD
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" OUTPUT_VARIABLE NBM_GIT_BRANCH
    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  execute_process (COMMAND "${GIT_EXECUTABLE}" status --porcelain --untracked-files=no
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" OUTPUT_VARIABLE _nbm_git_status ERROR_QUIET)
  if (_nbm_git_status)
    set (NBM_GIT_DIRTY "-dirty")
  endif ()
endif ()
# ramo preferito dalla CI (GITHUB_REF_NAME), poi quello di Git
if (NOT NBM_GIT_BRANCH AND DEFINED ENV{GITHUB_REF_NAME})
  set (NBM_GIT_BRANCH "$ENV{GITHUB_REF_NAME}")
endif ()
# informazioni della compilazione CI (dalle variabili d'ambiente del workflow)
set (NBM_CI_RUN "")
set (NBM_CI_URL "")
if (DEFINED ENV{GITHUB_RUN_NUMBER})
  set (NBM_CI_RUN "$ENV{GITHUB_RUN_NUMBER}")
  if (DEFINED ENV{GITHUB_SERVER_URL} AND DEFINED ENV{GITHUB_REPOSITORY} AND DEFINED ENV{GITHUB_RUN_ID})
    set (NBM_CI_URL "$ENV{GITHUB_SERVER_URL}/$ENV{GITHUB_REPOSITORY}/actions/runs/$ENV{GITHUB_RUN_ID}")
  endif ()
endif ()
# ufficiale solo se compilata dalla CI e albero pulito; altrimenti «di prova» o «modificata»
# voce 29: la build di sviluppo (opzione NBM_SVILUPPO) lo dice nel titolo e nel registro
if (NBM_SVILUPPO)
  set (NBM_BUILD_KIND "sviluppo")
elseif (NBM_CI_RUN AND NOT NBM_GIT_DIRTY)
  set (NBM_BUILD_KIND "ufficiale")
elseif (NBM_GIT_DIRTY)
  set (NBM_BUILD_KIND "modificata")
else ()
  set (NBM_BUILD_KIND "di prova")
endif ()
string (TIMESTAMP NBM_BUILD_DATE "%Y-%m-%d %H:%M UTC" UTC)
string (SUBSTRING "${NBM_GIT_COMMIT}" 0 10 NBM_GIT_SHORT)
configure_file ("${CMAKE_SOURCE_DIR}/CMake/nbm_build_info.h.in"
                "${CMAKE_BINARY_DIR}/generated/nbm_build_info.h" @ONLY)
message (STATUS "Marca build NBMODES: ${NBM_GIT_SHORT}${NBM_GIT_DIRTY} ramo ${NBM_GIT_BRANCH} (${NBM_BUILD_KIND})")
