// Console for LCD.emu: the owner's Console app, trimmed to its LCD.emu and LCD.sim shelves, as a native SDL2 program (Linux and Windows).
// Home -> shelf (box art) -> game, with LT's Quick Menu and the RT Menu over it. The game is played by LCD.emu, a libretro core:
// on Linux cores/<core> is loaded while a game runs, on Windows it is linked in (win/core_link.cpp).
// Test hook: --test "<frames|button|shot:file ...>" (see runTest).
#include <SDL2/SDL.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef near
#undef far
#endif
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_opengl.h>
#include <SDL2/SDL_ttf.h>
#include <dlfcn.h>
#include <unistd.h>
#include <sys/stat.h>
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "libretro.h"
#include "romset.h"   // LCD.emu's own zip reader: opens the LCD.sim zips
namespace fs = std::filesystem;
using std::string; using std::vector;

// ------------------------------------------------------------------ the consoles
// pad: which Xbox buttons press each of the core's buttons (retro name = a b x y lb rb lt rt start back). The keyboard is the same
// everywhere: Z = B, X = A, A = Y, S = X, Q = L, W = R, Enter = Start, Backspace / right Shift = Select.
struct System { const char *id, *name, *tag; Uint32 color; const char *year, *folder, *core, *exts; int artW, artH; const char *pad; bool handheld = false; };
#define SS " START=start SELECT=back"
static const System SYSTEMS[] = {   // Console for LCD.emu: only the LCD.emu and LCD.sim shelves
    {"lcd", "LCD.emu", "LCD.EMU", 0x7FB069, "1980", "lcd", "libcmtzlcd_libretro.so", ".zip", 480, 310, "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr" SS, true},   // the owner's own emulator (Desktop/Console/lcd-emu; ~/cmtz-cores/lcd-emu on the HP): LCD games such as Game & Watch; Start = Game A
    {"lcdsim", "LCD.sim", "LCD.SIM", 0x26A69A, "2026", "lcdsim", "libcmtzlcd_libretro.so", ".zip", 480, 310, "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr" SS, true},   // homemade LCD games (ids "h..."): one zip each, the whole game, played by LCD.emu's own core from its game.json, with every LCD.emu feature (isLcd)
};

static string curGame;   // "lcd/tbatman": the game being played or chosen on the shelf; its buttons are its own (pad:lcd/tbatman)
static string padFor(const System &s);   // which Xbox buttons press what: the owner's choice (Buttons page) or s.pad
static string padKey(const System &s);
static string APP, GAMES, DATA;
static bool ends(const string &s, const string &e) { return s.size() >= e.size() && !strcasecmp(s.c_str() + s.size() - e.size(), e.c_str()); }
static bool accepts(const System &s, const string &f) { std::istringstream e(s.exts); string x; while (e >> x) if (ends(f, x)) return true; return false; }

// ------------------------------------------------------------------ settings (a small key=value file)
static std::map<string, string> prefs;
static void loadPrefs() {
    std::ifstream f(DATA + "/settings.txt"); string l;
    while (std::getline(f, l)) { auto p = l.find('='); if (p != string::npos) prefs[l.substr(0, p)] = l.substr(p + 1); }
    // the owner's buttons for single LCD games, as on the HP Retro (each runs once; a change made later is kept)
    while (std::getline(f, l)) { auto p = l.find('='); if (p != string::npos) prefs[l.substr(0, p)] = l.substr(p + 1); }
    if (!prefs.count("padBatman")) { prefs["padBatman"] = "1"; if (!prefs.count("pad:lcd/tbatman")) prefs["pad:lcd/tbatman"] = "B=x A=b Y=a X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Batman (Tiger): Attack on X, Pick on A (the owner wish)
    if (!prefs.count("padBatman2")) { prefs["padBatman2"] = "1"; auto &b = prefs["pad:lcd/tbatman"]; if (b.empty() || b == "B=x A=b Y=a X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back") b = "B=x A=rt Y=a,b,y X=lt L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Batman: Pick on A, B and Y; Max Score on LT
    if (!prefs.count("padBatman3")) { prefs["padBatman3"] = "1"; auto &b = prefs["pad:lcd/tbatman"]; if (b == "B=x A=rsl Y=a,b,y X=lt L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back") b = "B=x A=rt Y=a,b,y X=lt L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }
    if (!prefs.count("padBatmana")) { prefs["padBatmana"] = "1"; if (!prefs.count("pad:lcd/tbatmana")) prefs["pad:lcd/tbatmana"] = "B=a,x A=b Y=x X=y L=lb R=rb L2=lt R2=back L3=rsl R3=rsr START=start SELECT=back"; }   // Batman: The Animated Series: Throw/Attack on A and X, Max Score on View (Jump and Fast are on the D-pad)
    if (!prefs.count("padBttf")) { prefs["padBttf"] = "1"; if (!prefs.count("pad:lcd/tbttf")) prefs["pad:lcd/tbttf"] = "B=x A=rt Y=a,b X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Back to the Future: Accelerate on X, Rescue on A and B, Pause on Y
    if (!prefs.count("padBatfor")) { prefs["padBatfor"] = "1"; if (!prefs.count("pad:lcd/tbatfor")) prefs["pad:lcd/tbatfor"] = "B=x A=a Y=y X=b L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Batman Forever: Grappling Gun on X, Batarang on Y, Help on A, Thruster on B (Pause stays on LB)
    if (!prefs.count("padGaunt")) { prefs["padGaunt"] = "1"; if (!prefs.count("pad:lcd/tgaunt")) prefs["pad:lcd/tgaunt"] = "B=a A=y Y=x X=b L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Gauntlet: Pick on X, Attack on A, Bomb on Y, Key on B (Select stays on LB)
    if (!prefs.count("padHalone2")) { prefs["padHalone2"] = "1"; if (!prefs.count("pad:lcd/thalone2")) prefs["pad:lcd/thalone2"] = "B=y A=b Y=x X=back L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Home Alone 2 (Tiger): Climb/Pick on Y, Trap (left end) on X, Flash (right end) on B, Pause on View (the owner wish)
    if (!prefs.count("padDdragon")) { prefs["padDdragon"] = "1"; if (!prefs.count("pad:lcd/tddragon")) prefs["pad:lcd/tddragon"] = "B=a A=rt Y=x X=back L=lb R=b L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Double Dragon (Tiger): Punch on X, Kick on A (left end) and B (right end), Status on View, Y nothing (the owner wish)
    if (!prefs.count("padDdragon3")) { prefs["padDdragon3"] = "1"; if (!prefs.count("pad:lcd/tddragon3")) prefs["pad:lcd/tddragon3"] = "B=a A=x Y=b X=back L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Double Dragon 3 (Tiger): Throw on A, Kick on B, Punch on X, Select on View, Y nothing (the owner wish)
    if (!prefs.count("padGarg")) { prefs["padGarg"] = "1"; if (!prefs.count("pad:lcd/tgargnf")) prefs["pad:lcd/tgargnf"] = "B=x A=rt Y=a X=back L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Gargoyles Night Flight: Punch/Claw on X, Call on A, Max Score on View (the owner wish)
    if (!prefs.count("padDennis")) { prefs["padDennis"] = "1"; if (!prefs.count("pad:lcd/tdennis")) prefs["pad:lcd/tdennis"] = "B=a A=b Y=x X=y L=back R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Dennis the Menace: Slingshot Left on X, Slingshot Right on Y, Pick Left on A, Pick Right on B, Pause on View (the owner wish)
    if (!prefs.count("padBtoads")) { prefs["padBtoads"] = "1"; if (!prefs.count("pad:lcd/tbtoads")) prefs["pad:lcd/tbtoads"] = "B=x A=b Y=a X=back L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Battletoads: Attack Left on X, Attack Right on B, Select on A, Score on View (the owner wish)
    if (!prefs.count("padHook")) { prefs["padHook"] = "1"; if (!prefs.count("pad:lcd/thook")) prefs["pad:lcd/thook"] = "B=a A=b Y=x X=back L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Hook: Swing Left on X, Swing Right on B, Attack/Pick on A, Pause on View (the owner wish)
    if (!prefs.count("padSddragon")) { prefs["padSddragon"] = "1"; if (!prefs.count("pad:lcd/tsddragon")) prefs["pad:lcd/tsddragon"] = "B=x A=b Y=y X=a L=back R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Super Double Dragon: Kick Left on X, Kick Right on B, Special Technique on Y, Punch on A, Select on View (the owner wish)
    if (!prefs.count("padXmen")) { prefs["padXmen"] = "1"; if (!prefs.count("pad:lcd/txmen")) prefs["pad:lcd/txmen"] = "B=a A=b Y=x X=back L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // X-Men: Attack Left on X, Attack Right on B, Punch/Claws on A, Pause on View (the owner wish)
    if (!prefs.count("padXmenpx")) { prefs["padXmenpx"] = "1"; if (!prefs.count("pad:lcd/txmenpx")) prefs["pad:lcd/txmenpx"] = "B=lt A=x Y=rt X=back L=lb R=rb L2=a R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // X-Men Project X: Jump on X, Move on A, Pick on D-pad down, Pause on View (the owner wish)
    if (!prefs.count("padHalone")) { prefs["padHalone"] = "1"; if (!prefs.count("pad:lcd/thalone")) prefs["pad:lcd/thalone"] = "B=y A=b Y=x X=back L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Home Alone (Tiger): Climb on Y, Trap Left on X, Trap Right on B, Pause on View (the owner wish)
    if (!prefs.count("hhNelsonic")) { prefs["hhNelsonic"] = "1"; for (const char *g : {"nstarfox", "nsmb3", "nsmw"}) if (!prefs.count(string("hh:lcd/") + g)) prefs[string("hh:lcd/") + g] = "1"; }   // the Nelsonic watches start in their watch view (the start-up question can still pick Full screen)
    if (!prefs.count("padShuriken")) { prefs["padShuriken"] = "1"; if (!prefs.count("pad:lcd/cshuriken")) prefs["pad:lcd/cshuriken"] = "B=a A=b Y=x X=back L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; if (!prefs.count("hh:lcd/cshuriken")) prefs["hh:lcd/cshuriken"] = "1"; }   // Shuriken Dojo (an original game, native in LCD.emu): Jump on A (and B), Attack on X, Game B / Sound on View, Sound on LB, On/Start on Menu; Handheld comes up first
    if (!prefs.count("padApollo")) { prefs["padApollo"] = "1"; if (!prefs.count("pad:lcd/tapollo13")) prefs["pad:lcd/tapollo13"] = "B=a,b A=y Y=back X=x L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Apollo 13: Capture on A and B, Parachute on X, Pause on View, thrusters on LB and RB (the owner wish)
    if (!prefs.count("padFlash")) { prefs["padFlash"] = "1"; if (!prefs.count("pad:lcd/tflash")) prefs["pad:lcd/tflash"] = "B=b A=a Y=y X=x L=back R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // The Flash (Tiger): Punch/Brake on the d-pad left, Run on right, Tie on X, Pick on A, Pause on View, B and Y nothing (the owner wish)
    if (!prefs.count("padDummies")) { prefs["padDummies"] = "1"; if (!prefs.count("pad:lcd/tdummies")) prefs["pad:lcd/tdummies"] = "B=x A=a Y=back X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Crash Dummies (Tiger): Accelerate on X, Pick on A, Pause on View, B and Y nothing (the owner wish)
    if (!prefs.count("padStrider")) { prefs["padStrider"] = "1"; if (!prefs.count("pad:lcd/tstrider")) prefs["pad:lcd/tstrider"] = "B=a A=b Y=x X=back L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // Strider (Tiger): Attack/Pick on X, Weapon on A, Select on View, B and Y nothing (the owner wish)
    if (!prefs.count("padRtHowto")) { prefs["padRtHowto"] = "1"; for (const char *g : {"tbatmana", "tmigmax", "tpitfight", "trobhood", "tsharr2", "tsuperman", "ttransf2"}) { auto &b = prefs[string("pad:lcd/") + g]; if (b.empty()) b = "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=back L3=rsl R3=rsr START=start SELECT=back"; else if (auto k = b.find(" R2=rt "); k != string::npos) b.replace(k, 7, " R2=back "); } }   // RT opens How to Play in Tiger games: what was on RT moves to View (Max Score in Batman TAS, Max Steel, Superman, Shaq Attaq... Pick On Right in Pit-Fighter, Money in Robin Hood, Transform in Transformers 2)
    if (!prefs.count("padNelsonic")) { prefs["padNelsonic"] = "1"; if (!prefs.count("pad:lcd/nstarfox")) prefs["pad:lcd/nstarfox"] = "B=a A=x Y=y X=b L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back";   // Star Fox watch: Laser (its MODE button) on A and Menu, Bomb (its SET button) on X and B
        for (const char *g : {"nsmb3", "nsmw"}) if (!prefs.count(string("pad:lcd/") + g)) prefs[string("pad:lcd/") + g] = "B=back A=a,b Y=y X=x L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // the Mario watches: SET on A, B and X, MODE on Menu and View
    if (!prefs.count("padLtSave")) { prefs["padLtSave"] = "1"; static const char *M[][3] = {{"tbatman", "B=x A=rt Y=a,b,y X=lt L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=x A=rt Y=a,b,y X=back L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"kst25", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"kloneran", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"knfl", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"kblades", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"kbottom9", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"tkarnov", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"trobocop2", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=y R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"tmegaman3", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=b R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"tpitfight", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=back L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=y R2=back L3=rsl R3=rsr START=start SELECT=back"}, {"trobhood", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=back L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=b R2=back L3=rsl R3=rsr START=start SELECT=back"}, {"tspidman", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"trobocop3", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=y R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"twworld", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=y R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"ttransf2", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=back L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=y R2=back L3=rsl R3=rsr START=start SELECT=back"}, {"tmigmax", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=back L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=y R2=back L3=rsl R3=rsr START=start SELECT=back"}, {"tsuperman", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=back L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=y R2=back L3=rsl R3=rsr START=start SELECT=back"}, {"trthuball", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"gnw_judge", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"gnw_dkjr", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"gnw_stennis", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"gnw_smb", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"gnw_smbn", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"gnw_climbern", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"gnw_bfightn", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"gnw_pinball", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=lb R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"gnw_judgeo", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=y R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"gnw_helmeto", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"gnw_mariocmta", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=y R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"gnw_dkcirc", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"rzindy500", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}, {"rztoshden", "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back", "B=a A=b Y=x X=y L=lb R=rb L2=back R2=rt L3=rsl R3=rsr START=start SELECT=back"}};
        for (auto &m : M) { auto &b = prefs[string("pad:lcd/") + m[0]]; if (b.empty() || b == m[1]) b = m[2]; } }   // LT is Save / Load in every LCD game: what was on it moves to a free button (Game B / Time / Pause / Max Score to View, game actions to a free face button)
    if (!prefs.count("padRtMenu")) { prefs["padRtMenu"] = "1"; for (const char *g : {"cgalaxn", "gnw_boxing", "gnw_dkong3", "gnw_dkhockey"}) { auto &b = prefs[string("pad:lcd/") + g]; if (b.empty()) b = "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=x L3=rsl R3=rsr START=start SELECT=back"; else if (auto k = b.find(" R2=rt "); k != string::npos) b.replace(k, 7, " R2=x "); } }   // RT opens the RT Menu in every LCD game: P2 Fire / Punch / Spray / Shoot move to X (its Y does nothing in those games)
    if (!prefs.count("padRocketeer")) { prefs["padRocketeer"] = "1"; if (!prefs.count("pad:lcd/trockteer")) prefs["pad:lcd/trockteer"] = "B=a A=b Y=x X=y L=back R=rb L2=lt R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // The Rocketeer (Tiger): Fire Up on Y, Fire Left on X, Fire Right on B, Pause on View, A nothing (the owner wish)
    if (!prefs.count("padShadow")) { prefs["padShadow"] = "1"; if (!prefs.count("pad:lcd/tshadow")) prefs["pad:lcd/tshadow"] = "B=x A=a Y=back X=y L=lb R=rb L2=b R2=rt L3=rsl R3=rsr START=start SELECT=back"; }   // The Shadow (Tiger): Kick on A, Punch on X, Shadow on B, Pause on View, Y nothing (the owner wish)
}
static void savePrefs() {
    { std::ofstream f(DATA + "/settings.tmp"); for (auto &k : prefs) f << k.first << "=" << k.second << "\n"; }
    std::error_code e; fs::rename(DATA + "/settings.tmp", DATA + "/settings.txt", e); if (e) fprintf(stderr, "settings: %s\n", e.message().c_str());   // (fs::rename replaces the old file on Windows too)
}
static int pref(const string &k, int d) { auto i = prefs.find(k); return i == prefs.end() ? d : atoi(i->second.c_str()); }
static void setPref(const string &k, int v) { prefs[k] = std::to_string(v); savePrefs(); }

// ------------------------------------------------------------------ LCD.sim: homemade LCD games (ids "h..."), each one zip that is the whole game, in <games>/lcdsim
// LCD.emu's core plays its game.json (runner=json). Console's own part is in the zip's console/ folder: info.txt (name, year, maker, where the screen is in the
// handheld picture, the lights and their colour, what each button does), handheld.jpg, boxart.jpg, howto.txt. lcdsimUnpack (when the shelf is read) copies that
// folder out to DATA/lcdsim/<id>/ whenever the zip changes, and assetFile() gives each assets/*-lcd.txt with the LCD.sim games' lines added, so both shelves read alike.
static bool isLcdSim(const System &s) { return !strcmp(s.id, "lcdsim"); }
static bool isLcd(const System &s) { return !strcmp(s.id, "lcd") || isLcdSim(s); }   // LCD.emu and LCD.sim: the same core, the same features
static string lcdsimFile(const string &stem, const string &name) { return DATA + "/lcdsim/" + stem + "/console/" + name; }
static std::map<string, std::map<string, string>> &lcdsimInfo() { static std::map<string, std::map<string, string>> m; return m; }   // game -> its info.txt
static void lcdsimRead() {
    auto &m = lcdsimInfo(); m.clear(); std::error_code e;
    for (auto &d : fs::directory_iterator(DATA + "/lcdsim", e)) { std::ifstream f(d.path().string() + "/console/info.txt"); if (!f) continue; string l; auto &k = m[d.path().filename().string()];
        while (std::getline(f, l)) { while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back(); if (l.empty() || l[0] == '#') continue; auto p = l.find('='); if (p != string::npos) k[l.substr(0, p)] = l.substr(p + 1); } }
}
static void lcdsimUnpack() {   // each <games>/lcdsim/<id>.zip: its console/ folder out to DATA/lcdsim/<id>/, again only when the zip has changed
    static Uint32 last = 0; static bool read = false; const Uint32 now = SDL_GetTicks(); if (last && now - last < 3000) return; last = now ? now : 1;
    std::error_code e; bool changed = false;
    for (auto &z : fs::directory_iterator(GAMES + "/lcdsim", e)) {
        const string zip = z.path().string(), stem = z.path().stem().string(); std::error_code x; if (!ends(zip, ".zip") || !z.is_regular_file(x)) continue;
        const string dir = DATA + "/lcdsim/" + stem; const auto size = fs::file_size(z.path(), x); const auto when = fs::last_write_time(z.path(), x).time_since_epoch().count();
        const string stamp = std::to_string(size) + " " + std::to_string((long long)when); { std::ifstream f(dir + "/stamp"); string had; std::getline(f, had); if (had == stamp) continue; }
        fs::remove_all(dir, x); fs::create_directories(dir, x);
        vector<ZipEntry> files; if (readZip(zip, files)) for (auto &f : files) if (!f.name.compare(0, 8, "console/") && f.name.size() > 8 && f.name.back() != '/' && f.name.find("..") == string::npos) {   // (LCD.emu's own zip reader: on Linux this is unzip)
            fs::create_directories(fs::path(dir + "/" + f.name).parent_path(), x); std::ofstream(dir + "/" + f.name, std::ios::binary).write((const char *)f.data.data(), f.data.size()); }
        std::ofstream(dir + "/stamp") << stamp << "\n"; changed = true; printf("LCD.sim: %s unpacked\n", stem.c_str());
    }
    if (changed || !read) { read = true; lcdsimRead(); }
}
static string lcdsimLines(const string &asset) {   // the LCD.sim games' info.txt, as lines of that assets file
    string o; for (auto &[stem, k] : lcdsimInfo()) { auto g = [&](const char *n) { auto i = k.find(n); return i == k.end() ? string() : i->second; };
        if (asset == "names-lcd.txt" || asset == "names-lcdsim.txt") { if (!g("name").empty()) o += stem + "=" + g("name") + "\n"; }
        else if (asset == "companies-lcd.txt") { if (!g("company").empty()) o += stem + "=" + g("company") + "\n"; }
        else if (asset == "years-lcd.txt") { if (!g("year").empty()) o += stem + "=" + g("year") + "\n"; }
        else if (asset == "handheld-lcd.txt") { if (!g("handheld").empty()) o += stem + "=" + g("handheld") + "\n"; }
        else if (asset == "jobs-lcd.txt") { if (!g("jobs").empty()) o += stem + "=" + g("jobs") + "\n"; }
        else if (asset == "handheld-buttons.txt") { for (auto &[n, v] : k) if (!n.compare(0, 6, "light:")) o += stem + ":" + n.substr(6) + "=" + v + "\n"; } }
    return o; }
static std::stringstream assetFile(const string &name) { std::stringstream s; { std::ifstream f(APP + "/assets/" + name); if (f) s << f.rdbuf(); } s.clear(); s << "\n" << lcdsimLines(name); s.seekg(0); return s; }   // assets/<name>, with the LCD.sim games' own lines
static string lcdMaker(const string &file) { static std::map<string, string> who; static bool got; if (!got) { got = true; std::ifstream f(APP + "/assets/companies-lcd.txt"); string l; while (std::getline(f, l)) if (auto e = l.find('='); e != string::npos) who[l.substr(0, e)] = l.substr(e + 1); } auto i = who.find(fs::path(file).stem().string()); return i == who.end() ? "" : i->second; }   // assets/companies-lcd.txt: who made this LCD game
static vector<string> hhChoices(const string &file) { std::ifstream f(APP + "/assets/handheld-cutouts.txt"); string l, me = fs::path(file).stem().string() + "="; while (std::getline(f, l)) if (!l.compare(0, me.size(), me)) return {"Off", "Handheld", "Full screen + buttons"}; return {"Off", "On"}; }   // a game with button circles marked can also play full screen with them beside it
// assets/handheld-lcd.txt: where the screen is in the handheld's picture ("game=x,y,w,h" in 960 x 620 parts of it); "game=x,y,w,h;x2,y2,w2,h2": a two-screen handheld (Game & Watch Multi Screen), its first screen (top or left) then its second
static bool handheldSpot(const string &sys, const string &file, SDL_Rect &r, string *img = nullptr, SDL_Rect *r2 = nullptr) {
    const string stem = fs::path(file).stem().string();
    if (img) { *img = APP + "/assets/boxart-lcd/" + stem + ".jpg"; if (fs::exists(APP + "/assets/handheld-lcd/" + stem + ".jpg")) *img = APP + "/assets/handheld-lcd/" + stem + ".jpg"; if (sys == "lcdsim" && fs::exists(lcdsimFile(stem, "handheld.jpg"))) *img = lcdsimFile(stem, "handheld.jpg"); }   // the whole handheld, buttons and all (LCD.sim: the picture in the game's own zip)
    auto f = assetFile("handheld-lcd.txt"); string l; while (std::getline(f, l)) for (const string me : {stem + "=", string("*=")}) if (l.rfind(me, 0) == 0) { SDL_Rect b{0, 0, 0, 0}; const int n = sscanf(l.c_str() + me.size(), "%d,%d,%d,%d;%d,%d,%d,%d", &r.x, &r.y, &r.w, &r.h, &b.x, &b.y, &b.w, &b.h); if (r2) *r2 = n == 8 ? b : SDL_Rect{0, 0, 0, 0}; return n >= 4; } return false; }

// ------------------------------------------------------------------ drawing
static SDL_Window *win; static SDL_Renderer *ren; static int W, H; static float U;   // U = pixels per "dp" (1.5 on a 1080 screen)
static int dp(float v) { return (int)lround(v * U); }
static SDL_Color col(Uint32 rgb, int a = 255) { return {(Uint8)(rgb >> 16), (Uint8)(rgb >> 8), (Uint8)rgb, (Uint8)a}; }
struct Tex { SDL_Texture *t = nullptr; int w = 0, h = 0; };

static void roundAlpha(SDL_Surface *s, int r) {   // rounded corners, smooth edges
    for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) {
        float dx = x < r ? r - x - .5f : x >= s->w - r ? x - (s->w - r) + .5f : 0;
        float dy = y < r ? r - y - .5f : y >= s->h - r ? y - (s->h - r) + .5f : 0;
        if (dx <= 0 || dy <= 0) continue;
        float a = std::clamp(r - sqrtf(dx * dx + dy * dy) + .5f, 0.f, 1.f);
        Uint32 *p = (Uint32 *)((Uint8 *)s->pixels + y * s->pitch) + x; Uint32 A = *p >> 24;
        *p = (*p & 0xFFFFFF) | ((Uint32)(A * a) << 24);
    }
}
static SDL_Surface *surf(int w, int h) { return SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888); }
static SDL_Texture *corner(int r) {   // a white rounded square, cached, drawn in nine pieces
    static std::map<int, SDL_Texture *> c; auto &t = c[r]; if (t) return t;
    int n = r * 2 + 2; SDL_Surface *s = surf(n, n); SDL_FillRect(s, nullptr, 0xFFFFFFFF); roundAlpha(s, r);
    t = SDL_CreateTextureFromSurface(ren, s); SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_FreeSurface(s); return t;
}
static void tri(float x1, float y1, float x2, float y2, float x3, float y3, SDL_Color c);
static void box(int x, int y, int w, int h, int r, SDL_Color c) {
    if (w < 4 || h < 4) return;
    r = std::max(1, std::min({r, w / 2 - 1, h / 2 - 1}));
    SDL_Texture *t = corner(r); SDL_SetTextureColorMod(t, c.r, c.g, c.b); SDL_SetTextureAlphaMod(t, c.a);
    int sx[] = {0, r, r + 2, r * 2 + 2}, dx[] = {x, x + r, x + w - r, x + w}, dy[] = {y, y + r, y + h - r, y + h};
    for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) {
        SDL_Rect s{sx[i], sx[j], sx[i + 1] - sx[i], sx[j + 1] - sx[j]}, d{dx[i], dy[j], dx[i + 1] - dx[i], dy[j + 1] - dy[j]};
        SDL_RenderCopy(ren, t, &s, &d);
    }
}
static TTF_Font *font(int px, bool bold) {
    static std::map<int, TTF_Font *> f; auto &x = f[px * 2 + bold];
    if (!x) x = TTF_OpenFont((APP + (bold ? "/assets/bold.ttf" : "/assets/regular.ttf")).c_str(), px);
#ifdef _WIN32
    if (!x) x = TTF_OpenFont(bold ? "C:/Windows/Fonts/segoeuib.ttf" : "C:/Windows/Fonts/segoeui.ttf", px);   // no fonts of its own: Windows' Segoe UI
#endif
   
    return x;
}
static int textW(const string &s, int px, bool bold) { int w = 0; TTF_SizeUTF8(font(px, bold), s.c_str(), &w, nullptr); return w; }
static std::map<string, Tex> texts;
static Tex &textTex(const string &s, int px, bool bold) {
    auto &t = texts[std::to_string(px) + (bold ? "b" : "r") + s];
    if (!t.t && !s.empty()) if (SDL_Surface *f = TTF_RenderUTF8_Blended(font(px, bold), s.c_str(), {255, 255, 255, 255})) {
        t.t = SDL_CreateTextureFromSurface(ren, f); t.w = f->w; t.h = f->h; SDL_FreeSurface(f); }
    return t;
}
static void trimTexts() { if (texts.size() > 1200) { for (auto &t : texts) if (t.second.t) SDL_DestroyTexture(t.second.t); texts.clear(); } }
// y = middle of the line; align: 0 left, 1 centre, 2 right; maxW > 0 shortens with an ellipsis
static int text(string s, int x, int y, float size, SDL_Color c, bool bold = false, int align = 0, int maxW = 0) {
    int px = dp(size);
    if (maxW > 0 && textW(s, px, bold) > maxW) {
        while (!s.empty()) { do { char last = s.back(); s.pop_back(); if ((last & 0xC0) != 0x80) break; } while (!s.empty()); if (textW(s + "…", px, bold) <= maxW) break; }
        s += "…";
    }
    Tex &t = textTex(s, px, bold); if (!t.t) return 0;
    SDL_SetTextureColorMod(t.t, c.r, c.g, c.b); SDL_SetTextureAlphaMod(t.t, c.a);
    SDL_Rect d{align == 1 ? x - t.w / 2 : align == 2 ? x - t.w : x, y - t.h / 2, t.w, t.h};
    SDL_RenderCopy(ren, t.t, nullptr, &d); return t.w;
}
static void shade(int a) { SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND); SDL_SetRenderDrawColor(ren, 7, 8, 11, a); SDL_RenderFillRect(ren, nullptr); }
static void background() {   // the tablet app's dark diagonal gradient
    static SDL_Texture *t = nullptr;
    if (!t) {
        SDL_Surface *s = surf(256, 144); const int c[3][3] = {{0x1B, 0x1F, 0x2B}, {0x0B, 0x0D, 0x12}, {0x07, 0x08, 0x0B}};
        for (int y = 0; y < 144; y++) for (int x = 0; x < 256; x++) {
            float f = x / 255.f + y / 143.f; int i = f < 1 ? 0 : 1; f = std::min(f - i, 1.f); int v[3];
            for (int k = 0; k < 3; k++) v[k] = (int)(c[i][k] + (c[i + 1][k] - c[i][k]) * f + ((x * 7 + y * 13) % 8) / 8.f);
            ((Uint32 *)((Uint8 *)s->pixels + y * s->pitch))[x] = 0xFF000000 | v[0] << 16 | v[1] << 8 | v[2];
        }
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1"); t = SDL_CreateTextureFromSurface(ren, s); SDL_FreeSurface(s);
    }
    SDL_RenderCopy(ren, t, nullptr, nullptr);
}
static Tex loadPic(const string &file, int w, int h, int r, bool crop) {   // scaled once, to its size on screen
    Tex t; SDL_Surface *a = IMG_Load(file.c_str()); if (!a) return t;
    SDL_Surface *b = SDL_ConvertSurfaceFormat(a, SDL_PIXELFORMAT_ARGB8888, 0); SDL_FreeSurface(a); if (!b) return t;
    float k = crop ? std::max((float)w / b->w, (float)h / b->h) : std::min((float)w / b->w, (float)h / b->h);
    int cw = crop ? w : std::max(1, (int)(b->w * k)), ch = crop ? h : std::max(1, (int)(b->h * k));
    SDL_Surface *d = surf(cw, ch); float ox = (b->w - cw / k) / 2, oy = (b->h - ch / k) / 2;
    for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) {   // every screen pixel = the mean of the picture pixels under it
        int x0 = std::clamp((int)(ox + x / k), 0, b->w - 1), x1 = std::clamp((int)(ox + (x + 1) / k), x0 + 1, b->w);
        int y0 = std::clamp((int)(oy + y / k), 0, b->h - 1), y1 = std::clamp((int)(oy + (y + 1) / k), y0 + 1, b->h);
        unsigned A = 0, R = 0, G = 0, B = 0, n = (x1 - x0) * (y1 - y0);
        for (int j = y0; j < y1; j++) { Uint32 *p = (Uint32 *)((Uint8 *)b->pixels + j * b->pitch);
            for (int i = x0; i < x1; i++) { unsigned q = p[i] >> 24; A += q; R += (p[i] >> 16 & 255) * q; G += (p[i] >> 8 & 255) * q; B += (p[i] & 255) * q; } }
        ((Uint32 *)((Uint8 *)d->pixels + y * d->pitch))[x] = A ? (A / n) << 24 | (R / A) << 16 | (G / A) << 8 | (B / A) : 0;
    }
    if (r) roundAlpha(d, r);
    t.t = SDL_CreateTextureFromSurface(ren, d); SDL_SetTextureBlendMode(t.t, SDL_BLENDMODE_BLEND); t.w = cw; t.h = ch;
    SDL_FreeSurface(b); SDL_FreeSurface(d); return t;
}
static void put(const Tex &t, int cx, int cy) { if (!t.t) return; SDL_Rect d{cx - t.w / 2, cy - t.h / 2, t.w, t.h}; SDL_RenderCopy(ren, t.t, nullptr, &d); }
static string toastMsg; static Uint32 toastAt;
static void toast(const string &s) { toastMsg = s; toastAt = SDL_GetTicks(); }
static void drawToast() {
    if (toastMsg.empty() || SDL_GetTicks() - toastAt > 2200) return;
    int w = textW(toastMsg, dp(16), false);
    box(W / 2 - w / 2 - dp(18), H - dp(82), w + dp(36), dp(40), dp(20), col(0x1E2430, 240)); text(toastMsg, W / 2, H - dp(62), 16, col(0xF2F4F8), false, 1);
}

// ------------------------------------------------------------------ input: controllers + keyboard + mouse / touch
enum { UP, DOWN, LEFT, RIGHT, OK, BACK, PGUP, PGDN, MENU, SETUP, DEL, FIND, KIND, RTKEY, NACT };   // RTKEY: Tab, the keyboard's RT (opens the RT Menu in a game)
struct Pad { SDL_GameController *c; SDL_JoystickID id; };
static vector<Pad> pads; static bool quitApp = false, testing = false;
static float flick; static bool gliding, touched;   // flick: how fast the finger left the glass (pixels a millisecond), told once; gliding: a list still rolls from it; touched: a finger just came down
static int pressX, pressY; static Uint32 pressMs; static bool pressUsed, pressBar;   // a finger (or the mouse) resting on one spot: where, and for how long (0 = none); pressUsed = it has done its work; pressBar = the bar was showing: in both cases letting go is not a tap
static char typed;   // a letter from a real keyboard this frame
static bool act[NACT]; static int tapX, tapY, wheel, dragY; static bool tapped;   // what happened this frame
static bool testBtn[SDL_CONTROLLER_BUTTON_MAX]; static int testAxis[SDL_CONTROLLER_AXIS_MAX];
static SDL_GameController *fake;   // a test's own controller (CONSOLE_GHOST=1: next to the real ones, to see who becomes player 1)
static bool viaSdl() { static const bool v = getenv("CONSOLE_GHOST") && atoi(getenv("CONSOLE_GHOST")) >= 2; return v && fake; }   // CONSOLE_GHOST=2: alone, and its presses go the whole way through SDL, as a real controller's do; 3: the same next to the real ones
static int testPlayer() { for (size_t i = 0; fake && i < pads.size(); i++) if (pads[i].c == fake) return i; return 0; }
static bool btn(int pl, int b) { if (testBtn[b] && !viaSdl() && pl == testPlayer()) return true; return pl < (int)pads.size() && SDL_GameControllerGetButton(pads[pl].c, (SDL_GameControllerButton)b); }
// a sleeping controller reads as both sticks fully up and left at once, which no hand can do: that is no input (as in Native PC)
static bool asleep(SDL_GameController *c) { for (int a = 0; a < 4; a++) if (SDL_GameControllerGetAxis(c, (SDL_GameControllerAxis)a) != -32768) return false; return true; }
static int axis(int pl, int a) { if (testAxis[a] && pl == testPlayer()) return testAxis[a]; if (pl < (int)pads.size() && asleep(pads[pl].c)) return 0; return pl < (int)pads.size() ? SDL_GameControllerGetAxis(pads[pl].c, (SDL_GameControllerAxis)a) : 0; }
static SDL_JoystickID lastPad = -1;   // the controller that pressed last: the one a handheld listens to
static int soloPad() { for (size_t i = 0; i < pads.size(); i++) if (pads[i].id == lastPad) return i; return 0; }
static void openPad(int i) {
    static const bool ghost = getenv("CONSOLE_GHOST"); if ((testing && !ghost) || !SDL_IsGameController(i)) return; if (testing && atoi(getenv("CONSOLE_GHOST")) == 2 && !SDL_JoystickIsVirtual(i)) return;   // (a test must not hear the owner playing next to it)
    SDL_GameController *c = SDL_GameControllerOpen(i); if (!c) return;
    SDL_JoystickID id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(c));
    for (auto &p : pads) if (p.id == id) { SDL_GameControllerClose(c); return; }
    if (testing && SDL_JoystickIsVirtual(i)) fake = c;
    pads.push_back({c, id}); printf("controller: %s\n", SDL_GameControllerName(c));
}
static void press(int b) {
    switch (b) {
        case SDL_CONTROLLER_BUTTON_A: case SDL_CONTROLLER_BUTTON_START: act[OK] = true; break;
        case SDL_CONTROLLER_BUTTON_B: act[BACK] = true; break;
        case SDL_CONTROLLER_BUTTON_Y: act[SETUP] = true; break;
        case SDL_CONTROLLER_BUTTON_BACK: act[DEL] = true; break;
        case SDL_CONTROLLER_BUTTON_X: act[FIND] = true; break;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: act[PGUP] = true; break;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: act[PGDN] = true; break;
        case SDL_CONTROLLER_BUTTON_LEFTSTICK: case SDL_CONTROLLER_BUTTON_GUIDE: case SDL_CONTROLLER_BUTTON_RIGHTSTICK: act[MENU] = true; break;
    }
}
static bool powerKey, letGo; static Uint32 powerAt; static bool powerBox();   // the PC's power button: asks instead of switching off at once; letGo: what is held now is not for the game
static int (*ramAt)(int);
static string *typing; static bool typeDone; static size_t typeMax = 60;   // a real keyboard writes here while the letters are on the screen
static void dropLast(string &s) { while (!s.empty()) { char c = s.back(); s.pop_back(); if ((c & 0xC0) != 0x80) break; } }
static void input() {
    static int downX, downY, lastY; static Uint32 downAt; static bool down = false, moved = false; static Uint32 heldAt[4]; static bool dirHeld[4];
    memset(act, 0, sizeof act); typed = 0; tapped = false; wheel = dragY = 0; flick = 0; touched = false; SDL_Event e; static bool caught = false; static struct { Uint32 t; int y; } trail[16]; static int trailN = 0;   // caught: this touch only stopped a rolling list
    while (SDL_PollEvent(&e)) switch (e.type) {
        case SDL_QUIT: quitApp = true; break;
        case SDL_CONTROLLERDEVICEADDED: openPad(e.cdevice.which); break;
        case SDL_CONTROLLERDEVICEREMOVED:
            for (size_t i = 0; i < pads.size(); i++) if (pads[i].id == e.cdevice.which) { SDL_GameControllerClose(pads[i].c); pads.erase(pads.begin() + i); break; }
            break;
        case SDL_CONTROLLERBUTTONDOWN: SDL_ShowCursor(SDL_DISABLE); lastPad = e.cbutton.which; press(e.cbutton.button); break;
        case SDL_KEYDOWN:
            if (typing) { auto k = e.key.keysym.sym; if (k == SDLK_BACKSPACE) { dropLast(*typing); break; } if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { typeDone = true; break; } if (k == SDLK_ESCAPE) act[BACK] = true; if (e.key.keysym.scancode != SDL_SCANCODE_POWER && k != SDLK_F4) break; }
            if (e.key.repeat) break; SDL_ShowCursor(SDL_DISABLE);
            if (e.key.keysym.scancode == SDL_SCANCODE_POWER || e.key.keysym.sym == SDLK_POWER) { if (e.key.timestamp - powerAt > 600) powerKey = true; powerAt = e.key.timestamp; break; }   // (some PCs send it twice)
            if (e.key.keysym.sym == SDLK_F4 && (e.key.keysym.mod & KMOD_ALT)) { quitApp = true; break; }
            if (e.key.keysym.sym >= SDLK_a && e.key.keysym.sym <= SDLK_z) typed = e.key.keysym.sym - 32;
            switch (e.key.keysym.sym) {
                case SDLK_f: act[FIND] = true; break;
                case SDLK_g: act[KIND] = true; break;
                case SDLK_TAB: act[RTKEY] = true; break;
                case SDLK_RETURN: act[OK] = true; break; case SDLK_ESCAPE: act[MENU] = act[BACK] = true; break; case SDLK_BACKSPACE: act[BACK] = true; break;
                case SDLK_PAGEUP: act[PGUP] = true; break; case SDLK_PAGEDOWN: act[PGDN] = true; break; case SDLK_s: act[SETUP] = true; break; case SDLK_DELETE: act[DEL] = true; break;
            }
            break;
        case SDL_MOUSEMOTION:
            if (e.motion.which != SDL_TOUCH_MOUSEID && abs(e.motion.xrel) + abs(e.motion.yrel) > 2) SDL_ShowCursor(SDL_ENABLE);
            if (down) { int far = dp(SDL_GetTicks() - downAt > 700 ? 30 : 10); if (abs(e.motion.y - downY) > far || abs(e.motion.x - downX) > far) moved = true;   // (a finger held long drifts a little)
                if (moved) dragY += e.motion.y - lastY; lastY = e.motion.y; trail[trailN++ % 16] = {e.motion.timestamp, e.motion.y}; }
            break;
        case SDL_MOUSEBUTTONDOWN: caught = gliding; gliding = false; touched = true; trailN = 0; down = true; moved = false; pressUsed = pressBar = false; downAt = SDL_GetTicks(); downX = e.button.x; downY = lastY = e.button.y; break;
        case SDL_MOUSEBUTTONUP:
            if (down && moved && trailN) {   // the speed over the last tenth of a second; a finger that rested before leaving does not throw
                auto &z = trail[(trailN - 1) % 16]; int o = trailN - 1; while (o > 0 && o > trailN - 16 && z.t - trail[(o - 1) % 16].t <= 100) o--;
                auto &a = trail[o % 16]; if (e.button.timestamp - z.t < 60 && z.t > a.t) flick = std::clamp((z.y - a.y) / (float)(z.t - a.t), -dp(6) * 1.f, dp(6) * 1.f); }
            if (down && !moved && !pressUsed && !pressBar && !caught) { tapped = true; tapX = e.button.x; tapY = e.button.y; } down = false; break;
        case SDL_TEXTINPUT: if (typing) for (const char *c = e.text.text; *c; c++) if ((typeMax > 4 || isdigit((unsigned char)*c)) && *c != '=' && typing->size() < typeMax) *typing += *c; break;
        case SDL_MOUSEWHEEL: wheel += e.wheel.y; break;
    }
    pressMs = down && !moved && !pressUsed ? std::max<Uint32>(1, SDL_GetTicks() - downAt) : 0; pressX = downX; pressY = downY;
    // an Xbox controller on a cable can show up twice: asleep on USB and awake over Bluetooth. Those awake come first, in the order they came, so the one in use is player 1
    if (pads.size() > 1) std::stable_sort(pads.begin(), pads.end(), [](const Pad &a, const Pad &b) { return std::make_pair(asleep(a.c), a.id) < std::make_pair(asleep(b.c), b.id); });
    const Uint8 *k = SDL_GetKeyboardState(nullptr); const int T = 18000;
    bool d[4] = {(bool)k[SDL_SCANCODE_UP], (bool)k[SDL_SCANCODE_DOWN], (bool)k[SDL_SCANCODE_LEFT], (bool)k[SDL_SCANCODE_RIGHT]};
    for (int p = 0; p < std::max(1, (int)pads.size()); p++) {
        d[0] |= btn(p, SDL_CONTROLLER_BUTTON_DPAD_UP) || axis(p, 1) < -T; d[1] |= btn(p, SDL_CONTROLLER_BUTTON_DPAD_DOWN) || axis(p, 1) > T;
        d[2] |= btn(p, SDL_CONTROLLER_BUTTON_DPAD_LEFT) || axis(p, 0) < -T; d[3] |= btn(p, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || axis(p, 0) > T;
    }
    Uint32 now = SDL_GetTicks();   // directions repeat while held
    for (int i = 0; i < 4; i++) {
        if (d[i] && !dirHeld[i]) { act[i] = true; heldAt[i] = now + 380; } else if (d[i] && now >= heldAt[i]) { act[i] = true; heldAt[i] = now + 90; }
        dirHeld[i] = d[i];
    }
    static bool inBox; if (powerKey && !inBox) { inBox = true; powerKey = false; powerBox(); inBox = false; memset(act, 0, sizeof act); tapped = false; letGo = true; }
}

// ------------------------------------------------------------------ test script: numbers wait frames, names press a button, leftx:32000 holds a stick
static vector<string> script; static size_t scriptAt; static int scriptWait, scriptBtn = -1; static string shotFile;
static void sdlBtn(int b, int on) { SDL_JoystickSetVirtualButton(SDL_GameControllerGetJoystick(fake), b, on); }
static bool ltPulled() { static bool was; bool now = false; for (int p = 0; p < std::max(1, (int)pads.size()); p++) now |= axis(p, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000; bool hit = now && !was; was = now; return hit; }   // asked once a frame, on the shelf
static void runTest() {
    if (!testing) return;
    if (scriptWait > 0) { if (--scriptWait == 0 && scriptBtn >= 0) { testBtn[scriptBtn] = false; if (viaSdl()) sdlBtn(scriptBtn, 0); scriptBtn = -1; scriptWait = 6; } return; }
    if (scriptAt >= script.size()) { quitApp = true; return; }
    string s = script[scriptAt++]; if (isdigit(s[0])) { scriptWait = atoi(s.c_str()); return; }
    if (s.rfind("shot:", 0) == 0) { shotFile = s.substr(5); return; }
    if (s.rfind("drag:", 0) == 0) { SDL_Event e{}; e.type = SDL_MOUSEMOTION; e.motion.which = SDL_TOUCH_MOUSEID; sscanf(s.c_str() + 5, "%d,%d", &e.motion.x, &e.motion.y); SDL_PushEvent(&e); return; }   // drag:900,200 moves the finger there
    if (s.rfind("key:", 0) == 0) { SDL_Event e{}; e.type = SDL_KEYDOWN; e.key.keysym.sym = s == "key:enter" ? (SDL_Keycode)SDLK_RETURN : s[4]; SDL_PushEvent(&e); return; }   // key:m presses it on a real keyboard
    if (s.rfind("ram:", 0) == 0) { if (ramAt) printf("ram %s = %d\n", s.c_str() + 4, ramAt(strtol(s.c_str() + 4, nullptr, 16))); fflush(stdout); return; }   // ram:075a tells what the game keeps there
    if (s.rfind("hold:", 0) == 0) { int b = SDL_GameControllerGetButtonFromString(s.c_str() + 5); if (b >= 0) testBtn[b] = !testBtn[b]; return; }   // hold:start holds it for the game, the second time lets go (a plain "start" can be too short: without a screen, frames fly by)
    if (s.rfind("text:", 0) == 0) { SDL_Event e{}; e.type = SDL_TEXTINPUT; snprintf(e.text.text, sizeof e.text.text, "%s", s.c_str() + 5); SDL_PushEvent(&e); return; }   // text:abc types it on a real keyboard
    static Uint32 msEnd; if (s.rfind("ms:", 0) == 0) { if (!msEnd) msEnd = SDL_GetTicks() + atoi(s.c_str() + 3); if (SDL_GetTicks() < msEnd) scriptAt--; else msEnd = 0; return; }   // ms:2000 waits real time (without a screen, frames fly by)
    if (s.rfind("finger:", 0) == 0) {   // finger:900,300 puts a finger down, finger:0 lifts it, through the real events
        static int fx, fy; SDL_Event e{}; bool on = s != "finger:0"; if (on) sscanf(s.c_str() + 7, "%d,%d", &fx, &fy); e.type = on ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP; e.button.which = SDL_TOUCH_MOUSEID; e.button.x = fx; e.button.y = fy; SDL_PushEvent(&e); return; }
    if (s.rfind("pc:", 0) == 0) {   // pc:Left_Ctrl holds that key of the real keyboard, the second time lets go
        static std::map<string, bool> held; string n = s.substr(3); for (char &c : n) if (c == '_') c = ' '; SDL_Event e{}; bool on = held[n] = !held[n]; e.type = on ? SDL_KEYDOWN : SDL_KEYUP; e.key.keysym.scancode = SDL_GetScancodeFromName(n.c_str()); e.key.keysym.sym = SDL_GetKeyFromScancode(e.key.keysym.scancode); SDL_PushEvent(&e); return; }
    if (s.rfind("click:", 0) == 0) { static Uint32 held; int b = s[6] - '0'; SDL_Event e{}; held ^= SDL_BUTTON(b); e.type = held & SDL_BUTTON(b) ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP; e.button.button = b; SDL_PushEvent(&e); return; }   // click:1 holds the mouse button, the second time lets go
    if (auto c = s.find(':'); c != string::npos) { int a = SDL_GameControllerGetAxisFromString(s.substr(0, c).c_str()); if (a >= 0) testAxis[a] = atoi(s.c_str() + c + 1); return; }   // leftx:32000 ... leftx:0
    if (s == "back+start") { bool on = !testBtn[SDL_CONTROLLER_BUTTON_BACK]; testBtn[SDL_CONTROLLER_BUTTON_BACK] = testBtn[SDL_CONTROLLER_BUTTON_START] = on; return; }   // the first time presses both, the second lets go
    if (s == "power") { powerKey = true; return; }
    int b = SDL_GameControllerGetButtonFromString(s.c_str()); if (b < 0) { printf("test: ? %s\n", s.c_str()); return; }
    testBtn[b] = true; scriptBtn = b; scriptWait = 6; if (viaSdl()) sdlBtn(b, 1); else press(b);
}
static void present() {
    if (!shotFile.empty()) {
        SDL_Surface *s = surf(W, H); SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, s->pixels, s->pitch);
        IMG_SavePNG(s, shotFile.c_str()); SDL_FreeSurface(s); shotFile.clear();
    }
    SDL_RenderPresent(ren);
}

// "Exit Console?", over any screen or game (which waits meanwhile). Works without a controller: a second press of the power button exits, doing nothing stays
static bool powerBox() {
    int sel = 0; Uint32 from = SDL_GetTicks(); const Uint32 WAIT = 20000; const char *LABEL[2] = {"Exit Console", "Stay"};
    while (!quitApp) {
        input(); runTest(); int left = ((int)WAIT - (int)(SDL_GetTicks() - from) + 999) / 1000; if (act[BACK] || act[MENU] || left <= 0) return false;
        if (powerKey) { powerKey = false; quitApp = true; return true; }
        if (act[LEFT] || act[RIGHT]) { sel = std::clamp(sel + (act[RIGHT] ? 1 : -1), 0, 1); from = SDL_GetTicks(); }
        int w = dp(680), h = dp(230), x = (W - w) / 2, y = (H - h) / 2, hit = act[OK] ? sel : -1; background(); box(x - 1, y - 1, w + 2, h + 2, dp(22), col(0x2A3140)); box(x, y, w, h, dp(22), col(0x121620));
        text("Exit Console?", W / 2, y + dp(46), 26, col(0xF2F4F8), true, 1); text("Press the power button again to exit", W / 2, y + dp(86), 17, col(0xE8B923), false, 1);
        for (int i = 0; i < 2; i++) {
            int bw = dp(304), bh = dp(52), bx = x + dp(26) + i * (bw + dp(20)), by = y + dp(116); if (tapped && tapX >= bx && tapX < bx + bw && tapY >= by && tapY < by + bh) hit = i;
            if (i == sel) box(bx - dp(3), by - dp(3), bw + dp(6), bh + dp(6), dp(17), col(0xE8B923)); box(bx, by, bw, bh, dp(14), col(i == sel ? 0x222C3E : 0x1E2430)); text(LABEL[i], bx + bw / 2, by + bh / 2, 17, col(i ? 0xF2F4F8 : 0xFF6B6B), true, 1);
        }
        text("Goes back by itself in " + std::to_string(left), W / 2, y + h - dp(28), 14, col(0x8A93A6), false, 1); present(); trimTexts();
        if (hit == 1) return false; if (hit == 0) quitApp = true;
    }
    return true;
}

// ------------------------------------------------------------------ the libretro core
#define CORE_FUNCS F(init) F(deinit) F(set_environment) F(set_video_refresh) F(set_audio_sample) F(set_audio_sample_batch) F(set_input_poll) \
    F(set_input_state) F(get_system_info) F(get_system_av_info) F(set_controller_port_device) F(reset) F(run) F(serialize_size) F(serialize) \
    F(unserialize) F(load_game) F(unload_game) F(get_memory_data) F(get_memory_size)

// ------------------------------------------------------------------ how a game looks (a small program on the graphics chip draws it) and seven sizes, kept per game
static const vector<string> SIZES = {"Tiny", "Smaller", "Small", "Original", "Large", "Zoom", "Stretched"};
static string sizeKey(const System &s, const string &file) { return string("size:") + s.id + "/" + fs::path(file).stem().string(); }
static int lookOf(const System &, const string &) { return 1; }   // LCD games: always Smooth (the owner's wish), so there is no choice of look
static int sizeOf(const System &s, const string &file) { return std::clamp(pref(sizeKey(s, file), pref("stretch", 0) ? 4 : 1), -2, 4) + 2; }   // saved as -2 (Tiny) .. 4 (Stretched); 0 was the smallest once
static void setSize(const System &s, const string &file, int v) { setPref(sizeKey(s, file), v - 2); }
static SDL_Rect sizeRect(float asp, int size, float rows) {   // rows: how many the game draws, top to bottom
    size -= 2; if (size == 4) return {0, 0, W, H};
    float h = H, w = h * asp; if (w > W) { w = W; h = w / asp; } float fill = std::max(W / w, H / h), k = size == 0 ? .8f : size == 2 ? (1 + fill) / 2 : size == 3 ? fill : 1;   // Large and Zoom run over the screen's edges
    if (size < 0) { k = size == -1 ? .6f : .4f; float a = rows > 0 ? roundf(h * .6f / rows) : 0, b = rows > 0 ? roundf(h * .4f / rows) : 0; if (b >= 1 && a > b) k = (size == -1 ? a : b) * rows / h; }   // Smaller and Tiny: every game dot equally big, unless that makes both the same
    int iw = lroundf(w * k), ih = lroundf(h * k); return {(W - iw) / 2, (H - ih) / 2, iw, ih};
}
namespace looks {
    static const char *CODE = R"(#version 120
uniform sampler2D tex; uniform vec4 rect; uniform vec2 used, src, grid; uniform int look, turn;
vec2 o;   // the picture's size on the screen, the game's own way up
vec3 at(vec2 q) { return texture2D(tex, clamp(q, .5 / src, 1. - .5 / src) * used).rgb; }
vec3 sharp(vec2 q) { vec2 t = q * src, s = max(floor(o / src), 1.), c = fract(t) - .5, r = .5 - .5 / s; return at((floor(t) + (c - clamp(c, -r, r)) * s + .5) / src); }
vec3 cell(vec2 q) { return at((floor(q * grid) + .5) / grid); }
vec3 soft(vec2 q) { vec2 d = vec2(.45, 0.) / grid; return at(q) * .5 + (at(q - d) + at(q + d)) * .25; }
vec3 glow(vec2 q) { vec2 d = 1.6 / grid; return (at(q + d) + at(q - d) + at(q + vec2(d.x, -d.y)) + at(q + vec2(-d.x, d.y))) * .25; }
float luma(vec3 c) { return dot(c, vec3(.299, .587, .114)); }
float lines(vec2 q, float deep) { return 1. - deep * (.5 + .5 * cos(6.28318 * q.y * grid.y)); }   // darkest between two rows
void main() {
    vec2 p = (gl_FragCoord.xy - rect.xy) / rect.zw; p.y = 1. - p.y; vec3 c = vec3(0.); float edge = 1.; o = rect.zw;
    if (look == 3) { vec2 m = p * 2. - 1.; m *= 1. + m.yx * m.yx * vec2(.025, .04); p = m * .5 + .5; vec2 e = min(p, 1. - p) * rect.zw; edge = clamp(min(e.x, e.y) + .5, 0., 1.); }
    vec2 q = turn == 1 ? vec2(1. - p.y, p.x) : turn == 2 ? 1. - p : turn == 3 ? vec2(p.y, 1. - p.x) : p; o = (turn == 1 || turn == 3) ? rect.wz : rect.zw;
    vec2 f = fract(q * grid), px = grid / o; float col = mod(floor(gl_FragCoord.x), 3.);
    if (look == 0) c = sharp(q);
    else if (look == 1) c = at(q);
    else if (look == 2) c = sharp(q) * lines(q, .55) * 1.12;
    else if (look == 3) { vec2 v = p * (1. - p); c = (soft(q) * .85 + glow(q) * .25) * lines(q, .35) * vec3(1.08, 1.02, .94) * (.45 + .55 * pow(clamp(16. * v.x * v.y, 0., 1.), .3)) * 1.1 * edge; }
    else if (look == 4) { vec3 b = soft(q); vec3 mask = col < .5 ? vec3(1.25, .8, .8) : col < 1.5 ? vec3(.8, 1.25, .8) : vec3(.8, .8, 1.25); c = pow(b, vec3(1.1)) * mix(lines(q, .75), 1., luma(b) * .45) * mask * 1.4 + glow(q) * glow(q) * .22; }
    else if (look == 5) { vec2 sz = 1. / px, gap = max(sz * .2, 1.), at0 = f * sz, a = clamp(at0 + .5 - gap, 0., 1.) * clamp(sz - at0 + .5, 0., 1.); c = cell(q); float d = a.x * a.y; c = mix(c * .5 + .11, c * 1.1, d); }   // little squares with a gap between them, like a Game Boy's screen
    else if (look == 6) { vec2 a = smoothstep(vec2(0.), px * 1.2, f) * smoothstep(vec2(0.), px * 1.2, 1. - f); c = cell(q); c = mix(vec3(luma(c)), c, .85) * (.62 + .38 * a.x * a.y) * 1.08 + .03; }
    else if (look == 7) { float l = floor(clamp(luma(cell(q)), 0., 1.) * 3.99) / 3.; vec2 a = smoothstep(vec2(0.), px * 1.2, f) * smoothstep(vec2(0.), px * 1.2, 1. - f); c = l < .5 ? mix(vec3(.06, .22, .06), vec3(.19, .38, .19), l * 3.) : mix(vec3(.45, .58, .12), vec3(.61, .74, .15), l * 3. - 2.); c = mix(vec3(.55, .66, .15), c, .75 + .25 * a.x * a.y); }
    else if (look == 8) c = vec3(luma(soft(q)) * lines(q, .3) * 1.12);
    else { float l = luma(soft(q)), g = luma(glow(q)); c = vec3(.1, 1., .32) * (pow(l, .9) * lines(q, .6) * 1.15 + g * .18) + vec3(0., .035, .012) + vec3(.35) * l * l * l; }
    gl_FragColor = vec4(c, 1.);
})";
#define LGL L(PFNGLCREATESHADERPROC, CreateShader) L(PFNGLSHADERSOURCEPROC, ShaderSource) L(PFNGLCOMPILESHADERPROC, CompileShader) L(PFNGLGETSHADERINFOLOGPROC, GetShaderInfoLog) L(PFNGLCREATEPROGRAMPROC, CreateProgram) L(PFNGLATTACHSHADERPROC, AttachShader) \
    L(PFNGLLINKPROGRAMPROC, LinkProgram) L(PFNGLGETPROGRAMIVPROC, GetProgramiv) L(PFNGLUSEPROGRAMPROC, UseProgram) L(PFNGLGETUNIFORMLOCATIONPROC, GetUniformLocation) L(PFNGLUNIFORM1IPROC, Uniform1i) L(PFNGLUNIFORM2FPROC, Uniform2f) L(PFNGLUNIFORM4FPROC, Uniform4f) \
    L(PFNGLACTIVETEXTUREPROC, ActiveTexture) L(void (APIENTRY *)(GLenum, GLuint), BindTexture) L(void (APIENTRY *)(GLenum, GLint *), GetIntegerv) L(void (APIENTRY *)(GLenum), Enable) L(void (APIENTRY *)(GLenum), Disable) L(GLboolean (APIENTRY *)(GLenum), IsEnabled) \
    L(void (APIENTRY *)(GLint, GLint, GLsizei, GLsizei), Viewport) L(void (APIENTRY *)(GLenum), Begin) L(void (APIENTRY *)(), End) L(void (APIENTRY *)(GLfloat, GLfloat), Vertex2f)
    template <class T> using Fn = T;
#define L(t, n) static Fn<t> n;
    LGL
#undef L
    static GLuint prog; static bool tried; static GLint uTex, uRect, uUsed, uSrc, uGrid, uLook, uTurn;
    static bool ready() {
        if (tried) return prog; tried = true; SDL_RendererInfo ri; SDL_GetRendererInfo(ren, &ri); if (strcmp(ri.name, "opengl") || getenv("CONSOLE_NOLOOKS")) return false;
        bool ok = true;
#define L(t, n) ok &= (n = (Fn<t>)SDL_GL_GetProcAddress("gl" #n)) != nullptr;
        LGL
#undef L
        if (!ok) return false; const char *vs = "#version 120\nvoid main() { gl_Position = gl_Vertex; }"; GLuint pr = CreateProgram();
        for (int i = 0; i < 2; i++) { GLuint sh = CreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER); ShaderSource(sh, 1, i ? &CODE : &vs, nullptr); CompileShader(sh); char log[600] = ""; GetShaderInfoLog(sh, 600, nullptr, log); if (*log) fprintf(stderr, "looks: %s\n", log); AttachShader(pr, sh); }
        LinkProgram(pr); GLint good = 0; GetProgramiv(pr, GL_LINK_STATUS, &good); if (!good) { fprintf(stderr, "looks: does not link\n"); return false; }
        prog = pr; uTex = GetUniformLocation(pr, "tex"); uRect = GetUniformLocation(pr, "rect"); uUsed = GetUniformLocation(pr, "used"); uSrc = GetUniformLocation(pr, "src"); uGrid = GetUniformLocation(pr, "grid"); uLook = GetUniformLocation(pr, "look"); uTurn = GetUniformLocation(pr, "turn"); return true;
    }
    // t: its top left w x h dots hold the picture; gw x gh: the game's own dots; everything SDL remembers about OpenGL is put back afterwards
    static bool draw(SDL_Texture *t, int w, int h, float gw, float gh, const SDL_Rect &d, int look, int turn) {
        if (!ready()) return false; int tw = 0, th = 0; SDL_QueryTexture(t, nullptr, nullptr, &tw, &th); SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear); SDL_RenderFlush(ren);
        GLint vp[4], pr = 0, unit = 0, tex = 0; GetIntegerv(GL_VIEWPORT, vp); GetIntegerv(GL_CURRENT_PROGRAM, &pr); GetIntegerv(GL_ACTIVE_TEXTURE, &unit); bool bl = IsEnabled(GL_BLEND), sc = IsEnabled(GL_SCISSOR_TEST);
        ActiveTexture(GL_TEXTURE0); GetIntegerv(GL_TEXTURE_BINDING_2D, &tex); float mu = 1, mv = 1; if (SDL_GL_BindTexture(t, &mu, &mv)) { ActiveTexture(unit); return false; }
        if (bl) Disable(GL_BLEND); if (sc) Disable(GL_SCISSOR_TEST); int y = H - d.y - d.h; Viewport(d.x, y, d.w, d.h); UseProgram(prog);
        Uniform1i(uTex, 0); Uniform4f(uRect, d.x, y, d.w, d.h); Uniform2f(uUsed, mu * w / tw, mv * h / th); Uniform2f(uSrc, w, h); Uniform2f(uGrid, gw, gh); Uniform1i(uLook, look); Uniform1i(uTurn, turn);
        Begin(GL_TRIANGLE_STRIP); Vertex2f(-1, -1); Vertex2f(1, -1); Vertex2f(-1, 1); Vertex2f(1, 1); End();
        UseProgram(pr); SDL_GL_UnbindTexture(t); BindTexture(GL_TEXTURE_2D, tex); ActiveTexture(unit); Viewport(vp[0], vp[1], vp[2], vp[3]); if (bl) Enable(GL_BLEND); if (sc) Enable(GL_SCISSOR_TEST); return true;
    }
}
namespace core {
    // Handheld (LCD games): the real handheld's picture round the game, and where its screen is in it
    static SDL_Texture *hhTex; static SDL_Rect hhIn, hhIn2, hhSrc[2]; static bool hhDual; static int hhW, hhH, hhMode, hhSrcW, hhSrcH; /* hhDual: two screens (hhIn, hhIn2 in the picture); hhSrc: where each is in the core's picture, found once from it (hhSrcW x hhSrcH) */ struct HhCut { float x, y, r; }; static vector<HhCut> hhCuts;   // hhMode 2: the game full screen, the handheld's two button circles (assets/handheld-cutouts.txt) beside it
    static bool hhCutsFor(const string &file, vector<HhCut> &c) { c.clear(); const string me = fs::path(file).stem().string() + "="; std::ifstream f(APP + "/assets/handheld-cutouts.txt"); string l;   // game=leftX,leftY,radius;rightX,rightY,radius in the picture's own pixels
        while (std::getline(f, l)) if (!l.compare(0, me.size(), me)) { HhCut a, b; if (sscanf(l.c_str() + me.size(), "%f,%f,%f;%f,%f,%f", &a.x, &a.y, &a.r, &b.x, &b.y, &b.r) == 6) c = {a, b}; } return !c.empty(); }
    struct HhButton { unsigned id; SDL_Rect r; int shape; }; static vector<HhButton> hhButtons; static Uint32 hhColor;   // assets/handheld-buttons.txt: where the handheld's buttons are in its picture, lit while held; hhColor: 0 = the usual white light with a pale yellow glow, else 0x1000000 | the game's own colour ("game:color=FFD800")
    static void useHandheld(const string &sysId, const string &file) {   // Handheld on (pref hh:lcd/game): the game's picture round it
        if (hhTex) { SDL_DestroyTexture(hhTex); hhTex = nullptr; } SDL_Rect r;
        string img; SDL_Rect r2; hhDual = false; hhSrcW = hhSrcH = 0; hhMode = pref("hh:" + curGame, 0); if (!hhMode || !handheldSpot(sysId, file, r, &img, &r2)) return; if (hhMode == 2 && !hhCutsFor(file, hhCuts)) hhMode = 1;
        hhTex = IMG_LoadTexture(ren, img.c_str()); if (!hhTex) return;
        hhButtons.clear(); hhColor = 0; { static const std::map<string, unsigned> ids = {{"up", RETRO_DEVICE_ID_JOYPAD_UP}, {"down", RETRO_DEVICE_ID_JOYPAD_DOWN}, {"left", RETRO_DEVICE_ID_JOYPAD_LEFT}, {"right", RETRO_DEVICE_ID_JOYPAD_RIGHT}, {"a", RETRO_DEVICE_ID_JOYPAD_A}, {"b", RETRO_DEVICE_ID_JOYPAD_B},
            {"x", RETRO_DEVICE_ID_JOYPAD_X}, {"y", RETRO_DEVICE_ID_JOYPAD_Y}, {"l", RETRO_DEVICE_ID_JOYPAD_L}, {"r", RETRO_DEVICE_ID_JOYPAD_R}, {"l2", RETRO_DEVICE_ID_JOYPAD_L2}, {"r2", RETRO_DEVICE_ID_JOYPAD_R2}, {"l3", RETRO_DEVICE_ID_JOYPAD_L3}, {"r3", RETRO_DEVICE_ID_JOYPAD_R3}, {"start", RETRO_DEVICE_ID_JOYPAD_START}, {"select", RETRO_DEVICE_ID_JOYPAD_SELECT}};
            const string me = fs::path(file).stem().string() + ":"; auto f = assetFile("handheld-buttons.txt"); string l;
            while (std::getline(f, l)) if (!l.compare(0, me.size(), me)) { auto e = l.find('='); if (e == string::npos) continue; if (l.compare(me.size(), e - me.size(), "color") == 0) { hhColor = 0x1000000 | ((Uint32)strtoul(l.c_str() + e + 1, nullptr, 16) & 0xFFFFFF); continue; } auto i = ids.find(l.substr(me.size(), e - me.size())); SDL_Rect r; if (i != ids.end() && sscanf(l.c_str() + e + 1, "%d,%d,%d,%d", &r.x, &r.y, &r.w, &r.h) == 4) hhButtons.push_back({i->second, r, ends(l, ",up") ? 1 : ends(l, ",down") ? 2 : ends(l, ",left") ? 3 : ends(l, ",right") ? 4 : 0}); } }   // ",up" / ",down" / ",left" / ",right" at the end: a triangle button pointing that way
        SDL_QueryTexture(hhTex, nullptr, nullptr, &hhW, &hhH); const float kx = hhW / 960.f, ky = hhH / 620.f; hhIn = {(int)lroundf(r.x * kx), (int)lroundf(r.y * ky), (int)lroundf(r.w * kx), (int)lroundf(r.h * ky)}; SDL_SetTextureScaleMode(hhTex, SDL_ScaleModeLinear);
        hhDual = r2.w > 0 && r2.h > 0; if (hhDual) hhIn2 = {(int)lroundf(r2.x * kx), (int)lroundf(r2.y * ky), (int)lroundf(r2.w * kx), (int)lroundf(r2.h * ky)}; }
    // a two-screen game's picture from the core: its screens stacked (taller than wide) or side by side, a black gap between; each screen = the lit part of its side of the gap
    static void hhSplit(const void *data, int w, int h, size_t pitch, bool px32) {
        auto lit = [&](int x, int y) { const uint8_t *row = (const uint8_t *)data + (size_t)y * pitch; return px32 ? (((const uint32_t *)row)[x] & 0xFFFFFF) != 0 : ((const uint16_t *)row)[x] != 0; };
        const bool stack = h > w; const int n = stack ? h : w, m = stack ? w : h; vector<char> any(n, 0);
        for (int i = 0; i < n; i++) for (int j = 0; j < m; j += 2) if (stack ? lit(j, i) : lit(i, j)) { any[i] = 1; break; }
        int g0 = -1, g1 = -1, best = 1 << 30; for (int i = 0; i < n;) { if (any[i]) { i++; continue; } int e = i; while (e < n && !any[e]) e++; const int mid = (i + e) / 2; if (i > 0 && e < n && e - i >= 2 && abs(mid - n / 2) < best) { best = abs(mid - n / 2); g0 = i; g1 = e; } i = e; }
        if (g0 < 0) { g0 = n / 2 - 4; g1 = n / 2 + 4; }   // no gap found: halves
        for (int k = 0; k < 2; k++) { const int a = k ? g1 : 0, b = k ? n : g0; int lo = m, hi = -1, s0 = b, s1 = a - 1;   // along the split: a..b; across: lo..hi
            for (int i = a; i < b; i++) { bool on = false; for (int j = 0; j < m; j++) if (stack ? lit(j, i) : lit(i, j)) { lo = std::min(lo, j); on = true; break; } if (!on) continue; s0 = std::min(s0, i); s1 = std::max(s1, i); for (int j = m - 1; j > hi; j--) if (stack ? lit(j, i) : lit(i, j)) { hi = j; break; } }
            if (hi < lo || s1 < s0) { lo = 0; hi = m - 1; s0 = a; s1 = b - 1; }
            hhSrc[k] = stack ? SDL_Rect{lo, s0, hi - lo + 1, s1 - s0 + 1} : SDL_Rect{s0, lo, s1 - s0 + 1, hi - lo + 1}; }
        hhSrcW = w; hhSrcH = h; printf("handheld: two screens %dx%d+%d+%d and %dx%d+%d+%d of %dx%d\n", hhSrc[0].w, hhSrc[0].h, hhSrc[0].x, hhSrc[0].y, hhSrc[1].w, hhSrc[1].h, hhSrc[1].x, hhSrc[1].y, w, h); }
    static void *so; static retro_system_av_info av; static retro_pixel_format fmt; static bool ended;
    static SDL_Texture *frame, *big; static int fw, fh, maxW, maxH, bigW, bigH;
    static std::map<string, string> opts; static string sysDir, saveDir; static vector<uint8_t> rom; static bool optsChanged;
    static const int RATE = 48000; static SDL_AudioDeviceID dev; static double inRate, ratio = 1, pos; static int16_t lastL, lastR; static double sumL, sumR; static int sumN; static vector<int16_t> out; static int volume = 100, gaps;
#define F(n) static decltype(&retro_##n) n;
    CORE_FUNCS
#undef F
    static void logger(enum retro_log_level l, const char *f, ...) { if (l < RETRO_LOG_WARN) return; va_list a; va_start(a, f); vfprintf(stderr, f, a); va_end(a); }
    static void step() { run(); }   // one frame of the game
    static bool env(unsigned cmd, void *d) {
        switch (cmd) {
            case RETRO_ENVIRONMENT_GET_CAN_DUPE: *(bool *)d = true; return true;
            case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: fmt = *(retro_pixel_format *)d; return true;
            case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: *(const char **)d = sysDir.c_str(); return true;
            case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *(const char **)d = saveDir.c_str(); return true;
            case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((retro_log_callback *)d)->log = logger; return true;
            case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS: return true;
            case RETRO_ENVIRONMENT_SET_GEOMETRY: av.geometry.aspect_ratio = ((retro_game_geometry *)d)->aspect_ratio; return true;
            case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO: av = *(retro_system_av_info *)d; inRate = av.timing.sample_rate; return true;
            case RETRO_ENVIRONMENT_SET_VARIABLES:   // "Name; default|other|..."
                for (auto *v = (retro_variable *)d; v->key; v++) { string s = v->value; auto p = s.find("; "); if (p == string::npos) continue; s = s.substr(p + 2); opts.emplace(v->key, s.substr(0, s.find('|'))); }
                return true;
            case RETRO_ENVIRONMENT_GET_VARIABLE: {
                auto *v = (retro_variable *)d; auto i = opts.find(v->key); if (i == opts.end()) { v->value = nullptr; return false; }
                v->value = i->second.c_str(); return true; }
            case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool *)d = optsChanged; optsChanged = false; return true;
            case RETRO_ENVIRONMENT_SHUTDOWN: ended = true; return true;
        }
        return false;
    }
    static void video(const void *data, unsigned w, unsigned h, size_t pitch) {
        if (!data || !w || !h) return;   // same picture again
        if (!frame || (int)w > maxW || (int)h > maxH) {
            if (frame) SDL_DestroyTexture(frame);
            maxW = std::max<int>({(int)w, maxW, (int)av.geometry.max_width}); maxH = std::max<int>({(int)h, maxH, (int)av.geometry.max_height});
            SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
            frame = SDL_CreateTexture(ren, fmt == RETRO_PIXEL_FORMAT_XRGB8888 ? SDL_PIXELFORMAT_RGB888 : fmt == RETRO_PIXEL_FORMAT_RGB565 ? SDL_PIXELFORMAT_RGB565 : SDL_PIXELFORMAT_XRGB1555, SDL_TEXTUREACCESS_STREAMING, maxW, maxH);
        }
        if (hhTex && hhDual && (hhSrcW != (int)w || hhSrcH != (int)h)) hhSplit(data, (int)w, (int)h, pitch, fmt == RETRO_PIXEL_FORMAT_XRGB8888);
        SDL_Rect r{0, 0, (int)w, (int)h}; SDL_UpdateTexture(frame, &r, data, (int)pitch); fw = w; fh = h;
    }
    // sound: resampled to 48 kHz, a hair faster or slower (0.5 % at most) so about 45 ms stay queued: no gaps, no lag
    static size_t audio(const int16_t *d, size_t n) {
        if (inRate <= 0) return n;   // sound sent while the game still loads, before its rate is known (PlayStation): step 0 would loop until memory runs out
        double step = inRate / RATE * ratio;
        if (step > 1.5) {   // many samples in, one out: their mean (picking single ones would hiss)
            for (size_t i = 0; i < n; i++) {
                sumL += d[i * 2]; sumR += d[i * 2 + 1]; sumN++;
                if (pos < 1) { out.push_back((int16_t)(sumL / sumN * volume / 100)); out.push_back((int16_t)(sumR / sumN * volume / 100)); sumL = sumR = sumN = 0; pos += step; }
                pos -= 1;
            }
            return n;
        }
        for (size_t i = 0; i < n; i++) {
            int16_t L = d[i * 2], R = d[i * 2 + 1];
            while (pos < 1) { out.push_back((int16_t)((lastL + (L - lastL) * pos) * volume / 100)); out.push_back((int16_t)((lastR + (R - lastR) * pos) * volume / 100)); pos += step; }
            pos -= 1; lastL = L; lastR = R;
        }
        return n;
    }
    static void sample(int16_t l, int16_t r) { int16_t s[2] = {l, r}; audio(s, 1); }
    static void flush(double speed) {   // speed: how fast the game runs against its own clock (60 / 60.1 in step with the screen)
        if (!dev) { out.clear(); return; }
        const int want = RATE * 45 / 1000; int q = SDL_GetQueuedAudioSize(dev) / 4;
        if (q == 0) { gaps++; vector<int16_t> z(want * 2, 0); SDL_QueueAudio(dev, z.data(), z.size() * 2); }   // the start, or after a hitch: refill
        ratio = speed * (1 + std::clamp((q - want) / (double)want, -1., 1.) * 0.005);
        if (q < RATE / 5) SDL_QueueAudio(dev, out.data(), out.size() * 2);
        out.clear();
    }
    static void poll() {}
    static vector<int> binds[16];   // binds: SDL buttons, 100 + axis for the triggers, 200-203 the right stick left / right / up / down
    static void bind(const char *pad) {
        static const std::map<string, int> R = {{"B", 0}, {"Y", 1}, {"SELECT", 2}, {"START", 3}, {"A", 8}, {"X", 9}, {"L", 10}, {"R", 11}, {"L2", 12}, {"R2", 13}, {"L3", 14}, {"R3", 15}};
        static const std::map<string, int> X = {{"a", SDL_CONTROLLER_BUTTON_A}, {"b", SDL_CONTROLLER_BUTTON_B}, {"x", SDL_CONTROLLER_BUTTON_X}, {"y", SDL_CONTROLLER_BUTTON_Y}, {"lb", SDL_CONTROLLER_BUTTON_LEFTSHOULDER}, {"rb", SDL_CONTROLLER_BUTTON_RIGHTSHOULDER},
            {"start", SDL_CONTROLLER_BUTTON_START}, {"back", SDL_CONTROLLER_BUTTON_BACK}, {"ls", SDL_CONTROLLER_BUTTON_LEFTSTICK}, {"rs", SDL_CONTROLLER_BUTTON_RIGHTSTICK}, {"lt", 100 + SDL_CONTROLLER_AXIS_TRIGGERLEFT}, {"rt", 100 + SDL_CONTROLLER_AXIS_TRIGGERRIGHT}, {"rsl", 200}, {"rsr", 201}, {"rsu", 202}, {"rsd", 203}};
        for (auto &b : binds) b.clear();
        std::istringstream in(pad); string t; while (in >> t) { auto e = t.find('='); std::istringstream l(t.substr(e + 1)); string b; while (std::getline(l, b, ',')) binds[R.at(t.substr(0, e))].push_back(X.at(b)); }
    }
    static bool solo;   // a handheld: one player, so any controller will do
    static bool noLt, noRt;   // LCD games: LT is Console's Quick Menu, RT its RT Menu, never the game's
    static vector<int> dirBind[4];   // LCD games: the buttons that press Up, Down, Left, Right in place of the D-pad ("dirs:lcd/<game>" = "UP=dpup DOWN=dpdown LEFT=dpleft RIGHT=b"); empty = the D-pad. The left stick always moves too
    static void bindDirs(const string &d) {
        static const char *K[4] = {"UP", "DOWN", "LEFT", "RIGHT"};
        static const std::map<string, int> X = {{"a", SDL_CONTROLLER_BUTTON_A}, {"b", SDL_CONTROLLER_BUTTON_B}, {"x", SDL_CONTROLLER_BUTTON_X}, {"y", SDL_CONTROLLER_BUTTON_Y}, {"lb", SDL_CONTROLLER_BUTTON_LEFTSHOULDER}, {"rb", SDL_CONTROLLER_BUTTON_RIGHTSHOULDER}, {"start", SDL_CONTROLLER_BUTTON_START}, {"back", SDL_CONTROLLER_BUTTON_BACK},
            {"dpup", SDL_CONTROLLER_BUTTON_DPAD_UP}, {"dpdown", SDL_CONTROLLER_BUTTON_DPAD_DOWN}, {"dpleft", SDL_CONTROLLER_BUTTON_DPAD_LEFT}, {"dpright", SDL_CONTROLLER_BUTTON_DPAD_RIGHT}};   // (never LT / RT: the menus)
        for (auto &v : dirBind) v.clear(); std::istringstream in(d); string t;
        while (in >> t) { auto e = t.find('='); if (e == string::npos) continue; int k = -1; for (int i = 0; i < 4; i++) if (!t.compare(0, e, K[i])) k = i; if (k < 0) continue;
            std::istringstream l(t.substr(e + 1)); string b; while (std::getline(l, b, ',')) if (auto i = X.find(b); i != X.end()) dirBind[k].push_back(i->second); } }
    static bool dirBtn(int p, int k, int pad) { if (dirBind[k].empty()) return btn(p, pad); for (int b : dirBind[k]) if (btn(p, b)) return true; return false; }
    static bool raw(int p, int i) {
        const Uint8 *k = SDL_GetKeyboardState(nullptr); const int T = 14000; bool kb = p == 0; if (solo && !p) p = viaSdl() || !testing ? soloPad() : 0;
        switch (i) {
            case RETRO_DEVICE_ID_JOYPAD_UP: return dirBtn(p, 0, SDL_CONTROLLER_BUTTON_DPAD_UP) || (axis(p, 1) < -T) || (kb && k[SDL_SCANCODE_UP]);
            case RETRO_DEVICE_ID_JOYPAD_DOWN: return dirBtn(p, 1, SDL_CONTROLLER_BUTTON_DPAD_DOWN) || (axis(p, 1) > T) || (kb && k[SDL_SCANCODE_DOWN]);
            case RETRO_DEVICE_ID_JOYPAD_LEFT: return dirBtn(p, 2, SDL_CONTROLLER_BUTTON_DPAD_LEFT) || (axis(p, 0) < -T) || (kb && k[SDL_SCANCODE_LEFT]);
            case RETRO_DEVICE_ID_JOYPAD_RIGHT: return dirBtn(p, 3, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || (axis(p, 0) > T) || (kb && k[SDL_SCANCODE_RIGHT]);
        }
        if (binds[i].empty()) return false;   // not a button of this console
        for (int b : binds[i]) if ((noLt && b == 100 + SDL_CONTROLLER_AXIS_TRIGGERLEFT) || (noRt && b == 100 + SDL_CONTROLLER_AXIS_TRIGGERRIGHT)) continue; else if (b >= 200 ? axis(p, b < 202 ? 2 : 3) * (b & 1 ? 1 : -1) > T : b >= 100 ? axis(p, b - 100) > T : btn(p, b)) return true;
        static const std::map<int, int> K = {{0, SDL_SCANCODE_Z}, {8, SDL_SCANCODE_X}, {1, SDL_SCANCODE_A}, {9, SDL_SCANCODE_S}, {10, SDL_SCANCODE_Q}, {11, SDL_SCANCODE_W}, {3, SDL_SCANCODE_RETURN}, {2, SDL_SCANCODE_BACKSPACE}};
        auto f = K.find(i); return kb && f != K.end() && (k[f->second] || (i == 2 && k[SDL_SCANCODE_RSHIFT]));
    }
    // a press that chose something in a menu is not for the game: each button counts again once it was let go
    static int stale[4]; static SDL_Rect area;   // area: where the picture is on screen
    static void refreshStale() { for (int p = 0; p < 4; p++) for (int i = 0; i < 16; i++) if (stale[p] >> i & 1 && !raw(p, i)) stale[p] &= ~(1 << i); }
    static void ignoreHeld() { for (int &m : stale) m = 0xFFFF; }
    static bool on(int p, int i) { return !(stale[p] >> i & 1) && raw(p, i); }
    static int16_t state(unsigned port, unsigned device, unsigned index, unsigned id) {
        if ((device & 0xFF) == RETRO_DEVICE_ANALOG && port < 4 && index < 2 && id < 2) return axis(solo && !port && !testing ? soloPad() : port, index * 2 + id);
        if ((device & 0xFF) != RETRO_DEVICE_JOYPAD || port > 3) return 0;
        if (id == RETRO_DEVICE_ID_JOYPAD_MASK) { int m = 0; for (int i = 0; i < 16; i++) if (on(port, i)) m |= 1 << i; return (int16_t)m; }
        return on(port, id);
    }
    static void unload() {
        if (!so) return;
        unload_game(); deinit(); if (dev) SDL_CloseAudioDevice(dev); dev = 0;
        if (frame) SDL_DestroyTexture(frame); if (big) SDL_DestroyTexture(big); frame = big = nullptr; maxW = maxH = fw = fh = bigW = bigH = 0;
        dlclose(so); so = nullptr; opts.clear(); out.clear(); rom.clear();
    }
    static bool load(const System &s, const string &file) {
        string lib = APP + "/cores/" + s.core; so = dlopen(lib.c_str(), RTLD_NOW | RTLD_LOCAL); if (!so) { fprintf(stderr, "%s\n", dlerror()); return false; }
#define F(n) n = (decltype(n))dlsym(so, "retro_" #n); if (!n) { fprintf(stderr, "the core lacks retro_" #n "\n"); dlclose(so); so = nullptr; return false; }
        CORE_FUNCS
#undef F
        ramAt = [](int a) { unsigned char *m = (unsigned char *)get_memory_data(RETRO_MEMORY_SYSTEM_RAM); return m && a >= 0 && a < (int)get_memory_size(RETRO_MEMORY_SYSTEM_RAM) ? (int)m[a] : -1; };
        curGame = string(s.id) + "/" + fs::path(file).stem().string(); sysDir = GAMES + "/system"; saveDir = DATA + "/saves/" + s.id; fmt = RETRO_PIXEL_FORMAT_0RGB1555; ended = false; useHandheld(s.id, file); ignoreHeld(); bind(padFor(s).c_str()); { auto d = prefs.find("dirs:" + curGame); bindDirs(isLcd(s) && d != prefs.end() ? d->second : ""); } noLt = isLcd(s); noRt = noLt; solo = s.handheld; pos = 0; lastL = lastR = 0; sumL = sumR = sumN = 0; ratio = 1; gaps = 0;
        if (isLcd(s)) { auto i = prefs.find("nudge:" + curGame); opts["cmtzlcd_nudge"] = i != prefs.end() ? i->second : "0,0"; }   // the segments, lined up by the owner on the HP Retro (its Picture > Line up segments)
        if (const char *o = getenv("CONSOLE_OPTS")) { std::istringstream i(o); string x; while (std::getline(i, x, ';')) { auto q = x.find('='); if (q != string::npos) opts[x.substr(0, q)] = x.substr(q + 1); } }   // to try core options: "name=value;name=value"
        set_environment(env); init(); set_video_refresh(video); set_audio_sample(sample); set_audio_sample_batch(audio); set_input_poll(poll); set_input_state(state);
        retro_system_info si{}; get_system_info(&si); retro_game_info g{}; g.path = file.c_str();
        if (!si.need_fullpath) { std::ifstream f(file, std::ios::binary); rom.assign(std::istreambuf_iterator<char>(f), {}); g.data = rom.data(); g.size = rom.size(); }
        if (!load_game(&g)) { deinit(); dlclose(so); so = nullptr; opts.clear(); return false; }
        get_system_av_info(&av); inRate = av.timing.sample_rate; for (int p = 0; p < 2; p++) set_controller_port_device(p, RETRO_DEVICE_JOYPAD);
        SDL_AudioSpec w{}; w.freq = RATE; w.format = AUDIO_S16SYS; w.channels = 2; w.samples = 512;
        dev = SDL_OpenAudioDevice(nullptr, 0, &w, nullptr, 0); if (dev) SDL_PauseAudioDevice(dev, 0); else fprintf(stderr, "no sound: %s\n", SDL_GetError());
        printf("core %s %s, %.4f fps, %.0f Hz sound, aspect %.3f\n", si.library_name, si.library_version, av.timing.fps, inRate, av.geometry.aspect_ratio);
        return true;
    }
    static bool hhWiz; static unsigned hhWizMask; static float hhAlpha = 1;   // Button Setup (RT Menu): only the button being set is lit (hhWizMask: 1 << its core ids), pulsing (hhAlpha)
    static bool hhLit(const HhButton &b) { static const bool all = getenv("CONSOLE_HH_BUTTONS_ALL") != nullptr; if (hhWiz) return hhWizMask >> b.id & 1; return all || state(0, RETRO_DEVICE_JOYPAD, 0, b.id); }   // (all: every light on, to check where the spots are)
    static void hhLight(const HhButton &b, float fx, float fy, float k) {   // a held button's glow, its spot drawn at fx,fy at scale k
        int x = (int)lroundf(fx), y = (int)lroundf(fy), w = (int)lroundf(b.r.w * k), h = (int)lroundf(b.r.h * k), m = std::max(3, w / 8); const Uint32 glow = hhColor ? hhColor & 0xFFFFFF : 0xFFF3A0, spot = hhColor ? hhColor & 0xFFFFFF : 0xFFFFFF; const int sa = hhColor ? 175 : 120;
        if (b.shape >= 3) { SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND); const float q = std::max(3, h / 8) * .45f, cy = y + h / 2.f, tip = b.shape == 3 ? x : x + w, base = b.shape == 3 ? x + w : x, d = b.shape == 3 ? -1.f : 1.f;   // a triangle on its side: its point left (3) or right (4)
            tri(tip + d * q * 1.6f, cy, base - d * q * .8f, y - q * 1.7f, base - d * q * .8f, y + h + q * 1.7f, col(glow, (int)(90 * (hhWiz ? hhAlpha : 1.f)))); tri(tip, cy, base, y, base, y + h, col(spot, (int)(sa * (hhWiz ? hhAlpha : 1.f)))); return; }
        if (b.shape) { SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND); const float q = m * .45f, cx = x + w / 2.f, tip = b.shape == 1 ? y : y + h, base = b.shape == 1 ? y + h : y, d = b.shape == 1 ? -1.f : 1.f;   // a triangle: its point and its flat side
            tri(cx, tip + d * q * 1.6f, x - q * 1.7f, base - d * q * .8f, x + w + q * 1.7f, base - d * q * .8f, col(glow, (int)(90 * (hhWiz ? hhAlpha : 1.f)))); tri(cx, tip, x, base, x + w, base, col(spot, (int)(sa * (hhWiz ? hhAlpha : 1.f)))); return; }
        box(x - m, y - m, w + 2 * m, h + 2 * m, (std::min(w, h) + 2 * m) / 2, col(glow, (int)(90 * (hhWiz ? hhAlpha : 1.f)))); box(x, y, w, h, std::min(w, h) / 2, col(spot, (int)(sa * (hhWiz ? hhAlpha : 1.f)))); }
    static void hhSides() {   // Full screen + buttons: the handheld's two button circles cut out of its picture, one each side of the game, lit while held
        const float D = std::min(W * .17f, H * .4f), ys = H * .58f; SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        for (int i = 0; i < 2 && i < (int)hhCuts.size(); i++) { const auto &c = hhCuts[i]; const float dx = i ? W - W * .115f : W * .115f, k = D / (2 * c.r); const int N = 72;
            vector<SDL_Vertex> v; v.reserve(N * 3); SDL_Color wc{255, 255, 255, 255};
            auto at = [&](float a) { float ux = c.x + cosf(a) * c.r, uy = c.y + sinf(a) * c.r; return SDL_Vertex{{dx + cosf(a) * c.r * k, ys + sinf(a) * c.r * k}, wc, {ux / hhW, uy / hhH}}; };
            for (int n = 0; n < N; n++) { float a0 = n * 6.2831853f / N, a1 = (n + 1) * 6.2831853f / N; v.push_back({{dx, ys}, wc, {c.x / hhW, c.y / hhH}}); v.push_back(at(a0)); v.push_back(at(a1)); }
            SDL_RenderGeometry(ren, hhTex, v.data(), (int)v.size(), nullptr, 0);
            for (auto &b : hhButtons) { const float bx = b.r.x + b.r.w / 2.f, by = b.r.y + b.r.h / 2.f; if ((bx - c.x) * (bx - c.x) + (by - c.y) * (by - c.y) > c.r * c.r || !hhLit(b)) continue;
                hhLight(b, dx + (b.r.x - c.x) * k, ys + (b.r.y - c.y) * k, k); } } }
    static void draw(int look, int size) {
        if (!frame || !fw) return;
        float shape = av.geometry.aspect_ratio > 0 ? av.geometry.aspect_ratio : fh > 500 ? 4 / 3.f : (float)fw / fh;
        float gw = fw, gh = fh; while (gh > 300) gh /= 2; while (gw > 520) gw /= 2;   // the lines and dots follow the game's own rows; high resolutions count as a normal one
        if (hhTex && hhMode == 2) {   // Full screen + buttons: the game big in the middle, the button circles at the sides
            hhSides(); const float side = W * .22f, bw = W - 2 * side, bh = (float)H; float w = bw, h = w / shape; if (h > bh) { h = bh; w = h * shape; }
            area = {(int)lroundf(W / 2.f - w / 2), (int)lroundf(H / 2.f - h / 2), (int)lroundf(w), (int)lroundf(h)};
            if (looks::draw(frame, fw, fh, gw, gh, area, look, 0)) return;
            SDL_SetTextureScaleMode(frame, SDL_ScaleModeLinear); SDL_Rect sr{0, 0, fw, fh}, d = area; SDL_RenderCopy(ren, frame, &sr, &d); return; }
        if (hhTex) {   // Handheld: the game in the handheld's own screen, the picture as big as the screen allows (Size does not count here)
            const float k = std::min((float)W / hhW, (float)H / hhH), cx = W / 2.f, cy = H / 2.f; SDL_Rect f{(int)lroundf(cx - hhW * k / 2), (int)lroundf(cy - hhH * k / 2), (int)lroundf(hhW * k), (int)lroundf(hhH * k)};
            SDL_RenderCopy(ren, hhTex, nullptr, &f);
            for (auto &b : hhButtons) if (hhLit(b)) hhLight(b, f.x + b.r.x * k, f.y + b.r.y * k, k);
            if (hhDual && hhSrcW == fw && hhSrcH == fh) {   // two screens: each part of the core's picture in its own window of the handheld (nothing drawn over the hinge)
                SDL_SetTextureScaleMode(frame, SDL_ScaleModeLinear); int ax0 = 1 << 30, ay0 = 1 << 30, ax1 = -(1 << 30), ay1 = -(1 << 30);
                for (int i = 0; i < 2; i++) { const SDL_Rect &in = i ? hhIn2 : hhIn; SDL_Rect d{(int)lroundf(f.x + in.x * k), (int)lroundf(f.y + in.y * k), (int)lroundf(in.w * k), (int)lroundf(in.h * k)};
                    SDL_RenderCopy(ren, frame, &hhSrc[i], &d); ax0 = std::min(ax0, d.x); ay0 = std::min(ay0, d.y); ax1 = std::max(ax1, d.x + d.w); ay1 = std::max(ay1, d.y + d.h); }
                area = {ax0, ay0, ax1 - ax0, ay1 - ay0}; return; }
            area = {(int)lroundf(f.x + hhIn.x * k), (int)lroundf(f.y + hhIn.y * k), (int)lroundf(hhIn.w * k), (int)lroundf(hhIn.h * k)};
            if (looks::draw(frame, fw, fh, fw, fh, area, look, 0)) return;
            SDL_Rect sr{0, 0, fw, fh}, d = area; SDL_RenderCopy(ren, frame, &sr, &d); return; }
        area = sizeRect(shape, size, gh);
        if (looks::draw(frame, fw, fh, gw, gh, area, look, 0)) return;
        bool crt = look > 1;   // no such program on this computer: only the plain picture and the lines
        if (fh > 500) {   // already drawn large (LCD.emu's pictures are)
            SDL_SetTextureScaleMode(frame, SDL_ScaleModeLinear);
            SDL_Rect s{0, 0, fw, fh}, d = area; SDL_RenderCopy(ren, frame, &s, &d); return;
        }
        const int kx = 4, ky = 5;
        if (!big || bigW != fw * kx || bigH != fh * ky) {
            if (big) SDL_DestroyTexture(big); bigW = fw * kx; bigH = fh * ky; SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
            big = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, bigW, bigH); SDL_SetTextureBlendMode(big, SDL_BLENDMODE_NONE);
        }
        SDL_SetRenderTarget(ren, big); SDL_Rect s{0, 0, fw, fh}; SDL_RenderCopy(ren, frame, &s, nullptr);
        if (crt) {
            static vector<SDL_Rect> a, b;
            static int madeW; if ((int)a.size() != fh || madeW != bigW) { madeW = bigW; a.clear(); b.clear(); int tv = fh > 300 ? 2 : 1; for (int y = 0; y < fh; y++) { if (y % tv != tv - 1) { a.push_back({0, 0, 0, 0}); b.push_back({0, 0, 0, 0}); continue; } a.push_back({0, y * ky + 5 - tv, bigW, tv}); b.push_back({0, y * ky + 4 - tv, bigW, 1}); } }
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(ren, 0, 0, 0, 130); SDL_RenderFillRects(ren, a.data(), a.size()); SDL_SetRenderDrawColor(ren, 0, 0, 0, 50); SDL_RenderFillRects(ren, b.data(), b.size());
        }
        SDL_SetRenderTarget(ren, nullptr);
        SDL_Rect d = area; SDL_RenderCopy(ren, big, nullptr, &d);
    }
}

// ------------------------------------------------------------------ playing a game
static string stem(const string &file) { return fs::path(file).stem().string(); }   // "tsonic.zip" -> "tsonic"
static string readable(string n) {   // "Legend of Zelda, The (USA).zip" -> "The Legend of Zelda"
    n = stem(n); auto p = std::min(n.find(" ("), n.find(" [")); if (p != string::npos && p > 0) n = n.substr(0, p);
    auto t = n.find(", The"); if (t != string::npos) n = "The " + n.substr(0, t) + n.substr(t + 5);
    return n;
}
static string titleKey(const string &file) {   // "Game & Watch Ball (Japan).zip" and "Game & Watch Ball.jpg" -> "gamewatchball"
    string k; for (unsigned char c : readable(file)) if (c >= 0x80 || isalnum(c)) k += tolower(c); return k; }
static std::map<string, string> listNames(const string &id) {   // assets/names-<id>.txt: "tsonic=Sonic the Hedgehog", for games kept under short names
    std::map<string, string> m; auto f = assetFile("names-" + id + ".txt"); string l; while (std::getline(f, l)) { auto p = l.find('='); if (p != string::npos) m[l.substr(0, p)] = l.substr(p + 1); } return m; }
static bool writeFile(const string &f, const void *d, size_t n) {
    string t = f + ".tmp"; { std::ofstream o(t, std::ios::binary); o.write((const char *)d, n); o.flush(); if (!o) return false; }
    std::error_code e; fs::rename(t, f, e); return !e;
}
static vector<char> readFile(const string &f) { std::ifstream i(f, std::ios::binary); return vector<char>(std::istreambuf_iterator<char>(i), {}); }
static double refresh = 60;
static bool windowed = false;

// ------------------------------------------------------------------ the panel of Settings and of the menu in a game: pages down the side, the choices beside them
struct SetRow { string label, now, help; vector<string> opts; int cur; std::function<void(int)> go; string icon = ""; bool red = false; };   // opts: the choices, all shown; none = a button that does something
struct SetPage { string name; std::function<vector<SetRow>()> rows; };
static bool in(int x, int y, int w, int h);
static SDL_Color tintOf(const System &s) { return {(Uint8)((s.color >> 16 & 255) * .8f), (Uint8)((s.color >> 8 & 255) * .8f), (Uint8)((s.color & 255) * .8f), 255}; }
static void tri(float x1, float y1, float x2, float y2, float x3, float y3, SDL_Color c) { SDL_Vertex v[3] = {{{x1, y1}, c, {}}, {{x2, y2}, c, {}}, {{x3, y3}, c, {}}}; SDL_RenderGeometry(ren, nullptr, v, 3, nullptr, 0); }
static void ring(float x, float y, float r, float t, float from, float to, SDL_Color c) {   // a part of a circle, in turns; t = how thick
    vector<SDL_Vertex> v; vector<int> k; const int n = 40; for (int i = 0; i <= n; i++) { float a = (from + (to - from) * i / n) * 6.2831853f; for (float q : {r - t / 2, r + t / 2}) v.push_back({{x + q * cosf(a), y + q * sinf(a)}, c, {}}); if (i < n) for (int d : {0, 1, 2, 1, 2, 3}) k.push_back(i * 2 + d); }
    SDL_RenderGeometry(ren, nullptr, v.data(), v.size(), k.data(), k.size()); }
static void icon(const string &n, int x, int y, SDL_Color c) {   // drawn, as the font has none; any other name is written as it is
    const float u = dp(1), X = x, Y = y;
    if (n == "play") tri(X - 8 * u, Y - 12 * u, X - 8 * u, Y + 12 * u, X + 13 * u, Y, c);
    else if (n == "save" || n == "load") { float d = n == "save" ? 1 : -1; box(x - dp(3), y - dp(n == "save" ? 13 : 3), dp(6), dp(12), 0, c); tri(X - 10 * u, Y - (d > 0 ? 2 : 2) * u, X + 10 * u, Y - 2 * u, X, Y + (d > 0 ? 8 : -13) * u, c); box(x - dp(12), y + dp(11), dp(24), dp(4), dp(1), c); }
    else if (n == "reset") { ring(X, Y, 10 * u, 4 * u, .02f, .8f, c); tri(X + 1 * u, Y - 17 * u, X + 1 * u, Y - 3 * u, X + 11 * u, Y - 10 * u, c); }
    else if (n == "genre") for (int i = 0; i < 4; i++) box(x - dp(11) + i % 2 * dp(12), y - dp(11) + i / 2 * dp(12), dp(10), dp(10), dp(2), c);
    else if (n == "keys") { for (int r = 0; r < 2; r++) for (int k = 0; k < 4; k++) box(x - dp(13) + k * dp(7), y - dp(8) + r * dp(7), dp(5), dp(5), dp(1), c); box(x - dp(8), y + dp(6), dp(16), dp(4), dp(1), c); }
    else if (n == "live") { box(x - dp(14), y - dp(11), dp(28), dp(19), dp(3), c); box(x - dp(11), y - dp(8), dp(22), dp(13), dp(1), col(0x14171F)); box(x - dp(7), y + dp(11), dp(14), dp(3), dp(1), c); }
    else text(n, x, y - dp(1), 28, c, true, 1); }
struct Panel { vector<SetPage> pages; SDL_Color tint; std::function<void(int, int, int)> top; int page = 0, row = 0; bool right = false; };   // top(x, y, w): what stands above the pages
static int panel(Panel &P, vector<SetRow> &r, int &val, const string &note, int alpha = 255) {   // one frame: moves, draws; returns the row to carry out (r[it].go(val)) or -1
    const int px = dp(32), py = dp(80), pw = dp(270), rx = px + pw + dp(20), rw = W - rx - dp(32), ph = H - py - dp(52), pad = dp(28), tabs = py + dp(214); auto &pages = P.pages; int &page = P.page, &row = P.row; bool &right = P.right; const SDL_Color dark = col(0x24272F), tint = P.tint;
    r = pages[page].rows(); row = std::clamp(row, 0, (int)r.size() - 1); int fire = -1; val = 0;
    if (!right) { if (act[UP] && page) page--, row = 0; else if (act[DOWN] && page + 1 < (int)pages.size()) page++, row = 0; else if (act[OK] || act[RIGHT]) { r = pages[page].rows(); if (r.size() == 1 && r[0].opts.empty()) { row = 0; fire = 0; memset(act, 0, sizeof act); return fire; } right = true; } r = pages[page].rows(); }   // a page that is one button (Buttons) does it at once
    else { if (act[UP] && row) row--; if (act[DOWN] && row + 1 < (int)r.size()) row++; int n = r[row].opts.size();
        if (!n) { if (act[OK]) fire = row; else if (act[LEFT] && pages.size() > 1) right = false; }
        else if (act[LEFT]) { if (r[row].cur > 0) { fire = row; val = r[row].cur - 1; } else if (pages.size() > 1) right = false; } else if (act[RIGHT]) { if (r[row].cur + 1 < n) { fire = row; val = r[row].cur + 1; } } else if (act[OK]) { fire = row; val = (r[row].cur + 1) % n; } }
    box(px, py, pw, ph, dp(20), col(0x14171F, alpha)); box(rx, py, rw, ph, dp(20), col(0x14171F, alpha)); P.top(px, py, pw);
    for (int i = 0; i < (int)pages.size(); i++) {
        int x = px + dp(16), y = tabs + i * dp(pages.size() > 7 ? 46 : pages.size() > 6 ? 51 : pages.size() > 5 ? 59 : 62), w = pw - dp(32), h = dp(pages.size() > 7 ? 41 : pages.size() > 6 ? 45 : pages.size() > 5 ? 51 : 52); bool on = i == page; if (on && !right) box(x - dp(3), y - dp(3), w + dp(6), h + dp(6), dp(17), col(0xE8B923)); if (on) box(x, y, w, h, dp(14), tint);
        text(pages[i].name, x + dp(20), y + h / 2, 19, col(on ? 0xFFFFFF : 0xB8C0D0), on); text("›", x + w - dp(20), y + h / 2 - dp(2), 24, col(on ? 0xFFFFFF : 0x5A6275), true, 1);
        if (in(x, y, w, h)) { page = i; row = 0; right = true; fire = -1; r = pages[page].rows(); tapped = false; }
    }
    text(pages[page].name, rx + pad, py + dp(36), 24, col(0xFFFFFF), true); int y = py + dp(70), all = 0; for (auto &q : r) all += dp(q.opts.empty() ? 96 : q.opts.size() > 6 ? 137 : 94); const bool props = pages[page].name == "Properties", low = props || all > ph - dp(116); const int bh = dp(low ? 66 : 84), bi = dp(low ? 44 : 48);
    for (int i = 0; i < (int)r.size(); i++) {
        const SetRow &q = r[i]; int n = q.opts.size(), per = n > 6 ? (n + 1) / 2 : n, h = n ? dp(82) + (n > per ? dp(43) : 0) : bh, x = rx + dp(16), w = rw - dp(32); bool on = right && i == row; if (on) { box(x - dp(3), y - dp(3), w + dp(6), h + dp(6), dp(17), col(0xE8B923)); box(x, y, w, h, dp(14), col(0x1E2430)); }
        if (n) {
            text(q.label, x + dp(14), y + dp(19), 16, col(0xF2F4F8), true); if (!q.now.empty()) text(q.now, x + w - dp(14), y + dp(19), 14, col(0x8A93A6), false, 2, w / 2);
            int g = dp(8), cw = (w - dp(24) - g * (per - 1)) / per;
            for (int k = 0; k < n; k++) { int cx = x + dp(12) + k % per * (cw + g), cy = y + dp(36) + k / per * dp(43), ch = dp(37); bool sel = k == q.cur; box(cx, cy, cw, ch, dp(10), sel ? tint : dark); text(q.opts[k], cx + cw / 2, cy + ch / 2, 15, col(sel ? 0xFFFFFF : 0x98A1B3), sel, 1, cw - dp(10)); if (in(cx, cy, cw, ch)) { row = i; right = true; fire = i; val = k; } }
        } else {
            if (!on) box(x, y, w, h, dp(14), dark); box(x + dp(16), y + (h - bi) / 2, bi, bi, dp(14), q.red ? col(0xB3261E) : tint); icon(q.icon, x + dp(16) + bi / 2, y + h / 2, col(0xFFFFFF));
            text(q.label, x + dp(82), y + dp(low ? 22 : 30), low ? 17 : 19, col(q.red ? 0xFF8A80 : 0xFFFFFF), true); text(q.help, x + dp(82), y + dp(low ? 45 : 57), props ? 15 : 14, col(props ? 0xE8B923 : 0x98A1B3), false, 0, w - dp(130)); text("›", x + w - dp(24), y + h / 2 - dp(2), 26, col(0xE8B923), true, 1); if (in(x, y, w, h)) { row = i; right = true; fire = i; }
        }
        y += h + dp(12);
    }
    if (right && row < (int)r.size() && !r[row].opts.empty()) text(r[row].help, rx + rw / 2, py + ph - (note.empty() ? dp(28) : dp(40)), 14, col(0xB8C0D0), false, 1, rw - dp(30));
    if (!note.empty()) text(note, rx + rw / 2, py + ph - dp(17), 13, col(0x8A93A6), false, 1);
    return fire < (int)r.size() ? fire : -1;
}
// ------------------------------------------------------------------ Buttons: which Xbox button does what, one choice for each console ("pad:lcd=B=a A=b ..." in the settings file, written as in SYSTEMS)
static vector<std::pair<string, vector<string>>> padList(const string &pad) { vector<std::pair<string, vector<string>>> r; std::istringstream in(pad); string t, b; while (in >> t) { auto e = t.find('='); if (e == string::npos) continue; r.push_back({t.substr(0, e), {}}); std::istringstream l(t.substr(e + 1)); while (std::getline(l, b, ',')) r.back().second.push_back(b); } return r; }
static string padText(const vector<std::pair<string, vector<string>>> &p) { string r; for (auto &f : p) { r += (r.empty() ? "" : " ") + f.first + "="; for (size_t i = 0; i < f.second.size(); i++) r += (i ? "," : "") + f.second[i]; } return r; }
static const std::map<string, string> XBOX = {{"a", "A"}, {"b", "B"}, {"x", "X"}, {"y", "Y"}, {"lb", "LB"}, {"rb", "RB"}, {"lt", "LT"}, {"rt", "RT"}, {"start", "Menu"}, {"back", "View"}};   // those that can be chosen: the sticks' clicks open our own menu
static string padKey(const System &s) { return !curGame.empty() && curGame.rfind(string(s.id) + "/", 0) == 0 ? "pad:" + curGame : string("pad:") + s.id; }   // this game's own buttons
static string padFor(const System &s) {   // the owner's choice for this game, else for this console, or the usual one if there is none or it does not fit this console (any more)
    auto i = prefs.find(padKey(s)); if (i == prefs.end()) i = prefs.find(string("pad:") + s.id); if (i == prefs.end()) return s.pad; auto usual = padList(s.pad), mine = padList(i->second); if (usual.size() != mine.size()) return s.pad;
    for (size_t k = 0; k < usual.size(); k++) { if (usual[k].first != mine[k].first) return s.pad; const bool xb = std::all_of(usual[k].second.begin(), usual[k].second.end(), [](auto &u) { return XBOX.count(u) > 0; }); if (xb ? mine[k].second.empty() : usual[k].second.size() != mine[k].second.size()) return s.pad; for (size_t j = 0; j < mine[k].second.size(); j++) { auto &m = mine[k].second[j]; if (xb ? !XBOX.count(m) : usual[k].second[j] != m) return s.pad; } } return i->second; }   // a job may have more Xbox buttons than usual (Apollo 13: Capture on A and B)
static void swapPad(const System &s, const string &was, const string &now) {   // the two buttons change places everywhere, so every job keeps a button
    auto p = padList(padFor(s)); for (auto &f : p) for (auto &b : f.second) b = b == was ? now : b == now ? was : b;
    string t = padText(p); if (t == padText(padList(s.pad)) && !prefs.count(string("pad:") + s.id)) prefs.erase(padKey(s)); else prefs[padKey(s)] = t; savePrefs(); }   // kept for this game only
static string jobName(const System &s, const string &fn) {   // what the console calls it
    static const std::map<string, const char *> JOBS = {{"lcd", "START=Start / Game A"}, {"lcdsim", "START=Start"}};
    auto i = JOBS.find(s.id); if (i != JOBS.end()) { string l = string(" ") + i->second, k = " " + fn + "="; size_t p = l.find(k); if (p != string::npos) { p += k.size(); size_t e = l.find('=', p); return l.substr(p, e == string::npos ? e : l.rfind(' ', e) - p); } }
    for (auto &f : padList(s.pad)) if (f.first == fn) for (auto &b : f.second) if (XBOX.count(b)) return b == "start" ? "Start" : b == "back" ? "Select" : "The game's " + XBOX.at(b) + " button";   // no name of its own: called after its usual button
    return fn; }
static void buttonsBox(const System &s) {   // the list; choose one, then press the button it should have
    int sel = 0, wait = 0; Uint32 until = 0; string was; bool changed = false; memset(act, 0, sizeof act); tapped = false;
    auto heldNow = [&]() -> string { for (int p = 0; p < std::max(1, (int)pads.size()); p++) for (auto &x : XBOX) { const string &n = x.first; if (n == "lt" || n == "rt" ? axis(p, n == "lt" ? SDL_CONTROLLER_AXIS_TRIGGERLEFT : SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000
        : btn(p, SDL_GameControllerGetButtonFromString(n == "lb" ? "leftshoulder" : n == "rb" ? "rightshoulder" : n.c_str()))) return n; } return ""; };
    while (!quitApp) {
        input(); runTest(); auto map = padList(padFor(s)); vector<int> rows; for (size_t i = 0; i < map.size(); i++) for (auto &b : map[i].second) if (XBOX.count(b)) { rows.push_back(i); break; }
        auto first = [&](int r) { for (auto &b : map[rows[r]].second) if (XBOX.count(b)) return b; return string(); };
        const int n = rows.size(), tall = (n + 1) / 2, w = dp(900), rh = dp(58), h = dp(150) + tall * rh, x = (W - w) / 2, y = (H - h) / 2; int go = -1;
        if (wait) {   // 1 = until what chose it is let go, 2 = the next press counts
            string now = heldNow(); if (wait == 1 && now.empty()) wait = 2; else if (wait == 2 && !now.empty()) { if (now != was) { swapPad(s, was, now); changed = true; } wait = 3; } else if (wait == 3 && now.empty()) wait = 0;
            if (wait && wait < 3 && (SDL_GetTicks() > until || act[MENU] || tapped)) wait = 0; if (wait == 0) memset(act, 0, sizeof act), tapped = false;
        } else {
            if (act[BACK] || act[MENU]) break; if (act[FIND] && padFor(s) != s.pad) { if (prefs.count(string("pad:") + s.id)) prefs[padKey(s)] = s.pad; else prefs.erase(padKey(s)); savePrefs(); changed = false; toast("Buttons are back to normal"); }   // X
            if (act[UP] && sel > 1) sel -= 2; if (act[DOWN] && sel + 2 < n) sel += 2; if (act[LEFT] && sel % 2) sel--; if (act[RIGHT] && sel % 2 == 0 && sel + 1 < n) sel++; if (act[OK]) go = sel; }
        background(); box(x - 1, y - 1, w + 2, h + 2, dp(22), col(0x2A3140)); box(x, y, w, h, dp(22), col(0x121620)); text(string("Buttons  ·  ") + s.name, x + dp(28), y + dp(38), 24, col(0xF2F4F8), true, 0, w - dp(120));
        int cx = x + w - dp(62), cy = y + dp(18); box(cx, cy, dp(44), dp(40), dp(10), col(0x3A4356)); text("×", cx + dp(22), cy + dp(18), 26, col(0xFFFFFF), true, 1); if (!wait && in(cx, cy, dp(44), dp(40))) break;
        for (int i = 0; i < n; i++) {
            const int bw = (w - dp(68)) / 2, bx = x + dp(24) + i % 2 * (bw + dp(20)), by = y + dp(76) + i / 2 * rh, bh = rh - dp(10); bool on = i == sel; string now; for (auto &b : map[rows[i]].second) if (XBOX.count(b)) now += (now.empty() ? "" : " or ") + XBOX.at(b);
            if (on) box(bx - dp(3), by - dp(3), bw + dp(6), bh + dp(6), dp(15), col(0xE8B923)); box(bx, by, bw, bh, dp(12), col(on ? 0x222C3E : 0x1A1F2B)); bool ask = on && (wait == 1 || wait == 2);
            text(jobName(s, map[rows[i]].first), bx + dp(18), by + bh / 2, 17, col(0xF2F4F8), true, 0, bw - dp(190)); text(ask ? "Press a button…" : now, bx + bw - dp(18), by + bh / 2, 17, col(0xE8B923), true, 2, dp(165));
            if (!wait && in(bx, by, bw, bh)) go = sel = i; }
        text(wait ? "Press the button you want on the controller. The two change places." : padFor(s) != s.pad ? (curGame.empty() ? "A = change   ·   X = back to normal   ·   B = done   ·   for every game of this console" : "A = change   ·   X = back to normal   ·   B = done   ·   only for this game") : (curGame.empty() ? "A = change   ·   B = done   ·   for every game of this console" : "A = change   ·   B = done   ·   only for this game"), W / 2, y + h - dp(30), 15, col(0x98A1B3), false, 1);
        if (go >= 0) { was = first(go); wait = 1; until = SDL_GetTicks() + 8000; } drawToast(); present(); trimTexts(); }
    if (changed) toast("Buttons saved"); memset(act, 0, sizeof act); tapped = false; }
static vector<SetRow> buttonRows(const System &s, std::function<void()> used) {   // used: the game that is running takes them over
    vector<SetRow> r;   // (Swap A and B and Back to normal are gone from here: X on the list puts them back to normal)
    r.push_back({"Change the buttons", "", "See what each one does and give it another.", {}, 0, [&s, used](int) { buttonsBox(s); used(); }, "keys"});
    return r; }

static string settings(const System &s, const string &file, const string &name, const string &open = "");
static int genreRound = 0;   // goes up each time something about a game is changed: the shelf sorts again
static vector<SetRow> propRows(const System &s, const string &file, string &title);
static string prop(const char *what, const System &s, const string &file);
static string fileNote(const System &s, const string &file) { std::error_code e; double n = fs::file_size(file, e); char b[32] = ""; if (!e) snprintf(b, sizeof b, n < 1e6 ? "%.0f KB" : n < 1e9 ? "%.0f MB" : "%.1f GB", n < 1e6 ? std::max(1., n / 1e3) : n < 1e9 ? n / 1e6 : n / 1e9); return string(s.name) + "   ·   " + fs::path(file).filename().string() + (*b ? string("   ·   ") + b : ""); }
static bool header(const string &tag, Uint32 color, const string &right, bool back);
static bool wipBox(const System &s, const string &file) {   // assets/wip-lcd.txt: "trunnjmp=614,276,350,262" = an LCD game not playable yet, and where the screen is in its picture; its page instead of the game (assets/wip-lcd/<game>.png the handheld, <game>-screen.png its screen, <game>.txt what is known)
    if (!isLcd(s)) return false; const string me = stem(file) + "="; SDL_Rect sr{}; bool wip = false; { std::ifstream f(APP + "/assets/wip-lcd.txt"); string l; while (std::getline(f, l)) if (!l.compare(0, me.size(), me)) { wip = true; sscanf(l.c_str() + me.size(), "%d,%d,%d,%d", &sr.x, &sr.y, &sr.w, &sr.h); } }
    if (!wip) return false;
    const string d = APP + "/assets/wip-lcd/" + stem(file); string name = stem(file); { auto n = listNames(s.id); if (auto k = n.find(name); k != n.end()) name = k->second; }
    vector<string> notes; { std::ifstream f(d + ".txt"); string l; while (std::getline(f, l)) notes.push_back(l); }
    int iw = 0, ih = 0; if (SDL_Surface *a = IMG_Load((d + ".png").c_str())) { iw = a->w; ih = a->h; SDL_FreeSurface(a); }
    const int pw = (int)(W * .47f), ph = (int)(H * .7f), px = dp(30); Tex pic = loadPic(d + ".png", pw, ph, 0, false); const float k = iw ? (float)pic.w / iw : 1; const int py = (H - pic.h) / 2 + dp(20);
    Tex scr = loadPic(d + "-screen.png", std::max(1, (int)lroundf(sr.w * k)), std::max(1, (int)lroundf(sr.h * k)), 0, true);
    const int tx = px + pw + dp(30), tw = W - tx - dp(30), fs = 15; vector<string> lines;   // the notes, wrapped to the width
    for (size_t i = 0; i < notes.size(); i++) { if (notes[i].empty()) { lines.push_back(""); continue; } std::istringstream ws(notes[i]); string wd, cur; while (ws >> wd) { string t = cur.empty() ? wd : cur + " " + wd; if (!cur.empty() && textW(t, dp(fs), false) > tw) { lines.push_back(cur); cur = wd; } else cur = t; } if (!cur.empty()) lines.push_back(cur); }
    memset(act, 0, sizeof act); tapped = false; int scroll = 0, full = 0; for (auto &l : lines) full += l.empty() ? dp(10) : dp(21);   // the notes scroll with Up / Down when they do not fit
    while (!quitApp) {
        input(); runTest(); if (act[BACK] || act[DEL] || act[MENU] || act[OK] || tapped) break;
        { const int room = H - dp(60) - (dp(112) + dp(68)), most = std::max(0, full - room); if (act[DOWN]) scroll = std::min(most, scroll + dp(105)); if (act[UP]) scroll = std::max(0, scroll - dp(105)); }
        background(); if (header(s.tag, s.color, "Not playable yet", true)) break;
        if (pic.t) { SDL_Rect r{px, py, pic.w, pic.h}; SDL_RenderCopy(ren, pic.t, nullptr, &r); }
        if (scr.t) { SDL_Rect r{px + (int)lroundf(sr.x * k), py + (int)lroundf(sr.y * k), scr.w, scr.h}; SDL_RenderCopy(ren, scr.t, nullptr, &r); }   // the printed screen, no segments: there is no game to draw them yet
        int y = dp(112); text(name, tx, y, 26, col(0xE8B923), true, 0, tw); y += dp(34); text("Not playable yet: no ROM of it is known", tx, y, 16, col(0xF2F4F8), true, 0, tw); y += dp(34);
        { const int top = y; y -= scroll; for (auto &l : lines) { if (!l.empty() && y >= top - dp(4) && y < H - dp(60)) text(l, tx, y, fs, col(0xB8C0D0), false, 0, tw); y += l.empty() ? dp(10) : dp(21); } }
        text(full > H - dp(60) - dp(180) ? "Up / Down = scroll      B = back" : "B = back", W / 2, H - dp(24), 15, col(0x8A93A6), false, 1); drawToast(); present(); trimTexts();
    }
    if (pic.t) SDL_DestroyTexture(pic.t); if (scr.t) SDL_DestroyTexture(scr.t); memset(act, 0, sizeof act); tapped = false; return true;
}
static void play(const System &s, const string &file) {
    if (wipBox(s, file)) return;   // not playable yet: its page, never the core
    string base = fs::path(file).stem().string(), title = readable(fs::path(file).filename().string()); { auto n = listNames(s.id); auto k = n.find(base); if (k != n.end()) title = k->second; } if (string n = prop("name:", s, file); !n.empty()) title = n;
    string saves = DATA + "/saves/" + s.id, states = DATA + "/states/" + s.id; fs::create_directories(saves); fs::create_directories(states);
    if (!core::load(s, file)) { toast("Could not start " + title); return; }
    // the game's own save (battery): read now, written whenever it changes
    string sramFile = saves + "/" + base + ".srm"; vector<char> saved;
    { char *p = (char *)core::get_memory_data(RETRO_MEMORY_SAVE_RAM); size_t n = core::get_memory_size(RETRO_MEMORY_SAVE_RAM); if (p && n) { auto d = readFile(sramFile); if (d.size() == n) memcpy(p, d.data(), n); saved.assign(p, p + n); } }
    auto keepSram = [&] {
        char *p = (char *)core::get_memory_data(RETRO_MEMORY_SAVE_RAM); size_t n = core::get_memory_size(RETRO_MEMORY_SAVE_RAM);
        if (p && n && (saved.size() != n || memcmp(saved.data(), p, n))) { saved.assign(p, p + n); if (!writeFile(sramFile, p, n)) toast("Could not write the save file"); }
    };
    int frames = 0, shown = 0, late = 0, total = 0; float fps = 0; double owed = 0, worst = 0; bool done = false, bothWas = false, paused = false;
    int look = lookOf(s, file), size = sizeOf(s, file);
    const string slot1 = states + "/" + base + ".state1"; int count = 0; Uint32 countAt = 0; string countWhat;   // count: the 3-2-1 before a loaded save plays (B skips it)
    auto quickSave = [&] { size_t n = core::serialize_size(); vector<char> b(n); bool ok = n && core::serialize(b.data(), n) && writeFile(slot1, b.data(), n); toast(ok ? "Quick saved" : "Could not save"); };   // Quick save: always the one quick slot (state1), never named on screen
    auto loadState = [&](int sl, const string &what) {   // loads, then holds the game still for 3-2-1
        auto b = readFile(states + "/" + base + ".state" + std::to_string(sl)); if (b.empty()) { toast(what == "quick save" ? "No quick save yet" : "Nothing saved in slot " + std::to_string(sl) + " yet"); return false; }
        bool ok = core::unserialize(b.data(), b.size()); if (!ok) { toast("Could not load that save"); return false; }
        count = 3; countAt = SDL_GetTicks(); countWhat = what; paused = true; core::ignoreHeld(); for (int i = 0; i < 4; i++) core::step(); if (core::dev) SDL_PauseAudioDevice(core::dev, 1); return true; };   // one frame, nothing held: the loaded moment shows behind the 3-2-1
    Uint32 fpsAt = SDL_GetTicks(); Uint64 last = SDL_GetPerformanceCounter(); const double freq = SDL_GetPerformanceFrequency(); core::volume = pref("volume", 100);
    // LCD games have no pause menu: LT (or the Xbox button, a stick pressed in, View + Menu together, Esc) opens the Quick Menu, RT (or Tab) the RT Menu
    // How to Play (Tiger LCD games): RT pauses the game and shows assets/howto-lcd/<game>.txt (first line the title, a blank line a new paragraph, "- " a bullet, "Heading:" a small heading); a small tag at the top says so
    bool howto = false, rtWas = true, ltOpen = false, ltWas = true; int howScroll = 0, ltRow = 0;   // ltOpen: the LT Save / Load menu (LCD games)
    bool rtOpen = false, sndOpen = false; int rtRow = 0, sndRow = 0;   // rtOpen: the RT Menu (every LCD game): How to Play, Button Setup, Sound; sndOpen: its Sound panel
    struct HowLine { int kind; string t; }; vector<HowLine> how;   // kind 0 title, 1 text, 2 bullet, 3 heading, 4 gap
    auto howLoad = [&] { how.clear(); std::ifstream f(isLcdSim(s) ? lcdsimFile(fs::path(file).stem().string(), "howto.txt") : APP + "/assets/howto-lcd/" + fs::path(file).stem().string() + ".txt"); string l; bool first = true;
        while (std::getline(f, l)) { while (!l.empty() && (l.back() == '\r' || l.back() == ' ' || l.back() == '\t')) l.pop_back(); size_t a = l.find_first_not_of(" \t"); l = a == string::npos ? "" : l.substr(a);
            if (first) { if (!l.empty()) { how.push_back({0, l}); first = false; } continue; }
            if (l.empty()) { if (how.back().kind != 4) how.push_back({4, ""}); continue; }
            if (l.rfind("- ", 0) == 0) how.push_back({2, l.substr(2)}); else if (l.back() == ':') how.push_back({3, l}); else if (how.back().kind == 1) how.back().t += " " + l; else how.push_back({1, l}); } };   // the lines of one paragraph run on
    auto ltHit = [&] { bool now = false; for (int p = 0; p < std::max(1, (int)pads.size()); p++) now |= axis(p, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000; bool hit = now && !ltWas; ltWas = now; return hit; };
    auto rtHit = [&] { bool now = false; for (int p = 0; p < std::max(1, (int)pads.size()); p++) now |= axis(p, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000; bool hit = (now && !rtWas) || act[RTKEY]; rtWas = now; return hit; };   // (Tab on a keyboard: Windows' own addition)
    auto howWrap = [&](const string &t, int px, int maxW) { vector<string> out; std::istringstream in(t); string w, line; while (in >> w) { string n = line.empty() ? w : line + " " + w; if (!line.empty() && textW(n, px, false) > maxW) { out.push_back(line); line = w; } else line = n; } if (!line.empty()) out.push_back(line); return out; };
    auto howDraw = [&] {
        shade(205); const int pw = std::min(W - dp(60), dp(900)), ph = H - dp(70), x = (W - pw) / 2, y = dp(35), pad = dp(40), top = y + dp(106), bot = y + ph - dp(54), bw = pw - 2 * pad; const bool none = how.size() <= 1;
        box(x, y, pw, ph, dp(22), col(0x0B0D12, 240));
        text("How to Play", x + pad, y + dp(34), 14, col(0xE8B923), true); text("Paused", x + pw - pad, y + dp(34), 14, col(0x8A93A6), false, 2);
        text(!how.empty() ? how[0].t : title, x + pad, y + dp(68), 26, col(0xFFFFFF), true, 0, bw);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND); SDL_SetRenderDrawColor(ren, 0x2A, 0x31, 0x40, 255); SDL_Rect sep{x + pad, y + dp(94), bw, std::max(1, dp(1))}; SDL_RenderFillRect(ren, &sep);
        struct Row { int kind; string t; int h; }; vector<Row> rows; if (none) rows.push_back({1, "How-to-play coming soon.", dp(30)});
        for (auto &h : how) { if (h.kind == 0) continue; if (h.kind == 4) { rows.push_back({4, "", dp(12)}); continue; } if (h.kind == 3) { rows.push_back({3, h.t, dp(32)}); continue; }
            auto ls = howWrap(h.t, dp(17), h.kind == 2 ? bw - dp(26) : bw - dp(10)); for (size_t i = 0; i < ls.size(); i++) rows.push_back({h.kind == 2 && i ? 5 : h.kind, ls[i], dp(27)}); }   // 5: a bullet's next line
        int total = 0; for (auto &r : rows) total += r.h; const int view = bot - top, maxScroll = std::max(0, total - view); howScroll = std::clamp(howScroll, 0, maxScroll);
        SDL_Rect clip{x, top, pw, view}; SDL_RenderSetClipRect(ren, &clip); int cy = top - howScroll;
        for (auto &r : rows) { const int mid = cy + r.h / 2; if (cy + r.h > top && cy < bot) {
                if (r.kind == 3) text(r.t, x + pad, mid + dp(3), 15, col(0xE8B923), true);
                else if (r.kind == 2 || r.kind == 5) { if (r.kind == 2) box(x + pad + dp(4), mid - dp(4), dp(8), dp(8), dp(4), col(0xE8B923)); text(r.t, x + pad + dp(26), mid, 17, col(0xE6E9EF)); }
                else if (r.kind == 1) text(r.t, none ? W / 2 : x + pad, mid, 17, col(0xE6E9EF), false, none ? 1 : 0); }
            cy += r.h; }
        SDL_RenderSetClipRect(ren, nullptr);
        if (maxScroll > 0) { const int kh = std::max(dp(30), view * view / total), ky = top + (view - kh) * howScroll / maxScroll; box(x + pw - dp(20), top, dp(6), view, dp(3), col(0x2A3140)); box(x + pw - dp(20), ky, dp(6), kh, dp(3), col(0xE8B923)); }
        text(maxScroll > 0 ? "Up / Down = scroll   ·   RT or B = back to the game" : "RT or B = back to the game", W / 2, y + ph - dp(26), 14, col(0xB8C0D0), false, 1); };
    auto cornerTag = [&](const string &key, const string &label, bool right) {   // a small tag in a top corner, beside the game; above it when there is no room beside (no corner buttons show while playing)
        const int bw = textW(key, dp(12), true) + dp(12), tw = textW(label, dp(13), false), w = bw + tw + dp(22), h = dp(26); const SDL_Rect a = core::area; int x = right ? W - w - dp(14) : dp(14), y = dp(12);
        if ((right ? a.x + a.w > W - w - dp(24) : a.x < w + dp(24)) && a.y >= h + dp(16)) { x = right ? a.x + a.w - w : a.x; y = (a.y - h) / 2; }
        box(x, y, w, h, dp(9), col(0x0B0D12, 160)); box(x + dp(4), y + dp(4), bw, h - dp(8), dp(6), col(0xE8B923, 220)); text(key, x + dp(4) + bw / 2, y + h / 2, 12, col(0x0B0D12), true, 1); text(label, x + dp(4) + bw + dp(8), y + h / 2, 13, col(0xE6E9EF, 210)); };
    auto ltDraw = [&] {   // the LT menu: a title, then Resume, Quick Save, Quick Load, Reset, Exit (in red) (the owner wants nothing else on it); the only in-game menu of LCD games
        shade(150); const int pw = dp(380), rh = dp(58), ph = dp(70) + 5 * rh + dp(14), x = (W - pw) / 2, y = (H - ph) / 2; box(x, y, pw, ph, dp(20), col(0x0B0D12, 240));
        text("Quick Menu", W / 2, y + dp(36), 20, col(0xFFFFFF), true, 1);
        static const char *ROWS[5] = {"Resume", "Quick Save", "Quick Load", "Reset", "Exit"};
        for (int i = 0; i < 5; i++) { const int ry = y + dp(64) + i * rh, bh = rh - dp(8); const bool on = ltRow == i, red = i == 4; box(x + dp(16), ry, pw - dp(32), bh, dp(12), col(on ? (red ? 0xB3261E : 0x2F62D8) : 0x171C27));   // Exit: red, as Quit to menu
            text(ROWS[i], W / 2, ry + bh / 2, 18, col(red && !on ? 0xFF8A80 : 0xFFFFFF), on, 1); } };
    auto soundRows = [&] { return vector<SetRow>{{"Volume", "for every console", "How loud the games are.", {"Off", "20%", "40%", "60%", "80%", "100%"}, std::clamp(pref("volume", 100) / 20, 0, 5), [](int v) { setPref("volume", v * 20); core::volume = v * 20; }}}; };   // the pause menu's Sound page, and the RT Menu's Sound
    auto rtDraw = [&] {   // the RT menu (LCD games): a title, then How to Play, Button Setup, Sound (as the LT menu: nothing else on it)
        shade(150); const int pw = dp(380), rh = dp(58), ph = dp(70) + 3 * rh + dp(14), x = (W - pw) / 2, y = (H - ph) / 2; box(x, y, pw, ph, dp(20), col(0x0B0D12, 240));
        text("RT Menu", W / 2, y + dp(36), 20, col(0xFFFFFF), true, 1);
        static const char *ROWS[3] = {"How to Play", "Button Setup", "Sound"};
        for (int i = 0; i < 3; i++) { const int ry = y + dp(64) + i * rh, bh = rh - dp(8); const bool on = rtRow == i; box(x + dp(16), ry, pw - dp(32), bh, dp(12), col(on ? 0x2F62D8 : 0x171C27));
            text(ROWS[i], W / 2, ry + bh / 2, 18, col(0xFFFFFF), on, 1); } };
    auto sndDraw = [&] {   // the RT Menu's Sound: the pause menu's Sound rows, Left / Right change them
        auto r = soundRows(); shade(150); const int pw = dp(480), rh = dp(62), ph = dp(70) + (int)r.size() * rh + dp(56), x = (W - pw) / 2, y = (H - ph) / 2; box(x, y, pw, ph, dp(20), col(0x0B0D12, 240));
        text("Sound", W / 2, y + dp(36), 20, col(0xFFFFFF), true, 1);
        for (int i = 0; i < (int)r.size(); i++) { const int ry = y + dp(64) + i * rh, bh = rh - dp(8); const bool on = sndRow == i; box(x + dp(16), ry, pw - dp(32), bh, dp(12), col(on ? 0x2F62D8 : 0x171C27));
            text(r[i].label, x + dp(36), ry + bh / 2, 18, col(0xFFFFFF), on); const string v = r[i].opts.empty() ? "" : r[i].opts[std::clamp(r[i].cur, 0, (int)r[i].opts.size() - 1)];
            text(string("\u2039  ") + v + "  \u203A", x + pw - dp(36), ry + bh / 2, 18, col(0xE8B923), true, 2); }
        text("Left / Right = change   \u00B7   B = back", W / 2, y + ph - dp(26), 14, col(0xB8C0D0), false, 1); };
    // Button Setup (RT Menu): this game's handheld buttons one at a time, its light pulsing; the D-pad stays as it is, each other job gets the Xbox button pressed for it; then A saves, B leaves it as it was
    struct WizStep { vector<string> keys; string job; int dir; unsigned mask; };   // keys: the core buttons of one handheld button (Blades of Steel: B, L and R are its one Shoot button); dir 1-4 = Up Down Left Right
    struct Wiz { bool on = false, sum = false, wasAny = true; vector<WizStep> st; size_t at = 0; vector<std::pair<string, vector<string>>> map, dirs; std::map<string, size_t> setAt; std::map<string, string> jobs; std::set<string> lost; string held, flash, before; Uint32 heldAt = 0, flashAt = 0; } wz;   // lost: jobs left with no button
    static const char *DIRN[4] = {"Up", "Down", "Left", "Right"}, *DIRK[4] = {"UP", "DOWN", "LEFT", "RIGHT"}, *DIRP[4] = {"dpup", "dpdown", "dpleft", "dpright"};
    static const string DIRS0 = "UP=dpup DOWN=dpdown LEFT=dpleft RIGHT=dpright";   // the directions as they come: the D-pad
    auto isDirKey = [](const string &k) { return k == "UP" || k == "DOWN" || k == "LEFT" || k == "RIGHT"; };
    auto ownDp = [&](const string &k) { for (int i = 0; i < 4; i++) if (k == DIRK[i]) return string(DIRP[i]); return string(); };
    auto btnName = [&](const string &b) -> string { for (int i = 0; i < 4; i++) if (b == DIRP[i]) return string("D-pad ") + DIRN[i]; return XBOX.count(b) ? XBOX.at(b) : b; };
    auto wizFlash = [&](const string &m) { wz.flash = m; wz.flashAt = SDL_GetTicks(); };
    auto wizVal = [&](const string &k) -> vector<string> * { for (auto &f : wz.map) if (f.first == k) return &f.second; for (auto &f : wz.dirs) if (f.first == k) return &f.second; return nullptr; };
    auto wizJob = [&](const string &k) { if (wz.setAt.count(k)) return wz.st[wz.setAt[k]].job; auto j = wz.jobs.find(k); return j != wz.jobs.end() ? j->second : isDirKey(k) ? k : jobName(s, k); };
    auto wizStart = [&] {
        wz = Wiz{}; wz.on = true; wz.before = padFor(s); wz.map = padList(wz.before); const string stem = fs::path(file).stem().string();
        wz.dirs = padList(DIRS0); if (auto d = prefs.find("dirs:" + curGame); d != prefs.end()) for (auto &f : padList(d->second)) for (auto &x : wz.dirs) if (x.first == f.first && !f.second.empty()) x.second = f.second;
        static const std::map<string, unsigned> RID = {{"B", 0}, {"Y", 1}, {"SELECT", 2}, {"START", 3}, {"UP", 4}, {"DOWN", 5}, {"LEFT", 6}, {"RIGHT", 7}, {"A", 8}, {"X", 9}, {"L", 10}, {"R", 11}, {"L2", 12}, {"R2", 13}};
        static const std::map<string, string> LID = {{"up", "UP"}, {"down", "DOWN"}, {"left", "LEFT"}, {"right", "RIGHT"}, {"a", "A"}, {"b", "B"}, {"x", "X"}, {"y", "Y"}, {"l", "L"}, {"r", "R"}, {"l2", "L2"}, {"r2", "R2"}, {"start", "START"}, {"select", "SELECT"}};
        static const char *ORDER[] = {"UP", "DOWN", "LEFT", "RIGHT", "B", "A", "Y", "X", "L", "R", "L2", "R2", "START", "SELECT"};
        std::map<string, string> spot;   // wz.jobs: assets/jobs-lcd.txt (made from LCD.emu's own tables), spot: where each light is in the picture (assets/handheld-buttons.txt)
        { auto f = assetFile("jobs-lcd.txt"); string l, me = stem + "="; while (std::getline(f, l)) if (!l.compare(0, me.size(), me)) { std::istringstream i(l.substr(me.size())); string t; while (std::getline(i, t, '|')) if (auto c = t.find(':'); c != string::npos) wz.jobs[t.substr(0, c)] = t.substr(c + 1); } }
        { auto f = assetFile("handheld-buttons.txt"); string l, me = stem + ":"; while (std::getline(f, l)) if (!l.compare(0, me.size(), me)) { auto e = l.find('='); if (e == string::npos) continue; auto k = LID.find(l.substr(me.size(), e - me.size())); int a, b, c, d; if (k != LID.end() && sscanf(l.c_str() + e + 1, "%d,%d,%d,%d", &a, &b, &c, &d) == 4) spot[k->second] = std::to_string(a) + "," + std::to_string(b) + "," + std::to_string(c) + "," + std::to_string(d); } }
        auto sysJob = [](const string &k, const string &n) { if (k == "START" || k == "SELECT") return true; for (const char *w : {"Pause", "Select", "Start", "Sound", "Time", "Game A", "Game B", "Power", "Mode", "Alarm", "Set"}) if (n.find(w) != string::npos) return true; return false; };
        vector<WizStep> all; std::map<string, size_t> grp;
        for (const char *kc : ORDER) { const string k = kc; const int dir = k == "UP" ? 1 : k == "DOWN" ? 2 : k == "LEFT" ? 3 : k == "RIGHT" ? 4 : 0;
            if (spot.empty() ? !wz.jobs.count(k) : !spot.count(k)) continue; if (!wizVal(k)) continue;   // only this game's buttons: its lights, or without a picture what it uses
            const string job = wz.jobs.count(k) ? wz.jobs[k] : dir ? string(DIRN[dir - 1]) : jobName(s, k), g = dir ? k : spot.empty() ? "job:" + job : spot[k];
            if (auto i = grp.find(g); i != grp.end()) { all[i->second].keys.push_back(k); all[i->second].mask |= 1u << RID.at(k); continue; }
            grp[g] = all.size(); all.push_back({{k}, job, dir, 1u << RID.at(k)}); }
        for (int pass = 0; pass < 3; pass++) for (auto &t : all) if ((pass == 0) == (t.dir > 0) && (pass < 2 ? pass == 0 || !sysJob(t.keys[0], t.job) : !t.dir && sysJob(t.keys[0], t.job))) wz.st.push_back(t);   // the directions, then the game's actions, then Start, Pause, Time and the like
        if (wz.st.empty()) { wz.on = false; toast("This game has no buttons to set"); } };
    auto wizEnd = [&](bool save) {
        if (save) { const string t = padText(wz.map), dt = padText(wz.dirs); if (t == padText(padList(s.pad)) && !prefs.count(string("pad:") + s.id)) prefs.erase(padKey(s)); else prefs[padKey(s)] = t;   // as the Buttons page keeps them: for this game only
            if (padFor(s) != t) { prefs[padKey(s)] = wz.before; if (wz.before == s.pad) prefs.erase(padKey(s)); toast("Could not use those buttons"); }
            else { if (dt == DIRS0) prefs.erase("dirs:" + curGame); else prefs["dirs:" + curGame] = dt; toast("Buttons saved"); }   // the directions: their own pref, so the 12 of pad: stay as padFor wants them
            savePrefs(); core::bind(padFor(s).c_str()); auto d = prefs.find("dirs:" + curGame); core::bindDirs(d != prefs.end() ? d->second : ""); }
        else toast("Buttons left as they were");
        wz.on = false; core::hhWiz = false; core::ignoreHeld(); memset(act, 0, sizeof act); };
    auto wizAssign = [&](const WizStep &t, const string &X) {   // X goes to this job; who had X gets this job's old button (a swap) when it can take it
        string old; if (auto *v = wizVal(t.keys[0])) if (!v->empty()) old = (*v)[0];
        const bool canSwap = !old.empty() && old != X && XBOX.count(old) && old != "lt" && old != "rt";   // an Xbox button: any job can take it (a D-pad direction only a direction)
        for (auto &k : t.keys) if (auto *v = wizVal(k)) *v = {X};
        auto later = [&](const string &k) { for (size_t i = wz.at + 1; i < wz.st.size(); i++) for (auto &q : wz.st[i].keys) if (q == k) return true; return false; };
        string note;
        auto fix = [&](std::pair<string, vector<string>> &f) {
            if (std::find(t.keys.begin(), t.keys.end(), f.first) != t.keys.end()) return; auto it = std::find(f.second.begin(), f.second.end(), X); if (it == f.second.end()) return;
            const bool earlier = wz.setAt.count(f.first) > 0, job = earlier || later(f.first) || wz.jobs.count(f.first); const string who = wizJob(f.first);
            if (isDirKey(f.first)) { if (canSwap && std::find(f.second.begin(), f.second.end(), old) == f.second.end()) *it = old; else if (f.second.size() > 1) f.second.erase(it); else f.second = {ownDp(f.first)};
                if (job && note.empty()) note = who + " is now on " + btnName(f.second[0]); return; }   // a direction always keeps one: the swap, else its own D-pad direction
            if (canSwap) { if (std::find(f.second.begin(), f.second.end(), old) != f.second.end()) f.second.erase(it); else *it = old; wz.lost.erase(f.first); if (earlier && note.empty()) note = "Swapped: " + who + " is now on " + btnName(old); return; }
            if (f.second.size() > 1) { f.second.erase(it); return; }
            if (t.dir || earlier) { f.second = {"rt"}; if (job) { wz.lost.insert(f.first); if (note.empty()) note = who + " has no button now"; } return; }   // a direction must not press a job too; RT never reaches an LCD game, so: no button
            if (!job) { f.second = {"rt"}; return; }   // a button with nothing to do in this game: out of the way
            if (!later(f.first) && note.empty()) note = "Also used for " + who; };   // (a job still to come shares X until its turn)
        for (auto &f : wz.map) fix(f); for (auto &f : wz.dirs) fix(f);
        for (auto &k : t.keys) { wz.setAt[k] = wz.at; wz.lost.erase(k); } if (!note.empty()) wizFlash(note); };
    auto wizHeld = [&]() -> string {   // what is held now: an Xbox button by its pad name, "lt" / "rt", or a direction (D-pad or left stick)
        const int T = 14000; for (int p = 0; p < std::max(1, (int)pads.size()); p++) {
            for (const char *n : {"a", "b", "x", "y", "lb", "rb", "start", "back"}) if (btn(p, SDL_GameControllerGetButtonFromString(!strcmp(n, "lb") ? "leftshoulder" : !strcmp(n, "rb") ? "rightshoulder" : n))) return n;
            if (axis(p, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000) return "lt"; if (axis(p, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000) return "rt";
            if (btn(p, SDL_CONTROLLER_BUTTON_DPAD_UP) || axis(p, 1) < -T) return "up"; if (btn(p, SDL_CONTROLLER_BUTTON_DPAD_DOWN) || axis(p, 1) > T) return "down";
            if (btn(p, SDL_CONTROLLER_BUTTON_DPAD_LEFT) || axis(p, 0) < -T) return "left"; if (btn(p, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || axis(p, 0) > T) return "right"; }
        return ""; };
    auto wizPress = [&](const string &h) {   // a press let go: the answer for the button being set
        const WizStep &t = wz.st[wz.at]; const bool isDir = h == "up" || h == "down" || h == "left" || h == "right";
        if (h == "lt" || h == "rt") { wizFlash("LT and RT are kept for the menus"); return; }
        if (t.dir && isDir) { static const char *D[4] = {"up", "down", "left", "right"}; if (h != D[t.dir - 1]) { wizFlash(string("Press ") + DIRN[t.dir - 1] + " to keep it on the D-pad, or a button"); return; }
            if (auto *v = wizVal(t.keys[0])) *v = {ownDp(t.keys[0])}; wz.setAt[t.keys[0]] = wz.at; wizFlash(string(DIRN[t.dir - 1]) + " stays on the D-pad"); }
        else if (isDir) { wizFlash("The D-pad only moves: press a button for this"); return; }
        else wizAssign(t, h);
        if (++wz.at >= wz.st.size()) { wz.sum = true; core::hhWiz = false; memset(act, 0, sizeof act); } };
    auto wizFrame = [&] {   // each press counts when it is let go; B held for a moment cancels
        if (wz.sum) { if (act[OK]) wizEnd(true); else if (act[BACK]) wizEnd(false); return; }
        const string now = wizHeld(); const Uint32 t = SDL_GetTicks();
        if (wz.wasAny) { if (now.empty()) wz.wasAny = false; }
        else if (wz.held.empty()) { if (!now.empty()) { wz.held = now; wz.heldAt = t; } }
        else if (wz.held == "b" && now == "b") { if (t - wz.heldAt >= 800) { wz.held.clear(); wizEnd(false); return; } }
        else if (now != wz.held) { const string h = wz.held; wz.held.clear(); wz.wasAny = !now.empty(); wizPress(h); }
        if (wz.on && !wz.sum) { core::hhWiz = true; core::hhWizMask = wz.st[wz.at].mask; core::hhAlpha = .3f + .7f * (.5f + .5f * sinf(t * 6.2831853f / 1000.f)); } };
    auto wizNowK = [&](const string &k) { string r; if (auto *v = wizVal(k)) for (auto &b : *v) if (b != "lt" && b != "rt") r += (r.empty() ? "" : " or ") + btnName(b); return r; };   // "" = no button
    auto wizDraw = [&] {
        const Uint32 t = SDL_GetTicks(); const bool fl = !wz.flash.empty() && t - wz.flashAt < 1600;
        if (wz.sum) {   // the new layout, A keeps it; jobs left with no button in red
            vector<std::pair<string, string>> rows; for (auto &q : wz.st) rows.push_back({q.job + (q.dir && q.job != DIRN[q.dir - 1] ? string(" (") + DIRN[q.dir - 1] + ")" : ""), wizNowK(q.keys[0])});
            for (auto &k : wz.lost) if (!wz.setAt.count(k)) rows.push_back({wizJob(k), wizNowK(k)});
            shade(170); const int n = rows.size(), rh = dp(36), pw = dp(620), ph = dp(112) + n * rh + dp(56), x = (W - pw) / 2, y = std::max(dp(10), (H - ph) / 2); box(x, y, pw, ph, dp(20), col(0x0B0D12, 240));
            text("Button Setup", x + dp(32), y + dp(36), 20, col(0xFFFFFF), true); text(title, x + pw - dp(32), y + dp(36), 15, col(0x8A93A6), false, 2, pw / 2);
            text("The new buttons for this game", x + dp(32), y + dp(72), 15, col(0xE8B923), true);
            for (int i = 0; i < n; i++) { const int ry = y + dp(96) + i * rh; const bool none = rows[i].second.empty(); box(x + dp(16), ry, pw - dp(32), rh - dp(4), dp(8), col(i % 2 ? 0x121620 : 0x171C27));
                text(rows[i].first, x + dp(32), ry + rh / 2 - dp(2), 16, col(0xE6E9EF), false, 0, pw / 2); text(none ? "no button" : rows[i].second, x + pw - dp(32), ry + rh / 2 - dp(2), 16, col(none ? 0xFF6B6B : rows[i].second.rfind("D-pad", 0) == 0 ? 0x8A93A6 : 0xE8B923), true, 2); }
            if (fl) text(wz.flash, W / 2, y + ph - dp(52), 14, col(0xE8B923), false, 1);
            text("A = save   \u00B7   B = leave them as they were", W / 2, y + ph - dp(26), 14, col(0xB8C0D0), false, 1); return; }
        const WizStep &s0 = wz.st[wz.at]; const int pw = std::min(W - dp(40), dp(700)), ph = dp(92), x = (W - pw) / 2, y = dp(14); box(x, y, pw, ph, dp(18), col(0x0B0D12, 235));
        const string now = wizNowK(s0.keys[0]);
        text("Press a button for: " + s0.job + (s0.dir && s0.job != DIRN[s0.dir - 1] ? string(" (") + DIRN[s0.dir - 1] + ")" : ""), x + dp(26), y + dp(30), 20, col(0xFFFFFF), true, 0, pw - dp(150));
        text(std::to_string(wz.at + 1) + " of " + std::to_string(wz.st.size()), x + pw - dp(26), y + dp(30), 15, col(0x8A93A6), true, 2);
        text(fl ? wz.flash : "Now on " + (now.empty() ? string("no button") : now) + (s0.dir ? string("   \u00B7   ") + DIRN[s0.dir - 1] + " keeps the D-pad" : "") + "   \u00B7   hold B to cancel", x + dp(26), y + dp(66), 15, col(fl ? 0xE8B923 : 0x98A1B3), fl, 0, pw - dp(52)); };
    auto countDraw = [&] { shade(150); text("Loading " + countWhat + " in", W / 2, H / 2 - dp(80), 26, col(0xF2F4F8), true, 1); text(std::to_string(count) + "…", W / 2, H / 2 + dp(6), 96, col(0xE8B923), true, 1); text("B = play now", W / 2, H / 2 + dp(96), 15, col(0xB8C0D0), false, 1); };
    double runMs = 0, runMax = 0; int runs = 0; auto timed = [&] { Uint64 a = SDL_GetPerformanceCounter(); core::step(); double m = (SDL_GetPerformanceCounter() - a) * 1000 / freq; if (++runs > 60) { runMs += m; runMax = std::max(runMax, m); } };
    while (!done && !quitApp && !core::ended) {
        input(); runTest(); if (letGo) { letGo = false; core::ignoreHeld(); }
        bool both = false; for (int p = 0; p < std::max(1, (int)pads.size()); p++) both |= btn(p, SDL_CONTROLLER_BUTTON_BACK) && btn(p, SDL_CONTROLLER_BUTTON_START);
        bool open = act[MENU] || (both && !bothWas); bothWas = both;
        if (count) { open = false;   // the 3-2-1: the loaded moment waits; nothing held now reaches the game
            if (act[BACK]) count = 0; else if (SDL_GetTicks() - countAt >= 1000) { countAt = SDL_GetTicks(); count--; }
            if (testing) { static int was; if (count != was) { printf("countdown %d at %u\n", count, SDL_GetTicks()); fflush(stdout); was = count; } }
            if (!count) { core::ignoreHeld(); memset(act, 0, sizeof act); } }
        if (open) {   // no pause menu: the Xbox button, a stick pressed in, View + Menu together or Esc open the LT Quick Menu instead (again: close it), closing the RT Menu's panels first
            if (rtOpen || sndOpen || howto || wz.on) { rtOpen = sndOpen = howto = false; if (wz.on) { wz.on = false; core::hhWiz = false; } }
            if (ltOpen) ltOpen = false; else { ltOpen = paused = true; ltRow = 0; keepSram(); if (core::dev) SDL_PauseAudioDevice(core::dev, 1); }
            core::ignoreHeld(); memset(act, 0, sizeof act); tapped = false; open = false; }
        if (const bool lt = ltHit(); !howto && !rtOpen && !sndOpen && !wz.on && !count) {   // LT: the Quick Menu (Save / Load)
            if (ltOpen) { if (lt || act[BACK] || open) { ltOpen = false; core::ignoreHeld(); if (!open) memset(act, 0, sizeof act); }
                else { if (act[UP]) ltRow = (ltRow + 4) % 5; if (act[DOWN]) ltRow = (ltRow + 1) % 5; if (act[OK]) { ltOpen = false; core::ignoreHeld(); if (ltRow == 1) quickSave(); else if (ltRow == 2) loadState(1, "quick save"); else if (ltRow == 3) { core::reset(); toast("Game reset"); } else if (ltRow == 4) done = true;  /* 0: Resume */ memset(act, 0, sizeof act); } } }
            else if (lt) { ltOpen = paused = true; ltRow = 0; core::ignoreHeld(); memset(act, 0, sizeof act); keepSram(); if (core::dev) SDL_PauseAudioDevice(core::dev, 1); } }
        if (const bool rt = rtHit(); !ltOpen && !count) {   // the RT Menu: RT opens it; How to Play and Sound close with RT, B or the menu (Sound's B goes back to the RT Menu); Button Setup with the menu, B held, or its summary's B
            auto close = [&] { rtOpen = sndOpen = howto = false; if (wz.on) { wz.on = false; core::hhWiz = false; } core::ignoreHeld(); if (!open) memset(act, 0, sizeof act); };
            if (howto) { if (rt || act[BACK] || open) close(); else { if (act[UP]) howScroll -= dp(54); if (act[DOWN]) howScroll += dp(54); } }
            else if (wz.on) { if (open) close(); else wizFrame(); }
            else if (sndOpen) { auto r = soundRows(); if (rt || open) close(); else if (act[BACK]) { sndOpen = false; rtOpen = true; memset(act, 0, sizeof act); }
                else { const int n = r.size(); if (act[UP] && sndRow) sndRow--; if (act[DOWN] && sndRow < n - 1) sndRow++; auto &q = r[sndRow]; const int m = q.opts.size(), go = (act[RIGHT] ? 1 : 0) - (act[LEFT] ? 1 : 0);
                    if (go && m) { const int v = std::clamp(q.cur + go, 0, m - 1); if (v != q.cur) q.go(v); } } }
            else if (rtOpen) { if (rt || act[BACK] || open) close();
                else { if (act[UP]) rtRow = (rtRow + 2) % 3; if (act[DOWN]) rtRow = (rtRow + 1) % 3;
                    if (act[OK]) { rtOpen = false; memset(act, 0, sizeof act); core::ignoreHeld(); if (rtRow == 0) { howto = true; howLoad(); howScroll = 0; } else if (rtRow == 1) { wizStart(); if (!wz.on) rtOpen = true; } else { sndOpen = true; sndRow = 0; } } } }
            else if (rt) { rtOpen = paused = true; rtRow = 0; core::ignoreHeld(); memset(act, 0, sizeof act); keepSram(); if (core::dev) SDL_PauseAudioDevice(core::dev, 1); } }
        const bool still = howto || ltOpen || rtOpen || sndOpen || wz.on || count;   // a menu or the 3-2-1 is up: the game waits
        if (!still) {
            core::refreshStale();
            if (core::dev && SDL_GetAudioDeviceStatus(core::dev) == SDL_AUDIO_PAUSED) SDL_PauseAudioDevice(core::dev, 0);
            if (paused) { paused = false; shown = 0; fpsAt = SDL_GetTicks(); }   // the counter leaves out the time in the menus
            // in step with the screen when the game's own speed is within 2 % of it (no skipped or doubled frames), else on its own clock
            double gf = core::av.timing.fps;
            if (fabs(gf / refresh - 1) < 0.02) { timed(); shown++; core::flush(refresh / gf); }
            else { owed = std::min(owed + gf / refresh, 3.); while (owed >= 1) { timed(); shown++; owed -= 1; } core::flush(1); }
        }
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren); core::draw(look, size);
        if (!still) { cornerTag("LT", "Quick Menu", false); cornerTag("RT", "RT Menu", true); }
        if (howto) howDraw(); if (ltOpen) ltDraw(); if (rtOpen) rtDraw(); if (sndOpen) sndDraw(); if (wz.on) wizDraw(); if (count) countDraw();
        if (pref("fps", 0) && !still) { char b[32]; snprintf(b, sizeof b, "%.0f FPS", fps); box(dp(12), dp(12), dp(86), dp(32), dp(8), col(0, 150)); text(b, dp(55), dp(28), 16, col(0xE8B923), true, 1); }
        drawToast(); present(); trimTexts();
        Uint64 t = SDL_GetPerformanceCounter(); double ms = (t - last) * 1000 / freq; last = t;
        if (!still && ++total > 60) { if (ms > 1500 / refresh) late++; worst = std::max(worst, ms); }
        if (SDL_GetTicks() - fpsAt >= 1000) { fps = shown * 1000.f / (SDL_GetTicks() - fpsAt); shown = 0; fpsAt = SDL_GetTicks(); }
        if (++frames % 120 == 0) keepSram();
    }
    core::hhWiz = false;
    keepSram(); printf("played %d frames, %d late, worst %.1f ms, sound gaps %d, picture %dx%d, emulator %.1f ms a frame, at most %.1f, game speed %.2f fps\n", total, late, worst, core::gaps, core::fw, core::fh, runs > 60 ? runMs / (runs - 60) : 0, runMax, core::av.timing.fps); fflush(stdout);
    core::unload(); memset(act, 0, sizeof act);
}
// ------------------------------------------------------------------ home and shelves
struct Game { string file, name; Tex art; bool tried = false; int at = 0; };   // at: its place on the whole shelf
static string markKey(const char *what, const System &s, const string &file) { string n = string(what) + s.folder + "/" + fs::path(file).filename().string(); for (char &c : n) if (c == '=') c = '~'; return n; }
static string favKey(const System &s, const string &file) { return markKey("fav:", s, file); }
static string hideKey(const System &s, const string &file) { return markKey("hide:", s, file); }   // a hidden game stays on the disk, only the shelf leaves it out
static vector<Game> listGames(const System &s, int hidden = 0) {   // hidden: 0 = leave them out, 1 = only those, 2 = all games
    if (isLcdSim(s)) lcdsimUnpack();
    vector<Game> g; std::error_code e; auto names = listNames(s.id);
    for (auto &f : fs::directory_iterator(GAMES + "/" + s.folder, e)) { string n = f.path().filename().string(); if (f.is_regular_file() && accepts(s, n) && (hidden == 2 || pref(hideKey(s, n), 0) == hidden)) { auto k = names.find(stem(n)); string own = prop("name:", s, n); g.push_back({f.path().string(), !own.empty() ? own : k != names.end() ? k->second : readable(n), {}, false}); } }
    std::sort(g.begin(), g.end(), [](const Game &a, const Game &b) { int c = strcasecmp(a.name.c_str(), b.name.c_str()); return c ? c < 0 : a.file < b.file; });
    for (size_t i = 0; i < g.size(); i++) g[i].at = i; return g;
}
static bool in(int x, int y, int w, int h) { return tapped && tapX >= x && tapX < x + w && tapY >= y && tapY < y + h; }
static bool askQuit = false;
static bool header(const string &tag, Uint32 color, const string &right, bool back) {   // true = the back button was tapped
    bool hit = false; int x = dp(32), cy = dp(38);
    if (back) { box(x, cy - dp(20), dp(44), dp(40), dp(10), col(0x2F62D8)); text("‹", x + dp(22), cy - dp(3), 30, col(0xFFFFFF), true, 1); hit = in(x, cy - dp(20), dp(44), dp(40)); x += dp(58); }
    for (const char *c = "CONSOLE"; *c; c++) x += text(string(1, *c), x, cy, 30, col(0xFFFFFF), true) + dp(4);
    int w = textW(tag, dp(16), true); x += dp(12); box(x, cy - dp(15), w + dp(24), dp(30), dp(8), col(color)); text(tag, x + dp(12) + w / 2, cy, 16, col(back ? 0xFFFFFF : 0x0B0D12), true, 1);
    static Uint32 armed; const bool red = armed && SDL_GetTicks() - armed < 4000; if (!red) armed = 0;   // the x: one tap turns it red, a second tap closes Console (no box in the middle of the screen)
    int r = W - dp(52); box(r - dp(20), cy - dp(20), dp(40), dp(40), dp(20), col(red ? 0xFF6B6B : 0x4A5162)); box(r - dp(19), cy - dp(19), dp(38), dp(38), dp(19), col(red ? 0xD83A3A : 0x0B0D12)); text("×", r, cy - dp(1), 24, col(0xFFFFFF), red, 1);
    if (!askQuit && in(r - dp(24), cy - dp(24), dp(48), dp(48))) { if (red) quitApp = true; else armed = SDL_GetTicks(); tapped = false; }
    else if (red && tapped) armed = 0;   // a tap anywhere else: never mind
    text(red ? "Tap again to close" : right, r - dp(36), cy, 15, col(red ? 0xFF6B6B : 0x8A93A6), red, 2); return hit;
}
static void quitBox() {   // "Close Console?"
    static int sel = 1; int w = dp(440), h = dp(180), x = (W - w) / 2, y = (H - h) / 2; shade(185); if (act[LEFT]) sel = 0; if (act[RIGHT]) sel = 1;
    box(x - 1, y - 1, w + 2, h + 2, dp(22), col(0x2A3140)); box(x, y, w, h, dp(22), col(0x121620)); text("Close Console?", W / 2, y + dp(50), 24, col(0xF2F4F8), true, 1);
    for (int i = 0; i < 2; i++) {
        int bw = dp(180), bh = dp(52), bx = x + dp(28) + i * (bw + dp(24)), by = y + h - bh - dp(26); if (in(bx, by, bw, bh)) { sel = i; act[OK] = true; }
        if (i == sel) box(bx - dp(3), by - dp(3), bw + dp(6), bh + dp(6), dp(17), col(0xE8B923));
        box(bx, by, bw, bh, dp(14), col(i == sel ? 0x222C3E : 0x1E2430)); text(i ? "Stay" : "Close", bx + bw / 2, by + bh / 2, 17, i ? col(0xF2F4F8) : col(0xFF6B6B), true, 1);
    }
    if (act[OK]) { if (sel == 0) quitApp = true; askQuit = false; sel = 1; } else if (act[BACK] || act[MENU]) { askQuit = false; sel = 1; }
}
// a scrolling grid: keeps the highlighted cell on screen, follows the wheel and a finger
struct Grid {
    int sel = 0; float y = 0, to = 0, vel = 0; bool free = false; Uint32 at = 0;
    void move(int n, int cols, int rowH, int top) {
        if (!n) return; int was = sel;
        if (act[LEFT] && sel % cols) sel--; if (act[RIGHT] && sel % cols < cols - 1 && sel < n - 1) sel++; if (act[UP] && sel >= cols) sel -= cols;
        if (act[DOWN]) { if (sel + cols < n) sel += cols; else if (sel / cols < (n - 1) / cols) sel = n - 1; }
        int page = std::max(1, (H - top) / rowH) * cols; if (act[PGDN]) sel = std::min(n - 1, sel + page); if (act[PGUP]) sel = std::max(0, sel - page);
        if (sel != was) free = false;
        float maxY = std::max(0, ((n - 1) / cols + 1) * rowH - (H - top) + dp(16));
        if (wheel) { to -= wheel * rowH * .6f; free = true; } if (dragY) { to -= dragY; y = to; free = true; }
        Uint32 now = SDL_GetTicks(); float dt = std::min<Uint32>(now - at, 50); at = now;   // after a flick it rolls on and slows down
        if (flick) vel = -flick; if (touched || wheel || sel != was) vel = 0;
        if (vel) { to += vel * dt; y = to; free = true; vel *= expf(-dt / 650); if (fabsf(vel) < dp(1) * .02f || to <= 0 || to >= maxY) vel = 0; } gliding = vel != 0;
        if (!free) to = sel / cols * rowH + rowH / 2.f - (H - top) / 2.f;
        to = std::clamp(to, 0.f, maxY); y += (to - y) * .22f; if (fabsf(to - y) < .5f) y = to;
    }
};

// ------------------------------------------------------------------ hold a game for 2 seconds, or press Select (View) on it: favorite, hide or delete
static const Uint32 HOLD = 2000;
static bool deleteBox(const System &s, const Game &g) {   // true = it is gone
    double mb = 0; std::error_code e; { auto n = fs::file_size(g.file, e); if (!e) mb = n / 1e6; }
    char size[40]; snprintf(size, sizeof size, mb >= 1000 ? "%.1f GB" : mb >= 1 ? "%.0f MB" : "%.2f MB", mb >= 1000 ? mb / 1000 : mb);
    int sel = 0;
    while (!quitApp) {
        input(); runTest(); if (act[BACK] || act[MENU]) return false; if (act[LEFT]) sel = 0; if (act[RIGHT]) sel = 1; int hit = act[OK] ? sel : -1;
        int w = dp(620), h = dp(250), x = (W - w) / 2, y = (H - h) / 2; background(); box(x - 1, y - 1, w + 2, h + 2, dp(22), col(0x2A3140)); box(x, y, w, h, dp(22), col(0x121620));
        text("Delete this game?", W / 2, y + dp(44), 26, col(0xF2F4F8), true, 1); text(g.name, W / 2, y + dp(84), 19, col(0xE8B923), true, 1, w - dp(50));
        text(string("Frees ") + size + ". It can't be undone. Your saves stay.", W / 2, y + dp(116), 15, col(0xB8C0D0), false, 1);
        for (int i = 0; i < 2; i++) {
            int bw = dp(270), bh = dp(56), bx = x + dp(28) + i * (bw + dp(24)), by = y + h - bh - dp(28); if (in(bx, by, bw, bh)) hit = i;
            if (i == sel) box(bx - dp(3), by - dp(3), bw + dp(6), bh + dp(6), dp(17), col(0xE8B923)); box(bx, by, bw, bh, dp(14), col(i == sel ? 0x222C3E : 0x1E2430)); text(i ? "Delete" : "Keep it", bx + bw / 2, by + bh / 2, 18, i ? col(0xFF6B6B) : col(0xF2F4F8), true, 1);
        }
        present(); trimTexts(); if (hit == 0) return false;
        if (hit == 1) {
            fs::remove(g.file, e); if (e || fs::exists(g.file)) { toast("Could not delete " + g.name); return false; }
            toast("Deleted " + g.name); return true;
        }
    }
    return false;
}
static int gameBox(const System &s, const Game &g) {   // 0 = nothing changed, 1 = hidden, 2 = deleted, 3 = favorite or not
    struct Choice { string name, help; Uint32 color; }; const bool fav = pref(favKey(s, g.file), 0); vector<Choice> v = {{fav ? "Remove from favorites" : "Favorite", fav ? "The game stays on the shelf." : "Find it again with LT, under Favorites.", 0xE8B923}, {"Hide", "Takes it off this list. Bring it back in Settings, under Hidden games.", 0xF2F4F8}, {"Delete", "Takes it off this computer. It asks once more first.", 0xFF6B6B}, {"Cancel", "", 0xB8C0D0}}; v.insert(v.begin() + 1, {"Properties", "Name, genre, year, company and players: see and change them.", 0xF2F4F8});
    int sel = 0; const int N = v.size(), bh = dp(74), gap = dp(12), w = dp(640), h = dp(136) + N * (bh + gap) + dp(12), x = (W - w) / 2, y = (H - h) / 2; memset(act, 0, sizeof act); tapped = false;
    while (!quitApp) {
        input(); runTest(); if (act[BACK] || act[MENU] || act[DEL]) return 0; if (act[UP] && sel) sel--; if (act[DOWN] && sel < N - 1) sel++; int hit = act[OK] ? sel : -1;
        background(); box(x - 1, y - 1, w + 2, h + 2, dp(22), col(0x2A3140)); box(x, y, w, h, dp(22), col(0x121620)); text(g.name, W / 2, y + dp(46), 26, col(0xE8B923), true, 1, w - dp(50)); text("What do you want to do with it?", W / 2, y + dp(86), 16, col(0xB8C0D0), false, 1);
        for (int i = 0; i < N; i++) {
            int bx = x + dp(28), bw = w - dp(56), by = y + dp(120) + i * (bh + gap); if (in(bx, by, bw, bh)) hit = i; if (i == sel) box(bx - dp(3), by - dp(3), bw + dp(6), bh + dp(6), dp(17), col(0xE8B923)); box(bx, by, bw, bh, dp(14), col(i == sel ? 0x2A3448 : 0x1E2430));
            bool one = v[i].help.empty(); text(v[i].name, bx + dp(24), by + (one ? bh / 2 : dp(26)), 19, col(v[i].color), true); if (!one) text(v[i].help, bx + dp(24), by + dp(52), 14, col(0x98A1B3), false, 0, bw - dp(48));
        }
        present(); trimTexts();
        if (hit == 0) { if (fav) { prefs.erase(favKey(s, g.file)); savePrefs(); } else setPref(favKey(s, g.file), 1); toast(g.name + (fav ? " is no longer a favorite" : " is a favorite")); return 3; }
        if (hit == 1) { int was = genreRound; settings(s, g.file, g.name, "Properties"); return was != genreRound ? 3 : 0; } if (hit > 1) hit--;
        if (hit == 1) { setPref(hideKey(s, g.file), 1); toast(g.name + " is hidden"); return 1; }
        if (hit == 2) { memset(act, 0, sizeof act); tapped = false; return deleteBox(s, g) ? 2 : 0; }
        if (hit == 3) return 0;
    }
    return 0;
}
// LCD games: on starting one, Handheld (the real machine's picture round the game) or Full screen; the choice is kept per game (pref hh:lcd/<game>) and comes up first the next time
static int viewAsk(const System &s, const Game &g) {   // the "hh:" pref (as hhMode reads it): 1 = handheld, 0 = full screen, 2 = full screen + buttons (Konami games with their button circles marked); -1 = back
    const string key = "hh:" + string(s.id) + "/" + fs::path(g.file).stem().string(); struct Choice { string name, help; int val; } v[3] = {{"Handheld", "The real handheld round the game, with its buttons lighting up as you press them.", 1}, {"Full screen", "Only the game's screen, as big as it goes.", 0}, {"Full screen + buttons", "The game as big as it goes, with the handheld's two buttons beside it, lighting up as you press them.", 2}};
    const int N = lcdMaker(g.file) == "Konami" && hhChoices(g.file).size() == 3 ? 3 : 2; int sel = 0; { int now = pref(key, 0); for (int i = 0; i < N; i++) if (v[i].val == now) sel = i; } const int bh = dp(74), gap = dp(12), w = dp(640), h = dp(136) + N * (bh + gap) + dp(12), x = (W - w) / 2, y = (H - h) / 2; memset(act, 0, sizeof act); tapped = false;
    while (!quitApp) {
        input(); runTest(); if (act[BACK] || act[MENU]) { memset(act, 0, sizeof act); return -1; } if (act[UP] && sel) sel--; if (act[DOWN] && sel < N - 1) sel++; int hit = act[OK] ? sel : -1;
        background(); box(x - 1, y - 1, w + 2, h + 2, dp(22), col(0x2A3140)); box(x, y, w, h, dp(22), col(0x121620)); text(g.name, W / 2, y + dp(46), 26, col(0xE8B923), true, 1, w - dp(50)); text("How do you want to see it?", W / 2, y + dp(86), 16, col(0xB8C0D0), false, 1);
        for (int i = 0; i < N; i++) {
            int bx = x + dp(28), bw = w - dp(56), by = y + dp(120) + i * (bh + gap); if (in(bx, by, bw, bh)) hit = i; if (i == sel) box(bx - dp(3), by - dp(3), bw + dp(6), bh + dp(6), dp(17), col(0xE8B923)); box(bx, by, bw, bh, dp(14), col(i == sel ? 0x2A3448 : 0x1E2430));
            text(v[i].name, bx + dp(24), by + dp(26), 19, col(0xF2F4F8), true); text(v[i].help, bx + dp(24), by + dp(52), 14, col(0x98A1B3), false, 0, bw - dp(48)); }
        present(); trimTexts();
        if (hit >= 0) { setPref(key, v[hit].val); memset(act, 0, sizeof act); tapped = false; return v[hit].val; }
    }
    return -1;
}
static string hiddenBox(const System &s) {   // the hidden games of this console; returns the last one that was brought back, if any
    vector<Game> g = listGames(s, 1); Grid gr; string back; const int top = dp(130), rowH = dp(58); memset(act, 0, sizeof act); tapped = false;
    while (!quitApp) {
        input(); runTest(); if (act[BACK] || act[MENU]) break; gr.move(g.size(), 1, rowH, top); background(); int go = act[OK] && !g.empty() ? gr.sel : -1; SDL_Rect clip{0, top - dp(6), W, H - top - dp(38)}; SDL_RenderSetClipRect(ren, &clip);
        for (int i = 0; i < (int)g.size(); i++) {
            int x = dp(60), w = W - dp(120), y = top + i * rowH - (int)gr.y, h = rowH - dp(10); if (y > H || y + rowH < 0) continue; bool on = i == gr.sel; if (on) box(x - dp(3), y - dp(3), w + dp(6), h + dp(6), dp(14), col(0xE8B923)); box(x, y, w, h, dp(11), col(on ? 0x3A4356 : 0x24272F));
            text(g[i].name, x + dp(20), y + h / 2, 17, col(0xF2F4F8), true, 0, w - dp(190)); text("Bring back", x + w - dp(20), y + h / 2, 15, col(0xE8B923), false, 2); if (tapY > top && tapY < H - dp(44) && in(x, y, w, h)) { gr.sel = i; go = i; }
        }
        SDL_RenderSetClipRect(ren, nullptr); if (g.empty()) text("No hidden games here.", W / 2, H / 2, 20, col(0xB8C0D0), false, 1); text("Hidden games", W / 2, dp(100), 22, col(0xF2F4F8), true, 1); text("A = bring back   ·   B = back", W / 2, H - dp(26), 14, col(0x8A93A6), false, 1);
        bool out = header(s.tag, s.color, "Settings", true); if (askQuit) { askQuit = false; break; } if (out) break; drawToast(); present(); trimTexts();
        if (go >= 0) { prefs.erase(hideKey(s, g[go].file)); savePrefs(); back = g[go].file; toast(g[go].name + " is back"); g.erase(g.begin() + go); gr.sel = std::clamp(gr.sel, 0, std::max(0, (int)g.size() - 1)); }
    }
    memset(act, 0, sizeof act); tapped = false; return back;
}

// ------------------------------------------------------------------ a console's settings (Y on its shelf): a menu down the side, the choices beside it
static string settings(const System &s, const string &file, const string &name, const string &open) {   // file: the game chosen on the shelf, or nothing; returns a game brought back from the hidden ones, if any
    string added; vector<SetPage> pages;
    curGame = file.empty() ? "" : string(s.id) + "/" + fs::path(file).stem().string();   // the Buttons page changes this game's own buttons
    pages.push_back({"Buttons", [&] { return buttonRows(s, [] {}); }});
    pages.push_back({"Picture", [&] { vector<SetRow> r;
        if (!file.empty()) {   // (no choice of look: LCD games are always Smooth)
            r.push_back({"Size", "only in " + name, "Large and Zoom fill more of the screen but cut off the edges. Stretched fills it all.", SIZES, sizeOf(s, file), [&](int v) { setSize(s, file, v); }}); }
        r.push_back({"Show FPS", "for every console", "Pictures per second, in the corner while you play.", {"Off", "On"}, pref("fps", 0) ? 1 : 0, [](int v) { setPref("fps", v); }}); return r; }});
    pages.push_back({"Sound", [&] { return vector<SetRow>{{"Volume", "for every console", "How loud the games are.", {"Off", "20%", "40%", "60%", "80%", "100%"}, std::clamp(pref("volume", 100) / 20, 0, 5), [](int v) { setPref("volume", v * 20); }}}; }});
    string title = name; if (!file.empty()) pages.push_back({"Properties", [&] { return propRows(s, file, title); }});
    pages.push_back({"Games", [&] { return vector<SetRow>{
        {"Hidden games", "", [&] { int n = listGames(s, 1).size(); return !n ? string("None. Hold a game on the shelf to hide it.") : std::to_string(n) + (n == 1 ? " hidden game. Open to bring it back." : " hidden games. Open to bring them back."); }(), {}, 0, [&](int) { added = hiddenBox(s); }, "H"}}; }});
    Tex pic = loadPic(APP + "/assets/consoles/" + s.id + ".png", dp(230), dp(130), 0, false); Panel P{pages, tintOf(s), [&](int x, int y, int w) { put(pic, x + w / 2, y + dp(84)); text(s.name, x + w / 2, y + dp(174), 19, col(0xFFFFFF), true, 1, w - dp(20)); }}; P.right = pages.size() == 1; for (size_t i = 0; i < pages.size(); i++) if (pages[i].name == open) { P.page = i; P.right = true; }
    vector<SetRow> r; memset(act, 0, sizeof act); tapped = false;
    while (!quitApp && added.empty()) {
        input(); runTest(); if (act[MENU] || act[SETUP]) break; if (act[BACK]) { if (!P.right || pages.size() == 1 || !open.empty()) break; P.right = false; memset(act, 0, sizeof act); }
        int val = 0; background(); int fire = panel(P, r, val, pages[P.page].name == "Properties" ? fileNote(s, file) : "");
        text(P.right ? "Left / Right = change   ·   B = back" : "A = open   ·   B = back to the games", W / 2, H - dp(26), 14, col(0x8A93A6), false, 1);
        bool back = header(s.tag, s.color, "Settings", true); if (askQuit) { askQuit = false; break; } if (back) break;
        drawToast(); present(); trimTexts(); if (fire >= 0) r[fire].go(val);
    }
    if (pic.t) SDL_DestroyTexture(pic.t); memset(act, 0, sizeof act); tapped = false; return added;
}

// ------------------------------------------------------------------ kinds of game: LCD.emu's games are sorted by who made them (assets/companies-lcd.txt, "tsonic=Tiger"); LCD.sim's by genre, as the other consoles on the HP Retro
static const vector<string> GENRES = {"Favorites", "Top 100", "Platformers", "Action", "Adventure", "Shooting", "Fighting", "RPG", "Racing", "Sports", "Puzzle", "Strategy", "Board & Quiz", "Casino", "Pinball", "Music", "Learning", "Light Gun", "Unlicensed", "Bad Games", "Other"};
static const vector<string> COMPANIES = {"Favorites", "Nintendo", "Tiger", "Konami", "Coleco", "Tronica", "Nelsonic", "Elektronika", "Other", "WIP"};   // LCD.emu's games are sorted by who made them: assets/companies-lcd.txt, "tsonic=Tiger"
static bool byCompany(const System &s) { return !strcmp(s.id, "lcd"); }   // (LCD.sim: one shelf, A to Z)
static const vector<string> GNW_TYPES = {"Silver", "Gold", "Wide Screen", "Multi Screen", "New Wide Screen", "Crystal Screen", "Tabletop", "Panorama", "Super Color", "Micro Vs."};   // the Game & Watch series, for Nintendo > Type
static string lcdSeries(const string &file) { static std::map<string, string> m; static bool got; if (!got) { got = true; std::ifstream f(APP + "/assets/series-lcd.txt"); string l; while (std::getline(f, l)) if (auto e = l.find('='); e != string::npos && l[0] != '#') m[l.substr(0, e)] = l.substr(e + 1); } auto i = m.find(fs::path(file).stem().string()); return i == m.end() ? "" : i->second; }   // assets/series-lcd.txt: "gnw_ball=Silver"
static string genreKey(const System &s, const string &file) { return markKey("genre:", s, file); }   // the player's own choice: "Racing,Sports"; it goes before the list
static bool ownGenre(const System &s, const string &file) { auto i = prefs.lower_bound("genre:"); return i != prefs.end() && !i->first.compare(0, 6, "genre:") && prefs.count(genreKey(s, file)); }
static vector<string> genresOf(const System &s, const string &file) {
    if (ownGenre(s, file)) { vector<string> r; std::istringstream i(prefs[genreKey(s, file)]); string g; while (std::getline(i, g, ',')) r.push_back(g); if (r.empty()) r.push_back("Other"); return r; }
    if (byCompany(s)) { static std::map<string, string> who; static bool got; if (!got) { got = true; std::ifstream f(APP + "/assets/companies-lcd.txt"); string l; while (std::getline(f, l)) if (auto e = l.find('='); e != string::npos) who[l.substr(0, e)] = l.substr(e + 1); }
        auto i = who.find(fs::path(file).stem().string()); vector<string> r{i == who.end() ? "Other" : i->second};
        static std::set<string> wip; static bool gotW; if (!gotW) { gotW = true; std::ifstream f(APP + "/assets/wip-lcd.txt"); string l; while (std::getline(f, l)) if (auto e = l.find('='); e != string::npos) wip.insert(l.substr(0, e)); }
        if (wip.count(fs::path(file).stem().string())) r.push_back("WIP"); return r; }   // WIP: the games not playable yet (assets/wip-lcd.txt), also under their maker
    return {"Other"}; }   // LCD.sim: no list of genres yet (on the HP Retro assets/genres.txt has none for it either), only the owner's own choice
static bool isKind(const System &s, const string &file, const string &genre) {
    if (byCompany(s) && genre.find('|') != string::npos) { std::istringstream i(genre); string g; bool first = true; while (std::getline(i, g, '|')) { if (first) { first = false; if (!isKind(s, file, g)) return false; } else if (isdigit((unsigned char)g[0]) ? prop("year:", s, file) != g : lcdSeries(file) != g) return false; } return true; }   // LCD.emu: "Nintendo|Wide Screen|1982" = the company, then its Game & Watch type and its year
    if (genre == "Favorites") return pref(favKey(s, file), 0); auto v = genresOf(s, file); return std::find(v.begin(), v.end(), genre) != v.end(); }
static bool hasGenres(const System &s, const vector<Game> &g) { int known = 0; for (auto &x : g) known += !isKind(s, x.file, "Other"); return g.size() >= 8 && known * 2 >= (int)g.size(); }   // (PICO-8's games have none)
static string shortKinds(const string &g, bool brief = false) { string r; int more = 0; for (char c : g) if (c == '|') { if (brief) more++; else r += " · "; } else if (!more) r += c; return more ? r + " + " + std::to_string(more) : r; }
static bool nintendoBox(const System &s, const vector<Game> &all, string &genre) {   // LCD.emu with Nintendo chosen: the companies, and under them Type (Game & Watch series) and Year to narrow Nintendo's games; true = something else than before
    struct Tile { string name; int part; int x, y, w, h; }; vector<Tile> v; string pick[3] = {"Nintendo"}; const int gap = dp(10), x0 = dp(40), cols = 6, w = (W - 2 * x0 - (cols - 1) * gap) / cols, h = dp(46); int y = dp(118); struct Head { string name; int y; }; vector<Head> heads;
    vector<string> years; { std::set<string> ys; for (auto &g : all) if (isKind(s, g.file, "Nintendo")) if (string yr = prop("year:", s, g.file); !yr.empty()) ys.insert(yr); years.assign(ys.begin(), ys.end()); }
    auto add = [&](const string &head, const vector<string> &names, int part) { heads.push_back({head, y}); y += dp(20); int i = 0; for (auto &n : names) { int c = 0; if (n == "All games") c = all.size(); else for (auto &g : all) c += isKind(s, g.file, part ? "Nintendo|" + n : n); if (!c) continue; v.push_back({n, part, x0 + i % cols * (w + gap), y + i / cols * (h + gap), w, h}); i++; } y += (i + cols - 1) / cols * (h + gap) + dp(16); };
    { vector<string> c = {"All games"}; c.insert(c.end(), COMPANIES.begin(), COMPANIES.end()); add("Company", c, 0); } add("Type", GNW_TYPES, 1); add("Year", years, 2);
    { std::istringstream i(genre); string g; bool first = true; while (std::getline(i, g, '|')) { if (first) { first = false; continue; } pick[isdigit((unsigned char)g[0]) ? 2 : 1] = g; } }
    auto joined = [&](int part, const string &as) { string r = "Nintendo"; for (int p : {1, 2}) { const string &x = p == part ? as : pick[p]; if (!x.empty()) r += "|" + x; } return r; };
    auto count = [&](const string &g) { int n = 0; for (auto &x : all) n += isKind(s, x.file, g); return n; };
    int sel = 0; vector<int> n(v.size()); bool fresh = true; for (size_t i = 0; i < v.size(); i++) if (v[i].part == 0 && v[i].name == "Nintendo") sel = i; for (size_t i = 0; i < v.size(); i++) if (v[i].part && pick[v[i].part] == v[i].name) { sel = i; break; }
    auto go = [&](int dx, int dy) { long best = -1; int to = sel; const Tile &a = v[sel]; for (size_t i = 0; i < v.size(); i++) { const Tile &b = v[i]; int X = b.x - a.x, Y = b.y - a.y; if (dx ? (Y || X * dx <= 0) : Y * dy <= 0) continue; long d = dx ? labs(X) : labs(Y) * 10000L + labs(X); if (best < 0 || d < best) { best = d; to = i; } } sel = to; };
    memset(act, 0, sizeof act); tapped = false;
    while (!quitApp) {
        input(); runTest(); int hit = -1; bool leave = act[BACK] || act[MENU] || act[KIND] || ltPulled();
        if (act[LEFT]) go(-1, 0); if (act[RIGHT]) go(1, 0); if (act[UP]) go(0, -1); if (act[DOWN]) go(0, 1); if (act[OK]) hit = sel;
        if (fresh) { fresh = false; for (size_t i = 0; i < v.size(); i++) n[i] = v[i].name == "All games" ? (int)all.size() : v[i].part ? count(joined(v[i].part, v[i].name)) : count(v[i].name); }
        const string now = joined(-1, ""); const int found = count(now);
        background(); if (header(s.tag, s.color, std::to_string(found) + (found == 1 ? " game" : " games"), true)) leave = true; if (askQuit) { askQuit = false; leave = true; }
        text(shortKinds(now), W / 2, dp(88), 22, col(0xE8B923), true, 1, W - dp(80));
        for (auto &q : heads) text(q.name, x0, q.y, 16, col(0x98A1B3), true);
        for (size_t i = 0; i < v.size(); i++) { auto &t = v[i]; bool on = (int)i == sel, is = t.part ? pick[t.part] == t.name : t.name == "Nintendo", none = !n[i] && !is; if (in(t.x, t.y, t.w, t.h)) { hit = i; sel = i; }
            if (on) box(t.x - dp(3), t.y - dp(3), t.w + dp(6), t.h + dp(6), dp(15), col(0xE8B923)); box(t.x, t.y, t.w, t.h, dp(12), is ? tintOf(s) : col(none ? 0x14171F : on ? 0x3A4356 : 0x24272F));
            text(t.name, t.x + dp(14), t.y + t.h / 2, 18, col(none ? 0x4A5162 : 0xFFFFFF), true, 0, t.w - dp(62)); text(std::to_string(n[i]), t.x + t.w - dp(12), t.y + t.h / 2, 14, col(is ? 0xFFFFFF : none ? 0x3A4050 : 0x98A1B3), false, 2); }
        text("A = on / off   ·   B = show " + (found == 1 ? string("the game") : "the " + std::to_string(found) + " games"), W / 2, H - dp(24), 15, col(0x8A93A6), false, 1); drawToast(); present(); trimTexts();
        if (hit >= 0) { auto &t = v[hit];
            if (!t.part) { if (t.name == "Nintendo") { pick[1].clear(); pick[2].clear(); fresh = true; continue; } const string was = genre; genre = t.name == "All games" ? "" : t.name; return genre != was; }   // another company: as the company filter does
            if (pick[t.part] == t.name) pick[t.part].clear(); else if (n[hit]) pick[t.part] = t.name; else toast("None of those together"); fresh = true; continue; }
        if (leave) { bool other = now != genre; genre = now; return other; }
    }
    return false;
}
static bool genreBox(const System &s, const vector<Game> &all, string &genre) {   // true: genre is the new choice ("" = all games)
    if (byCompany(s) && !genre.compare(0, 8, "Nintendo")) return nintendoBox(s, all, genre);   // Nintendo chosen: the Filter again narrows it by type and year
    struct Tile { string name; int n; }; vector<Tile> v{{"All games", (int)all.size()}}; for (auto &k : byCompany(s) ? COMPANIES : GENRES) { int n = 0; for (auto &x : all) n += isKind(s, x.file, k); if (n) v.push_back({k, n}); }
    int sel = 0; for (size_t i = 0; i < v.size(); i++) if (v[i].name == genre) sel = i; const int cols = 4, N = v.size(), rows = (N + cols - 1) / cols, gap = dp(12), x0 = dp(40), y0 = dp(140), w = (W - 2 * x0 - (cols - 1) * gap) / cols, h = std::min(dp(96), (H - y0 - dp(70) - (rows - 1) * gap) / rows);
    while (!quitApp) {
        input(); runTest(); ltPulled(); int hit = -1; if (act[BACK] || act[MENU] || act[KIND]) return false;
        if (act[LEFT] && sel) sel--; if (act[RIGHT] && sel < N - 1) sel++; if (act[UP] && sel >= cols) sel -= cols; if (act[DOWN] && sel / cols < rows - 1) sel = std::min(sel + cols, N - 1); if (act[OK]) hit = sel;
        background(); if (header(s.tag, s.color, "", true)) return false; if (askQuit) { askQuit = false; return false; }
        text(byCompany(s) ? "Which company?" : "What kind of game?", W / 2, dp(104), 26, col(0xF2F4F8), true, 1);
        for (int i = 0; i < N; i++) {
            int x = x0 + i % cols * (w + gap), y = y0 + i / cols * (h + gap); bool on = i == sel, now = v[i].name == genre || (!i && genre.empty()); if (in(x, y, w, h)) hit = i;
            if (on) box(x - dp(4), y - dp(4), w + dp(8), h + dp(8), dp(18), col(0xE8B923)); box(x, y, w, h, dp(14), col(v[i].name == "Bad Games" ? (on ? 0x7A2B2B : 0x4A1F22) : v[i].name == "Favorites" ? (on ? 0x6B5716 : 0x40350F) : on ? 0x3A4356 : 0x24272F));
            text(v[i].name, x + w / 2, y + h / 2 - dp(11), 21, col(now ? 0xE8B923 : 0xFFFFFF), true, 1, w - dp(16)); text(std::to_string(v[i].n) + (v[i].n == 1 ? " game" : " games"), x + w / 2, y + h / 2 + dp(17), 14, col(0x98A1B3), false, 1);
        }
        text("A  choose        B  back", W / 2, H - dp(32), 15, col(0x8A93A6), false, 1); drawToast(); present(); trimTexts();
        if (hit >= 0) { genre = hit ? v[hit].name : ""; return true; }
    }
    return false;
}

static string genreLine(const System &s, const string &file) { string r; for (auto &g : genresOf(s, file)) r += (r.empty() ? "" : ", ") + g; return r == "Other" ? "Not known" : r; }
static bool genrePick(const System &s, const string &file, const string &name) {   // the genres of one game, each on or off; true = changed
    vector<string> v; for (auto &g : GENRES) if (g != "Favorites" && g != "Other") v.push_back(g); const int G = v.size(); v.push_back("Put it back"); v.push_back("Done");
    int sel = 0; bool changed = false; const int cols = 4, N = v.size(), rows = (N + cols - 1) / cols, gap = dp(12), x0 = dp(40), y0 = dp(150), w = (W - 2 * x0 - (cols - 1) * gap) / cols, h = std::min(dp(84), (H - y0 - dp(60) - (rows - 1) * gap) / rows); { auto now = genresOf(s, file); for (int i = G; i-- > 0;) if (std::find(now.begin(), now.end(), v[i]) != now.end()) sel = i; } memset(act, 0, sizeof act); tapped = false;
    while (!quitApp) {
        input(); runTest(); int hit = -1; if (act[BACK] || act[MENU]) break;
        if (act[LEFT] && sel) sel--; if (act[RIGHT] && sel < N - 1) sel++; if (act[UP] && sel >= cols) sel -= cols; if (act[DOWN] && sel / cols < rows - 1) sel = std::min(sel + cols, N - 1); if (act[OK]) hit = sel;
        auto now = genresOf(s, file); background(); if (header(s.tag, s.color, "Change genre", true)) break; if (askQuit) { askQuit = false; break; }
        text("What kind of game is " + name + "?", W / 2, dp(100), 24, col(0xF2F4F8), true, 1, W - dp(80)); text("You can pick more than one", W / 2, dp(128), 14, col(0x8A93A6), false, 1);
        for (int i = 0; i < N; i++) {
            int x = x0 + i % cols * (w + gap), y = y0 + i / cols * (h + gap); bool on = i == sel, is = i < G && std::find(now.begin(), now.end(), v[i]) != now.end(); if (in(x, y, w, h)) hit = i;
            if (on) box(x - dp(4), y - dp(4), w + dp(8), h + dp(8), dp(18), col(0xE8B923)); box(x, y, w, h, dp(14), is ? tintOf(s) : i == G + 1 ? col(0x2F62D8) : col(on ? 0x3A4356 : 0x24272F)); text(v[i], x + w / 2, y + h / 2 - (i == G ? dp(10) : 0), 20, col(is || i >= G || on ? 0xFFFFFF : 0xB8C0D0), is || i >= G, 1, w - dp(16)); if (i == G) text("as it was at first", x + w / 2, y + h / 2 + dp(15), 13, col(0x98A1B3), false, 1);
        }
        text("A = on / off   ·   B = done", W / 2, H - dp(26), 14, col(0x8A93A6), false, 1); drawToast(); present(); trimTexts();
        if (hit == G + 1) break; if (hit < 0) continue; changed = true; sel = hit; if (hit == G) { prefs.erase(genreKey(s, file)); savePrefs(); toast("Back as it was"); continue; }
        auto at = std::find(now.begin(), now.end(), v[hit]); if (at != now.end()) now.erase(at); else now.push_back(v[hit]); string o; for (auto &g : now) if (g != "Other") o += (o.empty() ? "" : ",") + g; prefs[genreKey(s, file)] = o; savePrefs();
    }
    memset(act, 0, sizeof act); tapped = false; if (changed) genreRound++; return changed;
}

// ------------------------------------------------------------------ a game's properties: assets/info.txt, if there is one, has "lcd/gamewatchball=1980|Nintendo|1" (year, company, players); what the player changes is kept in the settings and goes first
static string prop(const char *what, const System &s, const string &file) {   // what: "name:", "year:", "by:", "players:"
    auto own = prefs.find(markKey(what, s, file)); if (own != prefs.end()) return own->second; if (!strcmp(what, "name:")) return "";
    if (isLcdSim(s)) { lcdsimUnpack(); auto i = lcdsimInfo().find(fs::path(file).stem().string()); if (i == lcdsimInfo().end()) return ""; auto g = [&](const char *n) { auto j = i->second.find(n); return j == i->second.end() ? string() : j->second; };   // LCD.sim: the zip's console/info.txt
        return !strcmp(what, "year:") ? g("year") : !strcmp(what, "by:") ? g("company") : g("players").empty() ? string("1") : g("players"); }
    if (!strcmp(s.id, "lcd") && !strcmp(what, "year:")) { static std::map<string, string> y; static bool got; if (!got) { got = true; std::ifstream f(APP + "/assets/years-lcd.txt"); string l; while (std::getline(f, l)) if (auto e = l.find('='); e != string::npos) y[l.substr(0, e)] = l.substr(e + 1); } if (auto i = y.find(fs::path(file).stem().string()); i != y.end()) return i->second; }   // LCD.emu: assets/years-lcd.txt, "gnw_ball=1980" (the years in the core's game list)
    static std::map<string, string> known; static bool read; if (!read) { read = true; std::ifstream f(APP + "/assets/info.txt"); string l; while (std::getline(f, l)) if (auto e = l.find('='); e != string::npos) known[l.substr(0, e)] = l.substr(e + 1); }
    auto i = known.find(string(s.id) + "/" + titleKey(file)); if (i == known.end()) return ""; const string &v = i->second; size_t a = v.find('|'), b = v.rfind('|'); if (a == string::npos || a == b) return ""; return !strcmp(what, "year:") ? v.substr(0, a) : !strcmp(what, "by:") ? v.substr(a + 1, b - a - 1) : v.substr(b + 1); }
static void setProp(const char *what, const System &s, const string &file, const string &v) { prefs[markKey(what, s, file)] = v; savePrefs(); genreRound++; }
static bool typeBox(const System &s, const string &ask, string &val, bool digits) {   // a keyboard on the screen; true = Done was chosen and val is the new text
    const vector<string> K = digits ? vector<string>{"12345", "67890"} : vector<string>{"1234567890", "QWERTYUIOP", "ASDFGHJKL'", "ZXCVBNM-.&", "!?:,()+/#*"}, S = digits ? vector<string>{"Delete", "Clear", "Done"} : vector<string>{"ABC / abc", "Space", "Delete", "Clear", "Done"};
    string t = val; bool flip = false, ok = false; int r = digits ? 0 : 1, c = 0; const int R = K.size(), C = K[0].size(), gap = dp(9), w = dp(digits ? 118 : 100), h = dp(60), x0 = (W - C * w - (C - 1) * gap) / 2, y0 = dp(digits ? 260 : 226), full = C * w + (C - 1) * gap, sn = S.size(), sw = (full - (sn - 1) * gap) / sn;
    typing = &t; typeDone = false; typeMax = digits ? 4 : 60; SDL_StartTextInput(); memset(act, 0, sizeof act); tapped = false;
    while (!quitApp) {
        input(); runTest(); if (typeDone) { ok = true; break; } if (act[BACK] || act[MENU]) break; string hit; bool up = (t.empty() || t.back() == ' ') != flip;
        if (act[UP] && r) r--; if (act[DOWN] && r < R) r++; if (r < R) { if (act[LEFT] && c) c--; if (act[RIGHT] && c < C - 1) c++; } else { int k = c * sn / C; if (act[LEFT] && k) k--; if (act[RIGHT] && k < sn - 1) k++; if (act[LEFT] || act[RIGHT]) c = (k * C + C / 2) / sn; }
        const int k = c * sn / C; if (act[OK]) hit = r < R ? string(1, K[r][c]) : S[k]; if (act[FIND]) hit = "Delete"; if (act[SETUP] && !digits) hit = "Space";
        background(); bool out = header(s.tag, s.color, "", true); if (askQuit) { askQuit = false; break; } if (out) break; text(ask, W / 2, dp(104), 24, col(0xF2F4F8), true, 1, W - dp(80));
        box(x0, dp(132), full, dp(62), dp(14), col(0xE8B923)); box(x0 + dp(3), dp(135), full - dp(6), dp(56), dp(12), col(0x14171F)); int tw = std::min(textW(t, dp(24), true), full - dp(50)); if (!t.empty()) text(t, x0 + dp(20), dp(163), 24, col(0xFFFFFF), true, 0, full - dp(48)); if (SDL_GetTicks() / 500 % 2) box(x0 + dp(22) + tw, dp(148), dp(3), dp(30), 0, col(0xE8B923));
        for (int i = 0; i < R; i++) for (int j = 0; j < C; j++) { int x = x0 + j * (w + gap), y = y0 + i * (h + gap); bool on = r == i && c == j; char q = K[i][j]; if (!up) q = tolower(q); if (on) box(x - dp(3), y - dp(3), w + dp(6), h + dp(6), dp(15), col(0xE8B923)); box(x, y, w, h, dp(12), col(on ? 0x3A4356 : 0x24272F)); text(string(1, q), x + w / 2, y + h / 2, 23, col(0xFFFFFF), true, 1); if (in(x, y, w, h)) { r = i; c = j; hit = string(1, K[i][j]); } }
        for (int i = 0; i < sn; i++) { int x = x0 + i * (sw + gap), y = y0 + R * (h + gap); bool on = r == R && k == i; if (on) box(x - dp(3), y - dp(3), sw + dp(6), h + dp(6), dp(15), col(0xE8B923)); box(x, y, sw, h, dp(12), S[i] == "Done" ? col(0x2F62D8) : col(on ? 0x3A4356 : 0x1E2430)); text(S[i], x + sw / 2, y + h / 2, 18, col(0xFFFFFF), true, 1); if (in(x, y, sw, h)) { r = R; c = (i * C + C / 2) / sn; hit = S[i]; } }
        text(digits ? "A = press   ·   X = delete   ·   B = cancel" : "A = press   ·   X = delete   ·   Y = space   ·   B = cancel   ·   a real keyboard works too", W / 2, H - dp(26), 14, col(0x8A93A6), false, 1); drawToast(); present(); trimTexts();
        if (hit == "Done") { ok = true; break; } if (hit == "Delete") dropLast(t); else if (hit == "Clear") t.clear(); else if (hit == "ABC / abc") flip = !flip; else if (hit == "Space") { if (t.size() < typeMax && !t.empty()) t += ' '; } else if (!hit.empty() && t.size() < typeMax) { t += up ? hit[0] : (char)tolower(hit[0]); flip = false; }
    }
    typing = nullptr; SDL_StopTextInput(); memset(act, 0, sizeof act); tapped = false; if (!ok) return false; while (!t.empty() && t.back() == ' ') t.pop_back(); while (!t.empty() && t[0] == ' ') t.erase(0, 1); val = t; return true; }
static vector<SetRow> propRows(const System &s, const string &file, string &title) {   // title: follows a new name at once
    vector<SetRow> r; auto say = [](const string &v) { return v.empty() ? string("Not known") : v; }; string year = prop("year:", s, file), by = prop("by:", s, file); int pl = atoi(prop("players:", s, file).c_str());
    r.push_back({"Name", "", title, {}, 0, [&](int) { string n = title; if (typeBox(s, "What is this game called?", n, false) && !n.empty() && n != title) { title = n; setProp("name:", s, file, n); } }, "A"});
    if (byCompany(s)) { string now = genresOf(s, file)[0]; vector<string> o(COMPANIES.begin() + 1, COMPANIES.end()); int k = std::find(o.begin(), o.end(), now) - o.begin(); r.push_back({"Company", "", "", o, k, [&, o](int v) { prefs[genreKey(s, file)] = o[v]; savePrefs(); genreRound++; }}); }
    else r.push_back({"Genre", "", genreLine(s, file), {}, 0, [&](int) { genrePick(s, file, title); }, "genre"});
    r.push_back({"Year", "", say(year), {}, 0, [&, year](int) { string v = year; if (typeBox(s, "What year did it come out?", v, true)) { int y = atoi(v.c_str()); if (v.empty() || (y >= 1950 && y <= 2099)) setProp("year:", s, file, v); else toast(v + " is not a year"); } }, "#"});
    if (!byCompany(s)) r.push_back({"Company", "", say(by), {}, 0, [&, by](int) { string v = by; if (typeBox(s, "Which company made it?", v, false)) setProp("by:", s, file, v); }, "C"});
    r.push_back({"Players", "", pl ? "" : "Not known yet.", {"1", "2", "3", "4", "5 or more"}, std::min(pl, 5) - 1, [&](int v) { setProp("players:", s, file, std::to_string(v + 1)); }});
    bool own = false; for (auto w : {"name:", "genre:", "year:", "by:", "players:"}) own |= prefs.count(markKey(w, s, file)) > 0;
    if (own) r.push_back({"Put it all back", "", "As it was before you changed it.", {}, 0, [&](int) { for (auto w : {"name:", "genre:", "year:", "by:", "players:"}) prefs.erase(markKey(w, s, file)); savePrefs(); genreRound++; for (auto &g : listGames(s, 2)) if (fs::path(g.file).filename() == fs::path(file).filename()) title = g.name; toast("Back as it was"); }, "reset"});
    return r; }


// ------------------------------------------------------------------ "Search": two letters, then the shelf jumps to the first game that begins so
static int letterBox(const System &s, const vector<Game> &g) {   // returns the game's place on the shelf, or -1
    char one = 0; int sel = 0; auto at = [&](size_t i, size_t k) { const string &n = g[i].name; return k < n.size() ? (char)toupper((unsigned char)n[k]) : ' '; };
    auto find = [&](char a, char b) { for (size_t i = 0; i < g.size(); i++) if (at(i, 0) == a && (!b || at(i, 1) == b)) return (int)i; return -1; };
    auto works = [&](int i) { return i == 26 ? one != 0 : one ? find(one, 'A' + i) >= 0 : find('A' + i, 0) >= 0; };   // 26: "All of A"
    auto first = [&] { for (int i = 0; i < 27; i++) if (works(i)) return i; return 0; }; sel = first();
    while (!quitApp) {
        input(); runTest(); int hit = -1; const int cols = 9;
        if (act[BACK] || act[MENU]) { if (!one) return -1; sel = one - 'A'; one = 0; continue; }
        if (act[LEFT]) for (int i = sel - 1; i >= 0; i--) if (works(i)) { sel = i; break; }   // letters without games are skipped
        if (act[RIGHT]) for (int i = sel + 1; i < 27; i++) if (works(i)) { sel = i; break; }
        if (act[UP] || act[DOWN]) for (int r = sel / cols + (act[DOWN] ? 1 : -1), best = -1; r >= 0 && r < 3; r += act[DOWN] ? 1 : -1) { for (int c = 0; c < cols; c++) if (works(r * cols + c) && (best < 0 || abs(c - sel % cols) < abs(best % cols - sel % cols))) best = r * cols + c; if (best >= 0) { sel = best; break; } }
        if (typed && works(typed - 'A')) hit = typed - 'A'; else if (act[OK]) hit = sel;
        background(); if (header(s.tag, s.color, "", true)) { if (!one) return -1; sel = one - 'A'; one = 0; continue; } if (askQuit) { askQuit = false; return -1; }   // here the x only closes the letters
        text(one ? "Second letter" : "First letter", W / 2, dp(118), 26, col(0xF2F4F8), true, 1);
        for (int k = 0; k < 2; k++) { int x = W / 2 - dp(68) + k * dp(72), y = dp(150); bool now = k == (one ? 1 : 0); box(x - dp(2), y - dp(2), dp(68), dp(76), dp(14), col(now ? 0xE8B923 : 0x3A4356)); box(x, y, dp(64), dp(72), dp(12), col(0x121620)); if (k == 0 && one) text(string(1, one), x + dp(32), y + dp(36), 36, col(0xFFFFFF), true, 1); }
        int gap = dp(12), kw = (W - dp(120) - 8 * gap) / cols, kh = dp(110), x0 = dp(60), y0 = dp(262);
        for (int i = 0; i < 27; i++) {
            if (i == 26 && !one) break; bool ok = works(i), on = i == sel; int x = x0 + i % cols * (kw + gap), y = y0 + i / cols * (kh + gap); if (ok && in(x, y, kw, kh)) hit = i;
            if (on) box(x - dp(4), y - dp(4), kw + dp(8), kh + dp(8), dp(18), col(0xE8B923)); box(x, y, kw, kh, dp(14), col(on ? 0x3A4356 : ok ? 0x24272F : 0x12141A));
            text(i == 26 ? string("All ") + one : string(1, 'A' + i), x + kw / 2, y + kh / 2, i == 26 ? 24 : 38, col(ok ? 0xFFFFFF : 0x3A4050), true, 1);
        }
        text(one ? "B  back to the first letter" : "B  back", W / 2, H - dp(44), 15, col(0x8A93A6), false, 1); drawToast(); present(); trimTexts();
        if (hit >= 0) { if (hit == 26) return find(one, 0); if (one) return find(one, 'A' + hit); one = 'A' + hit; sel = first(); }
    }
    return -1;
}
static void star(int x, int y, int r, SDL_Color c) {   // the font has none
    SDL_Vertex v[11]; int k[30]; v[0] = {{(float)x, (float)y}, c, {0, 0}};
    for (int i = 0; i < 10; i++) { float a = (float)i * .6283185f - 1.5707963f, q = i % 2 ? r * .42f : (float)r; v[i + 1] = {{x + q * cosf(a), y + q * sinf(a)}, c, {0, 0}}; k[i * 3] = 0; k[i * 3 + 1] = i + 1; k[i * 3 + 2] = (i + 1) % 10 + 1; }
    SDL_RenderGeometry(ren, nullptr, v, 11, k, 30);
}
static void shelf(const System &s) {
    static string genre; static const System *genreFor; if (genreFor != &s) { genreFor = &s; genre.clear(); }   // the chosen kind of game, until the shelf is left
    vector<Game> all = listGames(s), g; bool kinds = hasGenres(s, all); for (auto &x : all) kinds |= pref(favKey(s, x.file), 0) != 0 || (!byCompany(s) && ownGenre(s, x.file)); for (auto &x : all) if (genre.empty() || isKind(s, x.file, genre)) g.push_back(x); if (g.empty() && !genre.empty()) { genre.clear(); g = all; }
    Grid gr; int last = pref(string("last:") + s.id, 0); while (gr.sel < (int)g.size() - 1 && g[gr.sel].at < last) gr.sel++; bool first = true;
    std::map<string, string> covers; { std::error_code e; for (auto &f : fs::directory_iterator(APP + "/assets/boxart-" + s.id, e)) covers.emplace(titleKey(f.path().filename().string()), f.path().string()); }   // for games whose file has another name than their cover
    const int cols = s.artW > s.artH ? 5 : 6, top = dp(80), n = g.size(), cw = (W - dp(48)) / cols, pw = cw - dp(22), ph = pw * s.artH / s.artW, rowH = ph + dp(46);
    while (!quitApp) {
        input(); runTest(); if (ltPulled()) act[KIND] = true; auto again = [&] { for (auto &x : g) if (x.art.t) SDL_DestroyTexture(x.art.t); memset(act, 0, sizeof act); tapped = false; }; auto stay = [&](const string &f) { for (auto &x : listGames(s)) if (x.file == f) setPref(string("last:") + s.id, x.at); again(); };   // stay: the shelf anew, on the same game, also when its name moved it
        if (!askQuit && act[BACK] && !genre.empty()) { if (n) setPref(string("last:") + s.id, g[gr.sel].at); genre.clear(); again(); return shelf(s); }   // B: first all games again, then the consoles
        if (!askQuit && (act[BACK] || act[MENU])) break;
        if (!askQuit) gr.move(n, cols, rowH, top); if (first) { gr.y = gr.to; first = false; }
        background(); int start = -1, del = -1, budget = 3; SDL_Rect clip{0, top - dp(6), W, H - top + dp(6)}; SDL_RenderSetClipRect(ren, &clip);
        for (int i = 0; i < n; i++) {
            int x = dp(24) + i % cols * cw, y = top + i / cols * rowH - (int)gr.y;
            if (y > H + rowH || y + rowH < top - rowH) {   // far away: let its picture go
                if (g[i].art.t && (y > H + 4 * rowH || y + 5 * rowH < top)) { SDL_DestroyTexture(g[i].art.t); g[i].art = {}; g[i].tried = false; } continue; }
            if (!g[i].tried && budget-- > 0) { string n = stem(g[i].file) + ".jpg"; g[i].art = loadPic(isLcdSim(s) ? lcdsimFile(stem(g[i].file), "boxart.jpg") : APP + "/assets/boxart-" + s.id + "/" + n, pw, ph, dp(8), true);
                if (!g[i].art.t) { auto c = covers.find(titleKey(g[i].file)); if (c != covers.end()) g[i].art = loadPic(c->second, pw, ph, dp(8), true); }
                g[i].tried = true; }
            bool on = i == gr.sel; int bx = x + dp(5), bw = cw - dp(10), bh = rowH - dp(10);
            if (on) box(bx - dp(4), y - dp(4), bw + dp(8), bh + dp(8), dp(16), col(0xE8B923)); box(bx, y, bw, bh, dp(13), col(on ? 0x3A4356 : 0x24272F));
            if (g[i].art.t) put(g[i].art, x + cw / 2, y + dp(6) + ph / 2);
            else if (g[i].tried) { box(x + (cw - pw) / 2, y + dp(6), pw, ph, dp(8), col(0x1A1F33)); text(g[i].name, x + cw / 2, y + ph / 2, 16, col(0xFFFFFF), true, 1, pw - dp(16)); }
            if (pref(favKey(s, g[i].file), 0)) { box(bx + bw - dp(38), y + dp(10), dp(28), dp(28), dp(14), col(0x0B0D12, 225)); star(bx + bw - dp(24), y + dp(24), dp(10), col(0xE8B923)); }
            text(g[i].name, x + cw / 2, y + ph + dp(21), 13.5f, col(on ? 0xFFFFFF : 0xE4E8F0), true, 1, bw - dp(14));
            if (!askQuit && tapY > top && in(bx, y, bw, bh)) { gr.sel = i; start = i; }
            if (!askQuit && pressMs > 700 && pressY > top && pressX >= bx && pressX < bx + bw && pressY >= y && pressY < y + bh) {   // held: a bar fills up, then it asks
                gr.sel = i; gr.free = true; pressBar = true; int m = dp(12), full = bw - 2 * m, by = y + ph / 2 - dp(24); box(bx + m - dp(4), by, full + dp(8), dp(56), dp(10), col(0x0B0D12, 235)); text("Keep holding for options", x + cw / 2, by + dp(18), 13, col(0xFFFFFF), true, 1, full);
                box(bx + m, by + dp(36), full, dp(10), dp(5), col(0x3A4356)); box(bx + m, by + dp(36), std::max(dp(10), (int)(full * std::min<Uint32>(pressMs, HOLD) / HOLD)), dp(10), dp(5), col(0xE8B923));
                if (pressMs >= HOLD) { pressUsed = true; del = i; } }
        }
        SDL_RenderSetClipRect(ren, nullptr);
        if (!n) { text("No " + string(s.name) + " games yet.", W / 2, H / 2 - dp(14), 20, col(0xB8C0D0), false, 1); text("Put them in " + GAMES + "/" + s.folder, W / 2, H / 2 + dp(16), 16, col(0x8A93A6), false, 1); }
        string count = std::to_string(n) + (n == 1 ? " game" : " games"); bool back = header(s.tag, s.color, count, true), setup = false, find = false, kind = false; {   // the Settings button, left of the count
            int w = dp(136), x = W - dp(108) - textW(count, dp(15), false) - w, y = dp(20); box(x, y, w, dp(36), dp(10), col(0x3A4356)); text("Settings (Y)", x + w / 2, y + dp(18), 15, col(0xFFFFFF), true, 1); if (int sx = x - w - dp(12); n) { box(sx, y, w, dp(36), dp(10), col(0x3A4356)); text("Search (X)", sx + w / 2, y + dp(18), 15, col(0xFFFFFF), true, 1); if (!askQuit && (act[FIND] || in(sx, y, w, dp(36)))) find = true;
                if (int gx = sx - w - dp(12); kinds) { bool on = !genre.empty(); box(gx, y, w, dp(36), dp(10), col(on ? 0xE8B923 : 0x3A4356)); text(on ? shortKinds(genre, true) : byCompany(s) ? "Company (LT)" : "Genre (LT)", gx + w / 2, y + dp(18), 15, col(on ? 0x14171F : 0xFFFFFF), true, 1, w - dp(12)); if (!askQuit && (act[KIND] || in(gx, y, w, dp(36)))) kind = true; } } if (!askQuit && (act[SETUP] || in(x, y, w, dp(36)))) setup = true; }
        if (askQuit) quitBox(); else { if (back && !genre.empty()) { if (n) setPref(string("last:") + s.id, g[gr.sel].at); genre.clear(); again(); return shelf(s); } if (back) break; if (act[OK] && n) start = gr.sel; else if (act[DEL] && n) del = gr.sel; }
        drawToast(); present(); trimTexts();
        if (kind && !askQuit) { string was = genre; if (genreBox(s, all, genre) && genre != was && !quitApp) { setPref(string("last:") + s.id, genre.empty() && n ? g[gr.sel].at : 0); again(); return shelf(s); } memset(act, 0, sizeof act); tapped = false; continue; }
        if (find && !askQuit) { if (int i = letterBox(s, g); i >= 0) { gr.sel = i; gr.free = false; gr.vel = 0; } memset(act, 0, sizeof act); tapped = false; continue; }
        if (setup && !askQuit) {   // back on the shelf with the game chosen that was brought back, if one was
            int was = genreRound; string f = settings(s, n ? g[gr.sel].file : "", n ? g[gr.sel].name : ""); if (f.empty() && was != genreRound && n) { stay(g[gr.sel].file); return shelf(s); } if (f.empty()) continue; for (auto &x : g) if (x.art.t) SDL_DestroyTexture(x.art.t);
            g = listGames(s); for (int i = 0; i < (int)g.size(); i++) if (g[i].file == f) setPref(string("last:") + s.id, i); genre.clear(); return shelf(s); }
        if (del >= 0 && start < 0 && !askQuit && !quitApp) {
            int did = gameBox(s, g[del]); if (!did) { memset(act, 0, sizeof act); tapped = false; continue; } if (did == 3) { stay(g[del].file); return shelf(s); }
            for (auto &x : g) if (x.art.t) SDL_DestroyTexture(x.art.t); setPref(string("last:") + s.id, g[del].at); return shelf(s); }   // the next game takes its place
        if (start >= 0 && !askQuit && isLcd(s)) { SDL_Rect hr; if (handheldSpot(s.id, g[start].file, hr) && viewAsk(s, g[start]) < 0) start = -1; }   // Handheld or Full screen? asked each time, the last choice first
        if (start >= 0 && !askQuit) { setPref(string("last:") + s.id, g[start].at); int was = genreRound; play(s, g[start].file); if (was != genreRound && !quitApp) { stay(g[start].file); return shelf(s); } }
    }
    genre.clear(); for (auto &x : g) if (x.art.t) SDL_DestroyTexture(x.art.t);
    memset(act, 0, sizeof act);
}

static void home(const string &first) {
    struct Card { const System *s; int n; Tex pic; }; vector<Card> c;
    for (auto &s : SYSTEMS) c.push_back({&s, (int)listGames(s).size(), {}});
    Grid gr; const int cols = 5, top = dp(80), cw = (W - dp(48)) / cols, iw = cw - dp(24), ih = iw * 400 / 640, rowH = ih + dp(68);
    for (auto &x : c) x.pic = loadPic(APP + "/assets/consoles/" + x.s->id + ".png", iw - dp(8), ih - dp(8), 0, false);
    if (!first.empty()) for (size_t i = 0; i < c.size(); i++) if (first == c[i].s->id) { gr.sel = i; shelf(*c[i].s); c[i].n = listGames(*c[i].s).size(); }
    while (!quitApp) {
        input(); runTest(); ltPulled(); if (!askQuit) gr.move(c.size(), cols, rowH, top); background(); int open = -1;
        SDL_Rect clip{0, top - dp(6), W, H - top + dp(6)}; SDL_RenderSetClipRect(ren, &clip);   // cards slide away under the title
        for (int i = 0; i < (int)c.size(); i++) {
            int x = dp(24) + i % cols * cw, y = top + i / cols * rowH - (int)gr.y, bx = x + dp(6), bw = cw - dp(12), bh = rowH - dp(12); bool on = i == gr.sel; if (y > H + rowH || y + 2 * rowH < 0) continue;
            const System &s = *c[i].s;
            if (on) box(bx - dp(4), y - dp(4), bw + dp(8), bh + dp(8), dp(18), col(0xE8B923)); box(bx, y, bw, bh, dp(15), col(on ? 0x3A4356 : 0x24272F));
            box(x + (cw - iw) / 2, y + dp(6), iw, ih, dp(10), col(0xFFFFFF, 22)); put(c[i].pic, x + cw / 2, y + dp(6) + ih / 2); text(s.name, x + cw / 2, y + ih + dp(20), 17, col(0xFFFFFF), true, 1);
            Uint32 hue = s.color; SDL_Color light{(Uint8)(((hue >> 16 & 255) + 255) / 2), (Uint8)(((hue >> 8 & 255) + 255) / 2), (Uint8)(((hue & 255) + 255) / 2), 255};   // its colour, lifted so dark ones stay readable
            text(string(s.year) + "   ·   " + std::to_string(c[i].n) + (c[i].n == 1 ? " game" : " games"), x + cw / 2, y + ih + dp(42), 13, light, false, 1);
            if (!askQuit && tapY > top && in(bx, y, bw, bh)) { gr.sel = i; open = i; }
        }
        SDL_RenderSetClipRect(ren, nullptr);
        header("ALL CONSOLES", 0xB8C0D0, "", false);
        if (askQuit) quitBox(); else if (act[BACK] || act[MENU]) askQuit = true; else if (act[OK] && !c.empty()) open = gr.sel;
        drawToast(); present(); trimTexts();
        if (open >= 0 && !askQuit) { shelf(*c[open].s); c[open].n = listGames(*c[open].s).size(); }
    }
}

// --check: starts every game as fast as it goes and lists those that fail or show nothing in 20 seconds of game time
static void checkAll(const string &only, int part, int parts) {
    for (auto &s : SYSTEMS) { if (!only.empty() && only != s.id) continue; int ok = 0, n = 0, k = 0;
        for (auto &g : listGames(s)) { if (k++ % parts != part) continue; n++; if (!core::load(s, g.file)) { printf("FAILED %s\n", g.file.c_str()); continue; }
            const char *shots = getenv("CONSOLE_SHOTS"); const int F = shots ? atoi(getenv("CONSOLE_FRAMES") ? getenv("CONSOLE_FRAMES") : "1500") : 1200;   // CONSOLE_SHOTS=folder: plays each game this long with Start on the way, keeps a picture from before and after, and tells its speed
            auto shot = [&](const char *what) { const float a = core::av.geometry.aspect_ratio > 0 ? core::av.geometry.aspect_ratio : 4 / 3.f; const int h = 180, w = std::max(40, int(h * a)); SDL_Surface *p = surf(w, h); SDL_Texture *t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w, h); SDL_SetRenderTarget(ren, t); SDL_Rect r{0, 0, core::fw, core::fh}; if (core::frame) SDL_RenderCopy(ren, core::frame, &r, nullptr); SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, p->pixels, p->pitch); SDL_SetRenderTarget(ren, nullptr); SDL_DestroyTexture(t); SDL_SaveBMP(p, (string(shots) + "/" + stem(g.file) + what + ".bmp").c_str()); SDL_FreeSurface(p); };
            SDL_CloseAudioDevice(core::dev); core::dev = 0; bool seen = false; double spent = 0; int counted = 0; Uint64 worst = 0;
            for (int f = 0; f < F && (shots || !seen || f < 250); f++) { core::refreshStale(); testBtn[SDL_CONTROLLER_BUTTON_START] = shots ? (f > F * 2 / 3 && f % 100 < 6) : f > 200 && f < 206; if (shots) { if (f == F * 3 / 5) shot("-1"); if (f == F - 1) shot("-2"); } Uint64 a = SDL_GetPerformanceCounter(); core::step(); if (f > 120) { Uint64 u = SDL_GetPerformanceCounter() - a; spent += u; worst = std::max(worst, u); counted++; } core::flush(1);
                if (f % 50 == 49 && core::frame) { SDL_Surface *p = surf(64, 60); SDL_Texture *t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, 64, 60); SDL_SetRenderTarget(ren, t); SDL_Rect r{0, 0, core::fw, core::fh}; SDL_RenderCopy(ren, core::frame, &r, nullptr);
                    SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, p->pixels, p->pitch); SDL_SetRenderTarget(ren, nullptr); SDL_DestroyTexture(t); Uint32 *q = (Uint32 *)p->pixels; for (int i = 1; i < 64 * 60; i++) if (q[i] != q[0]) seen = true; SDL_FreeSurface(p); } }
            if (shots) printf("SPEED %5.1f ms of %4.1f, worst %5.1f  %s\n", counted ? spent * 1000 / SDL_GetPerformanceFrequency() / counted : 0, 1000 / core::av.timing.fps, worst * 1000. / SDL_GetPerformanceFrequency(), fs::path(g.file).stem().string().c_str());
            if (seen) ok++; else printf("BLANK %s\n", g.file.c_str()); core::unload(); }
        printf("%s: %d of %d games show a picture\n", s.name, ok, n); }
}

int main(int argc, char **argv) {
    setvbuf(stdout, nullptr, _IONBF, 0); bool check = false; string only; int part = 0, parts = 1; string direct, first;
    
#ifdef _WIN32
    { wchar_t m[4096]; GetModuleFileNameW(nullptr, m, 4096); APP = fs::path(m).parent_path().string(); const char *up = getenv("USERPROFILE"), *ad = getenv("APPDATA");
      GAMES = getenv("CONSOLE_GAMES") ? getenv("CONSOLE_GAMES") : string(up ? up : ".") + "/Console"; DATA = string(ad ? ad : ".") + "/Console for LCD.emu"; }   // games: <your folder>/Console/lcd
#else
    APP = fs::read_symlink("/proc/self/exe").parent_path().string(); GAMES = string(getenv("HOME")) + "/Console"; DATA = string(getenv("HOME")) + "/.local/share/console-app";
#endif
   
    for (int i = 1; i < argc; i++) {
        string a = argv[i];
        if (a == "--test" && i + 1 < argc) { std::istringstream s(argv[++i]); string t; while (s >> t) script.push_back(t); testing = true; }
        else if (a == "--data" && i + 1 < argc) DATA = argv[++i]; else if (a == "--window") windowed = true; else if (a == "--shelf" && i + 1 < argc) first = argv[++i]; else if (a == "--game" && i + 1 < argc) direct = argv[++i];   // --game "lcd/tsonic" starts the first match
        else if (a == "--check") { check = windowed = true; if (i + 1 < argc) only = argv[++i]; if (i + 1 < argc) sscanf(argv[++i], "%d/%d", &part, &parts); }   // --check lcd 0/4
    }
    fs::create_directories(DATA); loadPrefs(); setenv("SDL_VIDEO_X11_WMCLASS", "console", 0); SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengl");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) || TTF_Init()) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    IMG_Init(IMG_INIT_JPG | IMG_INIT_PNG);
    win = SDL_CreateWindow("Console", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, getenv("CONSOLE_FULLHD") ? 1920 : 1280, getenv("CONSOLE_FULLHD") ? 1080 : 720, windowed ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
#ifndef _WIN32   // (on Windows it would swallow Alt+Tab and the Windows key)
    if (win && (!windowed || getenv("CONSOLE_GRAB"))) SDL_SetWindowKeyboardGrab(win, SDL_TRUE);   // so the power button comes here and not to the desktop's own shutdown box; let go by itself when Console closes
#endif
    if (testing && getenv("CONSOLE_GHOST")) SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 15, 0);
    if (win) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC | SDL_RENDERER_TARGETTEXTURE);
    if (!ren) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    if (SDL_Surface *ic = IMG_Load((APP + "/assets/console-icon.png").c_str())) { SDL_SetWindowIcon(win, ic); SDL_FreeSurface(ic); }
    SDL_GetRendererOutputSize(ren, &W, &H); U = std::min(H / 720.f, W / 1280.f);
    SDL_DisplayMode m; if (!SDL_GetWindowDisplayMode(win, &m) && m.refresh_rate > 0) refresh = m.refresh_rate;
    SDL_RendererInfo ri; SDL_GetRendererInfo(ren, &ri); printf("screen %dx%d %.0f Hz, %s\n", W, H, refresh, ri.name);
    SDL_StopTextInput();   // SDL turns typing on by itself (and a touch screen then shows its keyboard); typeBox() turns it on while a name is typed
    SDL_ShowCursor(SDL_DISABLE); if (!font(dp(16), true) || !font(dp(16), false)) { fprintf(stderr, "font missing\n"); return 1; }
    if (check) checkAll(only, part, parts);
    else if (!direct.empty()) { auto c = direct.find('/'); bool found = false; for (auto &s : SYSTEMS) if (direct.substr(0, c) == s.id) for (auto &g : listGames(s)) if (!found && fs::path(g.file).filename().string().rfind(direct.substr(c + 1), 0) == 0) { found = true; play(s, g.file); } if (!found) printf("no such game\n"); }
    else home(first);
    savePrefs(); TTF_Quit(); SDL_Quit();
    return 0;
}
