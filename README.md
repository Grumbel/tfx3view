# TFX 3View (Linux)

Linux port of **3View**, a viewer for DID TFX / EF2000 / Super EF2000 / F-22 ADF / Total Air War `.3` shape files and `did.dat` archives.

![Eurofighter `efa1.3` in 3View (GLES2)](docs/3view-efa1.png)

## Original Windows version

3View was written by **Pjotr “Krishty” Krycztij** (2013 SDK era) for Windows with Direct3D 9.

- Homepage / download: [http://krishty.com/taw/3view_en](http://krishty.com/taw/3view_en)

This repository keeps the original D3D9 path for reference; the Linux build links the SDL2 + OpenGL ES 2.0 frontend instead.

## What changed vs the Windows original

| Area | Windows 3View | This Linux port |
|------|----------------|-----------------|
| API | Direct3D 9 | **OpenGL ES 2.0** via SDL2 |
| Window / input | Win32 | **SDL2** (mouse, keyboard, gamepad) |
| Textures | D3D9 texture path | GLES2 palette + true-colour textures, time-of-day / NVG palettes |
| Shading | Hardware Gouraud | Per-vertex Gouraud + flat / textured paths |
| Projection | D3D9 infinite projection | Matching zoom scales; perspective-correct UVs in the vertex shader |
| Font / HUD | D3D9 font atlas | Same 8×8 atlas; status top, help bottom |
| Screenshots | D3D surface path | **F5** → `screenshot-NNN.bmp` |
| Fullscreen | — | **F11** / **Alt+Enter** |
| Gamepad | — | Full **SDL_GameController** mapping |
| Archive browsing | Open single `.3` | Load **`ss\ssinfo.fn`** from `did.dat` and switch models in-app |
| Tools | — | **`tfxdat`**: list / extract / lookup / textures (+ palettes) |

Shape bytecode interpretation, DAT hashing, and most of `libTFX` are the same code as the SDK-era sources, compiled on Linux with a small POSIX platform layer.

## Requirements

- A game **PROGRAM** folder (the directory that contains `did.dat` and/or extracted `3/`, `colours/`, …)
- Supported games: EF2000 (DOS/v2), Super EF2000, F-22 ADF, TAW

## TFXplorer (world explorer)

Free-flight over the EF2000 Norway theatre (TFX2 data only on Linux so far).

```bash
cd /path/to/EF2000/PROGRAM
tfxplorer
```

Needs `did.dat` with `ss\ssinfo.fn`, `lev\norway.dat`, `lev\norway.4ev`, `lev\norway.4e2`, `lev\norway.trg`.

**Controls:** RMB look · WASD move · Q/E altitude · wheel zoom · F2 screenshot · F3 time · +/- view range · T target names · N NVG · F11 fullscreen · Esc quit

ADF/TAW (TFX3) explorer is not ported yet.

## Build

With Nix (preferred):

```bash
nix build -L .
# result/bin/3view  result/bin/tfxplorer  result/bin/tfxdat

nix run .#3view -- 3/efa1.3
nix run .#tfxplorer
nix run .#tfxdat -- list did.dat
```

Or CMake:

```bash
cmake -B build -DTFX3VIEW_BUILD_3VIEW=ON
cmake --build build -j
```

## Usage

```bash
cd /path/to/game/PROGRAM

# Browse every shape listed in ss\ssinfo.fn (from did.dat)
3view

# Open one shape (still enables catalog switching when ssinfo is present)
3view 3/efa1.3

# List catalog ids
3view --list
```

Extract helpers (optional; `FileSystem` can also read straight from `did.dat`):

```bash
tfxdat textures did.dat -o .          # init3d + .tm/.raw + palettes
tfxdat extract  did.dat -o out 3/efa1.3
tfxdat lookup   did.dat --paths tools/ef2000-shapes.paths
```

## Controls

**Mouse / keyboard**

| Input | Action |
|-------|--------|
| LMB drag | Rotate |
| MMB drag | Pan |
| RMB drag | Distance |
| Wheel | Zoom (FOV scale) |
| `[` `]` or ← → | Previous / next shape |
| Page Up / Page Down | Jump ±10 shapes |
| Home / End | First / last shape |
| F | Refit distance to current shape |
| F2 | Cycle time of day |
| F5 | Screenshot |
| F11 or Alt+Enter | Fullscreen |
| F12 | Debug dump (stdout) |
| N | Night vision |
| Q / Esc | Quit |

**Gamepad (SDL_GameController)**

| Input | Action |
|-------|--------|
| Left stick | Rotate |
| Right stick | Pan |
| L2 / R2 | Distance |
| LB / RB | Zoom |
| D-pad ← → | Shape (hold to repeat) |
| A | Time of day |
| B | Night vision |
| X | Screenshot |
| Y | Debug dump |
| Back | Reset pan |
| Start | Quit |

## Layout

- `framework/` — math, text, platform
- `libTFX/` — `.3` shapes, DAT archives, palettes, world helpers
- `3View/` — viewer (`main_sdl.cpp`, `ThreeView GLES2Rasterizer.*`, legacy D3D9)
- `tools/tfxdat.cpp` — archive utility
- `TFXplorer/` — Linux EF2000 explorer (`tfxplorer`); TFX3 not ported

## License

Follow the original project license and any third-party notices in the tree. Port changes are intended to stay compatible with the upstream licensing of the Krishty SDK sources.
