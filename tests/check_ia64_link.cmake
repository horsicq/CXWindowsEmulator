# In a fresh build directory run cmake -P /path/to/tests/check_ia64_link.cmake.
# A static library can build even if the CRT still refers to missing x87 code.
# Link both consumers with only the IA64 backend, then run the PE smoke test.
cmake_minimum_required(VERSION 3.21)
set(build "${CMAKE_CURRENT_BINARY_DIR}/windows-ia64")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}/.." -B "${build}"
    -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DXXEMUL_ARCHITECTURES=IA64
    -DCXWindowsEmulator_BUILD_GUI=OFF -DCXWindowsEmulator_BUILD_TUI=OFF
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${build}" --config Debug --parallel 1
    --target CXWindowsEmulator CXWindowsIA64PETests COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${build}" -C Debug
    --output-on-failure --no-tests=error -R "^CXWindowsEmulator[.]IA64PE$"
    COMMAND_ERROR_IS_FATAL ANY)
