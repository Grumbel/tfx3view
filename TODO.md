# TODO – TFX 3View / TFXplorer

## Current tip

See `git log -1`.

## State

Linux / SDL2 / GLES2 port continues:

### Done in this series
- Platform abstraction: `framework/platform.hpp` (`ReadablyMappedFile`, `cpuCounter`, `isFileExistent`)
- libTFX Windows hard-wires removed from TAW DAT, FileSystem, ADF Shape, executeBytecode
- `3View/main_sdl.cpp` loads `.3` via `ADF::Shape`, runs `prepareRasterization` + `ADF::rasterize<>` through GLES2
- Controls match original intent (LMB rotate, RMB distance, wheel zoom, N night, F2 time of day, F12 debug)

### Still required for a solid viewer
1. **Compile & fix** — run `nix build` / CMake on a machine with SDL2 + GLESv2; fix remaining includes (Text/Memory statics, Math template instantiations, any leftover Windows headers).
2. **Textures** — GLES2 path still uses a greyscale stub palette; upload `ThreeDFile` TM/AGP textures.
3. **Projection parity** — match D3D9Rasterizer eye→pixel math.
4. **beginPureRasterization** — restore optional `ThreeDFile const&` for sky/palette setup like D3D9.
5. **TFXplorer** — not ported.
6. Upstream LICENSE still unclear.

### Build
```bash
nix build
# or
cmake -B build -DTFX3VIEW_BUILD_3VIEW=ON && cmake --build build
./build/3view path/to/model.3   # cwd should be game dir with did.dat or extracted 3/
```

### Handoff
- Base of work line: `6cd49a2`
- Bundles under artifacts/: `tfx3view-NNN.M-…-6cd49a2.bundle`
