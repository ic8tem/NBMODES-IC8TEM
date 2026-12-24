# SPDX-License-Identifier: GPL-3.0-or-later
# IC8TEM-Claude (24/12, voce 777): quattro file Q65-120F simulati, larghi 300 Hz a -19 dB. Partendo dalle larghezze del
# sottomodo A se ne leggeva 1
file (REMOVE_RECURSE "${WORK_DIR}")
file (MAKE_DIRECTORY "${WORK_DIR}")
execute_process (COMMAND "${SIMULATOR}" "K1ABC I4XYZ JN54" F 1000 300 0.0 0 0 120 1 4 -19
  WORKING_DIRECTORY "${WORK_DIR}" RESULT_VARIABLE result OUTPUT_QUIET)
file (GLOB waves RELATIVE "${WORK_DIR}" "${WORK_DIR}/*.wav")
list (LENGTH waves count)
if (NOT "${result}" STREQUAL "0" OR NOT count EQUAL 4)
  message (FATAL_ERROR "q65sim: ${result}, ${count} file")
endif ()
execute_process (COMMAND "${DECODER}" -3 -p 120 -b F -f 1000 -F 200 -d 1 -a . -t . ${waves}
  WORKING_DIRECTORY "${WORK_DIR}" RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors)
string (REGEX MATCHALL "K1ABC I4XYZ JN54" lines "${output}")
list (LENGTH lines read)
if (NOT "${result}" STREQUAL "0" OR read LESS 3)
  message (FATAL_ERROR "Q65-120F largo: letti ${read} su 4 (${result})\n${output}\n${errors}")
endif ()
message (STATUS "Q65-120F largo: letti ${read} su 4")
