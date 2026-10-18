# TODO – TFX 3View / TFXplorer

## Current tip

See `git log -1`.

## Build

```bash
nix build -L .
# result/bin/3view   result/bin/tfxdat
```

## Recommended extract for viewing EF2000 shapes

```bash
tfxdat textures did.dat -o .          # init3d + .tm/.raw + palettes
tfxdat extract  did.dat -o out 3/efa1.3
./result/bin/3view out/3/efa1.3
# F5 → screenshot-NNN.bmp
```

## Done

- GLES2 textures, version-aware palettes, projection parity, screenshots
- Path dictionaries, `tfxdat lookup` / `textures`
- **Gouraud shading**: per-vertex palette colours (was flat of first vertex)

## Next

- Font / text rasterization in GLES2 (HUD / debug labels)
- Optional: wireframe mode toggle

## Error messages (009)

MappedFile includes path+errno; FileSystem probes before open; version heuristics for 3/init3d.txt; clearer 3view fatal help.
