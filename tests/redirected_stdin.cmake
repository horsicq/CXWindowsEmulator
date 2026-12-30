# CMake writes CRLF on Windows. Emit the exact input in binary mode.
foreach(sample IN ITEMS mixed single boundary)
    execute_process(COMMAND "${guest}" emit ${sample} OUTPUT_FILE "${input}" RESULT_VARIABLE result)
    if(NOT result STREQUAL "0")
        message(FATAL_ERROR "${sample} fixture failed: ${result}")
    endif()
    foreach(mode IN ITEMS narrow wide)
        execute_process(COMMAND "${emulator}" "${guest}" ${mode} ${sample}
            INPUT_FILE "${input}" RESULT_VARIABLE result TIMEOUT 15)
        if(NOT result STREQUAL "0")
            message(FATAL_ERROR "${sample} ${mode} file input failed: ${result}")
        endif()
        execute_process(COMMAND "${guest}" emit ${sample}
            COMMAND "${emulator}" "${guest}" ${mode} ${sample}
            RESULT_VARIABLE result TIMEOUT 15)
        if(NOT result STREQUAL "0")
            message(FATAL_ERROR "${sample} ${mode} pipe input failed: ${result}")
        endif()
    endforeach()
endforeach()
file(REMOVE "${input}")
