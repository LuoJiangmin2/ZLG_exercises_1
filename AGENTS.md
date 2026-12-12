# Repository Guidelines

## Project Structure & Module Organization

This is a Windows C++ learning project for the ZLG USBCAN-8E-U interface. `src/exercise.cpp` implements CAN0 reception, application-level CRC validation, and forwarding to CAN4. Keep examples small and easy to follow.

- `src/`: application source code.
- `third_party/zlg/zlg_sdk/`: vendor headers, import library, DLL, and `kerneldlls/` runtime dependencies. Treat these as vendor-owned files.
- `docs/images/`: hardware photographs and reference assets.
- `.vscode/`: MSVC build task and Windows debugger configuration.
- `build/`: ignored compiler outputs and local verification artifacts.

There is currently no dedicated test directory or build system such as CMake.

## Build, Test, and Development Commands

Use PowerShell in a Visual Studio Developer environment with `cl.exe` available. Run commands from the repository root:

```powershell
New-Item -ItemType Directory -Force build
cl /nologo /EHsc /utf-8 /c /I third_party/zlg/zlg_sdk src/exercise.cpp /Fo:build/exercise.obj
```

The second command compiles without linking. Vendor headers contain legacy-encoded comments and may produce encoding warnings.

`CRC` currently has only a declaration. After providing its implementation, build an executable by adding its source file and linking `third_party/zlg/zlg_sdk/zlgcan.lib`. Match the compiler target architecture to the SDK binaries. Make `zlgcan.dll` and its accompanying `kerneldlls/` directory available beside the executable before running `build/exercise.exe`.

The VS Code task builds the active file, but currently lacks SDK include and linker arguments; configure these before relying on F5.

## Coding Style & Naming Conventions

Use four-space indentation, explicit SDK types, and brace initialization for configuration and frame structures. Follow existing `initChannel` and `can0` naming. Preserve the requested `CRC` function name. Maintain explanatory Chinese comments for learning examples. No formatter or linter is configured.

## Testing Guidelines

No automated framework or coverage threshold is configured. Compile changes, then document hardware validation: matching bus rates, valid CRC forwarding, invalid CRC rejection, preserved IDs/data, and Esc cleanup. Distinguish compilation from actual device testing. CAN hardware handles protocol CRC; `CRC` checks application payloads.

## Commit & Pull Request Guidelines

History contains only `first` and `Initial commit: C++ project setup`; no formal convention exists. Use concise, descriptive imperative subjects. PRs should describe behavior changes, SDK or hardware assumptions, commands run, and validation results. Link relevant issues; include photographs only when wiring or hardware changes require them. Exclude generated binaries and unrelated SDK changes.
