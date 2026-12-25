# Installer

One setup program per language (`VerslangSetup.exe`, `VersscriptSetup.exe`), in two looks that you choose when building it. Both looks run the same install engine, so they install exactly the same files.

| Look | Built from | Output |
|---|---|---|
| **qt** (default when Qt 6 is found) | `qt/main.cpp`, Qt 6 Widgets | `dist-qt\<Product>Setup.exe` plus the Qt DLLs: ship the whole `dist-qt` folder |
| **classic** | `installer.cpp`, hand-drawn Win32 window | `<Product>Setup.exe`, a single file with no dependencies |

```text
build-installer.bat                    qt if Qt is found, otherwise classic
build-installer.bat --style qt
build-installer.bat --style classic
build-installer.bat --style qt --no-pause      for scripts
```

Requirements: Visual Studio 2022 with the C++ workload. For the Qt look also Qt 6 for MSVC 2022 x64; it is found through `%QT_DIR%` or in `C:\Qt\<version>\msvc2022_64` (newest first). CMake is taken from `PATH` or from Visual Studio.

## Files

| File | Role |
|---|---|
| `product.h` | product strings: name, exe, alias, extensions, docs module, accent colour. `PRODUCT_VERSLANG` selects Verslang. |
| `install_core.h` | the install engine: what is copied, PATH, file types, shortcuts, Programs and Features, uninstall |
| `installer.cpp` | classic front end |
| `qt/main.cpp`, `qt/CMakeLists.txt` | Qt front end |
| `build-installer.bat` | builds either look |

The same files are used in the Verslang and Versscript repositories; only `PRODUCT` at the top of `build-installer.bat` differs.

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

`dist-qt\VerslangSetup.exe --preview <folder>` renders every page to `page0.png` ... `page4.png` and exits, without installing anything.
