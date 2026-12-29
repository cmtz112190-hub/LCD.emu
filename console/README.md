# Console for LCD.emu (Windows)

The launcher from CMTZ's HP Retro PC ("Console"), cut down to two shelves: **LCD.emu** (LCD handhelds such as Game & Watch and Tiger) and **LCD.sim** (homemade LCD games). It looks and works the same as it does there: a home screen, a shelf of game covers, and the Quick Menu and RT Menu while you play. LCD.emu is built into `Console.exe`, so there is no RetroArch and no separate core to install.

## ⚠️ No games or covers included

Console comes empty. **Use only legal copies of games you own.**

## Setting up

1. Put your LCD.emu game zips in `%USERPROFILE%\Console\lcd` (for example `C:\Users\you\Console\lcd\gnw_ball.zip`) and LCD.sim games in `%USERPROFILE%\Console\lcdsim`. To keep them somewhere else, set the environment variable `CONSOLE_GAMES` to a folder that has `lcd` and `lcdsim` folders in it.
2. Optional pictures, in the `assets` folder next to `Console.exe`:
   - `boxart-lcd\` a cover per game, named like the game's zip (`gnw_ball.jpg`). Without one, the shelf shows the game's name.
   - `handheld-lcd\` a photo of the whole handheld (`gnw_ball.jpg`), for the Handheld view. Without one, the cover is used.
   - `howto-lcd\` a How to Play page per game (`tbatman.txt`).
   - `wip-lcd\` the pages of games that can't be played yet (`trunnjmp.png`, `trunnjmp-screen.png`, `trunnjmp.txt`).
   - `consoles\lcdsim.png` the LCD.sim card's picture.

   LCD.sim games need none of these: each zip carries its own cover, handheld photo and How to Play.
3. Start `Console.exe`. It opens full screen; use `--window` to open it in a window.

Saves, save states and settings are kept in `%APPDATA%\Console for LCD.emu`.

## What it has

- **Home**: the LCD.emu and LCD.sim cards, with the number of games. The **×** in the corner turns red on the first tap and closes Console on the second.
- **Shelf**: covers in a grid. **Company (LT)** on LCD.emu filters by maker (Nintendo, Tiger, Konami, Coleco, Tronica, Nelsonic, Elektronika, WIP) or shows your favorites; with **Nintendo** chosen, press LT again to narrow it down by Game & Watch type (Silver, Gold, Wide Screen, Multi Screen…) and by year. **Search (X)** jumps to a game by its first two letters. **Settings (Y)** sets the size, sound and the buttons of the chosen game. Hold a game, or press Select / View / Delete, to favorite, hide, delete it or see its properties.
- **Starting a game**: if there is a photo of its handheld, Console asks **Handheld** (the real handheld round the game, its buttons lighting up as you press them; two-screen games show both screens in place) or **Full screen**. Some Konami games also offer **Full screen + buttons**. Your choice comes up first the next time.
- **WIP games** (not playable yet) open their own page with a picture and what is known about them, instead of the game.
- **In a game**:
  - **LT** (or the Xbox button, View + Menu, a stick pressed in, or Esc): the **Quick Menu**: Resume, Quick Save, Quick Load (with a 3-2-1 before it plays; B skips it), Reset, Exit.
  - **RT** (or Tab on the keyboard): the **RT Menu**: How to Play, **Button Setup** (this game's buttons one at a time, its light on the handheld blinking; A saves, holding B cancels), and Sound.
  - LT and RT are always these menus, never game buttons. Many games come with buttons already set the way the HP Retro has them.
- **Controls**: an Xbox-style gamepad, or the keyboard. Z = B, X = A, A = Y, S = X, Q = L, W = R, Enter = Start, Backspace / right Shift = Select, arrows = D-pad, Esc = Quick Menu, Tab = RT Menu. Button Setup needs a gamepad.
- Each game keeps its memory (scores, the clock) between sessions, as the real handhelds do. LCD games always use the smooth picture.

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
- `assets/`: the window icon, the LCD.emu card's photo, and the owner's lists for the LCD games: names, companies, years, Game & Watch types (`series-lcd.txt`), what each button does (`jobs-lcd.txt`), where the screen and the buttons are in each handheld photo (`handheld-lcd.txt`, `handheld-buttons.txt`, `handheld-cutouts.txt`) and the WIP games (`wip-lcd.txt`).
- Text uses Windows' own Segoe UI font, which isn't included here.
