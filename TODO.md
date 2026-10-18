# TODO – TFX 3View / TFXplorer

## Current tip

See `git log -1`.

## Build (verified earlier)

```bash
nix build -L .
# result/bin/3view   result/bin/tfxdat
```

## tfxdat

DAT archives store **hashes**, not full path strings. Use:

```bash
tfxdat list   did.dat
tfxdat lookup did.dat --paths tools/ef2000-support.paths
tfxdat lookup did.dat --paths tools/ef2000-shapes.paths
tfxdat dump   did.dat -o dump/          # every entry → hash_XXXXXXXX.bin
tfxdat extract did.dat -o . --paths tools/ef2000-support.paths
tfxdat extract did.dat -o out --paths tools/ef2000-shapes.paths
tfxdat extract did.dat -o out 3/efa1.3
```

Then view (cwd = game PROGRAM folder with did.dat, or extracted support files):

```bash
./result/bin/3view out/3/efa1.3
```

Path dictionaries in `tools/`:
- `ef2000-support.paths` — palettes + `3\init3d.txt`
- `ef2000-shapes.paths` — aircraft / effect shapes (incl. efa1)
- `taw-support.paths` — TAW/ADF red*.ini + *pal.col

## Done

- GLES2 textures (palette i8 + true-colour AGP, portion cache)
- Version-aware .col palette paths (EF2000 vs TAW); reload + clear cache on ToD/NV change
- Path dictionaries + `tfxdat lookup` for hash reverse via known names

## Next

- Grow path lists further (parse init3d globaltextures → extract .tm names automatically)
- Projection parity (compare with D3D9 projection constants)
- Font / text rasterization in GLES2
- Screenshot implementation
- Optional: `tfxdat extract-textures` that reads 3/init3d.txt [dir].tm + [globaltextures] and extracts those .tm files

## Error messages (009)

MappedFile includes path+errno; FileSystem probes before open; version heuristics for 3/init3d.txt; clearer 3view fatal help.
