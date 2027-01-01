# CXWindowsEmulator

Run Windows PE32 (x86 and ARM32) and PE32+ (x86-64 and ARM64) programs with modeled Windows user-mode services.

## Run

```sh
CXWindowsEmulator PROGRAM.EXE
```

Arguments after the program reach it with quotes added where they are needed. `--windows-command-line TEXT` passes the text unchanged instead, for programs that read the quotes themselves: `CXWindowsEmulator --windows-command-line "\"one\" t.txt" find.exe`. System programs such as `find.exe` need `ulib.dll` and their `en-US\*.mui` files next to them.

Like Windows, the emulator runs code from data pages only for 32-bit programs without `NX_COMPAT`. Packers such as FSG 1.33 need more: `--windows-dep off` always allows it, `--windows-dep on` never does, and `auto` is the default. In the GUI the same choice is under Tools > Options > DEP; it is saved and used at every start, and the command line option takes its place for one run.

Use `CXWindowsEmulatorTUI` for the terminal interface or `CXWindowsEmulatorGUI` for the desktop interface. The GUI displays supported guest windows and console output. Compatibility depends on the guest APIs and instructions used.

## Build and package

Initialize the pinned dependencies under `dep/`. The Linux GUI requires GTK 3 development headers.

```sh
git submodule update --init --recursive
cmake -S . -B build -DBUILD_TESTING=OFF
cmake --build build --config Release
```

The maintained layout also works with a sibling `_mylibs/` directory and CXEmulator beside this checkout.

Run `bash packaging/linux.sh` on Linux or `packaging\windows.cmd` on Windows. The archive is written to `release/`.
