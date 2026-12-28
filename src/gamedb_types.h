#pragma once

// padMap entry: standard-gamepad button index -> K-matrix (row, mask).
struct PadBind { int button, row, mask; };

// Stick direction: {row, mask} for a K-matrix input, or {-1, pin} / {-3, pin}
// (inverted) for the B (pin 1) / BA (pin 2) pins.
struct StickDir { int a, b; };

struct Action { const char* name; int row, mask; };

struct GameDef {
    const char* gid;
    const char* shortName;
    const char* fullName;
    int year;
    const char* mcu;
    int rMaskOption, inpFixed, lcdDecay;
    int multi; // 0 = single screen, 1 = vertical dual screen, 2 = horizontal dual screen
    const char* progSha1; int progSize;
    const char* melSha1;
    const char* svgSha1;  // single screen, or top/left screen
    const char* svg2Sha1; // bottom/right screen
    float svgOx, svgOy, svgSx, svgSy;
    float svg2Ox, svg2Oy, svg2Sx, svg2Sy;
    float bgOx, bgOy, bgSx, bgSy;
    const char* bgColor;
    const PadBind* pad; int padCount;
    StickDir stick[4];  // left, right, up, down
    int hasStick2;
    StickDir stick2[4];
    const Action* actions; int actionCount;
    int wip;
};
