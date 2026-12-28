// Corrections to the two generated tables (checked game by game against MAME's hh_sm510.cpp, December 2026), and the Tiger R-Zone. Kept apart, so making the tables again does not lose them.
#pragma once
#include "gamedb_types.h"
#include <cstring>

// R-Zone: a row is four of its 14 buttons (see SM511::rzButtons). Start also presses Power On, Y / X / B / A = A-D by their places, LB = Select, RB = Pause, LT = Sound.
static const PadBind PAD_rzone[] = {{12,0,2},{15,0,4},{14,0,8},{13,1,1},{0,1,2},{1,1,4},{2,1,8},{3,2,1},{4,2,4},{5,3,1},{6,2,2},{9,0,1},{9,3,2}};
static const Action ACT_rzone[] = {{"Power On",0,1},{"Up",0,2},{"Right",0,4},{"Left",0,8},{"Down",1,1},{"A",1,2},{"B",1,4},{"C",1,8},{"D",2,1},{"Sound",2,2},{"Select",2,4},{"Power Off",2,8},{"Pause",3,1},{"Start",3,2}};
#define RZONE(gid, name, year, prog, svg) {gid,name,"R-Zone: " name,year,"sm510",-1,-1,3,0,prog,4096,"",svg,"",0,0,1,1,0,0,1,1,0,0,1,1,"#080101",PAD_rzone,13,{{0,8},{0,4},{0,2},{1,1}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_rzone,14,0}
static const GameDef GAMEDB_RZONE[] = {
    RZONE("rzindy500", "Indy 500", 1996, "64264499d45a566fa9a0801c20e7fa27eac18da6", "014b9123d81fba1488b4a22a6b6fd0c09e22c1ea"),
    RZONE("rztoshden", "Battle Arena Toshinden", 1996, "f94e4a17ffe90adcc6046070034be9b777f72288", "4f040d3c7dc06d66b4f06942e610a64c11e5cd4d"),   // wired the same (not tried: we do not have it)
};
static bool isRzone(const GameDef &g) { return !strncmp(g.gid, "rz", 2); }

template <size_t N> static bool oneOf(const char *gid, const char *const (&l)[N]) { for (auto s : l) if (!strcmp(gid, s)) return true; return false; }

static GameDef corrected(GameDef g) {
    // Plain SM510 toys (not the Tigers) make their beep from the chip's own 4096 Hz: R only opens and shuts it. Wired straight, all that is left is a click.
    static const char *const BEEP[] = {"gnw_dkjr","gnw_tbridge","gnw_stennis","gnw_fireatk","gnw_mariocm","gnw_manhole","gnw_tfish","gnw_opanic","gnw_dkong","gnw_dkong2","gnw_mickdon","gnw_ghouse","gnw_squish","gnw_mario","gnw_rshower","gnw_lboat","gnw_ssparky","gnw_cgrab","trsrescue","ktopgun","kdribble","trthuball"};
    if (oneOf(g.gid, BEEP)) g.rMaskOption = 2;
    // These read their left / right buttons as on = 1 (the others as on = 0): with nothing held the game saw both.
    static const char *const HIGH[] = {"gnw_fire","gnw_pchute","gnw_octopus","gnw_popeye","taynyoke","kosmicmt"};
    if (oneOf(g.gid, HIGH)) { g.stick[0] = {-3, 1}; g.stick[1] = {-3, 2}; }
    // Other editions of a game, listed under the wrong chip and with buttons in odd places: they are the same machine as the first edition.
    static const struct { const char *gid, *as, *mel; } SAME[] = {{"gnw_dkcirc", "gnw_mmousep", nullptr}, {"gnw_mariocmta", "gnw_mariocmt", "9d7c23f94b7f894ba1b7881f68824949702a37f2"}, {"gnw_judgeo", "gnw_judge", nullptr}, {"gnw_helmeto", "gnw_helmet", nullptr}};
    for (auto &e : SAME) if (!strcmp(g.gid, e.gid)) for (auto &m : GAMEDB) if (!strcmp(m.gid, e.as)) {
        g.mcu = m.mcu; g.rMaskOption = m.rMaskOption; g.inpFixed = m.inpFixed; g.melSha1 = e.mel ? e.mel : m.melSha1; g.pad = m.pad; g.padCount = m.padCount; g.actions = m.actions; g.actionCount = m.actionCount; for (int i = 0; i < 4; i++) g.stick[i] = m.stick[i]; }
    return g;
}
