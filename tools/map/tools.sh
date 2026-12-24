#!/bin/bash
# Compile the map tools written in C++ into DIR (default ~/ww2-data/network). Run inside the container.
set -e
cd "$(dirname "$(readlink -f "$0")")"
D=${1:-$HOME/ww2-data/network}; mkdir -p "$D"
F="-O2 -std=c++20 -Wall -Wextra -I../../src"
g++ $F osm.cpp -lz -o "$D/osm" &
g++ $F net.cpp ../../src/map/world.cpp ../../src/map/things.cpp ../../src/map/parts.cpp ../../src/map/plots.cpp ../../src/map/bridges.cpp ../../src/map/harbours.cpp ../../src/map/streets.cpp ../../src/map/city.cpp ../../src/map/source.cpp ../../src/map/less.cpp ../../src/map/globe.cpp -lzstd -o "$D/net" &
g++ $F netview.cpp ../../src/map/world.cpp ../../src/map/things.cpp ../../src/map/parts.cpp ../../src/map/plots.cpp ../../src/map/bridges.cpp ../../src/map/harbours.cpp ../../src/map/streets.cpp ../../src/map/city.cpp ../../src/map/source.cpp ../../src/map/less.cpp ../../src/map/globe.cpp -lzstd -o "$D/netview" &
g++ $F lines.cpp ../../src/map/world.cpp ../../src/map/things.cpp ../../src/map/parts.cpp ../../src/map/plots.cpp ../../src/map/bridges.cpp ../../src/map/harbours.cpp ../../src/map/streets.cpp ../../src/map/city.cpp ../../src/map/source.cpp ../../src/map/less.cpp ../../src/map/globe.cpp -lzstd -o "$D/lines" &
g++ $F tunnels.cpp ../../src/map/world.cpp ../../src/map/things.cpp ../../src/map/parts.cpp ../../src/map/plots.cpp ../../src/map/bridges.cpp ../../src/map/harbours.cpp ../../src/map/streets.cpp ../../src/map/city.cpp ../../src/map/source.cpp ../../src/map/less.cpp ../../src/map/globe.cpp -lzstd -o "$D/tunnels" &
wait %1 && wait %2 && wait %3 && wait %4 && wait %5
