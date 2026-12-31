file(MAKE_DIRECTORY "${work}")
configure_file("${guest}" "${work}/child.exe" COPYONLY)
foreach(mode IN ITEMS direct parent)
    file(REMOVE "${work}/wide.txt" "${work}/narrow.txt")
    execute_process(COMMAND "${emulator}" --workdir "${work}" "${guest}" ${mode} WORKING_DIRECTORY "${work}"
        RESULT_VARIABLE result OUTPUT_FILE "${work}/out" ERROR_FILE "${work}/err" TIMEOUT 15)
    if(NOT result STREQUAL "0")
        message(FATAL_ERROR "wide output guest returned ${result}")
    endif()
    file(READ "${work}/wide.txt" wide HEX)
    file(READ "${work}/narrow.txt" narrow HEX)
    file(READ "${work}/out" out HEX)
    file(READ "${work}/err" err HEX)
    # Emulator diagnostics also go to stderr.
    if(NOT wide STREQUAL "6180ff0d0a" OR NOT narrow STREQUAL "5b5d80ffe9626d5b202020206d5b"
       OR NOT out STREQUAL "e980ff0d0a" OR NOT err MATCHES "6572723ae9")
        message(FATAL_ERROR "wide=${wide} narrow=${narrow} stdout=${out} stderr=${err}")
    endif()
endforeach()
