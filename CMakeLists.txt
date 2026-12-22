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
    add_executable(CXWindowsIA64PETests tests/test_ia64_pe.c)
    target_compile_features(CXWindowsIA64PETests PRIVATE c_std_11)
    target_link_libraries(CXWindowsIA64PETests PRIVATE xxemul::xxemul cdisasm::cdisasm)
    add_test(NAME CXWindowsEmulator.IA64PE COMMAND CXWindowsIA64PETests)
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
