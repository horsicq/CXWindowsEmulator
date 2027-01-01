# A program that ends because of DEP says which option lets it run.
execute_process(COMMAND "${emulator}" --windows-dep on "${guest}" crash
    OUTPUT_VARIABLE output ERROR_VARIABLE error RESULT_VARIABLE result TIMEOUT 60)
if(result STREQUAL "0" OR NOT output MATCHES "before" OR NOT error MATCHES "data page.*Try --windows-dep off")
    message(FATAL_ERROR "exit ${result}\n${output}\n${error}")
endif()
