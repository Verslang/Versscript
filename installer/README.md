# Installer

One setup program per language, in two looks that you choose when building it. Both are a **single standalone file**: everything to install is packed inside, so the file can be copied to any Windows x64 PC and run there. Both looks use the same install engine, so they install exactly the same files.

| Look | Output | Size (Verslang / Versscript) |
|---|---|---|
| **qt** (default when Qt 6 is found) | `dist\<Product>Setup.exe` | about 10 MB / 11 MB |
| **classic** | `dist\<Product>Setup-classic.exe` | about 1 MB / 2 MB |

```text
build-installer.bat                    qt if Qt is found, otherwise classic
build-installer.bat --style qt
build-installer.bat --style classic
build-installer.bat --style both
build-installer.bat --style both --no-pause      for scripts
```

Build the language first (`build.bat`): setup packs `build\<exe>` and the files listed in `PAYLOAD` at the top of `build-installer.bat`. From `examples`, `docs`, `tests`, `stdlib` and `modules` only files that git tracks are packed, so local scratch files stay out.

Requirements: Visual Studio 2022 with the C++ workload. For the Qt look also Qt 6 for MSVC 2022 x64, found through `%QT_DIR%` or in `C:\Qt\<version>\msvc2022_64` (newest first). CMake is taken from `PATH` or from Visual Studio.

## How the single file works

`pack.exe` (built from `pack.cpp`) appends the files to the end of the setup exe, compressed with LZMS from the Windows Compression API (`payload.h` describes the format).

- **classic**: the setup exe itself carries the files and unpacks them to `%TEMP%` when it starts. They are deleted when it exits.
- **qt**: a Qt program needs its DLLs next to it, so the shipped file is a small launcher (`qtstub.cpp`). It asks for administrator rights, unpacks the Qt setup with a trimmed Qt runtime and the Visual C++ runtime DLLs, plus the files to install, then runs the Qt setup and deletes the temporary folder afterwards.

A setup run from a repository checkout without a payload (for example `build-qt\Release\...`) still installs from the checkout around it.

## Files

| File | Role |
|---|---|
| `product.h` | product strings: name, exe, alias, extensions, docs module, accent colour. `PRODUCT_VERSLANG` selects Verslang. |
| `install_core.h` | the install engine: what is copied, PATH, file types, shortcuts, Programs and Features, uninstall |
| `installer.cpp` | classic front end |
| `qt/main.cpp`, `qt/CMakeLists.txt` | Qt front end |
| `payload.h`, `pack.cpp` | the packed-files format and the packer |
| `qtstub.cpp` | single-file launcher for the Qt look |
| `build-installer.bat` | builds either look |

The same files are used in the Verslang and Versscript repositories; only the header of `build-installer.bat` (product name and the PAYLOAD list) differs.

## What gets installed

Into `C:\Program Files\<Product>` by default:

| Path | Verslang | Versscript |
|---|---|---|
| `bin\` | `verslang.exe`, `vlang.exe`, `verslangc.exe` | `verss.exe`, `vtile.exe` |
| `stdlib\` | standard library | |
| `modules\@docs\...` | `vlang` docs site | `verss` and `vtile` docs sites |
| `docs\` | the manual (Markdown) | the manual (Markdown) |
| `examples\` | examples (`test_*` scratch files are skipped) | same |
| `tests\` | `smoke\`, `fixtures\` | `smoke\` |
| `selfhost\` | `verslang.vlang` | |
| setup copy | `VerslangSetup.exe` (classic) or `setup\` (Qt, with its DLLs) | same |

The `vtile` docs site comes from the versatile repository: the Versscript installer picks it up from `modules\@docs\vtile` (with a `pages\` folder) or from a `versatile-project` checkout next to the Versscript folder.

Options: add `bin` to the system PATH, open the file types with the language, Start menu entries (the main shortcut and a **Documentation** shortcut that starts the docs site), desktop shortcut, VS Code extension.

## Update and uninstall

Running setup again offers **Update** (same folder) or **Uninstall**; the Programs and Features entry starts it with `--uninstall`. Uninstall removes only what setup created (`bin`, `docs`, `examples`, `modules`, `stdlib`, `selfhost`, `tests`, the setup copy), so other files in a folder you chose are kept. Files in use are deleted at the next restart.

## Reviewing the Qt pages

`build-qt\Release\VerslangSetup.exe --preview <folder>` (next to the Qt DLLs, e.g. in `dist-qt`) renders every page to `page0.png` ... `page4.png` and exits, without installing anything.
