// One LCD panel: background photo + MAME SVG segments, pre-rasterized for a
// fixed on-screen box so drawing a frame is just alpha blits.
#pragma once
#include <cstdint>
#include <vector>
#include <string>

struct Image { int w = 0, h = 0; std::vector<uint32_t> px; }; // RGBA8888 (R in the low byte)

bool loadImage(const std::vector<uint8_t>& file, Image& out);

struct Segment {
    int key;            // SM511::segKey of the "a.b.c" title
    int x, y, w, h;     // screen-space bbox
    uint32_t color;     // fill color (RGB)
    std::vector<uint8_t> alpha;
};

struct Align { float ox = 0, oy = 0, sx = 1, sy = 1; };

class LcdScreen {
public:
    // Builds the panel to fit inside box (bx,by,bw,bh). `bg` may be empty.
    // svgAlign / bgAlign are the per-game offset (px) + scale tweaks from LCD.emu.
    bool build(std::vector<uint8_t> svgText, const Image* bg, uint32_t fallbackColor,
               int bx, int by, int bw, int bh, Align svgAlign, Align bgAlign);

    // Paints the background into `base` (a full-screen RGBA buffer, stride in pixels).
    void drawBackground(uint32_t* base, int stride, int fbW, int fbH) const;
    // Blends segments: lit ones solid, unlit as faint "ghosts" like real glass.
    void drawSegments(uint32_t* fb, int stride, int fbW, int fbH, const uint8_t* segState, float ghost) const;

    int segmentCount() const { return (int)segs.size(); }
    int boxX = 0, boxY = 0, boxW = 0, boxH = 0; // fitted art box (screen px)
    int offX = 0, offY = 0; float scX = 1, scY = 1;   // scX scY: the owner's stretch, from the middle of the screen                     // the owner's nudge: segments moved this far (px), to line them up with the photo

private:
    std::vector<Segment> segs;
    Image bgScaled;
    int bgX = 0, bgY = 0;
    uint32_t fill = 0;
    int clipX = 0, clipY = 0, clipW = 0, clipH = 0;
};
