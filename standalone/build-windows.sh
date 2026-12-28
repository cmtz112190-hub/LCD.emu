#!/bin/sh
# Builds LCD.emu.exe, the standalone Windows app, with llvm-mingw (or MinGW g++) and the SDL2 MinGW development files.
# usage: SDL2=/path/to/SDL2-2.x/x86_64-w64-mingw32 sh standalone/build-windows.sh
# The result is one .exe with SDL2 built in (no .dll beside it).
set -e; cd "$(dirname "$0")/.."
CXX=${CXX:-x86_64-w64-mingw32-clang++}
: "${SDL2:?set SDL2 to the x86_64-w64-mingw32 folder of SDL2-devel-2.x-mingw}"
mkdir -p dist
$CXX -O2 -s -std=c++17 -w -Wno-c++11-narrowing -static -mwindows \
  -I"$SDL2/include/SDL2" -Isrc \
  standalone/main.cpp src/sm511.cpp src/romset.cpp src/lcdscreen.cpp \
  -L"$SDL2/lib" -lmingw32 -lSDL2main -lSDL2 \
  -lsetupapi -lwinmm -limm32 -lversion -lole32 -loleaut32 -lgdi32 -luser32 -lshell32 -lcomdlg32 -luuid -ladvapi32 \
  -o dist/LCD.emu.exe
echo "built dist/LCD.emu.exe"
