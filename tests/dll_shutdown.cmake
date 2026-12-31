imports(kernel32 ExitProcess@4 LoadLibraryA@4 FreeLibrary@4 GetModuleHandleA@4 GetProcAddress@8
    CreateFileA@28 WriteFile@20 CloseHandle@4)
imports(ntdll RtlDllShutdownInProgress@0)

file(REMOVE "${dir}/free.txt" "${dir}/exit.txt")
run("${clang}" "--target=${arch}-pc-windows-msvc" -O1 -ffreestanding -fno-stack-protector
    -DBUILD_DLL -c "${CMAKE_CURRENT_LIST_DIR}/dll_shutdown_guest.c" -o probe.obj)
run("${linker}" /threads:1 /dll /entry:DllMain /nodefaultlib /out:probe.dll probe.obj ${libs})

function(check_guest)
    file(READ "${dir}/free.txt" unloaded)
    file(READ "${dir}/exit.txt" terminated)
    if(NOT unloaded STREQUAL "0" OR NOT terminated STREQUAL "1")
        message(FATAL_ERROR "${arch} DLL shutdown state: FreeLibrary=${unloaded}, ExitProcess=${terminated}")
    endif()
endfunction()
