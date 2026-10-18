# TODO – TFX 3View / TFXplorer

## Current tip

See `git log -1`.

## State after 006

- `#pragma once` on all libTFX / 3View headers
- ADF INI includes Rasterizer; Shape forward-declares it

libTFX compiled cleanly through TAW DAT; only 3View GLES2/main_sdl failed on missing guards.

## Build

```bash
nix build -L .
```
