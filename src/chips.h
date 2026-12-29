// One face for the three chips LCD.emu plays in Console: the owner's own SM511 class (SM5A, SM510, SM511, SM512), and two more:
// Sm530 (Nelsonic watches) and Hmcs40 (Coleco table tops), both after MAME's cores (sm530.cpp, hmcs40.cpp, hh_hmcs40.cpp: BSD-3-Clause, hap).
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#define private public   // the S pins, for the 2-bit sound
#include "sm511.h"
#undef private

struct Chip {
    uint8_t seg[4096] = {0};   // the lit parts, by SM511::segKey
    virtual ~Chip() {}
    virtual void reset() = 0; virtual void setInputRow(int row, int mask) = 0; virtual void setPinB(int) {} virtual void setPinBA(int) {}
    virtual void run(std::vector<float> &out) = 0;   // 1/60 s; adds the speaker's level, 32768 a second
    virtual int stateSize() const = 0; virtual void saveState(uint8_t *) const = 0; virtual bool loadState(const uint8_t *, int) = 0;
    virtual bool dark() const { return false; }   // switched off (an LCD.sim game's Off): the whole screen goes black, the printed scene too
};

struct Sharp : Chip {   // the owner's
    SM511 c; uint8_t lv[12000]; bool twoBit = false;   // twoBit: some Tigers play on R (a third) and S1 (two thirds); their button rows start at S2
    Sharp(const uint8_t *p, int n, const uint8_t *mel, const char *mcu, int rMask, int decay, int inpFixed) : c(p, n, mel, mcu, rMask, decay) { c.setInpFixed(inpFixed); }
    void reset() override { c.reset(); } void setInputRow(int r, int m) override { c.setInputRow(r, m); } void setPinB(int s) override { c.setPinB(s); } void setPinBA(int s) override { c.setPinBA(s); }
    void run(std::vector<float> &out) override {
        if (twoBit) {   // as runFrame, with S1 in the level
            for (int t = 546; t > 0; ) { c.lastCycles = 1; c.step(); int a = c.lastCycles * c.clk_div; for (int i = 0; i < a && t > 0; i++, t--) { c.tickDivider(); out.push_back(((c.r_out & 1) + 2 * (c.inp_mux & 1)) * 2.f / 3.f - 1.f); } }
            c.lcdUpdate(); memcpy(seg, c.seg, sizeof seg); return; }
        int n = 0; c.runFrame(1000.0 / 60.0, lv, (int)sizeof lv, &n); for (int i = 0; i < n; i++) out.push_back(lv[i] ? 1.f : -1.f); memcpy(seg, c.seg, sizeof seg); }
    int stateSize() const override { return c.stateSize(); } void saveState(uint8_t *o) const override { c.saveState(o); } bool loadState(const uint8_t *i, int n) override { return c.loadState(i, n); }
};

template <class S> struct Plain : Chip {   // a chip whose whole state is one plain struct
    S s_; char tag;
    explicit Plain(char t) : tag(t) { memset((void *)&s_, 0, sizeof s_); }
    int stateSize() const override { return (int)sizeof(S) + 4; }
    void saveState(uint8_t *o) const override { o[0] = 'L'; o[1] = 'C'; o[2] = tag; o[3] = 1; memcpy(o + 4, &s_, sizeof s_); }
    bool loadState(const uint8_t *i, int n) override { if (n != stateSize() || i[0] != 'L' || i[1] != 'C' || i[2] != tag || i[3] != 1) return false; memcpy((void *)&s_, i + 4, sizeof s_); return true; }
};

struct Sm530State {
    uint8_t ram[128]; int stack, pc, prev_pc, op, prev_op, param, acc, bl, bm, bmask, c, skip, halt, wake, gamma, bp, ds, sOut;
    int div, subdiv, c1s, c10ms, mrd, mstep, mduty, mdutyI, maddr, r_out, clk; uint8_t decay[24][4];
};
struct Sm530 : Plain<Sm530State> {   // 2 KB program, 88 x 4 bits of memory (24 of them the screen), melody: 3 clocks an instruction
    Sm530State &s = s_; uint8_t prg[2048], mel[256]; int in = 0;
    Sm530(const uint8_t *p, int n, const uint8_t *m) : Plain('5') { memset(prg, 0, sizeof prg); memcpy(prg, p, n > 2048 ? 2048 : n); memset(mel, 0, sizeof mel); if (m) memcpy(mel, m, 256); reset(); }
    void reset() override { s.skip = s.halt = s.bmask = s.op = s.prev_op = s.r_out = 0; s.pc = 0xf << 6; s.prev_pc = s.pc; s.bp = 0; s.ds = 1; }
    void setInputRow(int r, int m) override { if (!r) { in = m & 255; s.wake = in != 0; } }
    int addr() const { int a = (s.bmask | s.bm << 4 | s.bl) & 127; if (a >= 0x40) a &= 0x5f; return a; }
    int rd() const { int a = addr(); return a >= 0x40 && (a & 15) > 11 ? 0 : s.ram[a] & 15; }
    void wr(int v) { s.ram[addr()] = v & 15; }
    void go(int pu, int pl) { s.pc = (pu << 6 | (pl & 63)) & 0x7ff; }
    void inc() { s.pc = (((s.pc >> 1 ^ s.pc) & 1) ? 0 : 0x20) | (s.pc >> 1 & 0x1f) | (s.pc & ~63); }
    void incb() { s.bl = (s.bl + 1) & 15; s.skip = (s.bl & 7) == 0; }
    void decb() { s.bl = (s.bl - 1) & 15; s.skip = s.bl == 15; }
    void exc() { int a = s.acc; s.acc = rd(); wr(a); s.bm ^= s.op & 3; }
    int step() {
        int n = 1; if (s.halt) { if (!s.wake && !s.gamma) return 1; s.halt = 0; go(0, 0); return 1; }
        s.prev_op = s.op; s.prev_pc = s.pc; s.op = prg[s.pc]; inc(); if (s.op == 0x6b || s.op == 0x78 || (s.op & 0xf8) == 0x60) { n++; s.param = prg[s.pc]; inc(); }
        if (s.skip) { s.skip = 0; s.op = 0; return n; }   // (a skipped one leaves bmask alone, as in MAME)
        const int o = s.op, bit = 1 << (o & 3);
        if (o < 0x10) { s.acc += o; s.skip = s.acc >> 4 & 1; s.acc &= 15; }                                                              // ADX
        else if (o < 0x20) { if ((s.prev_op & 0xf0) != 0x10) s.acc = o & 15; }                                                          // LAX
        else if (o < 0x24) { s.acc = rd(); s.bm ^= o & 3; } else if (o < 0x28) exc(); else if (o < 0x2c) { exc(); incb(); } else if (o < 0x30) { exc(); decb(); }   // LDA EXC EXCI EXCD
        else if (o < 0x40) { s.bl = (o << 2 & 8) | (o & 1) | 6; s.bm = o >> 2 & 3; }                                                     // LB
        else if (o < 0x44) wr(rd() & ~bit); else if (o < 0x48) wr(rd() | bit); else if (o < 0x4c) s.skip = (rd() & bit) != 0;             // RM SM TM
        else if (o >= 0xc0) { n++; s.stack = s.pc; int j = prg[14 << 6 | (o & 63)]; go((j >> 5 & 1) << 2 | (j >> 7 & 1) << 1 | (j >> 6 & 1), j & 31); }   // TRS
        else if (o >= 0x80) s.pc = (s.pc & ~63) | (o & 63);                                                                             // TR
        else if (o >= 0x60 && o < 0x68) go(o << 2 | (s.param >> 6 & 3), s.param & 63);                                                  // TL
        else if (o >= 0x6c && o < 0x70) { s.skip = (s.gamma & bit) != 0; s.gamma &= ~bit; }                                              // TG
        else switch (o) {
            case 0x4c: incb(); break; case 0x4d: decb(); break; case 0x4e: s.ds = 0; break; case 0x4f: s.ds = 1; break;
            case 0x50: s.acc = in & 15; break; case 0x51: s.acc = in >> 4 & 15; break; case 0x52: s.acc = s.c10ms; break; case 0x53: s.acc ^= 15; break;
            case 0x54: s.acc = (s.acc + rd()) & 15; break; case 0x55: s.acc += rd() + s.c; s.c = s.acc >> 4 & 1; s.skip = s.c; s.acc &= 15; break; case 0x56: s.c = 0; break; case 0x57: s.c = 1; break;
            case 0x58: s.skip = s.acc == s.bl; break; case 0x59: s.skip = s.acc == rd(); break; case 0x5a: { int a = s.acc; s.acc = s.bl; s.bl = a; } break; case 0x5b: s.skip = !s.c; break;
            case 0x5c: s.sOut = s.acc; break; case 0x5d: break; case 0x5e: s.bp = s.acc; break;
            case 0x68: s.pc = s.stack; break; case 0x69: s.pc = s.stack; s.skip = 1; break; case 0x6a: s.pc = (s.prev_pc & ~15) | s.acc; break; case 0x6b: s.bl = s.param & 15; s.bm = (s.param & 127) >> 4; break;
            case 0x70: s.div = s.subdiv = s.c1s = 0; break; case 0x71: s.c10ms = 0; break; case 0x72: case 0x73: break; case 0x74: s.halt = 1; break;
            case 0x75: s.skip = (s.mrd & 2) != 0; s.mrd &= ~2; break; case 0x76: s.mrd &= ~1; break; case 0x77: s.mrd |= 1; break; case 0x78: s.maddr = s.param; s.mstep = 0; break; case 0x79: s.skip = 1; break;   // (BA is not connected: high)
        }
        s.bmask = o == 0x72 ? 0x40 : o == 0x73 ? 8 : 0; return n;
    }
    void tick() {
        static const uint8_t T[64] = {0,0,7,8,8,9,9,10,11,11,12,13,14,14,0,0, 0,0,8,8,9,9,10,11,11,12,13,13,14,15,0,0, 0,0,8,8,9,9,10,10,11,12,12,13,14,15,0,0, 0,0,8,9,9,10,10,11,11,12,13,14,14,15,0,0};
        s.div = (s.div + 1) & 0x7fff; if (!s.div) { s.gamma |= 2; s.c1s = (s.c1s + 1) % 10; if (!s.c1s) s.gamma |= 1; } if (!(s.div & 0x3fff)) s.gamma |= 4;
        if ((s.div & 255) < 250) { s.subdiv = (s.subdiv + 1) % 32000; if (s.subdiv % 320 == 0) { s.c10ms = (s.c10ms + 1) % 10; if (!s.c10ms) s.gamma |= 8; } }
        const int cmd = mel[s.maddr & 255] & 63, note = cmd & 15; s.r_out = 0;
        if (note >= 2 && note <= 13) { s.r_out = s.mdutyI & s.mrd & 1; s.mduty++; if (s.mduty >= T[s.mdutyI << 4 | note] << (~cmd >> 4 & 1)) { s.mduty = 0; s.mdutyI = (s.mdutyI + 1) & 3; } } else if (note == 1) s.mrd |= 2;
        if (!(s.div & 255)) { s.mstep = (s.mstep + 1) & (cmd & 32 ? 31 : 15); if (!s.mstep) s.maddr = (s.maddr + 1) & 255; }
    }
    void run(std::vector<float> &out) override {
        for (int t = 546; t > 0; ) { int n = step() * 3; for (int i = 0; i < n && t > 0; i++, t--) { tick(); out.push_back(s.r_out ? 1.f : -1.f); } }
        for (int o = 0; o < 24; o++) for (int b = 0; b < 4; b++) { uint8_t &d = s.decay[o][b]; if (s.ds && s.ram[(o & 1 ? 0x50 : 0x40) + o / 2] >> b & 1) d = 3; else if (d) d--; seg[SM511::segKey(o / 2, b, o & 1)] = d > 0; }
    }
};

struct Hmcs40State {
    uint8_t ram[256]; int stack[4], r[8];
    int pc, prev_pc, pc_upper, op, prev_op, i, a, b, x, spx, y, spy, s, c, tc, cf, ie, iri, irt, if0, if1, tf, int0, int1, eint_line, prescaler, block_int, d;
    int grid, plate, mux; float glow[16][32], volume;
};
struct Hmcs40 : Plain<Hmcs40State> {   // 100,000 instructions a second; the tubes light up a group at a time, as long as the game says
    enum Game { DKONG, GALAXIAN, PACMAN, MSPACMAN } game; uint16_t prg[4096]; int inputs[8] = {0}, icount = 0, cycles = 0, last = 0; float on[16][32]; double phase = 0; static const int datamask = 255, pcmask = 0x7ff, prgmask = 0xfff, polarity = 0;
    int *stack = s_.stack, *r = s_.r; uint8_t *ram = s_.ram;
#define H(n) int &n = s_.n;
    H(pc) H(prev_pc) H(pc_upper) H(op) H(prev_op) H(i) H(a) H(b) H(x) H(spx) H(y) H(spy) H(s) H(c) H(tc) H(cf) H(ie) H(iri) H(irt) H(if0) H(if1) H(tf) H(int0) H(int1) H(eint_line) H(prescaler) H(block_int) H(d) H(grid) H(plate) H(mux)
#undef H
    Hmcs40(const uint8_t *p, int n, const char *gid) : Plain('H') {
        game = !strcmp(gid, "cgalaxn") ? GALAXIAN : !strcmp(gid, "cpacman") ? PACMAN : !strcmp(gid, "cmspacmn") ? MSPACMAN : DKONG; memset(prg, 0, sizeof prg);
        for (int k = 0; k + 1 < n; k += 2) { int w = k < 0x1000 ? k >> 1 : 0xf40 + ((k - 0x1000) >> 1); if (w < 4096) prg[w] = p[k] | p[k + 1] << 8; }   // the last 256 bytes are the pattern table
        if (game == GALAXIAN) inputs[1] = 1;   // one player
        memset(on, 0, sizeof on); reset();
    }
    void reset() override { pc = prev_pc = pcmask; s = if0 = if1 = tf = 1; ie = iri = irt = cf = 0; op = prev_op = 0; block_int = 0; for (int k = 0; k < 8; k++) writeR(k, 0); d = 0; onD(); }
    void setInputRow(int row, int m) override {
        const int was = inputs[row & 7]; if (game == GALAXIAN && row == 1) return; inputs[row & 7] = m;
        if (game == DKONG && !row && ((was ^ m) & 1)) setInt(0, m & 1); if (game == GALAXIAN && (row == 2 || row == 3) && ((was ^ m) & 1)) setInt(row - 2, m & 1);
    }
    int ramAddr(int k) const { k &= 255; return k >= 0xc0 ? 0xc0 | (k & 15) : k >= 0x80 ? 0x80 | (k & 15) : k; }
    int ram_r() const { return ram[ramAddr(x << 4 | y)] & 15; } void ram_w(int v) { ram[ramAddr(x << 4 | y)] = v & 15; }
    void popStack() { pc = stack[0] & pcmask; for (int k = 0; k < 3; k++) stack[k] = stack[k + 1]; } void pushStack() { for (int k = 3; k; k--) stack[k] = stack[k - 1]; stack[0] = pc; }
    void lit() { const float t = cycles - last; last = cycles; if (t > 0) for (int g = 0; g < 16; g++) if (grid >> g & 1) for (int p = 0; p < 32; p++) if (p >= 28 || (plate >> p & 1)) on[g][p] += t; }   // how long the parts were on until now
    void show(int g, int p) { if (g != grid || p != plate) { lit(); grid = g; plate = p; } }
    static int put(int v, int port, int data) { return (v & ~(15 << port * 4)) | data << port * 4; }
    void writeR(int port, int data) {
        port &= 7; data &= 15; r[port] = data;
        if (game == DKONG) { if (port < 7) show(grid, put(plate, port, data)); if (r[1] & 8) s_.volume = 1; }
        else if (game == GALAXIAN) { if (port == 1) mux = data & 3; if (port >= 1 && port <= 3) show(put(grid, port - 1, data), plate); }
        else if (port >= 1 && port <= 6) show(grid, put(plate, port - 1, data));
    }
    void onD() {
        if (game == DKONG) show(d >> 4 & 0x7ff, plate); else if (game == GALAXIAN) show(grid, (plate & 0x4000) | (d >> 2 & 0x3fff));
        else { mux = d >> 13 & 7; show(d >> 5 & 0x7ff, put(plate, 6, game == PACMAN ? d >> 1 & 3 : d & 3)); }
    }
    int readRPort(int port) { port &= 7; int v = 0; if (!port && game != DKONG) for (int k = 0; k < 3; k++) if (mux >> k & 1 && !(game == GALAXIAN && k == 2)) v |= inputs[k]; return (v | r[port]) & 15; }
    void writeD(int bit, int on_) { const int m = 1 << (bit & 15), was = d; d = on_ ? d | m : d & ~m; if (d != was) onD(); }
    int readDPin(int bit) { bit &= 15; return ((game == DKONG ? inputs[1] : 0) | d) >> bit & 1; }
    void setInt(int line, int v) {
        const int was = line ? int1 : int0; if (v && !was) { if (!(line ? if1 : if0)) { eint_line = line; iri = 1; (line ? if1 : if0) = 1; } if (cf && line) clockTimer(); } (line ? int1 : int0) = v; }
    void clockTimer() { tc = (tc + 1) & 15; if (!tc && !tf) { irt = 1; tf = 1; } }
    void cycle() { icount--; cycles++; prescaler = (prescaler + 1) & 63; if (!prescaler && !cf) clockTimer(); }
    void incrementPc() { const int low = pc & 63; int fb = (((low << 1) & 32) == (low & 32)); if (low == 31) fb = 1; else if (low == 63) fb = 0; pc = (pc & ~63) | (((low << 1) | fb) & 63); }
    void step() {
        if ((prev_op & 0x7e0) == 0x340) pc = (pc_upper << 6 | (pc & 63)) & pcmask;
        prev_op = op; prev_pc = pc;
        if (ie && (iri || irt) && !block_int) { pushStack(); ie = 0; pc = 63 | (iri ? 64 : 0); if (iri) iri = 0; else irt = 0; prev_pc = pc; cycle(); }
        block_int = 0; op = prg[pc] & 0x3ff; i = (op & 1) << 3 | (op & 2) << 1 | (op & 4) >> 1 | (op & 8) >> 3; incrementPc(); cycle(); dispatch(op);
    }
#include "hmcs40_ops.h"
    void run(std::vector<float> &out) override {
        memset(on, 0, sizeof on); cycles = last = 0; int made = 0; const int bit = game == DKONG ? 3 : game == MSPACMAN ? 2 : 0, total = 1667;
        while (cycles < total) {
            step(); const float v = (d >> bit & 1 ? 1.f : -1.f) * (game == DKONG ? s_.volume : 1.f); const int want = std::min(546, (int)(cycles * 546.f / total)); while (made < want) { out.push_back(v); made++; if (made % 33 == 0) s_.volume /= 1.02f; }
        }
        lit(); for (int g = 0; g < 16; g++) for (int p = 0; p < 32; p++) { float &q = s_.glow[g][p]; q = q * .5f + on[g][p] / total * .5f; seg[(p >> 4) << 8 | g << 4 | (p & 15)] = q > .01f; }   // MAME's threshold; titles "grid.plate" become (plate / 16).grid.(plate % 16)
    }
};
