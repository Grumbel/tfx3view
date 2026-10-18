# TODO – TFX 3View / TFXplorer

## Current tip

See `git log -1`.

## State

GCC/Linux compile fixes (batch after first `nix build` log):

- `sizeof(Element)` parentheses; `Exception::raise` GCC attributes; no `__declspec` on Linux
- `COMPILED_TO_EXECUTABLE` not redefined when already set by CMake
- `__cdecl` empty on non-MSVC; portable `snprintf` gcvt; `long`/`unsigned long` stream operators
- GCC/Clang branches for Text/Math/Memory/streams/intrinsics (`COMPILED_BY_GCC`)
- Forward-declare `print` for verifyBytecode; `__is_pod` → TypeTraits
- CMake: `-msse2`; flake: `SDL2` package name
- SSE vector attribute fix for `__m128i`

## Still expected after this commit

Re-run `nix build`. Remaining issues may include:

1. More `#error TODO` only if a compiler macro is missing (should not on GCC Linux x86_64)
2. GLES2 / SDL link paths under Nix
3. libTFX sources that still pull Windows-only headers at link/compile of later TUs
4. Textures still stubbed; projection approximate

## Build

```bash
nix build -L .
# or
cmake -B build -DTFX3VIEW_BUILD_3VIEW=ON && cmake --build build -j
```

## Handoff

- Base: `6cd49a2`
- Bundle naming: `tfx3view-NNN.M-…-6cd49a2.bundle`
