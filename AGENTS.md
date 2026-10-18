# TFX 3View / TFXplorer

Source import of the **3View 1.1 SDK** (and related TFXplorer bits) by Pjotr Krycztij (krishty).

## Origin

- Website: http://krishty.com/taw/3view_en
- Related: http://krishty.com/taw/tfxplorer_en
- Original download: 3View 1.1 SDK (source + dynamic library; updated 25 October 2013)
- Imported as-is from SDK.zip into this repository.

## What it is

Viewer and explorer for the proprietary `.3` / shape formats used by Digital Image Design (DID) flight sims:

- TFX (1993)
- Inferno (1994)
- EF2000 (1995) / Super EF2000
- F-22 Air Dominance Fighter (1997)
- F-22 Total Air War (1998)

Components in the tree:

| Path | Role |
|------|------|
| `3View/` | Standalone model viewer (D3D9) |
| `3View Plugin/` | DLL plugin variant |
| `TFXplorer/` | Larger explorer / early flight-sim clone work built on the same rasterizer |
| `libTFX/` | Core library for DID TFX engine data (shapes, supershapes, worlds, DAT, INI, etc.) |
| `framework/` | Low-level Windows / D3D9 / math / text / COM helpers |

Solution: `TFX.sln` (Visual Studio 2012 Express for Windows Desktop; Win32 + x64, Debug/Release).

## Build requirements (from original `compiling.txt`)

- DirectX SDK June 2010
- Windows Driver Kit 7.1.0 (only for TFXplorer)
- 32-bit: Visual Studio 2010 only (XP compatibility)
- 64-bit: Visual Studio 2012 for Windows Desktop
- Not tested with VS 2013+

## License

No LICENSE / COPYING file was present in the imported SDK. Original author is Pjotr Krycztij. Treat as third-party code; do not relicense without clarifying rights. New files added by this project line should use GPLv3+ with SPDX headers where appropriate.

## Author / attribution for agent commits

- Author: `Ingo Ruhnke <grumbel@gmail.com>`
- Trailer: `Co-authored-by: Grok <grok@x.ai>`

## Bundle naming

`tfx3view-{revCount}.{revision}-short-slug-{shortRevOfBase}.bundle`

Base of this work line: `6cd49a2` (the Import SDK.zip commit).

## Linux / SDL / GLES2 port

- Platform macros: `COMPILED_FOR_LINUX`, `COMPILED_BY_GCC` / `COMPILED_BY_CLANG`
- Windowing & input: SDL2 (`3View/main_sdl.cpp`)
- Graphics: OpenGL ES 2.0 (`3View/ThreeView GLES2Rasterizer.*`)
- POSIX I/O: `framework/posix/`
- Build: `CMakeLists.txt`, `flake.nix`
- Windows/D3D9 sources remain for the original VS solution; excluded from the Linux target.
