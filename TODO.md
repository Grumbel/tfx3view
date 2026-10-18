# TODO – TFX 3View / TFXplorer

## Current tip

See `git log -1`.

## State (Linux port foundation)

Linux / SDL2 / GLES2 port foundation is in place:

- `framework.hpp` supports GCC and `COMPILED_FOR_LINUX` (UTF-16 via `char16_t`, native paths as UTF-8 bytes).
- POSIX backends: `framework/posix/StandardOutputStream`, `framework/posix/MappedFile`.
- `Memory.cpp` and `FileSystem.cpp` dual-path (Windows heap / mmap vs malloc / POSIX mmap).
- `3View/ThreeView GLES2Rasterizer.*` — GLES2 backend implementing the `libTFX::ADF::Rasterizer` NVI (batched flat triangles, lines, discs; texture sampling still stubbed).
- `3View/main_sdl.cpp` — SDL2 window + input loop; currently draws a demo triangle while the shape bytecode pipeline is wired further.
- `CMakeLists.txt` — builds `3view` on Linux.
- `flake.nix` — NixOS flake (SDL2 + libGL/GLES).

Windows / D3D9 code is left intact under `COMPILED_FOR_WINDOWS` and is **not** built by the Linux CMake target.

## Known gaps / next work

1. **Shape loading**: connect `ADF::Shape` + `executeBytecode` to the GLES2 rasterizer in `main_sdl` (currently demo geometry only).
2. **Textures / palettes**: load `ThreeDFiles` from did.dat and upload as GLES2 textures; replace the greyscale stub palette.
3. **Projection parity**: match D3D9Rasterizer’s exact eye→pixel math.
4. **Text rendering**: font atlas path is stubbed.
5. **TFXplorer**: still Windows/D3D9 only.
6. **framework.cpp**: debug-assertion MessageBox path is ifdef’d; polish Linux assert UX.
7. **Build**: expect more compile fixes once libTFX headers pull in remaining Windows-only includes — isolate those as they appear.
8. Upstream LICENSE still unclear.

## Build (Nix)

```bash
nix build
# or
nix develop
cmake -B build -DTFX3VIEW_BUILD_3VIEW=ON
cmake --build build
```

## Handoff

- Base of work line: `6cd49a2`
- Bundles: `tfx3view-NNN.M-…-6cd49a2.bundle` under artifacts/
