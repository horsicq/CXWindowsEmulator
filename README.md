# CXWindowsEmulator

Run Windows PE32 (x86 and ARM32) and PE32+ (x86-64 and ARM64) programs with modeled Windows user-mode services.

## Run

```sh
CXWindowsEmulator PROGRAM.EXE
```

Use `CXWindowsEmulatorTUI` for the terminal interface or `CXWindowsEmulatorGUI` for the desktop interface. The GUI displays supported guest windows and console output. Compatibility depends on the guest APIs and instructions used.

## Build and package

Keep the required libraries in a sibling `_mylibs/` directory (`cdisasm`, `xxbyte`, `xxemul`, `xxfclib`, `xxwidgets`, `xxdebugscript`, and `xxdebug`). Keep [CXEmulator](https://github.com/horsicq/CXEmulator) beside this checkout. The Linux GUI requires GTK 3 development headers.

```sh
cmake -S . -B build -DBUILD_TESTING=OFF
cmake --build build --config Release
```

Run `bash packaging/linux.sh` on Linux or `packaging\windows.cmd` on Windows. The archive is written to `release/`.
