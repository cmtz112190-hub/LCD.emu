// Console for LCD.emu: the owner's Console app, trimmed to its LCD.emu shelf, as a native SDL2 program (Linux and Windows).
// Home -> shelf (box art) -> game, with a pause menu. The game is played by LCD.emu, a libretro core: on Linux cores/<core>
// is loaded while a game runs, on Windows it is linked in (win/core_link.cpp).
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
#include <sstream>
#include <string>
#include <vector>
#include "libretro.h"
namespace fs = std::filesystem;
using std::string; using std::vector;

// ------------------------------------------------------------------ the consoles
// pad: which Xbox buttons press each of the core's buttons (retro name = a b x y lb rb lt rt start back). The keyboard is the same
// everywhere: Z = B, X = A, A = Y, S = X, Q = L, W = R, Enter = Start, Backspace / right Shift = Select.
struct System { const char *id, *name, *tag; Uint32 color; const char *year, *folder, *core, *exts; int artW, artH; const char *pad; bool handheld = false; };
#define SS " START=start SELECT=back"
static const System SYSTEMS[] = {   // Console for LCD.emu: only the LCD.emu shelf
    {"lcd", "LCD.emu", "LCD.EMU", 0x7FB069, "1980", "lcd", "libcmtzlcd_libretro.so", ".zip", 480, 310, "B=a A=b Y=x X=y L=lb R=rb L2=lt R2=rt L3=rsl R3=rsr" SS, true},   // the owner's own emulator (Desktop/Console/lcd-emu; ~/cmtz-cores/lcd-emu on the HP): LCD games such as Game & Watch; Start = Game A
};

static string padFor(const System &s);   // which Xbox buttons press what: the owner's choice (Buttons page) or s.pad
static string APP, GAMES, DATA;
static bool ends(const string &s, const string &e) { return s.size() >= e.size() && !strcasecmp(s.c_str() + s.size() - e.size(), e.c_str()); }
static bool accepts(const System &s, const string &f) { std::istringstream e(s.exts); string x; while (e >> x) if (ends(f, x)) return true; return false; }

// ------------------------------------------------------------------ settings (a small key=value file)
static std::map<string, string> prefs;
static void loadPrefs() {
    std::ifstream f(DATA + "/settings.txt"); string l;
    while (std::getline(f, l)) { auto p = l.find('='); if (p != string::npos) prefs[l.substr(0, p)] = l.substr(p + 1); }
}
static void savePrefs() {
    { std::ofstream f(DATA + "/settings.tmp"); for (auto &k : prefs) f << k.first << "=" << k.second << "\n"; }
    std::error_code e; fs::rename(DATA + "/settings.tmp", DATA + "/settings.txt", e); if (e) fprintf(stderr, "settings: %s\n", e.message().c_str());   // (fs::rename replaces the old file on Windows too)
}
static int pref(const string &k, int d) { auto i = prefs.find(k); return i == prefs.end() ? d : atoi(i->second.c_str()); }
static void setPref(const string &k, int v) { prefs[k] = std::to_string(v); savePrefs(); }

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
enum { UP, DOWN, LEFT, RIGHT, OK, BACK, PGUP, PGDN, MENU, SETUP, DEL, FIND, KIND, NACT };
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

// ------------------------------------------------------------------ how a game looks: ten pictures (a small program on the graphics chip draws them) and five sizes, kept per game
static const vector<string> LOOKS = {"Sharp", "Smooth", "CRT lines", "Old TV", "Arcade", "Dot matrix", "Handheld", "Game Boy", "Black & white", "Green screen"}, SIZES = {"Tiny", "Smaller", "Small", "Original", "Large", "Zoom", "Stretched"};
static string lookKey(const System &s, const string &file) { return string("look:") + s.id + "/" + fs::path(file).stem().string(); }
static string sizeKey(const System &s, const string &file) { return string("size:") + s.id + "/" + fs::path(file).stem().string(); }
static int lookOf(const System &s, const string &file) {
    return std::clamp(pref(lookKey(s, file), pref(s.handheld ? "crt:handheld" : "crt", !s.handheld) ? 2 : 0), 0, 9); }   // a game without its own: as it always was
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
    static bool raw(int p, int i) {
        const Uint8 *k = SDL_GetKeyboardState(nullptr); const int T = 14000; bool kb = p == 0; if (solo && !p) p = viaSdl() || !testing ? soloPad() : 0;
        switch (i) {
            case RETRO_DEVICE_ID_JOYPAD_UP: return btn(p, SDL_CONTROLLER_BUTTON_DPAD_UP) || (axis(p, 1) < -T) || (kb && k[SDL_SCANCODE_UP]);
            case RETRO_DEVICE_ID_JOYPAD_DOWN: return btn(p, SDL_CONTROLLER_BUTTON_DPAD_DOWN) || (axis(p, 1) > T) || (kb && k[SDL_SCANCODE_DOWN]);
            case RETRO_DEVICE_ID_JOYPAD_LEFT: return btn(p, SDL_CONTROLLER_BUTTON_DPAD_LEFT) || (axis(p, 0) < -T) || (kb && k[SDL_SCANCODE_LEFT]);
            case RETRO_DEVICE_ID_JOYPAD_RIGHT: return btn(p, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || (axis(p, 0) > T) || (kb && k[SDL_SCANCODE_RIGHT]);
        }
        if (binds[i].empty()) return false;   // not a button of this console
        for (int b : binds[i]) if (b >= 200 ? axis(p, b < 202 ? 2 : 3) * (b & 1 ? 1 : -1) > T : b >= 100 ? axis(p, b - 100) > T : btn(p, b)) return true;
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
        sysDir = GAMES + "/system"; saveDir = DATA + "/saves/" + s.id; fmt = RETRO_PIXEL_FORMAT_0RGB1555; ended = false; ignoreHeld(); bind(padFor(s).c_str()); solo = s.handheld; pos = 0; lastL = lastR = 0; sumL = sumR = sumN = 0; ratio = 1; gaps = 0;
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
    static void draw(int look, int size) {
        if (!frame || !fw) return;
        float shape = av.geometry.aspect_ratio > 0 ? av.geometry.aspect_ratio : fh > 500 ? 4 / 3.f : (float)fw / fh;
        float gw = fw, gh = fh; while (gh > 300) gh /= 2; while (gw > 520) gw /= 2;   // the lines and dots follow the game's own rows; high resolutions count as a normal one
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
    std::map<string, string> m; std::ifstream f(APP + "/assets/names-" + id + ".txt"); string l; while (std::getline(f, l)) { auto p = l.find('='); if (p != string::npos) m[l.substr(0, p)] = l.substr(p + 1); } return m; }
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
    else if (n == "keys") { for (int r = 0; r < 2; r++) for (int k = 0; k < 4; k++) box(x - dp(13) + k * dp(7), y - dp(8) + r * dp(7), dp(5), dp(5), dp(1), c); box(x - dp(8), y + dp(6), dp(16), dp(4), dp(1), c); }
    else if (n == "live") { box(x - dp(14), y - dp(11), dp(28), dp(19), dp(3), c); box(x - dp(11), y - dp(8), dp(22), dp(13), dp(1), col(0x14171F)); box(x - dp(7), y + dp(11), dp(14), dp(3), dp(1), c); }
    else text(n, x, y - dp(1), 28, c, true, 1); }
struct Panel { vector<SetPage> pages; SDL_Color tint; std::function<void(int, int, int)> top; int page = 0, row = 0; bool right = false; };   // top(x, y, w): what stands above the pages
static int panel(Panel &P, vector<SetRow> &r, int &val, const string &note, int alpha = 255) {   // one frame: moves, draws; returns the row to carry out (r[it].go(val)) or -1
    const int px = dp(32), py = dp(80), pw = dp(270), rx = px + pw + dp(20), rw = W - rx - dp(32), ph = H - py - dp(52), pad = dp(28), tabs = py + dp(214); auto &pages = P.pages; int &page = P.page, &row = P.row; bool &right = P.right; const SDL_Color dark = col(0x24272F), tint = P.tint;
    r = pages[page].rows(); row = std::clamp(row, 0, (int)r.size() - 1); int fire = -1; val = 0;
    if (!right) { if (act[UP] && page) page--, row = 0; else if (act[DOWN] && page + 1 < (int)pages.size()) page++, row = 0; else if (act[OK] || act[RIGHT]) right = true; r = pages[page].rows(); }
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
static string padFor(const System &s) {   // the owner's choice, or the usual one if there is none or it does not fit this console (any more)
    auto i = prefs.find(string("pad:") + s.id); if (i == prefs.end()) return s.pad; auto usual = padList(s.pad), mine = padList(i->second); if (usual.size() != mine.size()) return s.pad;
    for (size_t k = 0; k < usual.size(); k++) { if (usual[k].first != mine[k].first || usual[k].second.size() != mine[k].second.size()) return s.pad; for (size_t j = 0; j < usual[k].second.size(); j++) { auto &u = usual[k].second[j], &m = mine[k].second[j]; if (XBOX.count(u) ? !XBOX.count(m) : u != m) return s.pad; } } return i->second; }
static void swapPad(const System &s, const string &was, const string &now) {   // the two buttons change places everywhere, so every job keeps a button
    auto p = padList(padFor(s)); for (auto &f : p) for (auto &b : f.second) b = b == was ? now : b == now ? was : b;
    string t = padText(p); if (t == padText(padList(s.pad))) prefs.erase(string("pad:") + s.id); else prefs[string("pad:") + s.id] = t; savePrefs(); }
static string jobName(const System &s, const string &fn) {   // what the console calls it
    static const std::map<string, const char *> JOBS = {{"lcd", "START=Start / Game A"}};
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
            if (act[BACK] || act[MENU]) break; if (act[UP] && sel > 1) sel -= 2; if (act[DOWN] && sel + 2 < n) sel += 2; if (act[LEFT] && sel % 2) sel--; if (act[RIGHT] && sel % 2 == 0 && sel + 1 < n) sel++; if (act[OK]) go = sel; }
        background(); box(x - 1, y - 1, w + 2, h + 2, dp(22), col(0x2A3140)); box(x, y, w, h, dp(22), col(0x121620)); text(string("Buttons  ·  ") + s.name, x + dp(28), y + dp(38), 24, col(0xF2F4F8), true, 0, w - dp(120));
        int cx = x + w - dp(62), cy = y + dp(18); box(cx, cy, dp(44), dp(40), dp(10), col(0x3A4356)); text("×", cx + dp(22), cy + dp(18), 26, col(0xFFFFFF), true, 1); if (!wait && in(cx, cy, dp(44), dp(40))) break;
        for (int i = 0; i < n; i++) {
            const int bw = (w - dp(68)) / 2, bx = x + dp(24) + i % 2 * (bw + dp(20)), by = y + dp(76) + i / 2 * rh, bh = rh - dp(10); bool on = i == sel; string now; for (auto &b : map[rows[i]].second) if (XBOX.count(b)) now += (now.empty() ? "" : " or ") + XBOX.at(b);
            if (on) box(bx - dp(3), by - dp(3), bw + dp(6), bh + dp(6), dp(15), col(0xE8B923)); box(bx, by, bw, bh, dp(12), col(on ? 0x222C3E : 0x1A1F2B)); bool ask = on && (wait == 1 || wait == 2);
            text(jobName(s, map[rows[i]].first), bx + dp(18), by + bh / 2, 17, col(0xF2F4F8), true, 0, bw - dp(190)); text(ask ? "Press a button…" : now, bx + bw - dp(18), by + bh / 2, 17, col(0xE8B923), true, 2, dp(165));
            if (!wait && in(bx, by, bw, bh)) go = sel = i; }
        text(wait ? "Press the button you want on the controller. The two change places." : "A = change   ·   B = done   ·   for every game of this console", W / 2, y + h - dp(30), 15, col(0x98A1B3), false, 1);
        if (go >= 0) { was = first(go); wait = 1; until = SDL_GetTicks() + 8000; } drawToast(); present(); trimTexts(); }
    if (changed) toast("Buttons saved"); memset(act, 0, sizeof act); tapped = false; }
static vector<SetRow> buttonRows(const System &s, std::function<void()> used) {   // used: the game that is running takes them over
    vector<SetRow> r; const bool own = padFor(s) != s.pad; string ja, jb; for (auto &f : padList(padFor(s))) for (auto &b : f.second) { if (b == "a") ja = f.first; if (b == "b") jb = f.first; } const bool ab = !ja.empty() && !jb.empty() && ja != jb;   // (on some consoles both do the same)
    r.push_back({"Change the buttons", "", "See what each one does and give it another.", {}, 0, [&s, used](int) { buttonsBox(s); used(); }, "keys"});
    if (ab) r.push_back({"Swap A and B", "", "For a game that feels the wrong way round. Again to swap them back.", {}, 0, [&s, used](int) { swapPad(s, "a", "b"); used(); toast("A and B have changed places"); }, "AB"});
    if (own) r.push_back({"Back to normal", "", "The buttons as they came.", {}, 0, [&s, used](int) { prefs.erase(string("pad:") + s.id); savePrefs(); used(); toast("Buttons are back to normal"); }, "reset"});
    return r; }

static string settings(const System &s, const string &file, const string &name, const string &open = "");
static int genreRound = 0;   // goes up each time something about a game is changed: the shelf sorts again
static vector<SetRow> propRows(const System &s, const string &file, string &title);
static string prop(const char *what, const System &s, const string &file);
static string fileNote(const System &s, const string &file) { std::error_code e; double n = fs::file_size(file, e); char b[32] = ""; if (!e) snprintf(b, sizeof b, n < 1e6 ? "%.0f KB" : n < 1e9 ? "%.0f MB" : "%.1f GB", n < 1e6 ? std::max(1., n / 1e3) : n < 1e9 ? n / 1e6 : n / 1e9); return string(s.name) + "   ·   " + fs::path(file).filename().string() + (*b ? string("   ·   ") + b : ""); }
static Tex coverOf(const System &s, const string &file, int w, int h) {   // the same picture as on the shelf, whole
    string d = APP + "/assets/boxart-" + s.id, n = stem(file) + ".jpg"; if (Tex t = fs::exists(d + "/" + n) ? loadPic(d + "/" + n, w, h, dp(8), false) : Tex{}; t.t) return t;
    std::error_code e; string k = titleKey(file); for (auto &f : fs::directory_iterator(d, e)) if (titleKey(f.path().filename().string()) == k) return loadPic(f.path().string(), w, h, dp(8), false);
    return loadPic(APP + "/assets/consoles/" + s.id + ".png", w, h, 0, false); }
static void play(const System &s, const string &file) {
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
    int slot = 1, frames = 0, shown = 0, late = 0, total = 0; float fps = 0; double owed = 0, worst = 0; bool menu = false, done = false, bothWas = false, paused = false;
    int look = lookOf(s, file), size = sizeOf(s, file), picking = 0;   // picking: the picture strip is open, 1 = on Picture, 2 = on Size
    auto statePath = [&] { return states + "/" + base + ".state" + std::to_string(slot); };
    Uint32 fpsAt = SDL_GetTicks(); Uint64 last = SDL_GetPerformanceCounter(); const double freq = SDL_GetPerformanceFrequency(); core::volume = pref("volume", 100);
    bool canSave = true;   // asked once each time the menu opens
    // the menu (Xbox button): the same panel as Settings, over the game
    Panel P; Tex art; vector<SetRow> rows;
    auto savedAt = [&] { struct stat st; if (stat(statePath().c_str(), &st)) return string("empty"); char b[64]; tm t = *localtime(&st.st_mtime); strftime(b, sizeof b, "saved %b %e, %l:%M %p", &t); string r; for (char *c = b; *c; c++) if (*c != ' ' || r.empty() || r.back() != ' ') r += *c; return r; };
    auto openMenu = [&] {
        if (!art.t) art = coverOf(s, file, dp(230), dp(186));
        P = Panel{{}, tintOf(s), [&](int x, int y, int w) { put(art, x + w / 2, y + dp(107)); }}; P.right = true;
        P.pages.push_back({"Game", [&] { vector<SetRow> r; r.push_back({"Resume", "", "Back to the game.", {}, 0, [&](int) { menu = false; }, "play"});
            r.push_back({"Reset game", "", "Starts it again from the beginning.", {}, 0, [&](int) { core::reset(); menu = false; }, "reset"});
            r.push_back({"Quit to menu", "", "Closes the game.", {}, 0, [&](int) { done = true; }, "×", true}); return r; }});
        if (canSave) P.pages.push_back({"Saves", [&] { bool none = !fs::exists(statePath()); string n = std::to_string(slot); return vector<SetRow>{
            {"Save slot", savedAt(), "Three places to save, for this game.", {"Slot 1", "Slot 2", "Slot 3"}, slot - 1, [&](int v) { slot = v + 1; }},
            {"Save state", "", none ? "Keeps this exact moment in slot " + n + "." : "Keeps this exact moment in slot " + n + ", in place of the old one.", {}, 0, [&](int) { size_t n = core::serialize_size(); vector<char> b(n); bool ok = n && core::serialize(b.data(), n) && writeFile(statePath(), b.data(), n); toast(ok ? "Saved to slot " + std::to_string(slot) : "Could not save"); menu = false; }, "save"},
            {"Load state", "", none ? "Nothing saved in slot " + n + " yet." : "Goes back to the moment saved in slot " + n + ".", {}, 0, [&](int) { auto b = readFile(statePath()); if (b.empty()) { toast("Nothing saved in slot " + std::to_string(slot) + " yet"); return; } bool ok = core::unserialize(b.data(), b.size()); toast(ok ? "Loaded slot " + std::to_string(slot) : "Could not load that save"); menu = false; }, "load"}}; }});
        P.pages.push_back({"Buttons", [&] { return buttonRows(s, [&] { core::bind(padFor(s).c_str()); core::ignoreHeld(); }); }});
        P.pages.push_back({"Properties", [&] { return propRows(s, file, title); }});
        P.pages.push_back({"Picture", [&] { return vector<SetRow>{
            {"See it live", "", "Change the picture and the size while you look at the game.", {}, 0, [&](int) { picking = 1; }, "live"},
            {"Picture", "only in this game", "How the picture looks.", LOOKS, look, [&](int v) { look = v; setPref(lookKey(s, file), v); }},
            {"Size", "only in this game", "Large and Zoom fill more of the screen but cut off the edges. Stretched fills it all.", SIZES, size, [&](int v) { size = v; setSize(s, file, v); }},
            {"Show FPS", "for every console", "Pictures per second, in the corner while you play.", {"Off", "On"}, pref("fps", 0) ? 1 : 0, [](int v) { setPref("fps", v); }}}; }});
        P.pages.push_back({"Sound", [&] { return vector<SetRow>{{"Volume", "for every console", "How loud the games are.", {"Off", "20%", "40%", "60%", "80%", "100%"}, std::clamp(pref("volume", 100) / 20, 0, 5), [](int v) { setPref("volume", v * 20); core::volume = v * 20; }}}; }});
    };
    double runMs = 0, runMax = 0; int runs = 0; auto timed = [&] { Uint64 a = SDL_GetPerformanceCounter(); core::step(); double m = (SDL_GetPerformanceCounter() - a) * 1000 / freq; if (++runs > 60) { runMs += m; runMax = std::max(runMax, m); } };
    while (!done && !quitApp && !core::ended) {
        input(); runTest(); if (letGo) { letGo = false; core::ignoreHeld(); }
        bool both = false; for (int p = 0; p < std::max(1, (int)pads.size()); p++) both |= btn(p, SDL_CONTROLLER_BUTTON_BACK) && btn(p, SDL_CONTROLLER_BUTTON_START);
        bool open = act[MENU] || (both && !bothWas); bothWas = both;   // Xbox button, a stick pressed in, View + Menu together, or Esc
        if (!menu && open) { menu = paused = true; canSave = core::serialize_size() > 0; core::ignoreHeld(); openMenu(); memset(act, 0, sizeof act); tapped = false; keepSram(); if (core::dev) SDL_PauseAudioDevice(core::dev, 1); }
        else if (picking && (open || act[BACK] || act[OK])) { picking = 0; memset(act, 0, sizeof act); }
        else if (menu && (open || act[BACK])) { menu = false; memset(act, 0, sizeof act); }
        if (!menu) {
            core::refreshStale();
            if (core::dev && SDL_GetAudioDeviceStatus(core::dev) == SDL_AUDIO_PAUSED) SDL_PauseAudioDevice(core::dev, 0);
            if (paused) { paused = false; shown = 0; fpsAt = SDL_GetTicks(); }   // the counter leaves out the time in the menu
            // in step with the screen when the game's own speed is within 2 % of it (no skipped or doubled frames), else on its own clock
            double gf = core::av.timing.fps;
            if (fabs(gf / refresh - 1) < 0.02) { timed(); shown++; core::flush(refresh / gf); }
            else { owed = std::min(owed + gf / refresh, 3.); while (owed >= 1) { timed(); shown++; owed -= 1; } core::flush(1); }
        }
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren); core::draw(look, size);
        if (menu && picking) {   // no shade: the game shows each choice at once
            int pw = dp(760), ph = dp(150), x = (W - pw) / 2, y = H - ph - dp(14); box(x, y, pw, ph, dp(20), col(0x0B0D12, 235)); if (act[UP]) picking = 1; if (act[DOWN]) picking = 2;
            for (int r = 1; r <= 2; r++) {
                int &v = r == 1 ? look : size, n = r == 1 ? LOOKS.size() : SIZES.size(), ry = y + dp(12) + (r - 1) * dp(52), rh = dp(46), aw = dp(64), lx = x + dp(150), rx = x + pw - dp(160) - aw, go = 0; bool on = picking == r;
                if (on) { box(lx - dp(3), ry - dp(3), rx + aw - lx + dp(6), rh + dp(6), dp(15), col(0xE8B923)); if (act[LEFT]) go = -1; if (act[RIGHT]) go = 1; }
                box(lx, ry, rx + aw - lx, rh, dp(12), col(on ? 0x222C3E : 0x171C27)); text(r == 1 ? "Picture" : "Size", x + dp(24), ry + rh / 2, 20, col(0xF2F4F8), true);
                text("‹", lx + aw / 2, ry + rh / 2 - dp(2), 32, col(0xE8B923), true, 1); text("›", rx + aw / 2, ry + rh / 2 - dp(2), 32, col(0xE8B923), true, 1); text(r == 1 ? LOOKS[v] : SIZES[v], (lx + rx + aw) / 2, ry + rh / 2, 20, col(0xFFFFFF), true, 1);
                text(std::to_string(v + 1) + " of " + std::to_string(n), rx + aw + dp(18), ry + rh / 2, 14, col(0x8A93A6)); if (in(lx, ry, (rx + aw - lx) / 2, rh)) { go = -1; picking = r; } else if (in((lx + rx + aw) / 2, ry, (rx + aw - lx) / 2, rh)) { go = 1; picking = r; }
                if (go) { v = (v + go + n) % n; if (r == 1) setPref(lookKey(s, file), v); else setSize(s, file, v); }
            }
            int bw = dp(76), bx = x + pw - bw - dp(16); text("Only in this game", x + dp(24), y + ph - dp(20), 14, col(0x8A93A6)); text("Left / Right  change      A  done", W / 2 + dp(20), y + ph - dp(20), 14, col(0x8A93A6), false, 1);
            box(bx, y + ph - dp(36), bw, dp(30), dp(10), col(0x3A4356)); text("Done", bx + bw / 2, y + ph - dp(21), 14, col(0xFFFFFF), true, 1); if (in(bx, y + ph - dp(40), bw, dp(40))) picking = 0;
        } else if (menu) {
            shade(205); int val = 0;
            int cy = dp(38); box(dp(32), cy - dp(20), dp(44), dp(40), dp(10), col(0x2F62D8)); text("‹", dp(54), cy - dp(3), 30, col(0xFFFFFF), true, 1); if (in(dp(32), cy - dp(20), dp(44), dp(40))) menu = false;
            int tw = textW(s.tag, dp(16), true), nw = std::min(textW(title, dp(26), true), W - dp(90 + 32 + 40) - tw - dp(100)); text(title, dp(90), cy, 26, col(0xFFFFFF), true, 0, nw + dp(2)); box(dp(90) + nw + dp(16), cy - dp(15), tw + dp(24), dp(30), dp(8), col(s.color)); text(s.tag, dp(90) + nw + dp(28) + tw / 2, cy, 16, col(0xFFFFFF), true, 1); text("Paused", W - dp(32), cy, 15, col(0xB8C0D0), false, 2);
            int fire = panel(P, rows, val, P.pages[P.page].name == "Properties" ? fileNote(s, file) : "", 238); bool pick = P.right && P.row < (int)rows.size() && !rows[P.row].opts.empty();
            text(string(pick ? "Left / Right = change" : P.right ? "A = choose   ·   Left = more pages" : "A = open") + "   ·   B = back to the game", W / 2, H - dp(26), 14, col(0xB8C0D0), false, 1); if (fire >= 0) rows[fire].go(val);
        }
        if (pref("fps", 0) && !menu) { char b[32]; snprintf(b, sizeof b, "%.0f FPS", fps); box(dp(12), dp(12), dp(86), dp(32), dp(8), col(0, 150)); text(b, dp(55), dp(28), 16, col(0xE8B923), true, 1); }
        drawToast(); present(); trimTexts();
        Uint64 t = SDL_GetPerformanceCounter(); double ms = (t - last) * 1000 / freq; last = t;
        if (!menu && ++total > 60) { if (ms > 1500 / refresh) late++; worst = std::max(worst, ms); }
        if (SDL_GetTicks() - fpsAt >= 1000) { fps = shown * 1000.f / (SDL_GetTicks() - fpsAt); shown = 0; fpsAt = SDL_GetTicks(); }
        if (++frames % 120 == 0) keepSram();
    }
    if (art.t) SDL_DestroyTexture(art.t);
    keepSram(); printf("played %d frames, %d late, worst %.1f ms, sound gaps %d, picture %dx%d, emulator %.1f ms a frame, at most %.1f, game speed %.2f fps\n", total, late, worst, core::gaps, core::fw, core::fh, runs > 60 ? runMs / (runs - 60) : 0, runMax, core::av.timing.fps); fflush(stdout);
    core::unload(); memset(act, 0, sizeof act);
}

// ------------------------------------------------------------------ home and shelves
struct Game { string file, name; Tex art; bool tried = false; int at = 0; };   // at: its place on the whole shelf
static string markKey(const char *what, const System &s, const string &file) { string n = string(what) + s.folder + "/" + fs::path(file).filename().string(); for (char &c : n) if (c == '=') c = '~'; return n; }
static string favKey(const System &s, const string &file) { return markKey("fav:", s, file); }
static string hideKey(const System &s, const string &file) { return markKey("hide:", s, file); }   // a hidden game stays on the disk, only the shelf leaves it out
static vector<Game> listGames(const System &s, int hidden = 0) {   // hidden: 0 = leave them out, 1 = only those, 2 = all games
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
    int r = W - dp(52); box(r - dp(20), cy - dp(20), dp(40), dp(40), dp(20), col(0x4A5162)); box(r - dp(19), cy - dp(19), dp(38), dp(38), dp(19), col(0x0B0D12)); text("×", r, cy - dp(1), 24, col(0xFFFFFF), false, 1);
    if (!askQuit && in(r - dp(24), cy - dp(24), dp(48), dp(48))) { askQuit = true; tapped = false; }
    text(right, r - dp(36), cy, 15, col(0x8A93A6), false, 2); return hit;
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
    pages.push_back({"Buttons", [&] { return buttonRows(s, [] {}); }});
    pages.push_back({"Picture", [&] { vector<SetRow> r;
        if (!file.empty()) {
            r.push_back({"Picture", "only in " + name, "To see them live: start the game, press the Xbox button, then Picture.", LOOKS, lookOf(s, file), [&](int v) { setPref(lookKey(s, file), v); }});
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

// ------------------------------------------------------------------ companies: LCD.emu's games are sorted by who made them (assets/companies-lcd.txt, "tsonic=Tiger")
static const vector<string> COMPANIES = {"Favorites", "Nintendo", "Tiger", "Konami", "Coleco", "Tronica", "Nelsonic", "Elektronika", "Other"};
static string genreKey(const System &s, const string &file) { return markKey("genre:", s, file); }   // the player's own choice; it goes before the list
static bool ownGenre(const System &s, const string &file) { auto i = prefs.lower_bound("genre:"); return i != prefs.end() && !i->first.compare(0, 6, "genre:") && prefs.count(genreKey(s, file)); }
static vector<string> genresOf(const System &s, const string &file) {
    if (ownGenre(s, file)) { vector<string> r; std::istringstream i(prefs[genreKey(s, file)]); string g; while (std::getline(i, g, ',')) r.push_back(g); if (r.empty()) r.push_back("Other"); return r; }
    static std::map<string, string> who; static bool got; if (!got) { got = true; std::ifstream f(APP + "/assets/companies-" + s.id + ".txt"); string l; while (std::getline(f, l)) if (auto e = l.find('='); e != string::npos) who[l.substr(0, e)] = l.substr(e + 1); }
    auto i = who.find(fs::path(file).stem().string()); return {i == who.end() ? "Other" : i->second}; }
static bool isKind(const System &s, const string &file, const string &genre) {
    if (genre == "Favorites") return pref(favKey(s, file), 0); auto v = genresOf(s, file); return std::find(v.begin(), v.end(), genre) != v.end(); }
static bool hasGenres(const System &s, const vector<Game> &g) { int known = 0; for (auto &x : g) known += !isKind(s, x.file, "Other"); return g.size() >= 8 && known * 2 >= (int)g.size(); }
static bool genreBox(const System &s, const vector<Game> &all, string &genre) {   // true: genre is the new choice ("" = all games)
    struct Tile { string name; int n; }; vector<Tile> v{{"All games", (int)all.size()}}; for (auto &k : COMPANIES) { int n = 0; for (auto &x : all) n += isKind(s, x.file, k); if (n) v.push_back({k, n}); }
    int sel = 0; for (size_t i = 0; i < v.size(); i++) if (v[i].name == genre) sel = i; const int cols = 4, N = v.size(), rows = (N + cols - 1) / cols, gap = dp(12), x0 = dp(40), y0 = dp(140), w = (W - 2 * x0 - (cols - 1) * gap) / cols, h = std::min(dp(96), (H - y0 - dp(70) - (rows - 1) * gap) / rows);
    while (!quitApp) {
        input(); runTest(); ltPulled(); int hit = -1; if (act[BACK] || act[MENU] || act[KIND]) return false;
        if (act[LEFT] && sel) sel--; if (act[RIGHT] && sel < N - 1) sel++; if (act[UP] && sel >= cols) sel -= cols; if (act[DOWN] && sel / cols < rows - 1) sel = std::min(sel + cols, N - 1); if (act[OK]) hit = sel;
        background(); if (header(s.tag, s.color, "", true)) return false; if (askQuit) { askQuit = false; return false; }
        text("Which company?", W / 2, dp(104), 26, col(0xF2F4F8), true, 1);
        for (int i = 0; i < N; i++) {
            int x = x0 + i % cols * (w + gap), y = y0 + i / cols * (h + gap); bool on = i == sel, now = v[i].name == genre || (!i && genre.empty()); if (in(x, y, w, h)) hit = i;
            if (on) box(x - dp(4), y - dp(4), w + dp(8), h + dp(8), dp(18), col(0xE8B923)); box(x, y, w, h, dp(14), col(v[i].name == "Favorites" ? (on ? 0x6B5716 : 0x40350F) : on ? 0x3A4356 : 0x24272F));
            text(v[i].name, x + w / 2, y + h / 2 - dp(11), 21, col(now ? 0xE8B923 : 0xFFFFFF), true, 1, w - dp(16)); text(std::to_string(v[i].n) + (v[i].n == 1 ? " game" : " games"), x + w / 2, y + h / 2 + dp(17), 14, col(0x98A1B3), false, 1);
        }
        text("A  choose        B  back", W / 2, H - dp(32), 15, col(0x8A93A6), false, 1); drawToast(); present(); trimTexts();
        if (hit >= 0) { genre = hit ? v[hit].name : ""; return true; }
    }
    return false;
}


// ------------------------------------------------------------------ a game's properties: assets/info.txt, if there is one, has "lcd/gamewatchball=1980|Nintendo|1" (year, company, players); what the player changes is kept in the settings and goes first
static string prop(const char *what, const System &s, const string &file) {   // what: "name:", "year:", "by:", "players:"
    auto own = prefs.find(markKey(what, s, file)); if (own != prefs.end()) return own->second; if (!strcmp(what, "name:")) return "";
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
    vector<SetRow> r; auto say = [](const string &v) { return v.empty() ? string("Not known") : v; }; string year = prop("year:", s, file); int pl = atoi(prop("players:", s, file).c_str());
    r.push_back({"Name", "", title, {}, 0, [&](int) { string n = title; if (typeBox(s, "What is this game called?", n, false) && !n.empty() && n != title) { title = n; setProp("name:", s, file, n); } }, "A"});
    { string now = genresOf(s, file)[0]; vector<string> o(COMPANIES.begin() + 1, COMPANIES.end()); int k = std::find(o.begin(), o.end(), now) - o.begin(); r.push_back({"Company", "", "", o, k, [&, o](int v) { prefs[genreKey(s, file)] = o[v]; savePrefs(); genreRound++; }}); }
    r.push_back({"Year", "", say(year), {}, 0, [&, year](int) { string v = year; if (typeBox(s, "What year did it come out?", v, true)) { int y = atoi(v.c_str()); if (v.empty() || (y >= 1950 && y <= 2099)) setProp("year:", s, file, v); else toast(v + " is not a year"); } }, "#"});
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
    vector<Game> all = listGames(s), g; bool kinds = hasGenres(s, all); for (auto &x : all) kinds |= pref(favKey(s, x.file), 0) != 0; for (auto &x : all) if (genre.empty() || isKind(s, x.file, genre)) g.push_back(x); if (g.empty() && !genre.empty()) { genre.clear(); g = all; }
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
            if (!g[i].tried && budget-- > 0) { string n = stem(g[i].file) + ".jpg"; g[i].art = loadPic(APP + "/assets/boxart-" + s.id + "/" + n, pw, ph, dp(8), true);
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
                if (int gx = sx - w - dp(12); kinds) { bool on = !genre.empty(); box(gx, y, w, dp(36), dp(10), col(on ? 0xE8B923 : 0x3A4356)); text(on ? genre : "Company (LT)", gx + w / 2, y + dp(18), 15, col(on ? 0x14171F : 0xFFFFFF), true, 1, w - dp(12)); if (!askQuit && (act[KIND] || in(gx, y, w, dp(36)))) kind = true; } } if (!askQuit && (act[SETUP] || in(x, y, w, dp(36)))) setup = true; }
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
    SDL_ShowCursor(SDL_DISABLE); if (!font(dp(16), true) || !font(dp(16), false)) { fprintf(stderr, "font missing\n"); return 1; }
    if (check) checkAll(only, part, parts);
    else if (!direct.empty()) { auto c = direct.find('/'); bool found = false; for (auto &s : SYSTEMS) if (direct.substr(0, c) == s.id) for (auto &g : listGames(s)) if (!found && fs::path(g.file).filename().string().rfind(direct.substr(c + 1), 0) == 0) { found = true; play(s, g.file); } if (!found) printf("no such game\n"); }
    else home(first);
    savePrefs(); TTF_Quit(); SDL_Quit();
    return 0;
}
