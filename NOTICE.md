# Third-party notices

LCD.emu includes or builds on the following work. Each keeps its own license.

- **MAME**: the HMCS40 instruction handling (`src/hmcs40_ops.h`) and some chip, button and layout data follow MAME's `hmcs40` and `hh_sm510` drivers. MAME's `hmcs40` code is BSD-3-Clause, by hap. <https://github.com/mamedev/mame>
- **nanosvg / nanosvgrast**: SVG parser and rasterizer by Mikko Mononen, zlib license. See `src/third_party/nanosvg-LICENSE.txt`.
- **stb_image**: image loader by Sean Barrett, public domain / MIT. See the license at the end of `src/third_party/stb_image.h`.
- **font8x8_basic**: 8×8 bitmap font by Daniel Hepper (based on public-domain fonts), public domain.
- **libretro.h**: libretro API header, © The RetroArch team, MIT license. See the top of `src/libretro.h`.

No game programs, melody data or artwork are included in this repository.
