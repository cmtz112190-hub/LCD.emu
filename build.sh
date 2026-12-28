#!/bin/sh
# Builds LCD.emu for Console, on the HP (~/cmtz-cores/lcd-emu). Then copy libcmtzlcd_libretro.so to ~/console-app/cores.
set -e; cd "$(dirname "$0")"
g++ -O3 -march=native -std=c++17 -fPIC -shared -fvisibility=hidden -w -Wl,--no-undefined -o libcmtzlcd_libretro.so src/sm511.cpp src/romset.cpp src/lcdscreen.cpp src/libretro.cpp -lm && echo core built
