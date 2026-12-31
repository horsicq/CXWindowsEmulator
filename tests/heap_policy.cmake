imports(kernel32 ExitProcess@4 GetModuleHandleA@4 GetProcAddress@8 GetLastError@0 GetCommandLineA@0
    GetProcessHeap@0 HeapAlloc@12 HeapFree@12 HeapValidate@12)
imports(api-ms-win-core-heap-l1-1-0 HeapSetInformation@16)

function(check_guest)
    execute_process(COMMAND "${emulator}" --workdir . guest.exe "!"
        WORKING_DIRECTORY "${dir}" TIMEOUT 20 RESULT_VARIABLE result ERROR_VARIABLE err)
    # POSIX keeps the low byte. Windows CMake reports a full exception code.
    if(WIN32)
        string(STRIP "${result}" result)
        string(TOLOWER "${result}" result)
        set(expected "exit code 0xc0000374")
    else()
        set(expected "116")
    endif()
    if(NOT result STREQUAL expected OR NOT err MATCHES "unhandled exception.*code=c0000374" OR err MATCHES "xxemul API stub")
        message(FATAL_ERROR "${case} (${arch}) did not terminate on heap corruption (${result})\n${err}")
    endif()
endfunction()
