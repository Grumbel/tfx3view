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
tfxdat extract  did.dat -o . --paths tools/ef2000-support.paths
tfxdat textures did.dat -o .
tfxdat extract  did.dat -o out 3/efa1.3
./result/bin/3view out/3/efa1.3
```

## Done

- GLES2 textures + version-aware palettes
- Path dictionaries + `tfxdat lookup` + `tfxdat textures`
- **Projection parity**: GPU vertex shader matches D3D9 `onProjectionChanged`
  - `zoomScaleX = zoom * h/w`, `zoomScaleY = zoom`
  - `clip = (zoomX·x, −zoomY·y, z−near, z)` → same NDC xy as D3D9
  - Perspective-correct UV (eye-space verts, divide in shader)
  - `projectedToPixels` matches D3D9 half-screen formula

## Next

- Font / text rasterization in GLES2
- Screenshot implementation
- Optional: extract palette files from `textures` command for convenience

## Error messages (009)

MappedFile includes path+errno; FileSystem probes before open; version heuristics for 3/init3d.txt; clearer 3view fatal help.
