# Install

## Windows installer

Run `VersscriptSetup.exe`. It asks for administrator rights once and installs to `C:\Program Files\Versscript`:

| Path | Contents |
|---|---|
| `bin\verss.exe` | the interpreter (also installed as `vtile.exe` for mixed files) |
| `docs\` | these pages as Markdown |
| `modules\@docs\verss\` | this documentation site |
| `modules\@docs\vtile\` | the vtile documentation site |
| `examples\` | example scripts |
| `tests\smoke\` | the smoke tests (`verss test`) |

Options in the installer add `bin` to `PATH`, open `.vs` and `.verss` files with Versscript, and create Start menu entries (the REPL and this documentation site) and a desktop shortcut. Open a new terminal afterwards and check:

```text norun
> verss --version
Versscript v2.0.0
```

The same setup program updates or uninstalls an existing installation.

## Building from source

With Visual Studio 2022 (C++ workload):

```text norun
git clone https://github.com/Verslang/Versscript.git
cd Versscript
build.bat
```

This writes `build\verss.exe`. CMake works as well (`cmake -B cmake-build -A x64` then `cmake --build cmake-build --config Release`). Check the build with:

```text norun
build\verss.exe test tests\smoke
```

## Using vtile files

`.vtile` files mix Versscript with Verslang. Their Verslang parts are compiled by `verslang`, so install Verslang too (or have `verslang.exe` on `PATH`). See the vtile documentation (`vtile module docs:vtile`).

## Building the installer

`installer\build-installer.bat` builds a standalone `installer\dist\VersscriptSetup.exe` (one file with everything inside). `--style qt` (the default when Qt 6 is installed) gives the Qt look, `--style classic` the original single-file Win32 one; both install the same files. See `installer\README.md`.
