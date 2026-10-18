# TODO – TFX 3View / TFXplorer

## Current tip

- Commit: `6cd49a21f5f2132914cae867e11bda93b9b966bd` (`6cd49a2`)
- Message: Import SDK.zip from http://krishty.com/taw/3view_en
- Branch: `master`
- Base of work line: `6cd49a2` (fixed for all subsequent bundles)

## State

Clean import of the 2013-era SDK. No modifications yet. Visual Studio 2010/2012 + DirectX SDK June 2010 required to build. No modern CMake / Meson / Nix packaging. No automated tests. No Linux / cross-platform port.

## Open work / next steps (suggestions)

1. Inventory & document the public API of `libTFX` (especially shape bytecode, supershapes, DAT loaders).
2. Add a proper LICENSE note / upstream attribution file.
3. Modern build system (CMake or Meson) that can target current MSVC / MinGW / possibly Wine-friendly builds; keep original .vcxproj as reference.
4. Fix any obvious bit-rot (deprecated WinAPI, D3D9 paths, hard-coded paths).
5. Optional: extract a headless shape → mesh / glTF exporter for modern tooling.
6. Do **not** rewrite large parts without explicit direction; prefer small, reviewable commits.

## Handoff notes

- Working tree is clean after import.
- Next agent: read AGENTS.md, continue from this tip, produce cumulative git bundles under artifacts/ named `tfx3view-NNN.M-…-6cd49a2.bundle`.
- Never create parallel histories; each new bundle must contain every commit from `6cd49a2` to the new HEAD.
