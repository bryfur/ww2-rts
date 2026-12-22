#!/bin/bash
# Compile the map tools written in C++ into DIR (default ~/ww2-data/network). Run inside the container.
set -e
cd "$(dirname "$(readlink -f "$0")")"
D=${1:-$HOME/ww2-data/network}; mkdir -p "$D"
F="-O2 -std=c++20 -Wall -Wextra"
g++ $F osm.cpp -lz -o "$D/osm" &
g++ $F net.cpp ../../src/map/world.cpp ../../src/map/things.cpp ../../src/map/bridges.cpp ../../src/map/harbours.cpp ../../src/map/source.cpp ../../src/map/less.cpp -lzstd -o "$D/net" &
g++ $F netview.cpp ../../src/map/world.cpp ../../src/map/things.cpp ../../src/map/bridges.cpp ../../src/map/harbours.cpp ../../src/map/source.cpp ../../src/map/less.cpp -lzstd -o "$D/netview" &
wait %1 && wait %2 && wait %3
