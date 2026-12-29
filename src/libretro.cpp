// LCD.emu inside Console: libretro entry points around the owner's own emulator (Desktop/LCDemuNX/source, its files unchanged here).
// A game is a MAME-style zip (program, melody, .svg art); each file in it is recognised by its SHA-1, as LCD.emu does.
// Screen photos: bg.png (bg2.png for the second screen) in the zip, or <gid>.png / <gid>1.png + <gid>2.png beside it.
#include "libretro.h"
#include "gamedb.h"
#include "gamedb_more.h"
#include "gamedb_fixes.h"
#include "romset.h"
#include <algorithm>
#include "chips.h"
#include "native_games.h"   // games written for Console in C++ (Shuriken Dojo): no chip program, the same segment drawing
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <dirent.h>
#include <strings.h>
#define private public   // to ask a screen how far its characters reach
#include "lcdscreen.h"
#undef private

static retro_environment_t envCb; static retro_video_refresh_t videoCb; static retro_audio_sample_batch_t audioCb; static retro_input_poll_t pollCb; static retro_input_state_t inputCb;
static const int BOX_W = 1920, BOX_H = 1080, GAP = 8, RATE = 48000;
static const GameDef *def; static GameDef theGame; static int lamp;   // lamp: frames until an R-Zone's light goes out
static std::unique_ptr<Chip> cpu; static LcdScreen screens[2]; static int screenCount, W, H;
static std::vector<uint8_t> prog, mel; static std::vector<uint32_t> base, plain, work, out; static uint8_t shown[4096]; static bool drawn, shownLit;
static int prevRows[8], prevB, prevBA; static std::vector<float> levels; static std::vector<int16_t> pcm;
static std::vector<uint8_t> saved; static bool resumed;   // the watch never forgets: its memory is the "save game", as in LCD.emu

struct Resampler {   // LCD.emu's: the 1-bit speaker at 32768 Hz -> 48 kHz, softened like a piezo
    double need = 0, acc = 0; float hpIn = 0, hpOut = 0, lp = 0;
    void push(const float *lv, int n) {
        const double step = 32768.0 / RATE;
        for (int i = 0; i < n; i++) {
            double left = 1.0; const float v = lv[i];
            while (left > 0) {
                if (need <= 0) need = step;
                double take = std::min(left, need); acc += v * take; need -= take; left -= take;
                if (need <= 1e-9) {
                    float x = (float)(acc / step), y = x - hpIn + 0.995f * hpOut; acc = 0; need = 0; hpIn = x; hpOut = y; lp += 0.45f * (y - lp);
                    int16_t s = (int16_t)std::max(-32767.f, std::min(32767.f, lp * 0.30f * 32767.f)); pcm.push_back(s); pcm.push_back(s);
                }
            }
        }
    }
};
static Resampler rs;

RETRO_API void retro_set_environment(retro_environment_t cb) { envCb = cb; }
RETRO_API void retro_set_video_refresh(retro_video_refresh_t cb) { videoCb = cb; }
RETRO_API void retro_set_audio_sample(retro_audio_sample_t) {}
RETRO_API void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) { audioCb = cb; }
RETRO_API void retro_set_input_poll(retro_input_poll_t cb) { pollCb = cb; }
RETRO_API void retro_set_input_state(retro_input_state_t cb) { inputCb = cb; }
RETRO_API void retro_init(void) {}
RETRO_API void retro_deinit(void) { cpu.reset(); }
RETRO_API unsigned retro_api_version(void) { return RETRO_API_VERSION; }
RETRO_API void retro_get_system_info(struct retro_system_info *i) { memset(i, 0, sizeof *i); i->library_name = "LCD.emu"; i->library_version = "1.0"; i->valid_extensions = "zip"; i->need_fullpath = true; i->block_extract = true; }
RETRO_API void retro_get_system_av_info(struct retro_system_av_info *i) {
    memset(i, 0, sizeof *i); i->geometry.base_width = i->geometry.max_width = W; i->geometry.base_height = i->geometry.max_height = H; i->geometry.aspect_ratio = H ? (float)W / H : 1.5f; i->timing.fps = 60; i->timing.sample_rate = RATE;
}
RETRO_API void retro_set_controller_port_device(unsigned, unsigned) {}

static void keep() { cpu->saveState(saved.data()); }
RETRO_API void retro_reset(void) { if (!cpu) return; cpu->reset(); memset(prevRows, 0, sizeof prevRows); prevB = prevBA = -1; resumed = true; }

static void applyInput() {
    static const int PAD[16] = {RETRO_DEVICE_ID_JOYPAD_B, RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_Y, RETRO_DEVICE_ID_JOYPAD_X, RETRO_DEVICE_ID_JOYPAD_L, RETRO_DEVICE_ID_JOYPAD_R, RETRO_DEVICE_ID_JOYPAD_L2, RETRO_DEVICE_ID_JOYPAD_R2,
        RETRO_DEVICE_ID_JOYPAD_SELECT, RETRO_DEVICE_ID_JOYPAD_START, RETRO_DEVICE_ID_JOYPAD_L3, RETRO_DEVICE_ID_JOYPAD_R3, RETRO_DEVICE_ID_JOYPAD_UP, RETRO_DEVICE_ID_JOYPAD_DOWN, RETRO_DEVICE_ID_JOYPAD_LEFT, RETRO_DEVICE_ID_JOYPAD_RIGHT};
    bool btn[16]; for (int i = 0; i < 16; i++) btn[i] = inputCb(0, RETRO_DEVICE_JOYPAD, 0, PAD[i]) != 0;
    const GameDef &g = *def; int rows[8] = {0}, b = 1, ba = 1; bool start = false;
    for (int i = 0; i < 4; i++) if (g.stick[i].a == -3) { if (g.stick[i].b == 1) b = 0; else ba = 0; }
    for (int i = 0; i < g.padCount; i++) { const PadBind &p = g.pad[i]; start |= p.button == 9; if (p.button >= 0 && p.button < 16 && p.button != 8 && btn[p.button]) rows[p.row & 7] |= p.mask; }
    if (!start && btn[9]) for (int i = 0; i < g.actionCount; i++) if (!strcmp(g.actions[i].name, "Game A") || !strcmp(g.actions[i].name, "Game")) rows[g.actions[i].row & 7] |= g.actions[i].mask;   // Start always starts
    const bool ballB = !strcmp(g.gid, "gnw_ball");   // Ball: the owner wants B (Xbox B) to throw right as well as the pad
    const bool dir[4] = {btn[14], btn[15] || (ballB && btn[1]), btn[12], btn[13]};
    for (int i = 0; i < 4; i++) { const StickDir &d = g.stick[i]; if (!dir[i]) continue;
        if (d.a == -1) { if (d.b == 1) b = 0; else ba = 0; } else if (d.a == -3) { if (d.b == 1) b = 1; else ba = 1; } else if (d.b) rows[d.a & 7] |= d.b; }
    if (g.hasStick2) {   // the second player of the Micro Vs. games
        int x = inputCb(0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_X), y = inputCb(0, RETRO_DEVICE_ANALOG, RETRO_DEVICE_INDEX_ANALOG_RIGHT, RETRO_DEVICE_ID_ANALOG_Y); const int T = 14000; const bool d2[4] = {x < -T, x > T, y < -T, y > T};
        for (int i = 0; i < 4; i++) if (d2[i] && g.stick2[i].a >= 0 && g.stick2[i].b) rows[g.stick2[i].a & 7] |= g.stick2[i].b; }
    for (int r = 0; r < 8; r++) if (rows[r] != prevRows[r]) { cpu->setInputRow(r, rows[r]); prevRows[r] = rows[r]; }
    if (b != prevB) cpu->setPinB(prevB = b); if (ba != prevBA) cpu->setPinBA(prevBA = ba);
}

static bool ghostsOn, allLit, shownDark; static float ghostLevel = 0.06f;   // ghostLevel: how faintly the unlit parts show (an LCD.sim game may say)
static void nudge() {   // Console's "cmtzlcd_nudge" = "dx,dy": the segments moved that many pixels, ghosts and all
    int dx = 0, dy = 0, sx = 1000, sy = 1000, all = 0; retro_variable v{"cmtzlcd_nudge", nullptr}; if (envCb && envCb(RETRO_ENVIRONMENT_GET_VARIABLE, &v) && v.value) sscanf(v.value, "%d,%d,%d,%d,%d", &dx, &dy, &sx, &sy, &all); allLit = all;   // all: every segment shown, while lining them up   // "dx,dy,sx,sy": moved, and stretched in thousandths
    for (int i = 0; i < screenCount; i++) { screens[i].offX = dx; screens[i].offY = dy; screens[i].scX = std::clamp(sx, 500, 2000) / 1000.f; screens[i].scY = std::clamp(sy, 500, 2000) / 1000.f; }
    base = plain; uint8_t none[4096] = {0}; if (ghostsOn) for (int i = 0; i < screenCount; i++) screens[i].drawSegments(base.data(), W, W, H, none, ghostLevel); drawn = false; }
static void paint() {
    const bool rz = isRzone(*def), lit = !rz || lamp > 0, dk = cpu->dark(); if (drawn && lit == shownLit && dk == shownDark && !allLit && (dk || !memcmp(shown, cpu->seg, sizeof shown))) return;
    shownDark = dk; if (dk) { std::fill(out.begin(), out.end(), 0u); drawn = true; return; }   // switched off: all black
    if (rz) for (auto &s : screens[0].segs) s.color = lit ? 0x2b30ff : 0x0a0c48;   // red on black, as in the headset; only just to be seen with the lamp off
    shownLit = lit;
    static uint8_t every[4096]; if (allLit && !every[0]) memset(every, 1, sizeof every);
    work = base; for (int i = 0; i < screenCount; i++) screens[i].drawSegments(work.data(), W, W, H, allLit ? every : cpu->seg, 0);   // (the unlit ghosts are in base)
    for (size_t i = 0; i < work.size(); i++) { uint32_t p = work[i]; out[i] = (p & 0xff00) | (p & 255) << 16 | (p >> 16 & 255); }
    memcpy(shown, cpu->seg, sizeof shown); drawn = true;
}

RETRO_API void retro_run(void) {
    if (!cpu) return;
    if (!resumed) { resumed = true; cpu->loadState(saved.data(), (int)saved.size()); }   // Console has put the kept memory there by now; an empty one is refused
    { bool upd = false; if (envCb && envCb(RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE, &upd) && upd) nudge(); }
    if (pollCb) pollCb(); if (inputCb) applyInput();
    levels.clear(); cpu->run(levels); pcm.clear(); rs.push(levels.data(), (int)levels.size());
    if (audioCb && !pcm.empty()) audioCb(pcm.data(), pcm.size() / 2);
    if (isRzone(*def)) { if (((Sharp *)cpu.get())->c.w & 1) lamp = 3; else if (lamp > 0) lamp--; }
    paint(); videoCb(out.data(), W, H, (size_t)W * 4); keep();
}

RETRO_API size_t retro_serialize_size(void) { return cpu ? cpu->stateSize() : 0; }
RETRO_API bool retro_serialize(void *d, size_t n) { if (!cpu || n < (size_t)cpu->stateSize()) return false; cpu->saveState((uint8_t *)d); return true; }
RETRO_API bool retro_unserialize(const void *d, size_t n) { if (!cpu || n < (size_t)cpu->stateSize()) return false; resumed = true; prevB = prevBA = -1; return cpu->loadState((const uint8_t *)d, cpu->stateSize()); }
RETRO_API void retro_cheat_reset(void) {}
RETRO_API void retro_cheat_set(unsigned, bool, const char *) {}

static std::map<std::string, std::vector<uint8_t>> files, named; static Image bg[2];   // sha -> data; named: a native game's own files, by name
static void take(const std::string &zip, bool own) {
    std::vector<ZipEntry> e; if (!readZip(zip, e)) return;
    for (auto &x : e) { if (own && (x.name == "bg.png" || x.name == "bg2.png")) { loadImage(x.data, bg[x.name == "bg2.png"]); continue; } if (own && (x.name == "native.txt" || x.name == "segments.svg" || x.name == "game.json")) named[x.name] = x.data; files.emplace(sha1Hex(x.data.data(), x.data.size()), std::move(x.data)); }
}
static const GameDef *nativeGame(const std::string &stem) {   // a native game: native.txt says "game=<gid>" (or the zip is named after it), and segments.svg is there
    if (!named.count("segments.svg")) return nullptr; std::string want = stem; if (named.count("native.txt")) { const auto &t = named["native.txt"]; std::string s(t.begin(), t.end()); size_t p = s.find("game="); if (p != std::string::npos) { want = s.substr(p + 5); want = want.substr(0, want.find_first_of(" \r\n\t")); } }
    if (named.count("native.txt") && named.count("game.json")) { const auto &t = named["native.txt"]; if (std::string(t.begin(), t.end()).find("runner=json") != std::string::npos) {   // an LCD.sim game: game.json is the whole game
        std::string err; const GameDef *g = jsonGameDef(named["game.json"], err); if (!g) { fprintf(stderr, "LCD.emu: game.json: %s\n", err.c_str()); return nullptr; }
        ghostLevel = jsonDef.game.ghost; files[g->svgSha1] = named["segments.svg"]; return g; } }
    for (auto &g : GAMEDB_NATIVE) if (want == g.gid) { files[g.svgSha1] = named["segments.svg"]; return &g; }
    return nullptr;
}
static bool complete(const GameDef &g) { return files.count(g.progSha1) && files.count(g.svgSha1) && (!g.multi || files.count(g.svg2Sha1)); }
static uint32_t colour(const char *hex) { unsigned v = hex && hex[0] == '#' && strlen(hex) == 7 ? strtoul(hex + 1, nullptr, 16) : 0xb9bfb3; return (v >> 16 & 255) | (v & 0xff00) | (v & 255) << 16; }

// Some art names a part inside its path (<path ..><title>5.1.0</title></path>) instead of in a group round it. The reader only knows groups and
// would give each such name to the part after it, so these become <g><title>5.1.0</title><path ../></g>.
static std::vector<uint8_t> grouped(const std::vector<uint8_t> &svg) {
    const std::string s(svg.begin(), svg.end()); std::string o; size_t at = 0;
    static const std::string KIND[] = {"path", "rect", "ellipse", "circle"};
    while (true) {
        size_t p = std::string::npos; std::string tag; for (auto &k : KIND) if (size_t q = s.find("<" + k, at); q < p && !isalnum((unsigned char)s[q + 1 + k.size()])) { p = q; tag = k; }
        if (p == std::string::npos) break; size_t e = s.find('>', p); if (e == std::string::npos) break;
        o.append(s, at, p - at); if (s[e - 1] == '/') { o.append(s, p, e + 1 - p); at = e + 1; continue; }
        const std::string end = "</" + tag + ">"; size_t c = s.find(end, e); if (c == std::string::npos) { at = p; break; } const std::string in = s.substr(e + 1, c - e - 1); size_t a = in.find("<title"), b = in.find("</title>");
        if (a != std::string::npos && b != std::string::npos) o += "<g>" + in.substr(a, b + 8 - a) + s.substr(p, e - p) + "/></g>"; else o += s.substr(p, e - p) + "/>";
        at = c + end.size();
    }
    o.append(s, at, std::string::npos);
    int always[16] = {0};   // "grid.a": lit whenever its grid is (Donkey Kong's girders, the maze): plates 28 to 31 of that grid, one each, as they differ in colour
    for (size_t p = 0; (p = o.find("<title", p)) != std::string::npos; p++) {   // the tubes' names are only grid.plate
        size_t b = o.find('>', p) + 1, e = o.find("</title>", b); int g, q; char more; if (e != std::string::npos && sscanf(o.substr(b, e - b).c_str(), " %d.%c %c", &g, &more, &more) == 2 && more == 'a' && g >= 0 && g < 16) { o.replace(b, e - b, "1." + std::to_string(g) + "." + std::to_string(12 + std::min(always[g]++, 3))); continue; }
        if (e == std::string::npos || sscanf(o.substr(b, e - b).c_str(), " %d.%d %c", &g, &q, &more) != 2) continue;
        o.replace(b, e - b, std::to_string(q >> 4) + "." + std::to_string(g) + "." + std::to_string(q & 15)); }
    return std::vector<uint8_t>(o.begin(), o.end());
}

static float shape(const std::vector<uint8_t> &svg) {   // no photo of the screen: as wide as the art says
    const std::string s(svg.begin(), svg.begin() + std::min<size_t>(svg.size(), 4000)); size_t p = s.find("<svg"); if (p == std::string::npos) return 1.55f; const std::string h = s.substr(p, s.find('>', p) - p);
    float a, b, w = 0, t = 0; if (size_t v = h.find("viewBox=\""); v != std::string::npos && sscanf(h.c_str() + v + 9, "%f%*[ ,]%f%*[ ,]%f%*[ ,]%f", &a, &b, &w, &t) == 4 && w > 0 && t > 0) return w / t;
    if (size_t v = h.find(" width=\""), u = h.find(" height=\""); v != std::string::npos && u != std::string::npos) { w = atof(h.c_str() + v + 8); t = atof(h.c_str() + u + 9); if (w > 0 && t > 0) return w / t; }
    return 1.55f;
}

RETRO_API bool retro_load_game(const struct retro_game_info *game) {
    if (!game || !game->path) return false;
    enum retro_pixel_format f = RETRO_PIXEL_FORMAT_XRGB8888; if (envCb && !envCb(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &f)) return false;
    std::string path = game->path, dir = path.substr(0, path.find_last_of('/') + 1), stem = path.substr(dir.size()); stem = stem.substr(0, stem.find_last_of('.'));
    files.clear(); named.clear(); bg[0] = bg[1] = Image(); def = nullptr; ghostLevel = 0.06f; jsonOn = false; take(path, true); def = nativeGame(stem); const std::map<std::string, std::vector<uint8_t>> mine = files;
    auto find = [&] {   // the game the file is named after; else one whose own files are in it
        for (auto &g : GAMEDB) if (stem == g.gid && complete(g)) def = &g;
        for (auto &g : GAMEDB) if (!def && complete(g) && (mine.count(g.progSha1) || mine.count(g.svgSha1))) def = &g; };
    auto all = [&] { find(); if (def && stem == def->gid) return; for (auto &g : GAMEDB_MORE) if (complete(g) && (stem == g.gid || (!def && mine.count(g.svgSha1)))) { def = &g; if (stem == g.gid) break; } };
    if (!def) all();
    if (!def) if (DIR *d = opendir(dir.c_str())) {   // sets that share a file with another set
        while (dirent *e = readdir(d)) { std::string n = e->d_name; if (n.size() > 4 && !strcasecmp(n.c_str() + n.size() - 4, ".zip") && dir + n != path) take(dir + n, false); } closedir(d); all(); }
    if (!def) for (auto &g : GAMEDB_RZONE) if (complete(g)) def = &g;
    if (!def) { fprintf(stderr, "LCD.emu: no game known in %s\n", path.c_str()); return false; }
    theGame = corrected(*def); def = &theGame; lamp = 0;
    const GameDef &g = *def; if (g.melSha1[0] && !files.count(g.melSha1) && !strcmp(g.gid, "gnw_dkcirc")) take(dir + "gnw_mmousep.zip", false);   // the same tunes
    prog = files[g.progSha1]; mel.clear(); if (g.melSha1[0] && files.count(g.melSha1)) mel = files[g.melSha1];
    for (int i = 0; i < (g.multi ? 2 : 1); i++) if (!bg[i].w)
        for (const char *s : g.multi ? (i ? std::vector<const char *>{"2", "bottom", "right"} : std::vector<const char *>{"1", "top", "left"}) : std::vector<const char *>{""}) { std::vector<uint8_t> b; if (!bg[i].w && readFile(dir + g.gid + s + ".png", b)) loadImage(b, bg[i]); }
    const uint8_t *tune = mel.size() >= 256 ? mel.data() : nullptr; const bool tube = !strcmp(g.mcu, "hmcs40"), native = !strcmp(g.mcu, "native");
    if (native) { cpu.reset(makeNative(g.gid)); if (!cpu) return false; } else if (tube) cpu.reset(new Hmcs40(prog.data(), (int)prog.size(), g.gid)); else if (!strcmp(g.mcu, "sm530")) cpu.reset(new Sm530(prog.data(), (int)prog.size(), tune)); else cpu.reset(new Sharp(prog.data(), (int)prog.size(), tune, g.mcu, g.rMaskOption, g.lcdDecay, g.inpFixed));
    if (!tube && !native && strcmp(g.mcu, "sm530")) for (const char *n : {"tsonic", "tsonic2", "tgargnf", "tbatmana", "tmigmax", "tsuperman"}) if (!strcmp(g.gid, n)) ((Sharp *)cpu.get())->twoBit = true;
    if (isRzone(g)) ((Sharp *)cpu.get())->c.rzone = true;
    if (!strcmp(g.gid, "gnw_mickdon")) ((Sharp *)cpu.get())->c.piezo = 1;
    // the picture is exactly as large as the art, in the largest size that fits a full HD screen
    screenCount = g.multi ? 2 : 1; const bool side = g.multi == 2, stack = g.multi == 1; float asp[2]; for (int i = 0; i < 2; i++) asp[i] = bg[i].w ? (float)bg[i].w / bg[i].h : shape(files[i ? g.svg2Sha1 : g.svgSha1]);
    Align a[2] = {{g.svgOx, g.svgOy, g.svgSx, g.svgSy}, {g.svg2Ox, g.svg2Oy, g.svg2Sx, g.svg2Sy}}, b{g.bgOx, g.bgOy, g.bgSx, g.bgSy}; uint8_t none[4096] = {0};
    for (const char *n : {"gnw_dkjr", "gnw_mariotj", "gnw_mario", "gnw_dkong2"}) if (!strcmp(g.gid, n)) a[0] = a[1] = Align();   // their art fits without the zoom (cage round Donkey Kong, boxes on the belts)
    auto build = [&](int i, int x, int y, int w, int h) { return screens[i].build(grouped(files[i ? g.svg2Sha1 : g.svgSha1]), bg[i].w ? &bg[i] : nullptr, colour(g.bgColor), x, y, w, h, a[i], g.multi ? Align() : b); };
    float L[2], R[2], T[2], B[2];   // some art is cropped tighter than the glass was: the characters reach past it by these parts of its size, and get that much room
    for (int i = 0; i < screenCount; i++) {
        const int ph = 540, pw = (int)lroundf(ph * asp[i]); if (!build(i, 0, 0, pw, ph)) { cpu.reset(); return false; }
        int l = 0, u = 0, r = pw, d = ph; for (auto &s : screens[i].segs) { l = std::min(l, s.x + 2); u = std::min(u, s.y + 2); r = std::max(r, s.x + s.w - 2); d = std::max(d, s.y + s.h - 2); }
        auto room = [](int over, int size) { float f = (float)over / size; return f > 0.002f ? std::min(f + 0.012f, 0.15f) : 0.f; }; L[i] = room(-l, pw); R[i] = room(r - pw, pw); T[i] = room(-u, ph); B[i] = room(d - ph, ph);
    }
    int w[2], h[2], iw[2], ih[2]; for (int i = 0; i < screenCount; i++) { const float ax = 1 + L[i] + R[i], ay = 1 + T[i] + B[i], oa = asp[i] * ax / ay; float bw = side ? (BOX_W - GAP) / 2 : BOX_W, bh = stack ? (BOX_H - GAP) / 2 : BOX_H, k = std::min(bw / oa, bh); h[i] = (int)k; w[i] = std::min((int)bw, (int)lroundf(k * oa)); iw[i] = (int)(w[i] / ax); ih[i] = (int)(h[i] / ay); }
    W = side ? w[0] + GAP + w[1] : stack ? std::max(w[0], w[1]) : w[0]; H = stack ? h[0] + GAP + h[1] : side ? std::max(h[0], h[1]) : h[0]; W &= ~1;
    base.assign((size_t)W * H, 0xff000000u); out.assign((size_t)W * H, 0);
    for (int i = 0; i < screenCount; i++) {
        int x = side ? i * (w[0] + GAP) : stack ? (W - w[i]) / 2 : 0, y = stack ? i * (h[0] + GAP) : 0;
        LcdScreen &s = screens[i]; if (!build(i, x + (int)lroundf(L[i] * iw[i]), y + (int)lroundf(T[i] * ih[i]), iw[i], ih[i])) { cpu.reset(); return false; }
        if (L[i] + R[i] + T[i] + B[i] > 0) { s.clipX = x; s.clipY = y; s.clipW = w[i]; s.clipH = h[i]; }
        s.drawBackground(base.data(), W, W, H);
        if (bg[i].w && L[i] + R[i] + T[i] + B[i] > 0) {   // the art goes on into that room, mirrored at its edge
            const int x0 = s.bgX, x1 = s.bgX + s.bgScaled.w - 1, y0 = s.bgY, y1 = s.bgY + s.bgScaled.h - 1;
            for (int Y = y; Y < std::min(y + h[i], H); Y++) for (int X = x; X < std::min(x + w[i], W); X++) { if (X >= x0 && X <= x1 && Y >= y0 && Y <= y1) continue;
                int sx = X < x0 ? 2 * x0 - X : X > x1 ? 2 * x1 - X : X, sy = Y < y0 ? 2 * y0 - Y : Y > y1 ? 2 * y1 - Y : Y; sx = std::clamp(sx, std::max(x0, 0), std::min(x1, W - 1)); sy = std::clamp(sy, std::max(y0, 0), std::min(y1, H - 1)); base[(size_t)Y * W + X] = base[(size_t)sy * W + sx]; } }
    }
    plain = base; ghostsOn = !tube && !isRzone(g); nudge();   // the unlit ghosts, where the owner lined them up (tubes are black when they are off)
    printf("LCD.emu: %s (%s), %dx%d\n", g.fullName, g.gid, W, H);
    files.clear(); named.clear(); bg[0] = bg[1] = Image(); drawn = resumed = false; memset(prevRows, 0, sizeof prevRows); prevB = prevBA = -1; rs = Resampler(); saved.assign(cpu->stateSize(), 0); return true;
}
RETRO_API bool retro_load_game_special(unsigned, const struct retro_game_info *, size_t) { return false; }
RETRO_API void retro_unload_game(void) { cpu.reset(); }
RETRO_API unsigned retro_get_region(void) { return RETRO_REGION_NTSC; }
RETRO_API void *retro_get_memory_data(unsigned id) { return id == RETRO_MEMORY_SAVE_RAM && cpu ? saved.data() : nullptr; }
RETRO_API size_t retro_get_memory_size(unsigned id) { return id == RETRO_MEMORY_SAVE_RAM && cpu ? saved.size() : 0; }
