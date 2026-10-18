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
# cwd = game PROGRAM folder (contains did.dat)
tfxdat extract  did.dat -o . --paths tools/ef2000-support.paths   # palettes + init3d
tfxdat textures did.dat -o .                                      # all .tm/.raw from init3d
tfxdat extract  did.dat -o out 3/efa1.3
./result/bin/3view out/3/efa1.3
```

`tfxdat textures` parses `[dir] tm=` and `[globaltextures]` from `3\init3d.txt`
(or TAW `3\red*.ini`) and extracts `tm_dir\name.tm` / `agp\name.raw`.

## tfxdat commands

```bash
tfxdat list     did.dat
tfxdat lookup   did.dat --paths tools/ef2000-shapes.paths
tfxdat dump     did.dat -o dump/
tfxdat extract  did.dat -o out --paths tools/ef2000-shapes.paths
tfxdat textures did.dat -o .
```

## Done

- GLES2 textures + version-aware palettes
- Path dictionaries + `tfxdat lookup`
- `tfxdat textures` — init3d / red*.ini → extract referenced .tm/.raw

## Next

- Projection parity (compare with D3D9 projection constants)
- Font / text rasterization in GLES2
- Screenshot implementation
- Optional: also extract palette files from `textures` command for convenience

## Error messages (009)

MappedFile includes path+errno; FileSystem probes before open; version heuristics for 3/init3d.txt; clearer 3view fatal help.
