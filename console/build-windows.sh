#!/bin/sh
# Builds Console for LCD.emu on Windows: dist/console/Console.exe, with LCD.emu and SDL2 built in.
# Needs llvm-mingw and the MinGW development files of SDL2, SDL2_image and SDL2_ttf (github.com/libsdl-org, *-devel-*-mingw.zip),
# unpacked side by side in one folder:  SDL=/path/to/that/folder sh console/build-windows.sh   (CONSOLE_DEBUG=1: keeps a console window for messages)
set -e; cd "$(dirname "$0")/.."
CXX=${CXX:-x86_64-w64-mingw32-clang++}; A=x86_64-w64-mingw32
: "${SDL:?set SDL to the folder holding SDL2-2.x, SDL2_image-2.x and SDL2_ttf-2.x}"
S2=$(ls -d "$SDL"/SDL2-2.* | head -1)/$A; SI=$(ls -d "$SDL"/SDL2_image-2.* | head -1)/$A; ST=$(ls -d "$SDL"/SDL2_ttf-2.* | head -1)/$A
if [ -n "$CONSOLE_DEBUG" ]; then SUB=-mconsole; STRIP=; else SUB=-mwindows; STRIP=-s; fi
mkdir -p dist/console
$CXX -O2 $STRIP -std=c++17 -w -Wno-c++11-narrowing -static $SUB \
  -include console/win/compat.h -Iconsole/win/include -Isrc \
  -I"$S2/include" -I"$S2/include/SDL2" -I"$SI/include" -I"$ST/include" \
  console/main.cpp console/win/core_link.cpp src/libretro.cpp src/sm511.cpp src/romset.cpp src/lcdscreen.cpp \
  -L"$S2/lib" -L"$SI/lib" -L"$ST/lib" -lmingw32 -lSDL2main -lSDL2_image -lSDL2_ttf -lSDL2 -lopengl32 \
  -lsetupapi -lwinmm -limm32 -lversion -lole32 -loleaut32 -lgdi32 -luser32 -lshell32 -lcomdlg32 -luuid -ladvapi32 -lrpcrt4 -lusp10 \
  -o dist/console/Console.exe
cp -r console/assets dist/console/ 2>/dev/null || true
echo "built dist/console/Console.exe"
