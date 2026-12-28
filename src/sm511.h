// SM-510 / SM-511 / SM-512 / SM-5A CPU core.
// Straight C++ port of the SM511 class in LCD.emu's lcdemu.html (itself ported
// from MAME's sm510 / sm511 / sm500 cores, BSD-3-Clause). Keep the two in sync.
#pragma once
#include <cstdint>
#include <cstring>

enum class Mcu { SM510, SM511, SM5A };

class SM511 {
public:
    // mcuName: "sm510" | "sm511" | "sm512" | "sm5a"
    SM511(const uint8_t* prg, int prgSize, const uint8_t* melody, const char* mcuName, int rMaskOption, int lcdDecay);

    void reset();
    void setInputRow(int row, int mask);
    void setInpFixed(int row) { inpFixed = row; }
    void setPinB(int s)  { pinB = s ? 1 : 0; }
    void setPinBA(int s) { pinBA = s ? 1 : 0; }

    // Runs dtMs of emulated time. Each divider tick (32768 Hz) appends the
    // 1-bit speaker level to `audio` (if non-null, up to audioCap entries).
    void runFrame(double dtMs, uint8_t* audio, int audioCap, int* audioLen);

    // Segment state, indexed by segKey(a,b,c) of the SVG title "a.b.c".
    static int segKey(int a, int b, int c) { return ((a & 15) << 8) | ((b & 15) << 4) | (c & 15); }
    uint8_t seg[4096];

    // Save state (raw struct copy of the CPU registers + RAM).
    int  stateSize() const;
    void saveState(uint8_t* out) const;
    bool loadState(const uint8_t* in, int len);

    Mcu  mcu;
    bool hasLcdC;

private:
    void doBranch(int pu, int pm, int pl) { pc = (((pu & 3) << 10) | ((pm << 6) & 0x3c0) | (pl & 0x3f)) & prgmask; }
    int  bitmask(int p) const { return 1 << (p & 3); }
    void incPc();
    bool opArgument() const;
    int  readK() const;
    void updateKLine() { ext_wakeup = readK() != 0; }   // the wake-up pin follows the buttons, as in MAME: up while one that is being read is held
    int  ramAddr() const;
    int  ramRead() const { return ram[ramAddr()] & 0xf; }
    void ramWrite(int v) { ram[ramAddr()] = v & 0xf; }
    void popStack();
    void pushStack();
    bool step();
    void executeSm510();
    void executeSm511();
    void executeSm5a();
    void tickDivider();
    void clockR();
    void clockMelody();
    void lcdUpdate();
    void setLcd(int a, int b, int c, int on) { seg[segKey(a, b, c)] = (uint8_t)on; }

    // SM-5A helpers
    int  getSu() const { return (stack[0] >> 6) & 0xf; }
    void setSu(int x) { stack[0] = (uint16_t)((stack[0] & ~0x3c0) | ((x << 6) & 0x3c0)); su = x; }
    void shiftW5a() { for (int i = 0; i < o_pins - 1; i++) ox[i] = ox[i + 1]; }
    int  getDigit5a() const;

    // ops shared by the families
    void op_exc() { int a = acc; acc = ramRead(); ramWrite(a); bm ^= (op & 3); }
    void op_incb() { bl = (bl + 1) & 0xf; skip = (bl == 0); }
    void op_decb() { bl = (bl - 1) & 0xf; skip = (bl == 0xf); }
    void op_incb5a() { bl = (bl + 1) & 0xf; skip = (bl == 8); }
    void wLatch() { if (mcu != Mcu::SM510) return; if (rzone) rzS(); else { inp_mux = w & 0xff; updateKLine(); } }   // only the SM510 shows W on its S pins at once; the others wait for PTW
    // Tiger R-Zone (after MAME's rzone.cpp): 14 buttons come one at a time on K1 from a 74165 in the console. R2 low = load them, S2 rising = next one, S1 = the lamp.
    // Kept in s (load line), su (clock line) and inp_mux (the 74165), which an SM510 does not use, so saved games keep their size.
    void rzR() { const int n = r >> 1 & 1; if (!n || !s) inp_mux = rzButtons; s = n; }
    void rzS() { const int n = w >> 1 & 1; if (s && !su && n) inp_mux >>= 1; su = n; }

    const uint8_t* prg;
    uint8_t melodyBuf[256];
    uint8_t prgBuf[4096];

    int prgmask, datamask, pagemask, stackLevels;
    int rMaskOption, lcdDecayFrames;

    // ---- CPU state (everything from here to stateEnd is saved) ----
    struct State {
        uint8_t ram[128];
        uint16_t stack[2];
        int pc, prev_pc, op, prev_op, param;
        int acc, bl, bm, bmask, c;
        int skip;
        int w, r, r_out, div, gamma;
        int halt, ext_wakeup, clk_div;
        int l, x, y, bp, bc;
        int pinB, pinBA;
        int melody_rd, melody_step_count, melody_duty_count, melody_duty_index, melody_address;
        int inp_mux;
        int mx, cb, s, su, rsub;
        uint8_t o[9], ox[9];
    } st;
public:
    int inp_rows[8];
    int inpFixed;
    int piezo = 0;   // 0 = on R1, 1 = on R2
    bool rzone = false; int rzButtons = 0;   // bit 0 Power On, 1 Up, 2 Right, 3 Left, 4 Down, 5-8 A-D, 9 Sound, 10 Select, 11 Power Off, 12 Pause, 13 Start
private:
    int o_pins;
    int lastCycles;
    uint8_t lcdH[200];
    uint8_t lcdDecayCnt[200];
    uint8_t lcdCount[200];
    bool forceRepaint;

    // register aliases into st (keeps the port readable next to the JS)
    uint8_t (&ram)[128] = st.ram;
    uint16_t (&stack)[2] = st.stack;
    int &pc = st.pc, &prev_pc = st.prev_pc, &op = st.op, &prev_op = st.prev_op, &param = st.param;
    int &acc = st.acc, &bl = st.bl, &bm = st.bm, &bmask = st.bmask, &c = st.c;
    int &skip = st.skip;
    int &w = st.w, &r = st.r, &r_out = st.r_out, &div = st.div, &gamma = st.gamma;
    int &halt = st.halt, &ext_wakeup = st.ext_wakeup, &clk_div = st.clk_div;
    int &l = st.l, &x = st.x, &y = st.y, &bp = st.bp, &bc = st.bc;
    int &pinB = st.pinB, &pinBA = st.pinBA;
    int &melody_rd = st.melody_rd, &melody_step_count = st.melody_step_count, &melody_duty_count = st.melody_duty_count;
    int &melody_duty_index = st.melody_duty_index, &melody_address = st.melody_address;
    int &inp_mux = st.inp_mux;
    int &mx = st.mx, &cb = st.cb, &s = st.s, &su = st.su, &rsub = st.rsub;
    uint8_t (&o)[9] = st.o;
    uint8_t (&ox)[9] = st.ox;
};
