# In an empty build directory, run cmake -P /path/to/tests/check_profiles.cmake.
# Check the actual frontend targets and CTest registrations without compiling.
cmake_minimum_required(VERSION 3.21)

if(NOT CMAKE_SCRIPT_MODE_FILE)
    # Included by project(). Wait until the frontend has registered its tests.
    function(check_test name expected)
        set(target "CXWindows${name}Tests")
        set(test "CXWindowsEmulator.${name}")
        if(expected)
            if(NOT TARGET "${target}" OR NOT TEST "${test}")
                message(FATAL_ERROR "Missing ${target} or ${test}")
            endif()
        elseif(TARGET "${target}" OR TEST "${test}")
            message(FATAL_ERROR "Unexpected ${target} or ${test}")
        endif()
    endfunction()
    cmake_language(DEFER CALL check_test CPUID "${expect_cpuid}")
    cmake_language(DEFER CALL check_test IA64PE "${expect_ia64}")
    return()
endif()

function(check_profile name architectures cpuid ia64)
    execute_process(COMMAND "${CMAKE_COMMAND}"
        -S "${CMAKE_CURRENT_LIST_DIR}/.." -B "${CMAKE_CURRENT_BINARY_DIR}/profile-${name}"
        "-DCMAKE_PROJECT_CXWindowsEmulator_INCLUDE=${CMAKE_CURRENT_LIST_FILE}"
        -DCXWindowsEmulator_BUILD_GUI=OFF -DCXWindowsEmulator_BUILD_TUI=OFF
        "-Dexpect_cpuid=${cpuid}" "-Dexpect_ia64=${ia64}" "${architectures}" ${ARGN}
        COMMAND_ERROR_IS_FATAL ANY)
endfunction()

check_profile(default -UXXEMUL_ARCHITECTURES ON ON)
check_profile(x86 -DXXEMUL_ARCHITECTURES=x86 ON OFF)
check_profile(arm -DXXEMUL_ARCHITECTURES=x86,arm ON OFF)
check_profile(ia64 -DXXEMUL_ARCHITECTURES=IA64 OFF ON)
check_profile(mixed "-DXXEMUL_ARCHITECTURES=iA64;X86" ON ON)
check_profile(all -DXXEMUL_ARCHITECTURES=ALL ON ON)
check_profile(no_extra -DXXEMUL_ARCHITECTURES=x86,ia64 OFF ON -DXXEMUL_CDISASM_EXTRA_OPCODES=OFF)
check_profile(disabled -UXXEMUL_ARCHITECTURES OFF OFF -DBUILD_TESTING=OFF)
