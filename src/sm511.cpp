// See sm511.h. Line-for-line port of lcdemu.html's SM511 class.
#include "sm511.h"
#include <cmath>

SM511::SM511(const uint8_t* program, int prgSize, const uint8_t* melody, const char* mcuName, int rMask, int lcdDecay) {
    memset(&st, 0, sizeof(st));
    hasLcdC = !strcmp(mcuName, "sm512");
    if (!strcmp(mcuName, "sm5a")) mcu = Mcu::SM5A;
    else if (!strcmp(mcuName, "sm510")) mcu = Mcu::SM510;
    else mcu = Mcu::SM511; // sm511 + sm512
    rMaskOption = rMask;
    lcdDecayFrames = lcdDecay > 0 ? lcdDecay : 3;

    memset(prgBuf, 0, sizeof(prgBuf));
    memcpy(prgBuf, program, prgSize > 4096 ? 4096 : prgSize);
    prg = prgBuf;
    memset(melodyBuf, 1, sizeof(melodyBuf));   // no tune file: every tune is "stop", for a game that waits for its tune to end (zeros are an endless pause)
    if (melody) memcpy(melodyBuf, melody, 256);

    if (mcu == Mcu::SM5A) {
        prgmask = 0x7ff; datamask = 0x7f; pagemask = 0x3f; stackLevels = 1; o_pins = 9;
    } else {
        prgmask = 0xfff; datamask = 0x7f; pagemask = 0x3f; stackLevels = 2; o_pins = 0;
    }
    clk_div = (mcu == Mcu::SM511) ? 4 : 2;
    bp = 1; pinB = 1; pinBA = 1;
    memset(inp_rows, 0, sizeof(inp_rows));
    inpFixed = -1;
    lastCycles = 1;
    memset(lcdH, 0, sizeof(lcdH));
    memset(lcdDecayCnt, 0, sizeof(lcdDecayCnt));
    memset(lcdCount, 0, sizeof(lcdCount));
    memset(seg, 0, sizeof(seg));
    forceRepaint = false;
    reset();
}

void SM511::reset() {
    skip = 0; halt = 0; bmask = 0;
    op = prev_op = 0;
    doBranch(3, 7, 0);
    prev_pc = pc;
    bp = 1; bc = 0; y = 0;
    r = r_out = 0;
    melody_rd &= ~1;
    clk_div = (mcu == Mcu::SM511) ? 4 : 2;
    if (mcu == Mcu::SM5A) {
        doBranch(0, 0xf, 0);
        prev_pc = pc;
        pushStack();
        div &= 0x3f;
        gamma = 1;
        cb = 0;
        rsub = 0;
        su = 0;
        r = 0xf;
        for (int i = 0; i < o_pins; i++) { o[i] = 0; ox[i] = 0; }
    }
}

void SM511::setInputRow(int row, int mask) {
    if (rzone) { rzButtons = (rzButtons & ~(15 << (row & 3) * 4)) | (mask & 15) << (row & 3) * 4; if (!s) inp_mux = rzButtons; updateKLine(); return; }
    inp_rows[row & 7] = mask & 0xf;
    updateKLine();
}

int SM511::readK() const {
    if (rzone) return (s ? inp_mux : rzButtons) & 1;
    if (mcu == Mcu::SM5A) {
        int k = 0;
        for (int i = 0; i < 3; i++)
            if ((~r & (1 << (i + 1))) != 0) k |= inp_rows[i];
        if (inpFixed >= 0 && inpFixed < 8) k |= inp_rows[inpFixed];
        return k & 0xf;
    }
    int ret = 0;
    for (int i = 0; i < 8; i++) if (inp_mux & (1 << i)) ret |= inp_rows[i];
    if (inpFixed >= 0 && inpFixed < 8) ret |= inp_rows[inpFixed];
    return ret & 0xf;
}

int SM511::ramAddr() const {
    int a = (bmask | (bm << 4) | bl) & datamask;
    if (mcu == Mcu::SM5A) {
        if (a >= 0x50) a = 0x40 | (a & 0x0f);
        if ((a & 0xf) >= 0xd) a = (a & ~0xf) | 0xc;
    }
    return a;
}

void SM511::popStack() {
    pc = stack[0] & prgmask;
    for (int i = 0; i < stackLevels - 1; i++) stack[i] = stack[i + 1];
}
void SM511::pushStack() {
    for (int i = stackLevels - 1; i >= 1; i--) stack[i] = stack[i - 1];
    stack[0] = (uint16_t)pc;
}

void SM511::incPc() {
    const int msb = (pagemask >> 1) ^ pagemask;
    const int feed = (((pc >> 1) ^ pc) & 1) ? 0 : msb;
    pc = feed | ((pc >> 1) & (pagemask >> 1)) | (pc & ~pagemask);
    pc &= prgmask;
}

bool SM511::opArgument() const {
    const int o_ = op;
    if (mcu == Mcu::SM5A)  return o_ == 0x5e || o_ == 0x5f;
    if (mcu == Mcu::SM510) return o_ == 0x5f || (o_ & 0xf0) == 0x70;
    return (o_ >= 0x5f && o_ <= 0x61) || ((o_ & 0xf0) == 0x70) || ((o_ & 0xfc) == 0x68);
}

int SM511::getDigit5a() const {
    static const uint8_t LUT[32] = {
        0xe, 0x0, 0xc, 0x8, 0x2, 0xa, 0xe, 0x2, 0xe, 0xa, 0x0, 0x0, 0x2, 0xa, 0x2, 0x2,
        0xb, 0x9, 0x7, 0xf, 0xd, 0xe, 0xe, 0xb, 0xf, 0xf, 0x4, 0x0, 0xd, 0xe, 0x4, 0x0,
    };
    const int sel = (bp >> 3) & 1;
    return (LUT[(sel << 4) | (acc & 0xf)] | ((~sel & 1) & mx)) & 0xf;
}

// ---- common opcode bodies (macros keep the three decoders close to the JS) ----
#define OP_LAX   if ((op & ~0xf) != (prev_op & ~0xf)) acc = op & 0xf
#define OP_ADX   { acc += (op & 0xf); skip = ((op & 0xf) != 10 && (acc & 0x10) != 0); acc &= 0xf; }
#define OP_LB    { bm = (bm & 4) | (op & 3); bl = ((op >> 2) & 3) | ((op & 0xc) ? 0xc : 0); }
#define OP_LBL   { bl = param & 0xf; bm = (param & datamask) >> 4; }
#define OP_EXBLA { int a_ = acc; acc = bl; bl = a_; }
#define OP_ATPL  { pc = (prev_pc & ~0xf) | acc; }
#define OP_RTN0  popStack()
#define OP_RTN1  { popStack(); skip = 1; }
#define OP_T     { pc = (pc & ~pagemask) | (op & pagemask); }
#define OP_TL    doBranch((param >> 6) & 3, op & 0xf, param & 0x3f)
#define OP_TML   { pushStack(); doBranch((param >> 6) & 3, op & 3, param & 0x3f); }
#define OP_TM    { lastCycles++; pushStack(); int idx_ = prg[op & 0x3f]; doBranch((idx_ >> 6) & 3, 4, idx_ & 0x3f); }
#define OP_BDC   { bc = (c != 0); }
#define OP_LDA   { acc = ramRead(); bm ^= (op & 3); }
#define OP_PTW   { inp_mux = w & 0xff; updateKLine(); }
#define OP_WR    { w = ((w << 1) | 0) & 0xff; wLatch(); }
#define OP_WS    { w = ((w << 1) | 1) & 0xff; wLatch(); }
#define OP_KTA   { acc = readK() & 0xf; }
#define OP_ATBP  { bp = acc; }
#define OP_ATX   { x = acc; }
#define OP_ATL   { l = acc; }
#define OP_ATFC  { y = acc; }
#define OP_ATR   { r = acc; clockR(); if (rzone) rzR(); else if (mcu == Mcu::SM5A) updateKLine(); }
#define OP_ADD   { acc = (acc + ramRead()) & 0xf; }
#define OP_ADD11 { int v_ = acc + ramRead() + c; c = (v_ >> 4) & 1; skip = (c == 1); acc = v_ & 0xf; }
#define OP_COMA  { acc ^= 0xf; }
#define OP_ROT   { int c_ = acc & 1; acc = (acc >> 1) | (c << 3); c = c_; }
#define OP_RC    { c = 0; }
#define OP_SC    { c = 1; }
#define OP_TB    { skip = (pinB != 0); }
#define OP_TC    { skip = !c; }
#define OP_TAM   { skip = (acc == ramRead()); }
#define OP_TMI   { skip = ((ramRead() & bitmask(op)) != 0); }
#define OP_TA0   { skip = (acc == 0); }
#define OP_TABL  { skip = (acc == bl); }
#define OP_TIS   { skip = !gamma; gamma = 0; }
#define OP_TAL   { skip = (pinBA != 0); }
#define OP_TF1   { skip = ((div & 0x4000) != 0); }
#define OP_TF4   { skip = ((div & 0x0800) != 0); }
#define OP_RM    { ramWrite(ramRead() & ~bitmask(op)); }
#define OP_SM    { ramWrite(ramRead() | bitmask(op)); }
#define OP_PRE   { melody_address = param; melody_step_count = 0; }
#define OP_SME   { melody_rd |= 1; }
#define OP_RME   { melody_rd &= ~1; }
#define OP_TMEL  { skip = ((melody_rd & 2) != 0); melody_rd &= ~2; }
#define OP_CEND  { halt = 1; }
#define OP_IDIV  { div = 0; }
#define OP_DTA   { acc = (div >> 11) & 0xf; }
#define OP_CLKLO { clk_div = 4; }
#define OP_CLKHI { clk_div = 2; }

void SM511::executeSm511() {
    const int o_ = op;
    switch (o_ & 0xf0) {
    case 0x20: OP_LAX; break;
    case 0x30: OP_ADX; break;
    case 0x40: OP_LB; break;
    case 0x70: OP_TL; break;
    case 0x80: case 0x90: case 0xa0: case 0xb0: OP_T; break;
    case 0xc0: case 0xd0: case 0xe0: case 0xf0: OP_TM; break;
    default:
        switch (o_ & 0xfc) {
        case 0x04: OP_RM; break;
        case 0x0c: OP_SM; break;
        case 0x10: op_exc(); break;
        case 0x14: op_exc(); op_incb(); break;
        case 0x18: OP_LDA; break;
        case 0x1c: op_exc(); op_decb(); break;
        case 0x54: OP_TMI; break;
        case 0x68: OP_TML; break;
        default:
            switch (o_) {
            case 0x00: OP_ROT; break;
            case 0x01: OP_DTA; break;
            case 0x02: break; // SBM
            case 0x03: OP_ATPL; break;
            case 0x08: OP_ADD; break;
            case 0x09: OP_ADD11; break;
            case 0x0a: OP_COMA; break;
            case 0x0b: OP_EXBLA; break;
            case 0x50: OP_KTA; break;
            case 0x51: OP_TB; break;
            case 0x52: OP_TC; break;
            case 0x53: OP_TAM; break;
            case 0x58: OP_TIS; break;
            case 0x59: OP_ATL; break;
            case 0x5a: OP_TA0; break;
            case 0x5b: OP_TABL; break;
            case 0x5c: OP_ATX; break;
            case 0x5d: OP_CEND; break;
            case 0x5e: OP_TAL; break;
            case 0x5f: OP_LBL; break;
            case 0x61: OP_PRE; break;
            case 0x62: OP_WR; break;
            case 0x63: OP_WS; break;
            case 0x64: op_incb(); break;
            case 0x65: OP_IDIV; break;
            case 0x66: OP_RC; break;
            case 0x67: OP_SC; break;
            case 0x6c: op_decb(); break;
            case 0x6d: OP_PTW; break;
            case 0x6e: OP_RTN0; break;
            case 0x6f: OP_RTN1; break;
            case 0x60:
                switch (param) {
                case 0x30: OP_RME; break;
                case 0x31: OP_SME; break;
                case 0x32: OP_TMEL; break;
                case 0x33: OP_ATFC; break;
                case 0x34: OP_BDC; break;
                case 0x35: OP_ATBP; break;
                case 0x36: OP_CLKHI; break;
                case 0x37: OP_CLKLO; break;
                }
                break;
            }
        }
    }
    bmask = (op == 0x02) ? 0x40 : 0;
}

void SM511::executeSm510() {
    const int o_ = op;
    switch (o_ & 0xf0) {
    case 0x20: OP_LAX; break;
    case 0x30: OP_ADX; break;
    case 0x40: OP_LB; break;
    case 0x80: case 0x90: case 0xa0: case 0xb0: OP_T; break;
    case 0xc0: case 0xd0: case 0xe0: case 0xf0: OP_TM; break;
    default:
        switch (o_ & 0xfc) {
        case 0x04: OP_RM; break;
        case 0x0c: OP_SM; break;
        case 0x10: op_exc(); break;
        case 0x14: op_exc(); op_incb(); break;
        case 0x18: OP_LDA; break;
        case 0x1c: op_exc(); op_decb(); break;
        case 0x54: OP_TMI; break;
        case 0x70: case 0x74: case 0x78: OP_TL; break;
        case 0x7c: OP_TML; break;
        default:
            switch (o_) {
            case 0x00: break; // SKIP
            case 0x01: OP_ATBP; break;
            case 0x02: break; // SBM
            case 0x03: OP_ATPL; break;
            case 0x08: OP_ADD; break;
            case 0x09: OP_ADD11; break;
            case 0x0a: OP_COMA; break;
            case 0x0b: OP_EXBLA; break;
            case 0x51: OP_TB; break;
            case 0x52: OP_TC; break;
            case 0x53: OP_TAM; break;
            case 0x58: OP_TIS; break;
            case 0x59: OP_ATL; break;
            case 0x5a: OP_TA0; break;
            case 0x5b: OP_TABL; break;
            case 0x5d: OP_CEND; break;
            case 0x5e: OP_TAL; break;
            case 0x5f: OP_LBL; break;
            case 0x60: OP_ATFC; break;
            case 0x61: OP_ATR; break;
            case 0x62: OP_WR; break;
            case 0x63: OP_WS; break;
            case 0x64: op_incb(); break;
            case 0x65: OP_IDIV; break;
            case 0x66: OP_RC; break;
            case 0x67: OP_SC; break;
            case 0x68: OP_TF1; break;
            case 0x69: OP_TF4; break;
            case 0x6a: OP_KTA; break;
            case 0x6b: OP_ROT; break;
            case 0x6c: op_decb(); break;
            case 0x6d: OP_BDC; break;
            case 0x6e: OP_RTN0; break;
            case 0x6f: OP_RTN1; break;
            }
        }
    }
    bmask = (op == 0x02) ? 0x40 : 0;
}

void SM511::executeSm5a() {
    const int o_ = op;
    switch (o_ & 0xf0) {
    case 0x20: OP_LAX; break;
    case 0x30: OP_ADX; break;
    case 0x40: { bm = op & 3; bl = ((op >> 2) & 3) | ((op & 0xc) ? 8 : 0); } break; // LB (SM-500)
    case 0x70: setSu(op & 0xf); break;                                               // SSR
    case 0x80: case 0x90: case 0xa0: case 0xb0:                                      // TR
        pc = (pc & ~0x3f) | (op & 0x3f);
        if (!rsub) doBranch(cb, getSu(), pc & 0x3f);
        break;
    case 0xc0: case 0xd0: case 0xe0: case 0xf0:                                      // TRS
        if (!rsub) {
            rsub = 1;
            const int su_ = getSu();
            pushStack();
            doBranch(1, 0, op & 0x3f);
            if ((prev_op & 0xf0) == 0x70) doBranch(cb, su_, pc & 0x3f);
        } else {
            pc = (pc & ~0xff) | ((op << 2) & 0xc0) | (op & 0xf);
        }
        break;
    default:
        switch (o_ & 0xfc) {
        case 0x04: OP_RM; break;
        case 0x0c: OP_SM; break;
        case 0x10: op_exc(); break;
        case 0x14: op_exc(); op_incb5a(); break; // EXCI
        case 0x18: OP_LDA; break;
        case 0x1c: op_exc(); op_decb(); break;   // EXCD
        case 0x54: OP_TMI; break;
        default:
            switch (o_) {
            case 0x00: break; // SKIP
            case 0x01: OP_ATR; break;
            case 0x02: bm |= 4; break;   // SBM
            case 0x03: OP_ATBP; break;
            case 0x08: OP_ADD; break;
            case 0x09: OP_ADD11; break;
            case 0x0a: OP_COMA; break;
            case 0x0b: OP_EXBLA; break;
            case 0x50: OP_TAL; break;
            case 0x51: OP_TB; break;
            case 0x52: OP_TC; break;
            case 0x53: OP_TAM; break;
            case 0x58: OP_TIS; break;
            case 0x59: o[o_pins - 1] = ox[o_pins - 1]; o[o_pins - 2] = ox[o_pins - 2]; break; // PTW
            case 0x5a: OP_TA0; break;
            case 0x5b: OP_TABL; break;
            case 0x5c: for (int i = 0; i < o_pins; i++) o[i] = ox[i]; break;                // TW
            case 0x5d: shiftW5a(); ox[o_pins - 1] = (uint8_t)getDigit5a(); break;            // DTW
            case 0x5e:
                switch (param) {
                case 0x00: OP_CEND; break;
                case 0x04: OP_DTA; break;
                }
                break;
            case 0x5f: OP_LBL; break;
            case 0x60: bp ^= 8; break;   // COMCN
            case 0x61: ox[o_pins - 2] = ox[o_pins - 1]; ox[o_pins - 1] = (uint8_t)getDigit5a(); break; // PDTW
            case 0x62: shiftW5a(); ox[o_pins - 1] = (uint8_t)(acc & 7); break;              // WR
            case 0x63: shiftW5a(); ox[o_pins - 1] = (uint8_t)((acc & 7) | 8); break;        // WS
            case 0x64: op_incb5a(); break;
            case 0x65: div &= 0x3f; break; // IDIV
            case 0x66: OP_RC; break;
            case 0x67: OP_SC; break;
            case 0x68: mx = 0; acc = 0; break; // RMF
            case 0x69: mx = 1; break;          // SMF
            case 0x6a: OP_KTA; break;
            case 0x6b: bm &= ~4; break;        // RBM
            case 0x6c: op_decb(); break;
            case 0x6d: cb ^= 1; break;         // COMCB
            case 0x6e: popStack(); rsub = 0; break;
            case 0x6f: popStack(); rsub = 0; skip = 1; break;
            }
        }
    }
}

void SM511::tickDivider() {
    div = (div + 1) & 0x7fff;
    if (div == 0) gamma |= 1;
    if (mcu == Mcu::SM511) clockMelody();
    else clockR();
}

void SM511::clockR() {
    int out;
    if (rMaskOption < 0) {
        out = r & 1;
    } else {
        out = (div >> rMaskOption) & 1;
        out |= (out << 1) ^ 2;
        out &= r;
    }
    r_out = out;
}

void SM511::clockMelody() {
    static const uint8_t LUT[64] = {
        0,0, 7, 8, 8, 9, 9,10,11,11,12,13,14,14, 0, 0,
        0,0, 8, 8, 9, 9,10,11,11,12,13,13,14,15, 0, 0,
        0,0, 8, 8, 9, 9,10,10,11,12,12,13,14,15, 0, 0,
        0,0, 8, 9, 9,10,10,11,11,12,13,14,14,15, 0, 0,
    };
    const int cmd = melodyBuf[melody_address & 0xff] & 0x3f;
    int out = 0;
    if ((cmd & 0xf) >= 2 && (cmd & 0xf) <= 13) {
        out = melody_duty_index & melody_rd & 1;
        melody_duty_count++;
        const int index = (melody_duty_index << 4) | (cmd & 0xf);
        const int shift = (~cmd >> 4) & 1;
        if (melody_duty_count >= (LUT[index] << shift)) {
            melody_duty_count = 0;
            melody_duty_index = (melody_duty_index + 1) & 3;
        }
    } else if ((cmd & 0xf) == 1) {
        melody_rd |= 2;
    }
    if ((div & 0x7f) == 0) {
        const int mask = (cmd & 0x20) ? 0x1f : 0x0f;
        melody_step_count = (melody_step_count + 1) & mask;
        if (melody_step_count == 0) melody_address = (melody_address + 1) & 0xff;
    }
    r_out = out;
}

bool SM511::step() {
    if (halt) {
        if (ext_wakeup || gamma) {
            halt = 0;
            if (mcu == Mcu::SM5A) { cb = 0; doBranch(0, 0, 0); }
            else doBranch(1, 0, 0);
            lastCycles = 1;
        } else { lastCycles = 1; return false; }
    }
    lastCycles = 1;
    prev_op = op;
    prev_pc = pc;
    op = prg[pc & prgmask];
    incPc();
    if (opArgument()) { param = prg[pc & prgmask]; incPc(); lastCycles = 2; }
    if (skip) { skip = 0; op = 0; }
    else if (mcu == Mcu::SM5A) executeSm5a();
    else if (mcu == Mcu::SM510) executeSm510();
    else executeSm511();
    return true;
}

void SM511::lcdUpdate() {
    const bool force = forceRepaint; forceRepaint = false;
    if (mcu == Mcu::SM5A) {
        const int MAX = 4, ON_THRESH = 3, OFF_THRESH = 1;
        const bool blankedA = !(bp & 1);
        for (int h = 0; h < 2; h++) {
            for (int o_ = 0; o_ < o_pins; o_++) {
                const int sv = h ? ox[o_] : o[o_];
                for (int b = 0; b < 4; b++) {
                    const int on = blankedA ? 0 : ((sv >> b) & 1);
                    const int idx = o_ * 8 + h * 4 + b;
                    if (on) { if (lcdCount[idx] < MAX) lcdCount[idx]++; }
                    else    { if (lcdCount[idx] > 0) lcdCount[idx]--; }
                    int display = lcdH[idx];
                    if (display == 0 && lcdCount[idx] >= ON_THRESH) display = 1;
                    else if (display == 1 && lcdCount[idx] <= OFF_THRESH) display = 0;
                    if (force) { display = on; lcdCount[idx] = on ? MAX : 0; }
                    if (lcdH[idx] != display || force) {
                        lcdH[idx] = (uint8_t)display;
                        setLcd(o_, b, h, display); // SM-5A SVG titles are (o, bit, h)
                    }
                }
            }
        }
        return;
    }
    const bool blanked = bc || !(bp & 1);
    const int DECAY = lcdDecayFrames;
    for (int h = 0; h < 4; h++) {
        for (int bank = 0; bank < 2; bank++) {
            const int base = bank ? 0x70 : 0x60;
            for (int o_ = 0; o_ < 16; o_++) {
                const int bit = (ram[base + o_] >> h) & 1;
                const int raw = blanked ? 0 : bit;
                const int idx = h * 32 + o_ * 2 + bank;
                if (raw) lcdDecayCnt[idx] = (uint8_t)DECAY;
                else if (lcdDecayCnt[idx] > 0) lcdDecayCnt[idx]--;
                const int on = lcdDecayCnt[idx] > 0 ? 1 : 0;
                if (lcdH[idx] != on) { lcdH[idx] = (uint8_t)on; setLcd(bank, o_, h, on); }
            }
        }
    }
    const int blink = (div & 0x4000) ? y : 0;
    for (int h = 0; h < 4; h++) {
        const int bs = blanked ? 0 : ((((l & ~blink) >> h) & 1) | (((x * 2) >> h) & 2));
        for (int o_ = 0; o_ < 2; o_++) {
            const int on = (bs >> o_) & 1;
            const int idx = 128 + h * 2 + o_;
            if (lcdH[idx] != on) { lcdH[idx] = (uint8_t)on; setLcd(2, o_, h, on); }
        }
    }
    if (hasLcdC) {
        for (int h = 0; h < 4; h++) {
            for (int o_ = 0; o_ < 16; o_++) {
                const int raw = blanked ? 0 : ((ram[0x50 + o_] >> h) & 1);
                const int idx = 136 + h * 16 + o_;
                if (raw) lcdDecayCnt[idx] = (uint8_t)DECAY;
                else if (lcdDecayCnt[idx] > 0) lcdDecayCnt[idx]--;
                const int on = lcdDecayCnt[idx] > 0 ? 1 : 0;
                if (lcdH[idx] != on) { lcdH[idx] = (uint8_t)on; setLcd(3, o_, h, on); }
            }
        }
    }
}

void SM511::runFrame(double dtMs, uint8_t* audio, int audioCap, int* audioLen) {
    int divTicks = (int)std::lround(32768.0 * dtMs / 1000.0);
    int n = 0;
    if (divTicks > 0) {
        if (divTicks > 10000) divTicks = 10000;
        while (divTicks > 0) {
            lastCycles = 1;
            step();
            int advance = lastCycles * clk_div;
            if (advance > divTicks) advance = divTicks;
            for (int i = 0; i < advance; i++) {
                tickDivider();
                if (audio && n < audioCap) audio[n++] = (uint8_t)(r_out >> piezo & 1);   // the piezo is on R1 (R2 in Mickey & Donald); the other pin is its opposite
            }
            divTicks -= advance;
        }
        lcdUpdate();
    }
    if (audioLen) *audioLen = n;
}

int SM511::stateSize() const { return (int)sizeof(State) + 4; }
void SM511::saveState(uint8_t* out) const {
    out[0] = 'L'; out[1] = 'C'; out[2] = 'D'; out[3] = 1;
    memcpy(out + 4, &st, sizeof(State));
}
bool SM511::loadState(const uint8_t* in, int len) {
    if (len != stateSize() || in[0] != 'L' || in[1] != 'C' || in[2] != 'D' || in[3] != 1) return false;
    memcpy(&st, in + 4, sizeof(State));
    memset(lcdH, 0xff, sizeof(lcdH));
    memset(lcdCount, 0, sizeof(lcdCount));
    forceRepaint = true;
    updateKLine();   // the buttons as they are now, not as they were
    return true;
}
