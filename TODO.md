# TODO – TFX 3View / TFXplorer

## Current tip

See `git log -1`.

## Build (verified)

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

## Done this session

- **GLES2 textures**: `useTexture` / `useTexturePortion` / textured triangles & quads
  - Palette-mapped `i8_256x192` (.tm) expanded to RGBA via current .col palette
  - Reinterpreted path (shadows/clouds: 0–31 black alpha, 32–63 white alpha)
  - True-colour AGP formats (RGB / BGRC) expanded to RGBA
  - Texture cache keyed by (id, portion, reinterpreted); binds GL texture + UV shader
  - `beginPureRasterization` takes optional `ThreeDFile const *` so slots resolve per time-of-day
  - `main_sdl` passes `&threeDFilesPerTimeOfDay[state.timeOfDay]`

## Next

- Grow path lists / optional hash reverse from known name dictionaries
- Projection parity (compare with D3D9 projection constants)
- Font / text rasterization in GLES2
- Screenshot implementation
- Invalidate texture cache when palette / night-vision changes mid-session (currently palette is fixed at ctor)

## Error messages (009)

MappedFile includes path+errno; FileSystem probes before open; version heuristics for 3/init3d.txt; clearer 3view fatal help.
