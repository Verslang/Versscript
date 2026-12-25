// product.h - which language this installer is for.
// The installer sources are shared by the Verslang and Versscript repositories:
//   compile with /DPRODUCT_VERSLANG (or -DPRODUCT=verslang in CMake) for Verslang,
//   without it for Versscript.
#pragma once

#ifdef PRODUCT_VERSLANG
#define P_NAME          L"Verslang"
#define P_EXE           L"verslang.exe"
#define P_CMD           L"verslang"
#define P_ALIAS         L"vlang.exe"          // same program, shorter name
#define P_EXT1          L".vlang"
#define P_EXT2          L".verslang"
#define P_FILETYPE      L"VerslangFile"
#define P_FILEDESC      L"Verslang Source File"
#define P_OPEN_ARGS     L" \"%1\""
#define P_VERSION       L"2.0.0"
#define P_SETUP_EXE     L"VerslangSetup.exe"
#define P_TAGLINE       L"A compiled systems language with its own x86-64 backend"
#define P_RUNTIME_DESC  L"Compiler, standard library and self-hosted compiler (verslang.exe, vlang.exe) \x2014 Required"
#define P_SHORTCUT      L"Verslang Command Prompt"
#define P_SHORTCUT_DESC L"Command prompt with the Verslang compiler"
#define P_DOCS_MODULE   L"docs:vlang"
#define P_BADGE         L"VL"
#define P_DOCS_PORT     L"4410"
#define P_ACCENT_RGB    0xE8, 0x87, 0x2E      // orange, matches the docs site
#else
#define P_NAME          L"Versscript"
#define P_EXE           L"verss.exe"
#define P_CMD           L"verss"
#define P_ALIAS         L"vtile.exe"          // runs .vtile files
#define P_EXT1          L".vs"
#define P_EXT2          L".verss"
#define P_FILETYPE      L"VersscriptFile"
#define P_FILEDESC      L"Versscript File"
#define P_OPEN_ARGS     L" run \"%1\""
#define P_VERSION       L"2.0.0"
#define P_SETUP_EXE     L"VersscriptSetup.exe"
#define P_TAGLINE       L"A scripting language with batteries included, plus vtile"
#define P_RUNTIME_DESC  L"Runtime, debugger, test runner and REPL (verss.exe, vtile.exe) \x2014 Required"
#define P_SHORTCUT      L"Versscript REPL"
#define P_SHORTCUT_DESC L"Versscript Interactive REPL"
#define P_DOCS_MODULE   L"docs:verss"
#define P_BADGE         L"VS"
#define P_DOCS_PORT     L"4412"
#define P_ACCENT_RGB    0x3B, 0x9E, 0xE8      // blue, matches the docs site
#endif
