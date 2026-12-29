// Shuriken Dojo (cshuriken): an original LCD game, made for Console in December 2026. LCD.emu plays it "natively": there is no chip program,
// this file is the whole game. It lights segments by key like the chips do (SM511::segKey of a title "a.b.c"), so the core draws it as any
// other LCD game: the segment shapes come from segments.svg and the printed scene from bg.png, both in the game's zip (swap them to reskin).
//
// Segment titles in segments.svg:
//   0.s.0 player standing at spot s (0-3)   0.s.1 jumping   0.s.2 sword slash (standing)   0.s.3 sword slash (in the air)   0.s.4 hit flash
//   1.l.0 / 1.l.1 / 1.l.2 rival ninja in lane l (0-3): on the wall roof, on the wall, pouncing   1.l.3 rival beaten (puff)
//   2.g.0 rolling log at gap g (0-4)   2.g.1 high shuriken at gap g   (gaps: 0 left of spot 0 ... 4 right of spot 3)
//   3.d.0-6 score digit d (0 = hundreds), segments a-g   4.i.0 life icon i (0-2)
//   5.0.0 GAME A   5.0.1 GAME B   5.0.2 GAME OVER   5.0.3 HI   5.0.4 sound on   5.0.5 PAUSE
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>

struct ShurikenGame {
    enum { SPOTS = 4, GAPS = 5, LANES = 4, SPF = 546, RATE = 32768, MAGIC = 0x314a4453 };   // SPF: speaker levels a frame (32768 Hz / 60)
    enum In { LEFT = 1, RIGHT = 2, JUMP = 4, ATTACK = 8, START = 16, GAMEB = 32, SOUND = 64 };
    enum Mode { TITLE, PLAY, MISS, OVER, PAUSE };
    struct Note { int16_t hz, frames; };
    struct State {   // plain data: it is also the save (Console keeps it as the game's memory)
        uint32_t magic; int mode, gameB, score, hi, lives, sound, newHi;
        int spot, jumpT, atkT, airAtk;                 // jumpT: ticks left in the air; atkT: frames the slash shows
        int tickLen, tickCnt, ticks;
        int rival[LANES], rivalWait[LANES], puff[LANES];   // rival: 0 none, 1 roof, 2 wall, 3 pouncing (strikes when its wait runs out)
        int hz, hzGap, hzDir, hzKind, hzCool;           // one hazard at a time: kind 0 log (jump it), 1 high shuriken (stay down)
        int missT, missLane, bonusAt, overT;
        uint32_t rng; int prevIn, frame;
        Note q[12]; int qn, qi, qt; double ph;          // the beeper
    } s;
    uint8_t seg[4096];
    static int key(int a, int b, int c) { return (a & 15) << 8 | (b & 15) << 4 | (c & 15); }

    void reset() { memset(&s, 0, sizeof s); s.magic = MAGIC; s.mode = TITLE; s.sound = 1; s.spot = 1; s.rng = 0x9e3779b9u; memset(seg, 0, sizeof seg); draw(); }
    int rnd(int n) { s.rng ^= s.rng << 13; s.rng ^= s.rng >> 17; s.rng ^= s.rng << 5; return (int)(s.rng % (uint32_t)n); }
    void play(std::initializer_list<Note> n) { if (!s.sound) return; s.qn = 0; for (auto &x : n) if (s.qn < 12) s.q[s.qn++] = x; s.qi = s.qt = 0; }
    bool quiet() const { return s.qi >= s.qn; }

    int baseTick() const {   // frames a step: the game speeds up as the score goes up
        const int t = (s.gameB ? 24 : 34) - s.score / 15, floor = s.gameB ? 9 : 13; return t < floor ? floor : t; }
    int maxRivals() const { int m = 1 + (s.score >= 40) + (s.score >= 150) + s.gameB; return m > 3 ? 3 : m; }

    void startGame(int b) {
        const int hi = s.hi, snd = s.sound; const uint32_t seed = s.rng ^ (uint32_t)s.frame * 2654435761u; const int frame = s.frame, prevIn = s.prevIn;
        reset(); s.hi = hi; s.sound = snd; s.rng = seed ? seed : 1; s.frame = frame; s.prevIn = prevIn;
        s.mode = PLAY; s.gameB = b; s.lives = 3; s.spot = 1; s.bonusAt = 100; s.hzCool = 2; s.tickLen = baseTick();
        play({{1568, 5}, {0, 2}, {2093, 8}});
    }
    void addScore(int n) {
        s.score += n;
        while (s.score >= s.bonusAt) { s.bonusAt += 100; if (s.lives < 3) s.lives++; else s.score += 10; play({{1319, 5}, {1568, 5}, {2093, 5}, {2637, 10}}); }   // every 100: a lost life back, else 10 more
    }
    void miss(int lane) { s.mode = MISS; s.missT = 100; s.missLane = lane; s.lives--; s.atkT = 0; play({{880, 8}, {698, 8}, {587, 8}, {440, 16}}); }
    void clearField() { for (int l = 0; l < LANES; l++) s.rival[l] = s.rivalWait[l] = s.puff[l] = 0; s.hz = 0; s.hzCool = 2; s.jumpT = 0; s.atkT = 0; s.tickCnt = 0; }

    void tick() {
        s.ticks++;
        if (s.hz) {   // the hazard rolls / flies one gap on, passing one spot
            const int ng = s.hzGap + s.hzDir, crossed = s.hzDir > 0 ? s.hzGap : s.hzGap - 1;
            if (crossed >= 0 && crossed < SPOTS && crossed == s.spot) {
                if ((s.hzKind == 0 && !s.jumpT) || (s.hzKind == 1 && s.jumpT)) { if (ng >= 0 && ng < GAPS) s.hzGap = ng; miss(-1); return; }
                addScore(1); play({{2637, 2}, {3136, 3}});
            }
            if (ng < 0 || ng >= GAPS) { s.hz = 0; s.hzCool = 1 + rnd(2); } else s.hzGap = ng;
        }
        for (int l = 0; l < LANES; l++) if (s.rival[l] > 0 && --s.rivalWait[l] <= 0) {   // rivals come down a step every two ticks; a pouncing one strikes
            if (s.rival[l] == 3) { miss(l); return; }
            s.rival[l]++; s.rivalWait[l] = 2;
        }
        if (s.jumpT > 0) s.jumpT--;
        int active = 0, onRoof = 0; for (int l = 0; l < LANES; l++) { active += s.rival[l] > 0; onRoof += s.rival[l] == 1; }
        if (active < maxRivals() && !onRoof && rnd(100) < 45) {   // (never two on the roof: two rivals never strike within two ticks of each other)
            int free[LANES], n = 0; for (int l = 0; l < LANES; l++) if (!s.rival[l] && !s.puff[l]) free[n++] = l;
            if (n) { const int l = free[rnd(n)]; s.rival[l] = 1; s.rivalWait[l] = 2; }
        }
        if (!s.hz) { if (s.hzCool > 0) s.hzCool--; else if (rnd(100) < 45) { s.hz = 1; s.hzKind = rnd(100) < (s.score < 30 ? 25 : 45); s.hzDir = rnd(2) ? 1 : -1; s.hzGap = s.hzDir > 0 ? 0 : GAPS - 1; } }
        s.tickLen = baseTick();
        if (quiet()) play({{(int16_t)(s.hz ? 1760 : 1397), 1}});   // the step's tick
    }

    void step(int in) {   // one frame (1/60 s)
        s.frame++; const int e = in & ~s.prevIn; s.prevIn = in;
        for (int l = 0; l < LANES; l++) if (s.puff[l] > 0) s.puff[l]--;
        if (e & SOUND) s.sound = !s.sound, s.qn = 0;
        switch (s.mode) {
        case TITLE: case OVER:
            if (s.mode == OVER && s.overT > 0) s.overT--;
            if (s.overT == 0 && (e & START)) startGame(0); else if (s.overT == 0 && (e & GAMEB)) startGame(1);
            break;
        case PAUSE: if (e & START) s.mode = PLAY; else if (e & GAMEB) s.sound = !s.sound, s.qn = 0; break;
        case MISS:
            if (--s.missT <= 0) {
                clearField();
                if (s.lives <= 0) { s.mode = OVER; s.overT = 40; s.newHi = s.score > s.hi; if (s.newHi) s.hi = s.score; play({{784, 10}, {659, 10}, {523, 10}, {392, 24}}); }
                else s.mode = PLAY;
            }
            break;
        case PLAY:
            if (e & START) { s.mode = PAUSE; break; }
            if (e & GAMEB) s.sound = !s.sound, s.qn = 0;
            if (!s.jumpT) {
                if ((e & LEFT) && s.spot > 0) { s.spot--; play({{2093, 2}}); }
                else if ((e & RIGHT) && s.spot < SPOTS - 1) { s.spot++; play({{2093, 2}}); }
            }
            if ((e & JUMP) && !s.jumpT) { s.jumpT = 2; s.atkT = 0; play({{1047, 3}, {1397, 4}}); }
            if (s.atkT > 0) s.atkT--;
            if ((e & ATTACK) && !s.atkT) {
                s.atkT = 10; s.airAtk = s.jumpT > 0;
                if (s.rival[s.spot] == 3) { s.rival[s.spot] = 0; s.puff[s.spot] = 24; addScore(3); if (quiet() || s.q[0].hz != 1319) play({{3136, 3}, {2349, 3}, {1568, 5}}); }
                else play({{1175, 2}});
            }
            if (++s.tickCnt >= s.tickLen) { s.tickCnt = 0; tick(); }
            break;
        }
        draw();
    }

    void digits(int v, bool lead) {
        static const uint8_t D[10] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};
        v %= 1000; const int d[3] = {v / 100, v / 10 % 10, v % 10};
        for (int i = 0; i < 3; i++) { if (!lead && ((i == 0 && v < 100) || (i == 1 && v < 10))) continue; for (int b = 0; b < 7; b++) if (D[d[i]] >> b & 1) seg[key(3, i, b)] = 1; }
    }
    void draw() {
        memset(seg, 0, sizeof seg); const int f = s.frame;
        if (s.sound) seg[key(5, 0, 4)] = 1;
        if (s.mode == TITLE) {
            digits(s.hi, false); seg[key(5, 0, 3)] = 1; seg[key(5, 0, f / 40 % 2)] = 1; seg[key(0, 1, 0)] = 1;
            for (int i = 0; i < 3; i++) seg[key(4, i, 0)] = 1;
            const int t = f % 240; if (t >= 120 && t < 220) seg[key(1, 2, t < 160 ? 0 : t < 200 ? 1 : 2)] = 1;   // a rival comes down now and then
            return;
        }
        seg[key(5, 0, s.gameB)] = 1;
        for (int i = 0; i < s.lives && i < 3; i++) seg[key(4, i, 0)] = 1;
        if (s.mode == OVER) {
            digits(s.score, false); seg[key(5, 0, 2)] = 1; if (s.newHi && f / 20 % 2) seg[key(5, 0, 3)] = 1;
            seg[key(0, s.spot, 0)] = 1; return;
        }
        const bool blinkOff = s.mode == MISS && s.missT / 8 % 2;
        if (s.mode == PAUSE && f / 30 % 2) seg[key(5, 0, 5)] = 1;   // PAUSE and the score take turns
        if (!(s.mode == PAUSE && f / 30 % 2)) digits(s.score, false);
        if (!blinkOff) { seg[key(0, s.spot, s.jumpT ? 1 : 0)] = 1; if (s.atkT) seg[key(0, s.spot, s.airAtk && s.jumpT ? 3 : 2)] = 1; }
        if (s.mode == MISS) seg[key(0, s.spot, 4)] = 1;
        for (int l = 0; l < LANES; l++) {
            if (s.rival[l] > 0 && !(s.mode == MISS && l == s.missLane && blinkOff)) seg[key(1, l, s.rival[l] - 1)] = 1;
            if (s.puff[l] > 0) seg[key(1, l, 3)] = 1;
        }
        if (s.hz && !(s.mode == MISS && s.missLane < 0 && blinkOff)) seg[key(2, s.hzGap, s.hzKind)] = 1;
    }

    void audio(std::vector<float> &out) {   // one frame of the speaker: a square wave
        const int hz = s.qi < s.qn ? s.q[s.qi].hz : 0;
        for (int i = 0; i < SPF; i++) { if (hz > 0) { s.ph += (double)hz / RATE; if (s.ph >= 1) s.ph -= 1; out.push_back(s.ph < 0.5 ? 1.f : -1.f); } else out.push_back(-1.f); }
        if (s.qi < s.qn && ++s.qt >= s.q[s.qi].frames) { s.qi++; s.qt = 0; }
    }
};
