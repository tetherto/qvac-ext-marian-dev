# Checks that marian-conv installs Marian's error handlers before createLoggers().
#
# Reading an empty .npz throws std::runtime_error, which nothing in marian-conv
# catches, so std::terminate runs. With the opt-in, that is Marian's handler, which
# reports "Unhandled exception of type ..."; without it, the C++ runtime's default
# handler reports the exception in its own words.
#
# Usage: cmake -DMARIAN=<executable> [-DSUBCOMMAND=convert] -DWORK_DIR=<dir> -P conv_error_handlers.cmake
# SUBCOMMAND runs the conversion through the `marian` dispatcher instead of marian-conv.

foreach(var MARIAN WORK_DIR)
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "${var} is not set")
  endif()
endforeach()

set(name conv_error_handlers)
if(SUBCOMMAND)
  set(name "${name}_${SUBCOMMAND}")
endif()
set(model "${WORK_DIR}/${name}_empty.npz")
file(WRITE "${model}" "")

execute_process(
  COMMAND "${MARIAN}" ${SUBCOMMAND} --from "${model}" --to "${WORK_DIR}/${name}_out.bin"
  RESULT_VARIABLE result
  OUTPUT_VARIABLE stdout
  ERROR_VARIABLE stderr)

if(result EQUAL 0)
  message(FATAL_ERROR "Conversion of an empty .npz succeeded.\nstderr:\n${stderr}")
endif()
if(NOT stderr MATCHES "Unhandled exception of type")
  message(FATAL_ERROR
    "Marian's terminate handler did not report the exception, so the error handlers "
    "were not installed.\nexit: ${result}\nstderr:\n${stderr}")
endif()
