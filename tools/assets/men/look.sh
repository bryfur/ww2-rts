#!/bin/bash
# look.sh OUT ROWS...: every row from in front and from behind
o=$1; shift; r=()
for x in "$@"; do if [[ $x == *=* ]]; then r+=("$x"); else r+=("$x" "$(sed 's/,/\/205,/g; s/$/\/205/' <<< "$x")"); fi; done
tools/dev/run python3 tools/assets/men/draw.py shots/$o.png "${r[@]}" 2>&1 | tail -5
