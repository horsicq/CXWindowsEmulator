# The text next to each program was printed by the program on Windows 11 x64.
file(MAKE_DIRECTORY "${directory}")
execute_process(COMMAND "${emulator}" --max-steps 0 --workdir "${directory}" "${guest}"
    WORKING_DIRECTORY "${directory}" OUTPUT_VARIABLE actual ERROR_VARIABLE log RESULT_VARIABLE result)
file(READ "${expected}" text)
string(REPLACE "\r\n" "\n" actual "${actual}")
string(REPLACE "\r\n" "\n" text "${text}")
if(NOT result STREQUAL "0" OR NOT actual STREQUAL text)
    message(FATAL_ERROR "exit ${result}\n--- Windows\n${text}\n--- emulator\n${actual}\n--- messages\n${log}")
endif()
