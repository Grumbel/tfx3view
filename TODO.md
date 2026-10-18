# TODO – TFX 3View / TFXplorer

## Current tip

See `git log -1`.

## State after 005

Fixed from second nix build log:

- `#pragma once` on RangeWithCapacity (and other core headers)
- POSIX MappedFile: construct `Range` without calling member `range()`
- FileSystem version heuristics: `N("lev/…")` instead of UTF16; `\` → `/` on Linux paths

## Build

```bash
nix build -L .
```

## Still open

- Further compile errors (next log)
- GLES2 textures/palettes
- Projection parity
- TFXplorer
