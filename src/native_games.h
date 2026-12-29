// LCD.emu's "native" games: games written for Console in C++ (no chip program to run). Each is a GameDef with mcu "native", found by
// the zip's native.txt ("game=<gid>") or by the zip's name; its segment shapes are segments.svg and its printed scene bg.png, both in the zip,
// drawn by the core's usual segment drawing (lit parts solid, unlit ones as faint ghosts over the backdrop), as every other LCD game.
#pragma once
#include "chips.h"
#include "gamedb_types.h"
#include "shuriken_game.h"
#include "json_runner.h"
#include <string>

// Shuriken Dojo: row 0 = Left 1, Right 2, Jump 4, Attack 8; row 1 = On/Start 1, Game B 2, Sound 4.
// Buttons (libretro): B and A = Jump, Y = Attack, X = Game B (Sound while playing), L = Sound, Start = On/Start; d-pad left / right move, up jumps.
static const PadBind PAD_cshuriken[] = {{0,0,4},{1,0,4},{2,0,8},{3,1,2},{4,1,4},{9,1,1}};
static const Action ACT_cshuriken[] = {{"Left",0,1},{"Right",0,2},{"Jump",0,4},{"Attack",0,8},{"Game A",1,1},{"Game B",1,2},{"Sound",1,4}};
static const GameDef GAMEDB_NATIVE[] = {
    {"cshuriken","Shuriken Dojo","Shuriken Dojo",2026,"native",0,0,0,0,"",0,"","native:segments.svg","",0,0,1,1,0,0,1,1,0,0,1,1,"#d9d4bf",
     PAD_cshuriken,6,{{0,1},{0,2},{0,4},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_cshuriken,7,0},
};

struct NativeShuriken : Chip {
    ShurikenGame g; int rows[2] = {0, 0};
    NativeShuriken() { g.reset(); memcpy(seg, g.seg, sizeof seg); }
    void reset() override { const int hi = g.s.hi, snd = g.s.sound; g.reset(); g.s.hi = hi; g.s.sound = snd; }   // (the high score stays, as in a real one's memory)
    void setInputRow(int r, int m) override { if (r >= 0 && r < 2) rows[r] = m; }
    void run(std::vector<float> &out) override { g.step((rows[0] & 15) | (rows[1] & 7) << 4); g.audio(out); memcpy(seg, g.seg, sizeof seg); }
    int stateSize() const override { return (int)sizeof g.s; }
    void saveState(uint8_t *o) const override { memcpy(o, &g.s, sizeof g.s); }
    bool loadState(const uint8_t *i, int n) override {
        if (n != (int)sizeof g.s) return false; ShurikenGame::State t; memcpy(&t, i, sizeof t); if (t.magic != ShurikenGame::MAGIC) return false;
        g.s = t; if (g.s.mode == ShurikenGame::PLAY) g.s.mode = ShurikenGame::PAUSE;   // a game left half way comes back paused: Start goes on
        if (g.s.mode == ShurikenGame::OVER) { g.s.mode = ShurikenGame::TITLE; g.s.spot = 1; g.s.overT = 0; }   // a finished one: the title, with the high score
        g.s.qn = 0; g.s.prevIn = 0x7f; return true; }   // (prevIn: a button still held from the menu does nothing until let go)
};
// LCD.sim's games (homemade, ids "h..."): no C++ of their own. The zip's native.txt says "runner=json", and game.json is the whole game
// (json_runner.h plays it). Its GameDef (names, buttons, colour) is made from game.json when the zip is loaded.
struct NativeJson : Chip {
    lcdj::Game g; int rows[8] = {0};
    explicit NativeJson(const lcdj::Game &p) : g(p) { g.reset(); memcpy(seg, g.seg, sizeof seg); }
    void reset() override { g.reset(); }   // (the kept values, such as the high score, stay)
    void setInputRow(int r, int m) override { if (r >= 0 && r < 8) rows[r] = m; }
    void run(std::vector<float> &out) override { int in = 0; for (int k = 0; k < (int)g.buttons.size(); k++) if (rows[k / 4] >> (k % 4) & 1) in |= 1 << k; g.step(in); g.audio(out); memcpy(seg, g.seg, sizeof seg); }
    int stateSize() const override { return g.stateSize(); }
    void saveState(uint8_t *o) const override { g.saveState(o); }
    bool loadState(const uint8_t *i, int n) override { return g.loadState(i, n); }
    bool dark() const override { return g.dark(); }
};
struct JsonDef { lcdj::Game game; GameDef def{}; std::string gid, name, color; std::vector<PadBind> pad; std::vector<Action> act; std::vector<std::string> actNames; };
static JsonDef jsonDef; static bool jsonOn;
// game.json -> the GameDef the core needs: button k is bit k%4 of row k/4; "LEFT/RIGHT/UP/DOWN" go on the d-pad, the rest on the pad's buttons
static const GameDef *jsonGameDef(const std::vector<uint8_t> &text, std::string &err) {
    jsonDef = JsonDef(); jsonOn = false; JsonDef &d = jsonDef;
    if (!d.game.load(std::string(text.begin(), text.end()))) { err = d.game.err; return nullptr; }
    static const char *PADN[] = {"B", "A", "Y", "X", "L", "R", "L2", "R2", "SELECT", "START", "L3", "R3"}; static const char *DIRN[] = {"LEFT", "RIGHT", "UP", "DOWN"};
    GameDef &g = d.def; d.gid = d.game.id; d.name = d.game.title.empty() ? d.game.id : d.game.title; d.color = d.game.bgColor;
    for (int k = 0; k < (int)d.game.buttons.size(); k++) {
        const auto &b = d.game.buttons[k]; const int row = k / 4, mask = 1 << (k % 4);
        for (auto &c : b.core) { bool done = false;
            for (int i = 0; i < 4 && !done; i++) if (c == DIRN[i]) { if (g.stick[i].b && g.stick[i].a != row) { err = "button " + b.name + ": the d-pad's " + c + " is already on another row"; return nullptr; } g.stick[i].a = row; g.stick[i].b |= mask; done = true; }
            for (int i = 0; i < 12 && !done; i++) if (c == PADN[i]) { if (i == 8) { err = "SELECT is Console's own (the menu)"; return nullptr; } d.pad.push_back({i, row, mask}); done = true; }
            if (!done) { err = "button " + b.name + ": no such core button " + c; return nullptr; } }
        d.actNames.push_back(b.name);
    }
    for (int k = 0; k < (int)d.game.buttons.size(); k++) d.act.push_back({d.actNames[k].c_str(), k / 4, 1 << (k % 4)});
    g.gid = d.gid.c_str(); g.shortName = g.fullName = d.name.c_str(); g.year = 2026; g.mcu = "native"; g.progSha1 = ""; g.melSha1 = ""; g.svgSha1 = "native:segments.svg"; g.svg2Sha1 = "";
    g.svgSx = g.svgSy = g.svg2Sx = g.svg2Sy = g.bgSx = g.bgSy = 1; g.bgColor = d.color.c_str();
    g.pad = d.pad.data(); g.padCount = (int)d.pad.size(); g.actions = d.act.data(); g.actionCount = (int)d.act.size();
    jsonOn = true; return &g;
}
static Chip *makeNative(const char *gid) {
    if (jsonOn && jsonDef.gid == gid) return new NativeJson(jsonDef.game);
    if (!strcmp(gid, "cshuriken")) return new NativeShuriken(); return nullptr; }
