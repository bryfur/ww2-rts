#!/bin/bash
# strips: sh.sh OUT ARGS...   (from the root of the tree)
o=$1; shift
tools/assets/blender tools/assets/men/strip.py ${LOOK:-GermanRifle} $PWD/shots/$o.png "$@" 2>&1 | grep "Err\|line \|WARN" | grep -v HIP
