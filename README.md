# LCD.emu

An emulator for handheld LCD games from the 1980s (Game & Watch-style, Tiger, Konami, Tronica and similar), built as a **libretro core**. It runs in RetroArch or any other libretro frontend, and it's the LCD core used by the Console launcher on Linux.

It emulates the Sharp SM510/SM511 and Hitachi HMCS40 microcontrollers these games ran on, and it draws the LCD segments from each game's SVG artwork.

## ⚠️ No games or artwork included

This repository contains **only the emulator's source code**. It does not include any game programs (ROMs), melody data, screen artwork or box art, and it never will.

**Only use legal copies of games you own.** Game programs and artwork are copyrighted by their makers. Please don't open issues or pull requests asking for, linking to, or containing ROMs or artwork.

## Building

On Linux, with `g++`:

```sh
sh build.sh
```

This makes `libcmtzlcd_libretro.so`. Copy it to your frontend's cores folder (for RetroArch, usually `~/.config/retroarch/cores`).

## Console for LCD.emu (Windows)

`console/` is the launcher from the HP Retro PC, cut down to the LCD.emu shelf: a home screen, a shelf of covers with company filter, search and favorites, and a full pause menu with save states, buttons, picture and sound. See [console/README.md](console/README.md).

## Windows app (no RetroArch needed)

`standalone/` holds a small Windows app, `LCD.emu.exe`, with the core built in. Drag a game `.zip` onto its window, or press **O** to open one. It works with a keyboard or a gamepad, shows each game's keys (press **H**), and keeps each game's memory between sessions in `%APPDATA%\LCD.emu\saves`.

To build it, install [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) and download the [SDL2 MinGW development files](https://github.com/libsdl-org/SDL/releases) (`SDL2-devel-2.x-mingw.zip`), then run, in Git Bash:

```sh
SDL2=/path/to/SDL2-2.x/x86_64-w64-mingw32 sh standalone/build-windows.sh
```

This makes `dist/LCD.emu.exe`, one file with SDL2 built in.

| Key | Gamepad | Core button |
|---|---|---|
| Arrows | D-pad / left stick | Up, Down, Left, Right |
| Enter or Space | Start | Start |
| Backspace | Back | Select |
| Z / X / A / S | A / B / X / Y | B / A / Y / X |
| Q / W | LB / RB | L / R |
| E / R | LT / RT | L2 / R2 |

What each button does depends on the game; press **H** in the app to see it. **F5** resets, **F11** toggles full screen and **Esc** quits.

## Game files

A game is a MAME-style `.zip` containing the program, the melody (if the game has one) and the `.svg` screen art. Each file inside the zip is recognized by its SHA-1, so file names don't matter. A photo of the console's screen can be added as `bg.png` (`bg2.png` for a second screen) inside the zip.

The supported games and their settings are listed in `src/gamedb.h` and `src/gamedb_more.h`.

## What's in here

| Path | What it is |
|---|---|
| `src/sm511.cpp`, `src/sm511.h` | Sharp SM510/SM511 CPU emulation |
| `src/chips.h`, `src/hmcs40_ops.h` | Hitachi HMCS40 CPU emulation |
| `src/lcdscreen.cpp` | Draws the LCD segments from the SVG art |
| `src/romset.cpp` | Reads game zips and matches files by SHA-1 |
| `src/libretro.cpp` | The libretro core entry points |
| `src/gamedb*.h` | List of supported games, buttons and settings |
| `src/third_party/` | nanosvg, stb_image and an 8×8 font (see NOTICE.md) |
| `build.sh` | Builds the core |
| `chk.cpp` | Test tool: loads games and prints their LCD segments |
| `gendb.py` | Developer tool that regenerates `gamedb_more.h` and `hmcs40_ops.h` |
| `verify.py` | Developer tool that checks game zips' SVG art |
| `fixes.json` | Corrections to chip, button and layout data used by `gendb.py` |

## License

LCD.emu is under the [PolyForm Noncommercial License 1.0.0](LICENSE). In plain words:

- ✅ You can use it, change it, build on it and share it for free.
- ✅ Please credit LCD.emu by CMTZ: keep the `Required Notice:` line from `LICENSE` with any copy you share, changed or not.
- ❌ You can't sell it or use it for any commercial purpose.

The license covers the emulator's code only, not any game or artwork. If you'd like to use it commercially, open an issue to ask.

See [NOTICE.md](NOTICE.md) for the third-party code this project builds on and its licenses.
