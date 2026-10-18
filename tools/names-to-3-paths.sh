#!/usr/bin/env bash
# Convert a list of bare .3 filenames to game paths for tfxdat extract.
# Usage: names-to-3-paths.sh < names.txt > shapes.paths
while IFS= read -r line || [[ -n "$line" ]]; do
  line="${line%%$''}"
  [[ -z "$line" || "$line" == \#* ]] && continue
  # strip directory if present; force 3\
  base=$(basename "$line" | tr 'A-Z' 'a-z')
  echo "3/${base}"
done
