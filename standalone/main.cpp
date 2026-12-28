// LCD.emu standalone: a small SDL2 app around the LCD.emu libretro core, so it runs without RetroArch.
// The core is compiled into this program (as chk.cpp does), so there is no separate .dll to load.
// Open a game: drag its .zip onto the window, pass it on the command line, or press O.
#include <SDL.h>
#include "../src/libretro.cpp"
#include "../src/third_party/font8x8_basic.h"
#include <string>
#include <vector>
#include <cstdio>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#endif

// ---------------------------------------------------------------- input
static const int NBTN = 16;   // libretro joypad order used by the core: B A Y X L R L2 R2 Select Start L3 R3 Up Down Left Right
static bool keyBtn[NBTN], padBtn[NBTN];
static int16_t rx, ry;   // right stick, for the second player of the Micro Vs. games
static SDL_GameController *pad;
static const char *KEYNAME[NBTN] = {"Z", "X", "A", "S", "Q", "W", "E", "R", "Backspace", "Enter", "C", "V", "Up", "Down", "Left", "Right"};
static const char *PADNAME[NBTN] = {"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "Back", "Start", "LS", "RS", "Up", "Down", "Left", "Right"};

static int keyIndex(SDL_Keycode k) {
    switch (k) {
    case SDLK_z: return 0; case SDLK_x: return 1; case SDLK_a: return 2; case SDLK_s: return 3;
    case SDLK_q: return 4; case SDLK_w: return 5; case SDLK_e: return 6; case SDLK_r: return 7;
    case SDLK_BACKSPACE: case SDLK_RSHIFT: return 8; case SDLK_RETURN: case SDLK_KP_ENTER: case SDLK_SPACE: return 9;
    case SDLK_c: return 10; case SDLK_v: return 11;
    case SDLK_UP: return 12; case SDLK_DOWN: return 13; case SDLK_LEFT: return 14; case SDLK_RIGHT: return 15;
    }
    return -1;
}
static void readPad() {
    memset(padBtn, 0, sizeof padBtn); rx = ry = 0; if (!pad) return;
    static const SDL_GameControllerButton B[NBTN] = {SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y,
        SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_INVALID, SDL_CONTROLLER_BUTTON_INVALID,
        SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK,
        SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT};
    for (int i = 0; i < NBTN; i++) if (B[i] != SDL_CONTROLLER_BUTTON_INVALID) padBtn[i] = SDL_GameControllerGetButton(pad, B[i]);
    padBtn[6] = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 16000;
    padBtn[7] = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 16000;
    const int T = 16000, lx = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX), ly = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY);
    padBtn[12] |= ly < -T; padBtn[13] |= ly > T; padBtn[14] |= lx < -T; padBtn[15] |= lx > T;
    rx = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_RIGHTX); ry = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_RIGHTY);
}
static void cbPoll() { readPad(); }
static int16_t cbInput(unsigned port, unsigned device, unsigned index, unsigned id) {
    if (port) return 0;
    if (device == RETRO_DEVICE_JOYPAD && id < NBTN) return keyBtn[id] || padBtn[id];
    if (device == RETRO_DEVICE_ANALOG && index == RETRO_DEVICE_INDEX_ANALOG_RIGHT) return id == RETRO_DEVICE_ID_ANALOG_X ? rx : ry;
    return 0;
}

// ---------------------------------------------------------------- video and sound
static SDL_Window *win; static SDL_Renderer *ren; static SDL_Texture *tex; static int texW, texH;
static std::vector<uint32_t> frame; static int fw, fh;
static SDL_AudioDeviceID audio;
static bool cbEnv(unsigned cmd, void *data) { return cmd == RETRO_ENVIRONMENT_SET_PIXEL_FORMAT && *(retro_pixel_format *)data == RETRO_PIXEL_FORMAT_XRGB8888; }
static void cbVideo(const void *d, unsigned w, unsigned h, size_t pitch) {
    if (!d) return; fw = w; fh = h; frame.resize((size_t)w * h);
    for (unsigned y = 0; y < h; y++) memcpy(&frame[(size_t)y * w], (const uint8_t *)d + y * pitch, w * 4);
}
static size_t cbAudio(const int16_t *d, size_t frames) {
    if (audio && SDL_GetQueuedAudioSize(audio) < 48000 * 4 / 6) SDL_QueueAudio(audio, d, (Uint32)(frames * 4));   // keep under ~170 ms
    return frames;
}

// 8x8 text, drawn into a 32-bit picture
static void text(std::vector<uint32_t> &b, int w, int h, int x, int y, int s, const std::string &t, uint32_t col) {
    for (unsigned char c : t) {
        if (c >= 128) c = '?';
        for (int r = 0; r < 8; r++) for (int q = 0; q < 8; q++) if ((unsigned char)font8x8_basic[c][r] >> q & 1)
            for (int a = 0; a < s; a++) for (int e = 0; e < s; e++) { int X = x + q * s + e, Y = y + r * s + a; if (X >= 0 && Y >= 0 && X < w && Y < h) b[(size_t)Y * w + X] = col; }
        x += 8 * s;
    }
}
static void shade(std::vector<uint32_t> &b, int w, int h, int x0, int y0, int x1, int y1) {
    for (int y = std::max(0, y0); y < std::min(h, y1); y++) for (int x = std::max(0, x0); x < std::min(w, x1); x++) { uint32_t &p = b[(size_t)y * w + x]; p = (p >> 2 & 0x3f3f3f) | 0xff000000; }
}
static void present(const std::vector<uint32_t> &b, int w, int h) {
    if (!tex || texW != w || texH != h) {
        if (tex) SDL_DestroyTexture(tex);
        tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, w, h); texW = w; texH = h;
        SDL_RenderSetLogicalSize(ren, w, h);
    }
    SDL_UpdateTexture(tex, nullptr, b.data(), w * 4);
    SDL_SetRenderDrawColor(ren, 0, 0, 0, 255); SDL_RenderClear(ren); SDL_RenderCopy(ren, tex, nullptr, nullptr); SDL_RenderPresent(ren);
}

// ---------------------------------------------------------------- files
static std::string dataDir() {
#ifdef _WIN32
    wchar_t p[MAX_PATH]; if (SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, p) != S_OK) return "";
    char u[MAX_PATH * 3]; WideCharToMultiByte(CP_UTF8, 0, p, -1, u, sizeof u, nullptr, nullptr);
    std::string d = std::string(u) + "\\LCD.emu"; CreateDirectoryA(d.c_str(), nullptr); CreateDirectoryA((d + "\\saves").c_str(), nullptr); return d;
#else
    const char *h = getenv("HOME"); return h ? std::string(h) : ".";
#endif
}
static std::string slash(std::string p) { for (char &c : p) if (c == '\\') c = '/'; return p; }
static std::string lastFolder() { std::string s; FILE *f = fopen((dataDir() + "\\last.txt").c_str(), "rb"); if (f) { char b[2048]; size_t n = fread(b, 1, sizeof b - 1, f); b[n] = 0; s = b; fclose(f); } return s; }
static void setLastFolder(const std::string &p) { FILE *f = fopen((dataDir() + "\\last.txt").c_str(), "wb"); if (f) { fputs(p.c_str(), f); fclose(f); } }

static std::string pickGame() {
#ifdef _WIN32
    wchar_t file[4096] = L""; std::wstring init; std::string last = lastFolder();
    if (!last.empty()) { init.resize(last.size() + 1); init.resize(MultiByteToWideChar(CP_UTF8, 0, last.c_str(), -1, &init[0], (int)init.size()) - 1); }
    OPENFILENAMEW o = {}; o.lStructSize = sizeof o; o.lpstrFilter = L"LCD game (*.zip)\0*.zip\0All files\0*.*\0"; o.lpstrFile = file; o.nMaxFile = 4096;
    o.lpstrTitle = L"Open an LCD game"; o.lpstrInitialDir = init.empty() ? nullptr : init.c_str(); o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&o)) return "";
    char u[4096 * 3]; WideCharToMultiByte(CP_UTF8, 0, file, -1, u, sizeof u, nullptr, nullptr); return u;
#else
    return "";
#endif
}

// ---------------------------------------------------------------- games
static bool running; static std::string gameId, message; static Uint32 helpUntil, messageUntil; static bool helpOn;
static std::string savePath() { return dataDir() + "\\saves\\" + gameId + ".sav"; }
static void saveGame() {
    if (!running) return; size_t n = retro_get_memory_size(RETRO_MEMORY_SAVE_RAM); void *d = retro_get_memory_data(RETRO_MEMORY_SAVE_RAM); if (!n || !d) return;
    FILE *f = fopen(savePath().c_str(), "wb"); if (f) { fwrite(d, 1, n, f); fclose(f); }
}
static void unload() { if (running) { saveGame(); retro_unload_game(); running = false; } }
static void say(const std::string &m) { message = m; messageUntil = SDL_GetTicks() + 4000; }

static void fitWindow() {
    if (SDL_GetWindowFlags(win) & (SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_MAXIMIZED)) return;
    SDL_Rect r; if (SDL_GetDisplayUsableBounds(SDL_GetWindowDisplayIndex(win), &r)) return;
    float k = std::min(r.w * 0.85f / W, r.h * 0.85f / H); SDL_SetWindowSize(win, (int)(W * k), (int)(H * k)); SDL_SetWindowPosition(win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
}

static bool loadGame(const std::string &raw) {
    std::string path = slash(raw);
    if (path.size() < 5 || strcasecmp(path.c_str() + path.size() - 4, ".zip")) { say("That isn't a .zip game file."); return false; }
    unload();
    retro_game_info g = {}; g.path = path.c_str();
    if (!retro_load_game(&g)) { say("No game LCD.emu knows was found in that zip."); return false; }
    gameId = def->gid; running = true;
    size_t n = retro_get_memory_size(RETRO_MEMORY_SAVE_RAM); void *d = retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    if (FILE *f = fopen(savePath().c_str(), "rb")) { std::vector<uint8_t> b(n); if (fread(b.data(), 1, n, f) == n) memcpy(d, b.data(), n); fclose(f); }
    setLastFolder(raw.substr(0, raw.find_last_of("/\\")));
    SDL_SetWindowTitle(win, (std::string("LCD.emu - ") + def->fullName).c_str());
    fitWindow(); helpUntil = SDL_GetTicks() + 6000; message.clear(); frame.clear();
    if (audio) SDL_ClearQueuedAudio(audio);
    return true;
}

// what each key does in this game, from its own list of buttons
static std::vector<std::string> helpLines() {
    std::vector<std::string> L; if (!def) return L;
    bool arrows = false; for (auto &s : def->stick) if (s.a || s.b) arrows = true;
    if (arrows) L.push_back("Arrows / left stick: move");
    for (int i = 0; i < def->padCount; i++) {
        const PadBind &p = def->pad[i]; if (p.button < 0 || p.button >= NBTN) continue; const char *name = nullptr;
        for (int a = 0; a < def->actionCount; a++) if (def->actions[a].row == p.row && def->actions[a].mask == p.mask) name = def->actions[a].name;
        if (!name) continue;
        L.push_back(std::string(KEYNAME[p.button]) + " (pad " + PADNAME[p.button] + "): " + name);
    }
    L.push_back("O: open another game   F5: reset   F11: full screen");
    L.push_back("H: show or hide these keys   Esc: quit");
    return L;
}

static void drawStart(int w, int h) {
    std::vector<uint32_t> b((size_t)w * h, 0xff1b1f1a);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if ((x / 24 + y / 24) % 2) b[(size_t)y * w + x] = 0xff20251f;
    text(b, w, h, 60, 70, 7, "LCD.emu", 0xffb9bfb3);
    text(b, w, h, 64, 150, 3, "Handheld LCD games of the 1980s", 0xff8f968a);
    const char *L[] = {"Drag a game .zip onto this window", "or press O to open one.", "", "Use only legal copies of games you own.", "", "Esc: quit"};
    int y = 260; for (const char *s : L) { text(b, w, h, 64, y, 3, s, s[0] == 'U' ? 0xffe0b060 : 0xffe8ece4); y += 40; }
    if (!message.empty() && SDL_GetTicks() < messageUntil) text(b, w, h, 64, h - 70, 3, message, 0xffff8080);
    text(b, w, h, 64, h - 30, 2, "by CMTZ - github.com/cmtz112190-hub/LCD.emu", 0xff6a7066);
    present(b, w, h);
}

static void drawGame() {
    if (frame.empty()) return;
    const bool help = helpOn || SDL_GetTicks() < helpUntil, msg = !message.empty() && SDL_GetTicks() < messageUntil;
    if (!help && !msg) { present(frame, fw, fh); return; }
    std::vector<uint32_t> b = frame; const int s = std::max(2, fw / 480);
    std::vector<std::string> L = help ? helpLines() : std::vector<std::string>{}; if (msg) L.push_back(message);
    int lw = 0; for (auto &l : L) lw = std::max(lw, (int)l.size() * 8 * s);
    const int lh = 12 * s, x = 3 * s, y = fh - (int)L.size() * lh - 4 * s;
    shade(b, fw, fh, 0, y - 3 * s, lw + 6 * s, fh);
    for (size_t i = 0; i < L.size(); i++) text(b, fw, fh, x, y + (int)i * lh, s, L[i], 0xfff0f0e8);
    present(b, fw, fh);
}

int main(int argc, char **argv) {
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) { SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "LCD.emu", SDL_GetError(), nullptr); return 1; }
    win = SDL_CreateWindow("LCD.emu", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    SDL_AudioSpec want = {}, got; want.freq = RATE; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024;
    audio = SDL_OpenAudioDevice(nullptr, 0, &want, &got, 0); if (audio) SDL_PauseAudioDevice(audio, 0);
    SDL_EventState(SDL_DROPFILE, SDL_ENABLE);

    retro_set_environment(cbEnv); retro_set_video_refresh(cbVideo); retro_set_audio_sample_batch(cbAudio);
    retro_set_input_poll(cbPoll); retro_set_input_state(cbInput); retro_init();
    if (argc > 1) loadGame(argv[1]);

    const double step = 1000.0 / 60; double next = SDL_GetTicks(); bool quit = false; Uint32 lastSave = SDL_GetTicks();
    while (!quit) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) quit = true;
            else if (e.type == SDL_DROPFILE) { loadGame(e.drop.file); SDL_free(e.drop.file); }
            else if (e.type == SDL_CONTROLLERDEVICEADDED && !pad) pad = SDL_GameControllerOpen(e.cdevice.which);
            else if (e.type == SDL_CONTROLLERDEVICEREMOVED && pad && e.cdevice.which == SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad))) { SDL_GameControllerClose(pad); pad = nullptr; }
            else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
                const bool down = e.type == SDL_KEYDOWN; const SDL_Keycode k = e.key.keysym.sym;
                if (down && !e.key.repeat) {
                    if (k == SDLK_ESCAPE) { quit = true; continue; }
                    if (k == SDLK_F11 || (k == SDLK_RETURN && (e.key.keysym.mod & KMOD_ALT))) { SDL_SetWindowFullscreen(win, (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP) ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); continue; }
                    if (k == SDLK_o) { std::string p = pickGame(); if (!p.empty()) loadGame(p); next = SDL_GetTicks(); continue; }
                    if (k == SDLK_F5 && running) { retro_reset(); say("Reset"); continue; }
                    if (k == SDLK_h || k == SDLK_F1) { helpOn = !helpOn; helpUntil = 0; continue; }
                }
                const int i = keyIndex(k); if (i >= 0) keyBtn[i] = down;
            }
        }
        if (!running) { drawStart(1280, 720); SDL_Delay(30); next = SDL_GetTicks(); continue; }
        const double now = SDL_GetTicks();
        if (now - next > 250) next = now;   // after a pause (window dragged, dialog open), don't race to catch up
        int ran = 0; while (now >= next && ran < 4) { retro_run(); next += step; ran++; }
        if (ran) drawGame(); else SDL_Delay(1);
        if (SDL_GetTicks() - lastSave > 10000) { saveGame(); lastSave = SDL_GetTicks(); }
    }
    unload(); retro_deinit();
    if (pad) SDL_GameControllerClose(pad);
    if (audio) SDL_CloseAudioDevice(audio);
    SDL_Quit();
    return 0;
}
