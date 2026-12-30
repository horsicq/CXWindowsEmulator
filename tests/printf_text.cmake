# OUTPUT_VARIABLE normalizes newlines. Inspect the redirected bytes instead.
execute_process(COMMAND "${emulator}" "${guest}" OUTPUT_FILE "${capture}" RESULT_VARIABLE result)
file(READ "${capture}" actual HEX)
file(REMOVE "${capture}")
set(text "31203120310d0a750d0a660d0a770d0a0d0a780d0a")
set(binary "620a750a660a770a0a780a")
if(NOT result STREQUAL "0" OR NOT actual STREQUAL "${text}${binary}0d0a0d0d0a770a")
    message(FATAL_ERROR "printf text/binary and WriteFile check exited ${result}, stdout hex ${actual}")
endif()
