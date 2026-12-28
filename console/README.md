# Console for LCD.emu (Windows)

The launcher from CMTZ's HP Retro PC ("Console"), cut down to one shelf: LCD.emu. It looks and works the same as it does there: a home screen, a shelf of game covers, and a full pause menu while you play. LCD.emu is built into `Console.exe`, so there is no RetroArch and no separate core to install.

## ⚠️ No games or covers included

Console comes empty. **Use only legal copies of games you own.**

## Setting up

1. Put your LCD.emu game zips in `%USERPROFILE%\Console\lcd` (for example `C:\Users\you\Console\lcd\gnw_ball.zip`). To keep them somewhere else, set the environment variable `CONSOLE_GAMES` to a folder that has an `lcd` folder in it.
2. Optional covers: a picture per game in `assets\boxart-lcd\`, named like the game's zip (`gnw_ball.jpg`). Without one, the shelf shows the console's photo.
3. Start `Console.exe`. It opens full screen; use `--window` to open it in a window.

Saves, save states and settings are kept in `%APPDATA%\Console for LCD.emu`.

## What it has

- **Home**: the LCD.emu card, with the number of games.
- **Shelf**: covers in a grid. **Company (LT)** filters by maker (Nintendo, Tiger, Konami, Coleco, Tronica, Nelsonic, Elektronika) or shows your favorites. **Search (X)** jumps to a game by its first two letters. **Settings (Y)** sets the picture, sound and buttons. Hold a game, or press Select / View / Delete, to favorite, hide, delete it or see its properties.
- **In a game** (Xbox button, View + Menu, a stick pressed in, or Esc): Resume, Reset, Quit; save states in slots; buttons; properties; picture looks and sizes; sound.
- **Controls**: an Xbox-style gamepad, or the keyboard. Z = B, X = A, A = Y, S = X, Q = L, W = R, Enter = Start, Backspace / right Shift = Select, arrows = D-pad.
- Each game keeps its memory (scores, the clock) between sessions, as the real handhelds do.

## Building

Needs [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) and the MinGW development files (`*-devel-*-mingw.zip`) of [SDL2](https://github.com/libsdl-org/SDL/releases), [SDL2_image](https://github.com/libsdl-org/SDL_image/releases) and [SDL2_ttf](https://github.com/libsdl-org/SDL_ttf/releases), unpacked side by side in one folder. In Git Bash, from the repository's top folder:

```sh
SDL=/path/to/that/folder sh console/build-windows.sh
```

This makes `dist/console/Console.exe` and copies `assets` beside it. `CONSOLE_DEBUG=1` builds one that shows its messages in a console window.

## How it's put together

- `main.cpp`: the launcher.
- `win/compat.h`, `win/include/`: the few Linux calls the launcher uses, done the Windows way or left out.
- `win/core_link.cpp`: LCD.emu is linked into the program, so "loading the core" hands out its own functions.
- `assets/`: the window icon, the LCD.emu card's photo, and the lists of game names and companies.
- Text uses Windows' own Segoe UI font, which isn't included here.
