#!/bin/bash
# The roads, rivers and railways of map44: see docs/map.md. In the container.
W=/home/bryan/ww2-data/network; H=/home/bryan/ww2-data/hist44; O=/home/bryan/ww2-data/map44
cd "$(dirname "$(readlink -f "$0")")/../.."
g++ -O2 -std=c++20 -Wall -Wextra -Isrc tools/map/net.cpp src/map/{world,things,parts,plots,bridges,harbours,streets,city,source,less,globe}.cpp -lzstd -o $W/net44 && nice -n 10 $W/net44 $W/eu $O/europe.map $O/europe.vec $H/motorways.txt $O/europe.net 4 $H/towns39.tsv data/map/bridges_1939.tsv $H/drained.bin 2>&1
