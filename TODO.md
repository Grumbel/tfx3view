# TODO – TFX 3View / TFXplorer

## Current tip

`d7515a2` — Linux SDL2 + GLES2 port builds cleanly with `nix build`.

## Done

- Platform abstraction (`platform.hpp`, POSIX mmap, stdout)
- SDL2 window/events + GLES2 rasterizer implementing `ADF::Rasterizer`
- CMakeLists.txt + flake.nix (`SDL2`, libGL, libglvnd)
- GCC/Linux fixes: sizeof(), attributes, gcvt, long streams, SSE, include guards
- Shape load path wired in `main_sdl.cpp`

## Build (verified)

```bash
nix build -L .
# result: result/bin/3view
```

Run (needs game data / `.3` files in cwd or via args as implemented in main):

```bash
./result/bin/3view [shape.3]
```

## Next (functional polish)

1. Texture/palette loading (still stubbed in GLES2 path)
2. Projection parity with D3D9 viewer
3. Input/camera controls parity
4. Optional: TFXplorer port
5. Quiet remaining GCC warnings (narrowing, fallthrough) if desired

## Handoff

- Base: `6cd49a2`
- Tip bundle: `tfx3view-006.1-header-guards-6cd49a2.bundle`
