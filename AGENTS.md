# AGENTS – TFX 3View / TFXplorer

## Origin

DID TFX / EF2000 / ADF / TAW `.3` shape viewer (2013 SDK by Krishty). Original Windows + D3D9.

## Linux port

- Windowing/input: SDL2
- Graphics: OpenGL ES 2.0 (`GLES2Rasterizer` implements `libTFX::ADF::Rasterizer`)
- Build: CMake + Nix flake
- Windows/D3D9 code retained behind `COMPILED_FOR_WINDOWS` / not linked on Linux

## Build

```bash
nix build -L .
# or
cmake -B build -DTFX3VIEW_BUILD_3VIEW=ON && cmake --build build -j
```

## Layout

- `framework/` – core types, math, text, platform
- `libTFX/` – shape/DAT/world formats
- `3View/` – viewer (`main_sdl.cpp`, GLES2 + legacy D3D9)
- `TFXplorer/` – not ported yet

## Conventions

- Git bundles only for handoff; each bundle is full stack from `6cd49a2`
- Document progress in `TODO.md`
