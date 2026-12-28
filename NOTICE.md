# Third-party notices

LCD.emu's own code is under the PolyForm Noncommercial License 1.0.0 (see `LICENSE`). It includes or builds on the following work, and each keeps its own license.

- **MAME**: the SM530 and HMCS40 chip code (`src/chips.h`, `src/hmcs40_ops.h`) follows MAME's `sm530`, `hmcs40` and `hh_hmcs40` cores. Some chip, button and layout data was checked against MAME's `hh_sm510` driver. These MAME files are BSD-3-Clause, by hap. <https://github.com/mamedev/mame>
- **nanosvg / nanosvgrast**: SVG parser and rasterizer, © 2013-14 Mikko Mononen, zlib license. See `src/third_party/nanosvg-LICENSE.txt`.
- **stb_image**: image loader by Sean Barrett, public domain / MIT. See the license at the end of `src/third_party/stb_image.h`.
- **font8x8_basic**: 8×8 bitmap font by Daniel Hepper, based on Marcel Sondaar's font, public domain.
- **SDL2, SDL2_image, SDL2_ttf** (Windows apps only): © Sam Lantinga and contributors, zlib license. Linked into `LCD.emu.exe` and `Console.exe`, not included in this repository. SDL2_image and SDL2_ttf bring their own image and font libraries (libpng, libjpeg, zlib, FreeType, HarfBuzz), each under its own free license. <https://libsdl.org>
- **Game & Watch photo** (`console/assets/consoles/lcd.png`, the LCD.emu card in Console): "Game-and-watch-ball.png" by masatsu, CC BY-SA 2.0 <https://creativecommons.org/licenses/by-sa/2.0/>, via Wikimedia Commons.
- **libretro.h**: libretro API header, © 2010-2020 The RetroArch team, MIT license. See the top of `src/libretro.h`.

No game programs, melody data or artwork are included in this repository.

## MAME license (BSD-3-Clause), for the parts after MAME

Copyright (c) hap and the MAME team

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.
3. Neither the name of the copyright holder nor the names of its contributors
   may be used to endorse or promote products derived from this software
   without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
