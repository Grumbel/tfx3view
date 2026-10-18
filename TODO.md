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
tfxdat list  did.dat
tfxdat dump  did.dat -o dump/          # every entry → hash_XXXXXXXX.bin
tfxdat extract did.dat -o out 3/efa.3  # known paths
tfxdat extract did.dat -o out --paths tools/ef2000-shapes.paths
```

Then view:

```bash
./result/bin/3view out/3/efa.3
```

(cwd should still allow FileSystem to find palettes / remaining game data.)

## Next

- Texture/palette in GLES2
- Grow path lists / optional hash reverse from known name dictionaries
- Projection parity

## Error messages (009)

MappedFile includes path+errno; FileSystem probes before open; version heuristics for 3/init3d.txt; clearer 3view fatal help.
