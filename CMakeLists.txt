cmake_minimum_required(VERSION 3.21)
project(CXWindowsEmulator VERSION 0.1.0 LANGUAGES C)

include(CTest)
set(_cx_frontend_dir "${CMAKE_CURRENT_SOURCE_DIR}/dep/xxemul")
if(NOT EXISTS "${_cx_frontend_dir}/cmake/NativeFrontend.cmake")
    set(_cx_frontend_dir "${CMAKE_CURRENT_SOURCE_DIR}/../_mylibs/xxemul")
endif()
set(CX_EMULATOR_DIR "${_cx_frontend_dir}" CACHE PATH "Directory containing the shared CXEmulator front end")
unset(_cx_frontend_dir)
include("${CX_EMULATOR_DIR}/cmake/NativeFrontend.cmake")
cx_native_frontends(CXWindowsEmulator windows windows "x86,arm,ia64")

include(GNUInstallDirs)
if(BUILD_TESTING)
    # Use the resolved backend list, including defaults and embedded builds.
    get_target_property(_cx_windows_architectures xxemul::xxemul XXEMUL_ARCHITECTURES)
    if(XXEMUL_CDISASM_EXTRA_OPCODES AND "x86" IN_LIST _cx_windows_architectures)
        add_executable(CXWindowsCPUIDTests tests/test_cpuid.c)
        target_compile_features(CXWindowsCPUIDTests PRIVATE c_std_11)
        target_link_libraries(CXWindowsCPUIDTests PRIVATE xxemul::xxemul)
        add_test(NAME CXWindowsEmulator.CPUID COMMAND CXWindowsCPUIDTests)
    endif()
    # Freestanding x86 and x64 guests need LLVM tools but no Windows SDK.
    if(TARGET CXWindowsEmulator AND "x86" IN_LIST _cx_windows_architectures)
        find_program(CX_WINDOWS_CLANG clang)
        find_program(CX_WINDOWS_DLLTOOL llvm-dlltool)
        find_program(CX_WINDOWS_LLD_LINK lld-link)
        if(CX_WINDOWS_CLANG AND CX_WINDOWS_DLLTOOL AND CX_WINDOWS_LLD_LINK)
            function(cx_windows_llvm_guest case)
                foreach(arch IN ITEMS i686 x86_64)
                    add_test(NAME "CXWindowsEmulator.${case}.${arch}"
                        COMMAND "${CMAKE_COMMAND}" "-Demulator=$<TARGET_FILE:CXWindowsEmulator>"
                            "-Dclang=${CX_WINDOWS_CLANG}" "-Ddlltool=${CX_WINDOWS_DLLTOOL}"
                            "-Dlinker=${CX_WINDOWS_LLD_LINK}" "-Dcase=${case}" "-Darch=${arch}"
                            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/llvm_guest.cmake")
                endforeach()
            endfunction()
            cx_windows_llvm_guest(console_language)
            cx_windows_llvm_guest(console_input_exe)
            cx_windows_llvm_guest(heap_policy)
            cx_windows_llvm_guest(exe_directory)
            cx_windows_llvm_guest(crt_time32)
            cx_windows_llvm_guest(crt_decimal_point)
            cx_windows_llvm_guest(initial_narrow_environment)
            cx_windows_llvm_guest(private_ucrt)
            cx_windows_llvm_guest(dll_shutdown)
            cx_windows_llvm_guest(extraction_manifest)
        endif()
    endif()
    if("ia64" IN_LIST _cx_windows_architectures)
        add_executable(CXWindowsIA64PETests tests/test_ia64_pe.c)
        target_compile_features(CXWindowsIA64PETests PRIVATE c_std_11)
        target_link_libraries(CXWindowsIA64PETests PRIVATE xxemul::xxemul cdisasm::cdisasm)
        add_test(NAME CXWindowsEmulator.IA64PE COMMAND CXWindowsIA64PETests)
    endif()
endif()
install(FILES
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/sfx_7z.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/sfx_Compaq_SoftPaq_win.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/installer_ClickTeam.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/installer_CreateInstall.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/installer_DeskSoft.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/installer_Eschalon_EPSF.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/sfx_Eschalon_EPSF.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/sfx_IExpress.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/sfx_INFTool.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/installer_Gentee_Installer.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/installer_Inno_Setup.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/installer_InstallShield_12.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/installer_Nullsoft_Scriptable_Install_System.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/installer_PackageForTheWeb_NHL99.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/sfx_PowerArchiver_SFX_Maker.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/sfx_PowerArchiver_Workshop.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/installer_Pantaray_QSetup.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/installer_Setup_Factory.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/installer_Smart_Install_Maker.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/sfx_Vise_QuickTime.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/sfx_WinImage.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/sfx_WinRAR.ds
    ${CX_RETRO_LIBRARIES}/xxdebugscript/debugscripts/PE/sfx_ZipCentral_SFX.ds
    DESTINATION "${CMAKE_INSTALL_DATADIR}/xxdebugscript/debugscripts/PE")

if(BUILD_TESTING AND MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 8 AND
   (CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|amd64|x86_64" OR CMAKE_C_COMPILER_ARCHITECTURE_ID STREQUAL "x64"))
    add_executable(CXWindowsDisplayGuest WIN32 tests/display_guest.c)
    target_compile_options(CXWindowsDisplayGuest PRIVATE /GS- /Zl)
    target_link_options(CXWindowsDisplayGuest PRIVATE /ENTRY:entry /NODEFAULTLIB)
    target_link_libraries(CXWindowsDisplayGuest PRIVATE kernel32 user32 gdi32)
    add_executable(CXWindowsDisplayTests tests/test_display.c)
    target_link_libraries(CXWindowsDisplayTests PRIVATE xxemul::xxemul)
    target_compile_features(CXWindowsDisplayTests PRIVATE c_std_11)
    add_test(NAME CXWindowsEmulator.Display COMMAND CXWindowsDisplayTests "$<TARGET_FILE:CXWindowsDisplayGuest>")

    foreach(encoding IN ITEMS Unicode ANSI)
        set(guest "CXWindowsMessageBox${encoding}Guest")
        add_executable(${guest} WIN32 tests/messagebox_guest.c)
        target_compile_definitions(${guest} PRIVATE CX_MESSAGEBOX_${encoding}=1)
        target_compile_options(${guest} PRIVATE /GS- /Zl)
        target_link_options(${guest} PRIVATE /ENTRY:entry /NODEFAULTLIB)
        target_link_libraries(${guest} PRIVATE kernel32 user32)
    endforeach()
    add_executable(CXWindowsMessageBoxTests tests/test_messagebox.c)
    target_link_libraries(CXWindowsMessageBoxTests PRIVATE xxemul::xxemul)
    target_compile_features(CXWindowsMessageBoxTests PRIVATE c_std_11)
    add_test(NAME CXWindowsEmulator.MessageBox COMMAND CXWindowsMessageBoxTests
        "$<TARGET_FILE:CXWindowsMessageBoxUnicodeGuest>" "$<TARGET_FILE:CXWindowsMessageBoxANSIGuest>")

    enable_language(RC)
    add_executable(CXWindowsResourceDialogGuest WIN32 tests/resource_dialog_guest.c tests/resource_dialog_guest.rc)
    target_compile_options(CXWindowsResourceDialogGuest PRIVATE $<$<COMPILE_LANGUAGE:C>:/GS-> $<$<COMPILE_LANGUAGE:C>:/Zl>)
    target_link_options(CXWindowsResourceDialogGuest PRIVATE /ENTRY:entry /NODEFAULTLIB)
    target_link_libraries(CXWindowsResourceDialogGuest PRIVATE kernel32 user32)
    add_executable(CXWindowsWindowCreationTests tests/test_window_creation.c)
    target_link_libraries(CXWindowsWindowCreationTests PRIVATE xxemul::xxemul)
    target_compile_features(CXWindowsWindowCreationTests PRIVATE c_std_11)
    add_test(NAME CXWindowsEmulator.WindowCreation COMMAND CXWindowsWindowCreationTests
        "$<TARGET_FILE:CXWindowsResourceDialogGuest>" "$<TARGET_FILE:CXWindowsMessageBoxUnicodeGuest>")
endif()

if(BUILD_TESTING AND MSVC AND TARGET CXWindowsEmulator AND
   CMAKE_C_COMPILER_ARCHITECTURE_ID MATCHES "^(X86|x64)$")
    enable_language(CXX)
    set(target CXWindowsLocaleFallbackGuest)
    add_executable(${target} tests/locale_fallback_guest.cpp)
    set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
    string(REPEAT "a" 255 long_locale)
    foreach(name IN ITEMS nosuch-locale-xyz fr-FR)
        add_test(NAME CXWindowsEmulator.LocaleFallback.${name}
            COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>" "${name}" caught)
    endforeach()
    add_test(NAME CXWindowsEmulator.LocaleFallback.Long
        COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>" "${long_locale}" caught)
    add_test(NAME CXWindowsEmulator.LocaleFallback.de-DE
        COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>" de-DE 1.234.567)

    add_executable(CXWindowsHexStreamGuest tests/hex_stream_guest.cpp)
    set_property(TARGET CXWindowsHexStreamGuest PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
    add_test(NAME CXWindowsEmulator.HexStream COMMAND CXWindowsEmulator "$<TARGET_FILE:CXWindowsHexStreamGuest>")

    foreach(runtime IN ITEMS MultiThreadedDLL MultiThreadedDebugDLL MultiThreaded)
        set(target CXWindowsWideOutput${runtime}Guest)
        add_executable(${target} tests/crt_wide_output_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.WideOutput.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dwork=${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.dir"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/crt_wide_output.cmake")

        set(target CXWindowsDescriptor${runtime}Guest)
        add_executable(${target} tests/crt_descriptor_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.Descriptor.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dwork=${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.dir"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/crt_descriptor.cmake")

        set(target CXWindowsFreopenStd${runtime}Guest)
        add_executable(${target} tests/freopen_std_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.FreopenStd.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dwork=${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.dir"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/freopen_std.cmake")

        set(target CXWindowsRedirectedStdin${runtime}Guest)
        add_executable(${target} tests/redirected_stdin_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.RedirectedStdin.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dinput=${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.in"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/redirected_stdin.cmake")

        set(target CXWindowsFileStreams${runtime}Guest)
        add_executable(${target} tests/file_streams_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.FileStreams.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dwork=${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.dir"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/file_streams.cmake")

        set(target CXWindowsTextMapping${runtime}Guest)
        add_executable(${target} tests/text_mapping_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        target_link_libraries(${target} PRIVATE user32)
        add_test(NAME CXWindowsEmulator.TextMapping.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dwork=${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.dir"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/text_mapping.cmake")

        set(target CXWindowsDataFile${runtime}Guest)
        add_library(${target}Library SHARED tests/data_file_library.c tests/data_file_library.rc)
        set_target_properties(${target}Library PROPERTIES OUTPUT_NAME data_file_library MSVC_RUNTIME_LIBRARY "${runtime}"
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.dir"
            ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.lib")
        add_executable(${target} tests/data_file_guest.c)
        # LOAD_LIBRARY_SEARCH_DEFAULT_DIRS finds the library only beside the program.
        set_target_properties(${target} PROPERTIES MSVC_RUNTIME_LIBRARY "${runtime}"
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.dir")
        target_link_libraries(${target} PRIVATE user32)
        add_dependencies(${target} ${target}Library)
        add_test(NAME CXWindowsEmulator.DataFile.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dwork=${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.dir"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/data_file.cmake")

        set(target CXWindowsStandardStreams${runtime}Guest)
        add_executable(${target} tests/standard_streams_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.StandardStreams.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dwork=${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.dir"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/standard_streams.cmake")

        set(target CXWindowsWideBinary${runtime}Guest)
        add_executable(${target} tests/wide_binary_guest.cpp)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.WideBinary.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dcapture=${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.out"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/wide_binary.cmake")

        set(target CXWindowsPrintf${runtime}Guest)
        add_executable(${target} tests/printf_text_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.PrintfText.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dcapture=${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.out"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/printf_text.cmake")
        set(target CXWindowsStreamText${runtime}Guest)
        add_executable(${target} tests/stream_text_guest.cpp)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.StreamText.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dcapture=${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.out"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stream_text.cmake")
    endforeach()

    foreach(runtime IN ITEMS MultiThreaded MultiThreadedDLL MultiThreadedDebugDLL)
        if(NOT runtime STREQUAL "MultiThreaded")
            set(target CXWindowsFormatter${runtime}Guest)
            add_executable(${target} tests/formatter_lookup_guest.c)
            set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
            add_test(NAME CXWindowsEmulator.Formatter.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>")
        endif()

        set(crt_target CXWindowsCrtMdExports${runtime}Guest)
        add_executable(${crt_target} tests/crt_md_exports_guest.c)
        set_property(TARGET ${crt_target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.CrtMdExports.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${crt_target}>")
        # The guests use the same file name.
        set_tests_properties(CXWindowsEmulator.CrtMdExports.${runtime} PROPERTIES RESOURCE_LOCK crt_md_wide)

        set(ucrt_misc_target CXWindowsUcrtMisc${runtime}Guest)
        add_executable(${ucrt_misc_target} tests/ucrt_misc_guest.c)
        set_property(TARGET ${ucrt_misc_target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.UcrtMisc.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${ucrt_misc_target}>")
        if(runtime STREQUAL "MultiThreadedDebugDLL")
            add_test(NAME CXWindowsEmulator.UcrtUnimplemented.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${ucrt_misc_target}>" unimplemented)
            set_tests_properties(CXWindowsEmulator.UcrtUnimplemented.${runtime} PROPERTIES
                PASS_REGULAR_EXPRESSION "unsupported instruction.*c16rtomb")
        endif()

        set(isatty_target CXWindowsIsattyNul${runtime}Guest)
        add_executable(${isatty_target} tests/isatty_nul_guest.c)
        set_property(TARGET ${isatty_target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.IsattyNul.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${isatty_target}>")

        if(NOT runtime STREQUAL "MultiThreadedDebugDLL")
            set(loc_target CXWindowsLocaleNames${runtime}Guest)
            add_executable(${loc_target} tests/locale_names_guest.cpp)
            set_property(TARGET ${loc_target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
            add_test(NAME CXWindowsEmulator.LocaleNames.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${loc_target}>")

            set(target CXWindowsStreamLocales${runtime}Guest)
            add_executable(${target} tests/stream_locales_guest.cpp)
            set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
            add_test(NAME CXWindowsEmulator.StreamLocales.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>")

            set(target CXWindowsTextServices${runtime}Guest)
            add_executable(${target} tests/text_services_guest.c)
            set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
            add_test(NAME CXWindowsEmulator.TextServices.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>")
        endif()

        set(target CXWindowsLocaleInput${runtime}Guest)
        add_executable(${target} tests/locale_input_guest.cpp)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.LocaleInput.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>")

        set(target CXWindowsLocaleDecimal${runtime}Guest)
        add_executable(${target} tests/locale_decimal_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.LocaleDecimal.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>")

        set(wof_target CXWindowsWofstream${runtime}Guest)
        add_executable(${wof_target} tests/wofstream_guest.cpp)
        set_property(TARGET ${wof_target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.Wofstream.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${wof_target}>")
        set_tests_properties(CXWindowsEmulator.Wofstream.${runtime} PROPERTIES PASS_REGULAR_EXPRESSION "3 42")
        if(runtime STREQUAL "MultiThreadedDLL")
            add_test(NAME CXWindowsEmulator.CrtMdDeferredMissing.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${crt_target}>" call_missing)
            set_tests_properties(CXWindowsEmulator.CrtMdDeferredMissing.${runtime} PROPERTIES
                PASS_REGULAR_EXPRESSION "unsupported instruction.*_heapmin")
        endif()
    endforeach()

    foreach(runtime IN ITEMS MultiThreaded MultiThreadedDLL MultiThreadedDebugDLL)
        set(target CXWindowsCommand${runtime}Guest)
        add_executable(${target} tests/command_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.Command.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dwork=${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.work" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/command.cmake")
    endforeach()

    foreach(runtime IN ITEMS MultiThreaded MultiThreadedDLL MultiThreadedDebugDLL)
        set(target CXWindowsCrtFunctions${runtime}Guest)
        add_executable(${target} tests/crt_functions_guest.c)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.CrtFunctions.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>")
    endforeach()

    foreach(runtime IN ITEMS MultiThreaded MultiThreadedDLL)
        set(target CXWindowsPageProtection${runtime}Guest)
        add_executable(${target} tests/page_protection_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.PageProtection.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>")

        set(target CXWindowsStdoutBuffer${runtime}Guest)
        add_executable(${target} tests/stdout_buffer_guest.c)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.StdoutBuffer.${runtime} COMMAND CXWindowsEmulator --workdir "$<TARGET_FILE_DIR:${target}>" "$<TARGET_FILE:${target}>")
        # The text is shown although the emulator stops before the program ends.
        # A static runtime keeps its buffer in the memory of the program.
        if(runtime STREQUAL "MultiThreadedDLL")
            add_test(NAME CXWindowsEmulator.StdoutStop.${runtime} COMMAND CXWindowsEmulator --max-steps 100000 "$<TARGET_FILE:${target}>" stop)
            set_tests_properties(CXWindowsEmulator.StdoutStop.${runtime} PROPERTIES PASS_REGULAR_EXPRESSION "first\r?\nsecond")
        endif()

        set(target CXWindowsTlsExitThread${runtime}Guest)
        add_executable(${target} tests/tls_exit_thread_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.TlsExitThread.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>")

        set(target CXWindowsExecuteOnly${runtime}Guest)
        add_executable(${target} tests/execute_only_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        target_link_options(${target} PRIVATE /SECTION:.text,E)
        add_test(NAME CXWindowsEmulator.ExecuteOnly.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>")
    endforeach()

    # Windows lets a 32-bit program without NX_COMPAT run code from data pages.
    foreach(compat IN ITEMS Nx NoNx)
        set(target CXWindowsDataExecution${compat}Guest)
        add_executable(${target} tests/data_execution_guest.c)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
        set(auto blocked)
        if(compat STREQUAL "NoNx" AND CMAKE_SIZEOF_VOID_P EQUAL 4)
            target_link_options(${target} PRIVATE /NXCOMPAT:NO)
            set(auto allowed)
        endif()
        add_test(NAME CXWindowsEmulator.DataExecution.${compat}.Default COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>" ${auto})
        add_test(NAME CXWindowsEmulator.DataExecution.${compat}.Policy COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>" ${auto} policy)
        add_test(NAME CXWindowsEmulator.DataExecution.${compat}.Auto COMMAND CXWindowsEmulator --windows-dep auto "$<TARGET_FILE:${target}>" ${auto})
        add_test(NAME CXWindowsEmulator.DataExecution.${compat}.Off COMMAND CXWindowsEmulator --windows-dep off "$<TARGET_FILE:${target}>" allowed)
        add_test(NAME CXWindowsEmulator.DataExecution.${compat}.On COMMAND CXWindowsEmulator --windows-dep on "$<TARGET_FILE:${target}>" blocked)
        add_test(NAME CXWindowsEmulator.DataExecution.${compat}.Child COMMAND CXWindowsEmulator --windows-dep off "$<TARGET_FILE:${target}>" allowed child)
        add_test(NAME CXWindowsEmulator.DataExecution.${compat}.Script COMMAND CXWindowsEmulator
            --script "${CMAKE_CURRENT_SOURCE_DIR}/tests/data_execution.ds" "$<TARGET_FILE:${target}>" allowed)
    endforeach()
    add_test(NAME CXWindowsEmulator.DataExecution.Hint COMMAND "${CMAKE_COMMAND}"
        "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:CXWindowsDataExecutionNxGuest>"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/data_execution_hint.cmake")
    if(TARGET CXWindowsEmulatorGUI)
        add_executable(CXWindowsHiddenDesktop tests/hidden_desktop.c)
        target_link_libraries(CXWindowsHiddenDesktop PRIVATE user32)
        add_test(NAME CXWindowsEmulator.GuiDepSetting COMMAND "${CMAKE_COMMAND}"
            "-Dgui=$<TARGET_FILE:CXWindowsEmulatorGUI>" "-Ddesktop=$<TARGET_FILE:CXWindowsHiddenDesktop>"
            "-Dguest=$<TARGET_FILE:CXWindowsDataExecutionNxGuest>" "-Dwork=${CMAKE_CURRENT_BINARY_DIR}/gui_dep_setting-$<CONFIG>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/gui_dep_setting.cmake")
        set_tests_properties(CXWindowsEmulator.GuiDepSetting PROPERTIES TIMEOUT 600)
    endif()

    add_executable(CXWindowsProcessExitEntryGuest tests/process_exit_guest.c)
    target_compile_definitions(CXWindowsProcessExitEntryGuest PRIVATE BUILD_ENTRY)
    target_compile_options(CXWindowsProcessExitEntryGuest PRIVATE /GS- /RTC-)
    target_link_options(CXWindowsProcessExitEntryGuest PRIVATE /ENTRY:go)
    foreach(runtime IN ITEMS MultiThreaded MultiThreadedDLL)
        set(target CXWindowsProcessExit${runtime}Guest)
        add_library(${target}Dll MODULE tests/process_exit_guest.c)
        target_compile_definitions(${target}Dll PRIVATE BUILD_DLL)
        set_target_properties(${target}Dll PROPERTIES OUTPUT_NAME process_exit PREFIX ""
            LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/${target}"
            MSVC_RUNTIME_LIBRARY "${runtime}")
        add_executable(${target} tests/process_exit_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.ProcessExit.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dentry=$<TARGET_FILE:CXWindowsProcessExitEntryGuest>" "-Ddll=$<TARGET_FILE:${target}Dll>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/process_exit.cmake")
    endforeach()

    # The pages of real installers, answered by the scripts for them.
    add_executable(CXWindowsInstallerPagesGuest tests/installer_pages_guest.c)
    set_property(TARGET CXWindowsInstallerPagesGuest PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)
    target_link_libraries(CXWindowsInstallerPagesGuest PRIVATE user32 comctl32)
    foreach(script IN ITEMS ClickTeam CreateInstall)
        string(TOLOWER "${script}" mode)
        add_test(NAME CXWindowsEmulator.InstallerPages.${script} COMMAND CXWindowsEmulator --max-steps 0
            --workdir "$<TARGET_FILE_DIR:CXWindowsInstallerPagesGuest>"
            --ui-script "${CMAKE_CURRENT_SOURCE_DIR}/../_mylibs/xxdebugscript/debugscripts/PE/installer_${script}.ds"
            --script-options "TIMEOUT_MS=60000; SAVE_REGISTRY=false" "$<TARGET_FILE:CXWindowsInstallerPagesGuest>" ${mode})
    endforeach()

    # The dialog of a WinRAR archive, an archive that starts by itself and a trial notice.
    add_executable(CXWindowsSfxDialogGuest tests/sfx_dialog_guest.c)
    set_property(TARGET CXWindowsSfxDialogGuest PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)
    target_link_libraries(CXWindowsSfxDialogGuest PRIVATE user32 comctl32)
    foreach(name IN ITEMS WinRAR WinRARSilent TrialNotice)
        set(script sfx_WinRAR)
        set(options "TIMEOUT_MS=60000")
        if(name STREQUAL "WinRARSilent")
            set(options "TIMEOUT_MS=60000; SILENT=true")
        elseif(name STREQUAL "TrialNotice")
            set(script installer_Smart_Install_Maker)
        endif()
        add_test(NAME CXWindowsEmulator.SfxDialog.${name} COMMAND CXWindowsEmulator --max-steps 0
            --workdir "$<TARGET_FILE_DIR:CXWindowsSfxDialogGuest>"
            --ui-script "${CMAKE_CURRENT_SOURCE_DIR}/../_mylibs/xxdebugscript/debugscripts/PE/${script}.ds"
            --script-options "${options}" "$<TARGET_FILE:CXWindowsSfxDialogGuest>")
    endforeach()

    # A child program and a library on a mounted drive.
    add_library(CXWindowsChildPathLibrary MODULE tests/child_path_library.c)
    add_executable(CXWindowsChildPathGuest tests/child_path_guest.c)
    set_property(TARGET CXWindowsChildPathLibrary CXWindowsChildPathGuest PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)
    target_compile_definitions(CXWindowsChildPathGuest PRIVATE _CRT_SECURE_NO_WARNINGS)
    set_target_properties(CXWindowsChildPathLibrary CXWindowsChildPathGuest PROPERTIES PREFIX "" OUTPUT_NAME child_path
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/child_path" LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/child_path")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/child_path_drive")
    add_test(NAME CXWindowsEmulator.ChildPath COMMAND CXWindowsEmulator
        --workdir "$<TARGET_FILE_DIR:CXWindowsChildPathGuest>" --mount "F=${CMAKE_CURRENT_BINARY_DIR}/child_path_drive"
        "$<TARGET_FILE:CXWindowsChildPathGuest>" F: "C:\\$<TARGET_FILE_NAME:CXWindowsChildPathLibrary>")

    # Programs whose output was recorded on Windows, for 64-bit guests.
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        file(GLOB sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/windows_output/*.c")
        foreach(source IN LISTS sources)
            get_filename_component(case "${source}" NAME_WE)
            set(target CXWindowsOutput_${case}_Guest)
            add_executable(${target} "${source}")
            if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/windows_output/${case}.rc")
                target_sources(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/tests/windows_output/${case}.rc")
            endif()
            set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)
            target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
            target_link_libraries(${target} PRIVATE user32 gdi32 advapi32 ole32 oleaut32 uuid)
            add_test(NAME CXWindowsEmulator.WindowsOutput.${case} COMMAND "${CMAKE_COMMAND}"
                "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
                "-Dexpected=${CMAKE_CURRENT_SOURCE_DIR}/tests/windows_output/${case}.txt"
                "-Ddirectory=${CMAKE_CURRENT_BINARY_DIR}/windows_output/${case}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/windows_output.cmake")
        endforeach()
    endif()

    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_executable(CXWindowsExtractionReportGuest tests/extraction_report_guest.c)
        set_property(TARGET CXWindowsExtractionReportGuest PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)
        target_link_libraries(CXWindowsExtractionReportGuest PRIVATE advapi32)
        add_test(NAME CXWindowsEmulator.ExtractionReport COMMAND "${Python3_EXECUTABLE}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/extraction_report.py" "$<TARGET_FILE:CXWindowsEmulator>"
            "$<TARGET_FILE:CXWindowsExtractionReportGuest>" "${CMAKE_CURRENT_BINARY_DIR}/extraction-report-$<CONFIG>")
        set_tests_properties(CXWindowsEmulator.ExtractionReport PROPERTIES TIMEOUT 300)
        foreach(runtime IN ITEMS MultiThreaded MultiThreadedDLL)
            set(target CXWindowsStreamFiles${runtime}Guest)
            add_executable(${target} tests/stream_files_guest.cpp)
            target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS _CRT_NONSTDC_NO_WARNINGS)
            set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
            add_test(NAME CXWindowsEmulator.StreamFiles.${runtime} COMMAND "${Python3_EXECUTABLE}" -B
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/stream_files.py" "$<TARGET_FILE:CXWindowsEmulator>"
                "$<TARGET_FILE:${target}>" "${CMAKE_CURRENT_BINARY_DIR}/stream-files-${runtime}-$<CONFIG>")
        endforeach()
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            add_test(NAME CXWindowsEmulator.CmdExe COMMAND "${Python3_EXECUTABLE}" -B
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cmd_exe.py" "$<TARGET_FILE:CXWindowsEmulator>" "${CMAKE_CURRENT_BINARY_DIR}/cmd_exe")
            set_tests_properties(CXWindowsEmulator.CmdExe PROPERTIES TIMEOUT 300)
        endif()
    endif()

    # Static UCRT goes through GetStringTypeW. DLL builds import iswctype.
    foreach(runtime MultiThreaded MultiThreadedDLL MultiThreadedDebugDLL)
        set(target CXWindowsWideType${runtime}Guest)
        add_executable(${target} tests/wide_type_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.WideType.${runtime} COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>")
    endforeach()

    add_executable(CXWindowsManyModulesGuest tests/many_modules_guest.c)
    set_property(TARGET CXWindowsManyModulesGuest PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)
    target_link_libraries(CXWindowsManyModulesGuest PRIVATE user32 gdi32 advapi32 shell32 ole32 oleaut32 comctl32 comdlg32 version winmm ws2_32
        shlwapi setupapi iphlpapi crypt32 bcrypt userenv winspool mpr imm32 wininet urlmon rpcrt4 uxtheme dwmapi msimg32 netapi32 wtsapi32
        powrprof psapi)
    add_test(NAME CXWindowsEmulator.ManyModules COMMAND CXWindowsEmulator "$<TARGET_FILE:CXWindowsManyModulesGuest>")

    add_library(CXWindowsDllReloadAMtGuest SHARED tests/dll_reload_dll_guest.c)
    set_property(TARGET CXWindowsDllReloadAMtGuest PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)
    target_compile_definitions(CXWindowsDllReloadAMtGuest PRIVATE DLL_VALUE=7)

    add_library(CXWindowsDllReloadBMtGuest SHARED tests/dll_reload_dll_guest.c)
    set_property(TARGET CXWindowsDllReloadBMtGuest PROPERTY MSVC_RUNTIME_LIBRARY MultiThreaded)
    target_compile_definitions(CXWindowsDllReloadBMtGuest PRIVATE DLL_VALUE=11)

    add_library(CXWindowsDllReloadAMdGuest SHARED tests/dll_reload_dll_guest.c)
    set_property(TARGET CXWindowsDllReloadAMdGuest PROPERTY MSVC_RUNTIME_LIBRARY MultiThreadedDLL)
    target_compile_definitions(CXWindowsDllReloadAMdGuest PRIVATE DLL_VALUE=7)

    foreach(runtime IN ITEMS MultiThreaded MultiThreadedDLL)
        set(target CXWindowsDllReload${runtime}Guest)
        add_executable(${target} tests/dll_reload_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.DllReload.${runtime}
            COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>"
                "$<TARGET_FILE:CXWindowsDllReloadAMtGuest>"
                "$<TARGET_FILE:CXWindowsDllReloadBMtGuest>"
                "$<TARGET_FILE:CXWindowsDllReloadAMdGuest>")
        set_tests_properties(CXWindowsEmulator.DllReload.${runtime} PROPERTIES
            PASS_REGULAR_EXPRESSION "ADADADADADADADADADADADADADADADADADADADADADADADADADADADADADADADADADADADOK")
    endforeach()

    function(cx_windows_api_guest name source)
        set(target "CXWindows${name}Guest")
        add_executable(${target} "tests/${source}")
        target_compile_options(${target} PRIVATE /GS- /Zl)
        target_link_options(${target} PRIVATE /ENTRY:entry /NODEFAULTLIB)
        target_link_libraries(${target} PRIVATE kernel32 ${ARGN})
        add_test(NAME "CXWindowsEmulator.${name}" COMMAND CXWindowsEmulator "$<TARGET_FILE:${target}>")
    endfunction()
    cx_windows_api_guest(HandleInformation handle_information_guest.c)
    cx_windows_api_guest(StreamLimit stream_limit_guest.c)
    cx_windows_api_guest(SystemDlls system_dlls_guest.c)
    cx_windows_api_guest(BCryptHash bcrypt_hash_guest.c bcrypt)
    cx_windows_api_guest(DebugLeak debug_exit_guest.c)
    set_tests_properties(CXWindowsEmulator.DebugLeak PROPERTIES PASS_REGULAR_EXPRESSION "Data: <abc[^>]*> 61 62 63 00")
    cx_windows_api_guest(DebugCleanup debug_exit_guest.c)
    target_compile_definitions(CXWindowsDebugCleanupGuest PRIVATE CX_FREE_AT_EXIT)
    set_tests_properties(CXWindowsEmulator.DebugCleanup PROPERTIES FAIL_REGULAR_EXPRESSION "Detected memory leaks")
    cx_windows_api_guest(RttiNames rtti_names_guest.c)
    cx_windows_api_guest(WinsockStartup winsock_startup_guest.c)
    cx_windows_api_guest(Overlapped overlapped_guest.c)
    cx_windows_api_guest(FilePosition file_position_guest.c)
    cx_windows_api_guest(NamedEvent named_event_guest.c)
    cx_windows_api_guest(CondCS cond_cs_guest.c)
    cx_windows_api_guest(ShellArgs shell_args_guest.c shell32)
    cx_windows_api_guest(PowerStatus power_status_guest.c)
    cx_windows_api_guest(AutomationDate automation_date_guest.c oleaut32)
    cx_windows_api_guest(ConsoleState console_state_guest.c)
    cx_windows_api_guest(ScreenBuffer screen_buffer_guest.c)
    cx_windows_api_guest(StackCleanup stack_cleanup_guest.c shlwapi)
    if(CMAKE_SIZEOF_VOID_P EQUAL 4)
        cx_windows_api_guest(UnknownStack stack_cleanup_guest.c shlwapi)
        target_compile_definitions(CXWindowsUnknownStackGuest PRIVATE CX_UNKNOWN_STUB)
        set_tests_properties(CXWindowsEmulator.UnknownStack PROPERTIES PASS_REGULAR_EXPRESSION "unsupported instruction.*PathIsNetworkPathA")
    endif()
    cx_windows_api_guest(WorkerStack worker_stack_guest.c)
    cx_windows_api_guest(ChildReuse child_reuse_guest.c)
    cx_windows_api_guest(ExtendedPath extended_path_guest.c)
    cx_windows_api_guest(WindowHelpers window_helpers_guest.c user32)
    cx_windows_api_guest(RegistryTree registry_tree_guest.c advapi32)
    cx_windows_api_guest(RegValues reg_values_guest.c advapi32)
    cx_windows_api_guest(Drawing drawing_guest.c gdi32 msimg32)
    cx_windows_api_guest(ProcessInfo process_info_guest.c)
    cx_windows_api_guest(OnceBarrier once_barrier_guest.c)
    cx_windows_api_guest(ShellPaths shell_paths_guest.c shlwapi shell32)
    cx_windows_api_guest(LocaleFormatting nls_format_guest.c)
    cx_windows_api_guest(FileFunctions file_functions_guest.c)
    cx_windows_api_guest(ReadOnlyCreate readonly_create_guest.c)
    cx_windows_api_guest(StandardHandles standard_handles_guest.c)

    foreach(runtime IN ITEMS MultiThreaded MultiThreadedDLL)
        set(target CXWindowsChildStdHandles${runtime}Guest)
        add_executable(${target} tests/child_std_handles_guest.c)
        set_property(TARGET ${target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.ChildStdHandles.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${target}>"
            "-Dwork=${CMAKE_CURRENT_BINARY_DIR}/${target}-$<CONFIG>.dir"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/child_std_handles.cmake")

        set(nul_target CXWindowsChildNulHandles${runtime}Guest)
        add_executable(${nul_target} tests/child_nul_handles_guest.c)
        set_property(TARGET ${nul_target} PROPERTY MSVC_RUNTIME_LIBRARY "${runtime}")
        add_test(NAME CXWindowsEmulator.ChildNulHandles.${runtime} COMMAND "${CMAKE_COMMAND}"
            "-Demulator=$<TARGET_FILE:CXWindowsEmulator>" "-Dguest=$<TARGET_FILE:${nul_target}>"
            "-Dwork=${CMAKE_CURRENT_BINARY_DIR}/${nul_target}-$<CONFIG>.dir"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/child_nul_handles.cmake")
    endforeach()
    cx_windows_api_guest(LegacyTimers legacy_timers_guest.c)
    cx_windows_api_guest(GuestPipes guest_pipes_guest.c)
    cx_windows_api_guest(Fiber fiber_guest.c vcruntime)
    if(MSVC AND CMAKE_SIZEOF_VOID_P EQUAL 4)
        target_link_options(CXWindowsFiberGuest PRIVATE /SAFESEH:NO)
    endif()
    cx_windows_api_guest(EditLines edit_lines_guest.c user32)
    cx_windows_api_guest(ScrollBar scroll_bar_guest.c user32)
    cx_windows_api_guest(DialogKeys dialog_keys_guest.c user32)
    cx_windows_api_guest(MenuEdit menu_edit_guest.c user32)
    cx_windows_api_guest(WindowTree window_tree_guest.c user32)
    cx_windows_api_guest(ImageCells image_cells_guest.c user32 gdi32 comctl32)
    cx_windows_api_guest(GdiText gdi_text_guest.c gdi32 user32)
    cx_windows_api_guest(GdiImages gdi_images_guest.c gdi32 user32)
    cx_windows_api_guest(LongText long_text_guest.c user32)
    cx_windows_api_guest(GdiLines gdi_lines_guest.c gdi32)
    cx_windows_api_guest(GdiCoordinates gdi_coords_guest.c gdi32 user32)
    cx_windows_api_guest(EmfHeader emf_header_guest.c gdi32)
    cx_windows_api_guest(MdiFrame mdi_frame_guest.c user32)
    cx_windows_api_guest(MoveControl move_control_guest.c user32)
    cx_windows_api_guest(DirectoryChange dir_change_guest.c)
    cx_windows_api_guest(LegacyMsvcrt legacy_msvcrt_guest.c)
    cx_windows_api_guest(VirtualProtect virtual_protect_guest.c)
    cx_windows_api_guest(SidSecurity sid_security_guest.c advapi32)
    cx_windows_api_guest(IdnLocale idn_locale_guest.c normaliz)
    cx_windows_api_guest(NlsNonAscii nls_non_ascii_guest.c normaliz)
endif()
