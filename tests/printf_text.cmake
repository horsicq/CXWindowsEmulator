# OUTPUT_VARIABLE normalizes newlines. Inspect the redirected bytes instead.
execute_process(COMMAND "${emulator}" "${guest}" OUTPUT_FILE "${capture}" RESULT_VARIABLE result)
file(READ "${capture}" actual HEX)
file(REMOVE "${capture}")
set(text "31203120310d0a750d0a660d0a770d0a0d0a780d0a")
set(binary "620a750a660a770a0a780a")
if(NOT result STREQUAL "0" OR NOT actual STREQUAL "${text}${binary}0d0a0d0d0a770a")
    message(FATAL_ERROR "printf text/binary and WriteFile check exited ${result}, stdout hex ${actual}")
endif()

# In a non-C locale the static CRT uses a separate writer for consoles.
foreach(kind IN ITEMS file pipe)
    if(kind STREQUAL "pipe")
        execute_process(COMMAND "${emulator}" "${guest}" pipe COMMAND "${guest}" copy
            OUTPUT_FILE "${capture}" RESULTS_VARIABLE result TIMEOUT 20)
        set(expected "0;0")
    else()
        execute_process(COMMAND "${emulator}" "${guest}" file
            OUTPUT_FILE "${capture}" RESULT_VARIABLE result TIMEOUT 20)
        set(expected "0")
    endif()
    file(READ "${capture}" actual HEX)
    file(REMOVE "${capture}")
    if(NOT result STREQUAL expected OR NOT actual STREQUAL "312e35300d0a312c35300d0a")
        message(FATAL_ERROR "${kind} printf C/de-DE exited ${result}, stdout hex ${actual}")
    endif()
endforeach()

if(WIN32)
    execute_process(COMMAND "${emulator}" "${guest}" nout OUTPUT_FILE NUL ERROR_FILE "${capture}"
        RESULT_VARIABLE out TIMEOUT 20)
    execute_process(COMMAND "${emulator}" "${guest}" nerr OUTPUT_FILE "${capture}" ERROR_FILE NUL
        RESULT_VARIABLE err TIMEOUT 20)
    file(REMOVE "${capture}")
    if(NOT out STREQUAL "0" OR NOT err STREQUAL "0")
        message(FATAL_ERROR "NUL classification failed for stdout (${out}) or stderr (${err})")
    endif()
endif()
