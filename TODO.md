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
# F5 → screenshot-NNN.bmp in cwd
```

## Done

- GLES2 textures, version-aware palettes, projection parity
- Path dictionaries, `tfxdat lookup`, `tfxdat textures` (tables + textures + palettes)
- **Screenshot**: F5 writes `screenshot-NNN.bmp` via glReadPixels

## Next

- Font / text rasterization in GLES2
- Optional polish: Gouraud shading (currently flat of first vertex colour)

## Error messages (009)

MappedFile includes path+errno; FileSystem probes before open; version heuristics for 3/init3d.txt; clearer 3view fatal help.
