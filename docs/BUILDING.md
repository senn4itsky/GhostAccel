# Building GhostAccel from source

Two independent products: a C++ engine and an AutoIt GUI. Neither depends on the other at compile time.

## Engine — `engine/`

Visual Studio 2022, toolset **MSVC v145**. Requires the *Desktop development with C++* workload.

```
engine/
├── GhostAccel.sln              solution, x86 + x64 Release configurations
├── GhostAccel.vcxproj
├── GhostAccel.rc               version resource
├── ghostaccel.cpp              main loop, settings parser, acceleration math
├── ghostaccel.h
├── utils.cpp / utils.h
├── ghostinterception.h         public API declarations
├── ghostaccel.ico
└── libs/
    ├── x86/  ghostinterception.lib, .dll, .def
    └── x64/
```

### Build

1. Open `engine\GhostAccel.sln`.
2. Configuration **Release**, platform **x64** (or **x86** for 32-bit).
3. Build Solution — `Ctrl+Shift+B`.

Output: `engine\x64\Release\GhostAccel.exe` or `engine\Release\GhostAccel.exe`. Rename to `ghostaccel.exe` and place it beside `ghostinterception.dll`.

### Import libraries

`ghostinterception.lib` was generated from the shipped `ghostinterception.dll`, not supplied by upstream. The library resolves through `$(SolutionDir)libs\$(Platform)` — do not move the project folder or the `libs` tree independently, or linking fails with `LNK1181`.

To regenerate from the DLL:

```bat
dumpbin /exports ghostinterception.dll > exports.txt
```

Build a `.def` file from the export list, keeping the public `interception_*` symbols, with:

```
LIBRARY ghostinterception.dll
EXPORTS
    interception_create_context
    interception_destroy_context
    ...
```

Then:

```bat
lib /def:ghostinterception.def /machine:x64 /out:ghostinterception.lib
```

Use `/machine:x86` for the 32-bit library. The `.def` and `.lib` are committed; the `.dll` is committed because the engine cannot run without it.

### Version resource

`GhostAccel.rc` sets `ProductName GhostAccel`, `FileVersion 2.1.0.0`, `CompanyName dj`, `LegalCopyright "Copyright (C) 2026 dj"`. Edit here to bump a release; the version appears in Explorer's details pane and in the file's Properties dialog.

## GUI — `gui/`

[AutoIt3](https://www.autoitscript.com/site/autoit/) **3.3.18**, compiled with Aut2Exe.

```
gui/
├── ghostGUI.au3            main window, graph, engine supervision
├── ghostoptions.au3        automatic profile manager
├── ColorChooser.au3        third-party UDF
├── ColorPicker.au3         third-party UDF
├── GraphGDIPlus.au3        third-party UDF (GPL v3)
├── GuiSysLink.au3          third-party UDF
├── SysLinkConstants.au3
├── UDFGlobalID.au3
└── ghostaccel.ico          multi-size icon, 16–256 px DIB entries
```

### Build

```bat
Aut2Exe.exe /in ghostGUI.au3 /out ghostGUI.exe /icon ghostaccel.ico /comp 0 /x64
```

Drop `/x64` for the 32-bit build. **`/comp 0` matters**: uncompressed output draws fewer heuristic detections from Windows Defender and from VirusTotal's static engines. AutoIt stubs are a well-known false-positive cluster, and compression makes it worse.

### Architecture pairing

The GUI launches `ghostaccel.exe` and loads `ghostinterception.dll` from its own directory. All three must match:

- 64-bit Windows → compile the GUI with AutoIt's x64 interpreter, ship beside the x64 engine and x64 DLL.
- 32-bit Windows → x86 interpreter, x86 engine, x86 DLL.

A 64-bit GUI beside a 32-bit DLL fails at load. Mismatches are silent — the engine exits and the GUI reports that the engine stopped.

### Icon format

`ghostaccel.ico` contains uncompressed DIB entries at 16, 24, 32, 48, 64, 128 and 256 px. Do not rebuild it with PNG-compressed entries: Aut2Exe's icon injector hangs on them without an error, leaving a build that never completes.

### Known build hazards

- **Aut2Exe exits `-1` with no output** when a script raises an error during compilation, and on some failures it opens a modal *Aut2Exe Error* dialog. Poll for the process and capture dialog text rather than assuming a silent failure means success.
- **A compiled AutoIt build reports merged line numbers** in its error dialogs, not the line numbers of the `.au3` source. To get a real location, run `AutoIt3.exe ghostGUI.au3` — the interpreter reports true source lines.
- **`/manifest` is not a valid Aut2Exe argument.** It fails with exit `-1`. Elevation is handled by `START GhostAccel (as admin).bat`, which launches the GUI with `-Verb RunAs`.
- **`GUICreate` is followed immediately by `GUISetState()`**, so UI automation must poll for child controls rather than querying right after process start.

## Packaging a release

The zip layout must preserve these paths — `INSTALL.txt` and `ghostreadme.txt` reference them:

```
GhostAccel-2.1\
├── 1. driver\            ghostdriver-setup.exe, driver_install.bat, driver_uninstall.bat
├── 2. application (64 bit)\
├── 3. application (32 bit)\
├── INSTALL.txt
├── ghostreadme.txt
├── LICENSE
└── README.md
```

Single top-level folder, nothing at the archive root. Verify by extracting into an empty directory and counting files.

## Never re-sign the driver

`mouse.sys` and `keyboard.sys` inside `ghostdriver-setup.exe` carry Francisco Lopes da Silva's valid kernel signature. Secure Boot accepts it as-is.

Re-signing those files to change their identity breaks the signature chain and requires Microsoft attestation signing to restore — a process that is not available for a fork. Leave them untouched. Only the user-mode executables and DLL may be signed, and only if a certificate is obtained.
