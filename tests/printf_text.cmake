# OUTPUT_VARIABLE normalizes newlines. Inspect the redirected bytes instead.
execute_process(COMMAND "${emulator}" "${guest}" OUTPUT_FILE "${capture}" RESULT_VARIABLE result)
file(READ "${capture}" actual HEX)
file(REMOVE "${capture}")
set(one "31203120310d0a620a0d0a0d0d0a")
if(NOT result STREQUAL "0" OR NOT actual STREQUAL "${one}770a")
    message(FATAL_ERROR "printf text/binary and WriteFile check exited ${result}, stdout hex ${actual}")
endif()
