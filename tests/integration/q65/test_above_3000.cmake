# SPDX-License-Identifier: GPL-3.0-or-later
# IC8TEM-Claude (25/12, voce 780): segnali Q65 simulati lontani da RX, coi toni sopra i 3000 Hz. Il segnale nel tempo si
# tagliava a 3000 Hz e di questi non se ne leggeva nessuno: 60E a 2000 Hz (toni fino a 3700), 60C e 60A tutti sopra
file (REMOVE_RECURSE "${WORK_DIR}")
foreach (signal "E;2000;-17" "C;3600;-19" "A;3300;-21")
  list (GET signal 0 submode)
  list (GET signal 1 frequency)
  list (GET signal 2 snr)
  set (directory "${WORK_DIR}/${submode}${frequency}")
  file (MAKE_DIRECTORY "${directory}")
  execute_process (COMMAND "${SIMULATOR}" "K1ABC I4XYZ JN54" ${submode} ${frequency} 0 0.0 0 0 60 1 3 ${snr}
    WORKING_DIRECTORY "${directory}" RESULT_VARIABLE result OUTPUT_QUIET)
  file (GLOB waves RELATIVE "${directory}" "${directory}/*.wav")
  list (LENGTH waves count)
  if (NOT "${result}" STREQUAL "0" OR NOT count EQUAL 3)
    message (FATAL_ERROR "q65sim: ${result}, ${count} file")
  endif ()
  execute_process (COMMAND "${DECODER}" -3 -p 60 -b ${submode} -f 700 -F 100 -H 4000 -d 1 -a . -t . ${waves}
    WORKING_DIRECTORY "${directory}" RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors)
  string (REGEX MATCHALL "K1ABC I4XYZ JN54" lines "${output}")
  list (LENGTH lines read)
  if (NOT "${result}" STREQUAL "0" OR read LESS 3)
    message (FATAL_ERROR "Q65-60${submode} a ${frequency} Hz: letti ${read} su 3 (${result})\n${output}\n${errors}")
  endif ()
  message (STATUS "Q65-60${submode} a ${frequency} Hz: letti ${read} su 3")
endforeach ()
