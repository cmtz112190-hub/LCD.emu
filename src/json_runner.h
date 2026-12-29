// LCD.sim's game runner: plays a homemade LCD game from its game.json (format 1), with no C++ of its own. The game lights segments by
// key a.b.c as the chips do, so the core draws it as any other LCD game (segments.svg + bg.png from the zip, unlit parts as ghosts).
// game.json: groups (segment sets), vars, buttons, sounds, procs, states (enter / frame / tick / display), every_frame, on_load.
// Actions: set add if each while pick goto call sound silence newgame stop. Expressions: integer, C-like, with
// min max abs rnd(n) pressed(B) held(B) playing(S) count(i,n,expr), busy, 'name' (a state, or a pose of the group being drawn).
// Self-contained (std only), so the tests can use it without the core.
#pragma once
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace lcdj {

// ---------- a small JSON reader (objects keep their order) ----------
struct J {
    enum T { Null, Bool, Num, Str, Arr, Obj } t = Null; double n = 0; bool b = false; std::string s; std::vector<J> a; std::vector<std::pair<std::string, J>> o;
    const J *get(const char *k) const { if (t != Obj) return nullptr; for (auto &p : o) if (p.first == k) return &p.second; return nullptr; }
    bool isStr() const { return t == Str; } bool isNum() const { return t == Num; } bool isArr() const { return t == Arr; } bool isObj() const { return t == Obj; }
};
struct JReader {
    const char *p, *e; std::string err;
    void ws() { while (p < e && isspace((unsigned char)*p)) p++; }
    bool fail(const char *m) { if (err.empty()) err = m; return false; }
    bool str(std::string &out) {
        if (p >= e || *p != '"') return fail("string expected"); p++;
        while (p < e && *p != '"') {
            if (*p == '\\') { p++; if (p >= e) return fail("bad escape"); char c = *p++;
                if (c == 'n') out += '\n'; else if (c == 't') out += '\t'; else if (c == 'r') out += '\r'; else if (c == 'b') out += '\b'; else if (c == 'f') out += '\f';
                else if (c == 'u') { if (e - p < 4) return fail("bad \\u"); unsigned v = (unsigned)strtoul(std::string(p, 4).c_str(), nullptr, 16); p += 4;
                    if (v < 0x80) out += (char)v; else if (v < 0x800) { out += (char)(0xc0 | v >> 6); out += (char)(0x80 | (v & 63)); } else { out += (char)(0xe0 | v >> 12); out += (char)(0x80 | (v >> 6 & 63)); out += (char)(0x80 | (v & 63)); } }
                else out += c; }
            else out += *p++;
        }
        if (p >= e) return fail("unterminated string"); p++; return true;
    }
    bool val(J &v, int depth = 0) {
        if (depth > 64) return fail("too deep"); ws(); if (p >= e) return fail("value expected");
        if (*p == '{') { v.t = J::Obj; p++; ws(); if (p < e && *p == '}') { p++; return true; }
            while (true) { ws(); std::string k; if (!str(k)) return false; ws(); if (p >= e || *p != ':') return fail("':' expected"); p++; J x; if (!val(x, depth + 1)) return false; v.o.emplace_back(k, std::move(x)); ws();
                if (p < e && *p == ',') { p++; continue; } if (p < e && *p == '}') { p++; return true; } return fail("',' or '}' expected"); } }
        if (*p == '[') { v.t = J::Arr; p++; ws(); if (p < e && *p == ']') { p++; return true; }
            while (true) { J x; if (!val(x, depth + 1)) return false; v.a.push_back(std::move(x)); ws();
                if (p < e && *p == ',') { p++; continue; } if (p < e && *p == ']') { p++; return true; } return fail("',' or ']' expected"); } }
        if (*p == '"') { v.t = J::Str; return str(v.s); }
        if (!strncmp(p, "true", 4)) { v.t = J::Bool; v.b = true; p += 4; return true; }
        if (!strncmp(p, "false", 5)) { v.t = J::Bool; v.b = false; p += 5; return true; }
        if (!strncmp(p, "null", 4)) { v.t = J::Null; p += 4; return true; }
        char *q; std::string tmp(p, std::min<size_t>(64, (size_t)(e - p))); double d = strtod(tmp.c_str(), &q); if (q == tmp.c_str()) return fail("bad value");
        v.t = J::Num; v.n = d; p += q - tmp.c_str(); return true;
    }
};
inline bool parseJson(const std::string &text, J &out, std::string &err) { JReader r{text.data(), text.data() + text.size(), ""}; if (!r.val(out)) { err = r.err + " (at byte " + std::to_string(r.p - text.data()) + ")"; return false; } r.ws(); if (r.p != r.e) { err = "text after the end"; return false; } return true; }

// ---------- the game ----------
struct Game {
    enum { MAGIC = 0x4e534a4c, SPF = 546, RATE = 32768, MAXQ = 12, OPS = 400000 };
    // expressions: a node pool
    enum NK { N_NUM, N_VAR, N_IDX, N_LOC, N_NEG, N_NOT, N_BIN, N_COND, N_MIN, N_MAX, N_ABS, N_RND, N_PRESSED, N_HELD, N_PLAYING, N_BUSY, N_COUNT };
    struct Node { int k, op = 0, a = -1, b = -1, c = -1, v = 0; };
    struct Var { int off, size; };
    struct Act { enum { SET, ADD, IF, EACH, WHILE, PICK, GOTO, CALL, SOUND, SILENCE, NEWGAME, STOP } op; int lv = -1, ex = -1, loc = -1, n = -1, id = -1, b1 = -1, b2 = -1; std::vector<std::pair<int, int>> args; };
    struct Disp { int k = 0 /*0 seg 1 digits 2 show*/, group = -1, slot = -1, pose = -1, cond = -1, eachLoc = -1, eachN = -1, value = -1, list = -1; bool lead = false; };
    struct Group { std::string name; int key = 0, slots = 1, poses = 1, digits = 0; std::vector<std::string> poseNames; };
    struct Tick { int counterLv = -1, len = -1, block = -1; };
    struct State { std::string name; int enter = -1, frame = -1, display = -1; Tick tick; bool hasTick = false, dark = false; };
    struct Proc { std::string name; int block = -1; std::vector<int> params; };
    struct Button { std::string name, role; std::vector<std::string> core; };
    struct Note { int16_t hz, frames; };

    std::string err, id, title;
    std::vector<Node> nodes; std::vector<Act> acts; std::vector<std::vector<int>> blocks; std::vector<std::vector<Disp>> displays;
    std::map<std::string, Var> vars; std::vector<int32_t> init; std::vector<int> keep;
    std::vector<std::string> locals; std::vector<Group> groups; std::vector<State> states; std::vector<Proc> procs; std::vector<Button> buttons;
    std::vector<std::string> soundNames; std::vector<std::vector<Note>> sounds; std::map<std::string, int> namedDisplay;
    int everyFrame = -1, onLoad = -1, always = -1, startState = 0; uint32_t seed0 = 0x9e3779b9u, hash = 0;
    int vScore, vHi, vLives, vSound, vFrame, vTicks, vState;
    std::string bgColor = "#b9bfb3", segments = "segments.svg", background = "bg.png"; float ghost = 0.06f;

    // the running state (all of it is saved)
    struct Rt { uint32_t magic, hash, rng; int32_t prevIn, edge, held, qn, qi, qt, last; Note q[MAXQ]; double ph; } rt;
    std::vector<int32_t> mem, loc; uint8_t seg[4096]; long ops = 0;

    // ----- compiling -----
    bool bad(const std::string &m) { if (err.empty()) err = m; return false; }
    int node(int k, int a = -1, int b = -1, int c = -1, int v = 0, int op = 0) { Node n; n.k = k; n.a = a; n.b = b; n.c = c; n.v = v; n.op = op; nodes.push_back(n); return (int)nodes.size() - 1; }
    int findLocal(const std::string &n) const { for (size_t i = 0; i < locals.size(); i++) if (locals[i] == n) return (int)i; return -1; }
    int addLocal(const std::string &n) { int i = findLocal(n); if (i >= 0) return i; locals.push_back(n); return (int)locals.size() - 1; }
    int findState(const std::string &n) const { for (size_t i = 0; i < states.size(); i++) if (states[i].name == n) return (int)i; return -1; }
    int findSound(const std::string &n) const { for (size_t i = 0; i < soundNames.size(); i++) if (soundNames[i] == n) return (int)i; return -1; }
    int findButton(const std::string &n) const { for (size_t i = 0; i < buttons.size(); i++) if (buttons[i].name == n) return (int)i; return -1; }
    int findGroup(const std::string &n) const { for (size_t i = 0; i < groups.size(); i++) if (groups[i].name == n) return (int)i; return -1; }
    int findProc(const std::string &n) const { for (size_t i = 0; i < procs.size(); i++) if (procs[i].name == n) return (int)i; return -1; }

    struct Lex { const char *p; std::string tok; int kind; };   // kind: 0 end, 1 number, 2 name, 3 string, 4 operator
    static void next(Lex &L) {
        while (*L.p && isspace((unsigned char)*L.p)) L.p++; L.tok.clear();
        if (!*L.p) { L.kind = 0; return; }
        if (isdigit((unsigned char)*L.p)) { while (isalnum((unsigned char)*L.p)) L.tok += *L.p++; L.kind = 1; return; }
        if (isalpha((unsigned char)*L.p) || *L.p == '_' || *L.p == '$') { while (isalnum((unsigned char)*L.p) || *L.p == '_' || *L.p == '$') L.tok += *L.p++; L.kind = 2; return; }
        if (*L.p == '\'') { L.p++; while (*L.p && *L.p != '\'') L.tok += *L.p++; if (*L.p) L.p++; L.kind = 3; return; }
        static const char *two[] = {"&&", "||", "==", "!=", "<=", ">="}; for (auto t : two) if (!strncmp(L.p, t, 2)) { L.tok = t; L.p += 2; L.kind = 4; return; }
        L.tok = *L.p++; L.kind = 4;
    }
    int ctxGroup = -1;   // while compiling a display entry's pose: 'name' is one of that group's poses
    static int prec(const std::string &t) {
        if (t == "||") return 2; if (t == "&&") return 3; if (t == "==" || t == "!=") return 4; if (t == "<" || t == "<=" || t == ">" || t == ">=") return 5;
        if (t == "+" || t == "-") return 6; if (t == "*" || t == "/" || t == "%") return 7; return -1; }
    int primary(Lex &L) {
        if (L.kind == 1) { int v = (int)strtol(L.tok.c_str(), nullptr, 0); next(L); return node(N_NUM, -1, -1, -1, v); }
        if (L.kind == 3) { std::string s = L.tok; next(L);
            if (ctxGroup >= 0) { auto &g = groups[ctxGroup]; for (size_t i = 0; i < g.poseNames.size(); i++) if (g.poseNames[i] == s) return node(N_NUM, -1, -1, -1, (int)i); }
            int st = findState(s); if (st >= 0) return node(N_NUM, -1, -1, -1, st); bad("unknown name '" + s + "'"); return node(N_NUM); }
        if (L.kind == 4 && L.tok == "(") { next(L); int e = expr(L, 0); if (L.tok != ")") bad("')' expected"); next(L); return e; }
        if (L.kind == 4 && (L.tok == "!" || L.tok == "-")) { const bool neg = L.tok == "-"; next(L); int a = unary(L); return node(neg ? N_NEG : N_NOT, a); }
        if (L.kind == 2) {
            std::string n = L.tok; next(L);
            if (n == "true") return node(N_NUM, -1, -1, -1, 1); if (n == "false") return node(N_NUM, -1, -1, -1, 0);
            if (n == "busy") return node(N_BUSY);
            if (L.kind == 4 && L.tok == "(") {   // a function
                next(L); auto name = [&]() { std::string s = L.tok; next(L); return s; };
                int r = -1;
                if (n == "pressed" || n == "held") { std::string b = name(); int i = findButton(b); if (i < 0) bad("no button '" + b + "'"); r = node(n == "pressed" ? N_PRESSED : N_HELD, -1, -1, -1, i); }
                else if (n == "playing") { std::string s = name(); int i = findSound(s); if (i < 0) bad("no sound '" + s + "'"); r = node(N_PLAYING, -1, -1, -1, i); }
                else if (n == "count") { std::string l = name(); int li = findLocal(l); if (li < 0) li = addLocal(l); if (L.tok != ",") bad("',' expected"); next(L); int cnt = expr(L, 0); if (L.tok != ",") bad("',' expected"); next(L); int e = expr(L, 0); r = node(N_COUNT, cnt, e, -1, li); }
                else if (n == "rnd" || n == "abs") { int a = expr(L, 0); r = node(n == "rnd" ? N_RND : N_ABS, a); }
                else if (n == "min" || n == "max") { int a = expr(L, 0); if (L.tok != ",") bad("',' expected"); next(L); int b = expr(L, 0); r = node(n == "min" ? N_MIN : N_MAX, a, b); }
                else { bad("unknown function '" + n + "'"); return node(N_NUM); }
                if (L.tok != ")") bad("')' expected after " + n); next(L); return r;
            }
            int li = findLocal(n); if (li >= 0) return node(N_LOC, -1, -1, -1, li);
            auto it = vars.find(n); if (it == vars.end()) { bad("unknown name '" + n + "'"); return node(N_NUM); }
            if (L.kind == 4 && L.tok == "[") { next(L); int i = expr(L, 0); if (L.tok != "]") bad("']' expected"); next(L); return node(N_IDX, i, -1, -1, it->second.off, it->second.size); }
            return node(N_VAR, -1, -1, -1, it->second.off);
        }
        bad("bad expression near '" + L.tok + "'"); next(L); return node(N_NUM);
    }
    int unary(Lex &L) { return primary(L); }
    int expr(Lex &L, int minPrec) {
        int a = unary(L);
        while (true) {
            if (L.kind == 4 && L.tok == "?" && minPrec <= 1) { next(L); int b = expr(L, 0); if (L.tok != ":") bad("':' expected"); next(L); int c = expr(L, 1); a = node(N_COND, a, b, c); continue; }
            int p = L.kind == 4 ? prec(L.tok) : -1; if (p < 0 || p < minPrec) break;
            std::string op = L.tok; next(L); int b = expr(L, p + 1);
            static const char *ops[] = {"||", "&&", "==", "!=", "<", "<=", ">", ">=", "+", "-", "*", "/", "%"};
            int o = 0; for (int i = 0; i < 13; i++) if (op == ops[i]) o = i; a = node(N_BIN, a, b, -1, 0, o);
        }
        return a;
    }
    int compileExpr(const J *j, int dflt = -1) {
        if (!j) return dflt;
        if (j->t == J::Num) return node(N_NUM, -1, -1, -1, (int)j->n);
        if (j->t == J::Bool) return node(N_NUM, -1, -1, -1, j->b);
        if (j->t != J::Str) { bad("an expression must be a string or a number"); return node(N_NUM); }
        Lex L{j->s.c_str(), "", 0}; next(L); int e = expr(L, 0); if (L.kind != 0) bad("unexpected '" + L.tok + "' in \"" + j->s + "\""); if (!err.empty() && err.find(" in \"") == std::string::npos) err += " in \"" + j->s + "\""; return e;
    }
    int compileLv(const std::string &s) { J j; j.t = J::Str; j.s = s; int n = compileExpr(&j); if (nodes[n].k != N_VAR && nodes[n].k != N_IDX && nodes[n].k != N_LOC) bad("can't set '" + s + "'"); return n; }

    int compileBlock(const J *j) {
        int bi = (int)blocks.size(); blocks.emplace_back(); if (!j) return bi;
        std::vector<int> list; const std::vector<J> *arr = j->t == J::Arr ? &j->a : nullptr;
        std::vector<const J *> items; if (arr) for (auto &x : *arr) items.push_back(&x); else if (j->t == J::Obj) items.push_back(j); else if (j->t == J::Str) items.push_back(j);
        for (auto *x : items) { int a = compileAct(*x); if (a >= 0) list.push_back(a); }
        blocks[bi] = list; return bi;
    }
    int compileAct(const J &j) {
        Act a{};
        if (j.t == J::Str) {   // "procName" = call it
            int p = findProc(j.s); if (p < 0) { bad("no proc '" + j.s + "'"); return -1; } a.op = Act::CALL; a.id = p; acts.push_back(a); return (int)acts.size() - 1; }
        if (j.t != J::Obj) { bad("an action must be an object"); return -1; }
        if (auto *x = j.get("set")) { a.op = Act::SET; a.lv = compileLv(x->s); a.ex = compileExpr(j.get("to")); if (a.ex < 0) bad("set needs 'to'"); }
        else if (auto *x = j.get("add")) { a.op = Act::ADD; a.lv = compileLv(x->s); a.ex = compileExpr(j.get("by"), node(N_NUM, -1, -1, -1, 1)); }
        else if (auto *x = j.get("if")) { a.op = Act::IF; a.ex = compileExpr(x); a.b1 = compileBlock(j.get("then")); a.b2 = compileBlock(j.get("else")); }
        else if (auto *x = j.get("each")) { a.op = Act::EACH; a.loc = addLocal(x->s); a.n = compileExpr(j.get("in")); a.b1 = compileBlock(j.get("do")); if (a.n < 0) bad("each needs 'in'"); }
        else if (auto *x = j.get("while")) { a.op = Act::WHILE; a.ex = compileExpr(x); a.b1 = compileBlock(j.get("do")); }
        else if (auto *x = j.get("pick")) { a.op = Act::PICK; a.loc = addLocal(x->s); a.n = compileExpr(j.get("in")); a.ex = compileExpr(j.get("where"), node(N_NUM, -1, -1, -1, 1)); a.b1 = compileBlock(j.get("do")); if (a.n < 0) bad("pick needs 'in'"); }
        else if (auto *x = j.get("goto")) { a.op = Act::GOTO; a.id = findState(x->s); if (a.id < 0) bad("no state '" + x->s + "'"); }
        else if (auto *x = j.get("call")) { a.op = Act::CALL; a.id = findProc(x->s); if (a.id < 0) { bad("no proc '" + x->s + "'"); return -1; }
            for (auto &kv : j.o) if (kv.first != "call") { int li = findLocal(kv.first); bool isParam = false; for (int p : procs[a.id].params) isParam |= p == li; if (!isParam) bad("proc '" + x->s + "' has no parameter '" + kv.first + "'"); a.args.emplace_back(li, compileExpr(&kv.second)); } }
        else if (auto *x = j.get("sound")) { a.op = Act::SOUND; a.id = findSound(x->s); if (a.id < 0) bad("no sound '" + x->s + "'"); }
        else if (j.get("silence")) a.op = Act::SILENCE;
        else if (j.get("newgame")) a.op = Act::NEWGAME;
        else if (j.get("stop")) a.op = Act::STOP;
        else { bad("unknown action"); return -1; }
        acts.push_back(a); return (int)acts.size() - 1;
    }
    int compileDisplay(const J *j) {
        int di = (int)displays.size(); displays.emplace_back(); if (!j) return di; std::vector<Disp> list;
        if (j->t != J::Arr) { bad("a display must be a list"); return di; }
        for (auto &x : j->a) {
            Disp d;
            if (x.t == J::Str || x.get("show")) { const std::string n = x.t == J::Str ? x.s : x.get("show")->s; auto it = namedDisplay.find(n); if (it == namedDisplay.end()) { bad("no display '" + n + "'"); continue; } d.k = 2; d.list = it->second; d.cond = compileExpr(x.t == J::Obj ? x.get("if") : nullptr); list.push_back(d); continue; }
            if (auto *e = x.get("each")) { d.eachLoc = addLocal(e->s); d.eachN = compileExpr(x.get("in")); if (d.eachN < 0) bad("each needs 'in'"); }
            d.cond = compileExpr(x.get("if"));
            if (auto *g = x.get("digits")) { d.k = 1; d.group = findGroup(g->s); if (d.group < 0 || !groups[d.group].digits) bad("no digits group '" + g->s + "'"); d.value = compileExpr(x.get("value")); if (d.value < 0) bad("digits needs 'value'"); if (auto *l = x.get("lead")) d.lead = l->b; }
            else if (auto *g = x.get("seg")) { d.k = 0; d.group = findGroup(g->s); if (d.group < 0) { bad("no group '" + g->s + "'"); continue; } d.slot = compileExpr(x.get("slot")); ctxGroup = d.group; d.pose = compileExpr(x.get("pose")); ctxGroup = -1; }
            else { bad("a display entry needs 'seg', 'digits' or 'show'"); continue; }
            list.push_back(d);
        }
        displays[di] = list; return di;
    }
    // locals first: every name that 'each', 'pick', 'count' or a proc's params bring in, so expressions can find them wherever they are
    void scanLocals(const J &j) {
        if (j.t == J::Obj) { for (const char *k : {"each", "pick"}) if (auto *x = j.get(k)) if (x->t == J::Str) addLocal(x->s); for (auto &kv : j.o) scanLocals(kv.second); }
        else if (j.t == J::Arr) for (auto &x : j.a) scanLocals(x);
    }
    int addVar(const std::string &n, int size, const std::vector<int> &v) {
        if (vars.count(n)) { bad("var '" + n + "' twice"); return -1; } Var x{(int)init.size(), size}; vars[n] = x; for (int i = 0; i < size; i++) init.push_back(i < (int)v.size() ? v[i] : 0); return x.off; }

    bool load(const std::string &text) {
        J root; if (!parseJson(text, root, err)) return false; if (!root.isObj()) return bad("game.json is not an object");
        uint32_t h = 2166136261u; for (unsigned char c : text) { h ^= c; h *= 16777619u; } hash = h;
        if (auto *f = root.get("format")) { if (!f->isNum() || f->n > 1) return bad("game.json format " + std::to_string((int)f->n) + " is newer than this runner (1)"); }
        if (auto *x = root.get("id")) id = x->s; if (auto *x = root.get("title")) title = x->s; if (id.empty()) return bad("no id");
        if (auto *sc = root.get("screen")) { if (auto *x = sc->get("bgColor")) bgColor = x->s; if (auto *x = sc->get("ghost")) ghost = (float)x->n; if (auto *x = sc->get("segments")) segments = x->s; if (auto *x = sc->get("background")) background = x->s; }
        if (auto *x = root.get("seed")) seed0 = (uint32_t)(int64_t)x->n;
        // built-in variables
        vScore = addVar("score", 1, {}); vHi = addVar("hi", 1, {}); vLives = addVar("lives", 1, {}); vSound = addVar("sound", 1, {1}); vFrame = addVar("frame", 1, {}); vTicks = addVar("ticks", 1, {}); vState = addVar("state", 1, {});
        if (auto *g = root.get("groups")) for (auto &kv : g->o) {
            Group G; G.name = kv.first; const J &v = kv.second; if (auto *k = v.get("key")) G.key = (int)k->n;
            if (auto *d = v.get("digits")) { G.digits = (int)d->n; G.slots = G.digits; G.poses = 7; }
            else { if (auto *s = v.get("slots")) G.slots = (int)s->n; if (auto *p = v.get("poses")) { if (p->isArr()) { for (auto &n : p->a) G.poseNames.push_back(n.s); G.poses = (int)p->a.size(); } else G.poses = (int)p->n; } }
            if (v.get("png")) return bad("group '" + G.name + "': PNG mask segments are not in this runner yet (M4); use segments.svg");
            if (G.key < 0 || G.key > 15 || G.slots < 1 || G.slots > 16 || G.poses < 1 || G.poses > 16) return bad("group '" + G.name + "' is out of range (key 0-15, up to 16 slots and 16 poses)");
            groups.push_back(G); }
        if (auto *v = root.get("vars")) for (auto &kv : v->o) {
            if (kv.second.isArr()) { std::vector<int> x; for (auto &n : kv.second.a) x.push_back((int)n.n); addVar(kv.first, (int)x.size(), x); }
            else if (kv.second.isObj()) { int sz = kv.second.get("size") ? (int)kv.second.get("size")->n : 1; int iv = kv.second.get("init") ? (int)kv.second.get("init")->n : 0; addVar(kv.first, sz, std::vector<int>(sz, iv)); }
            else addVar(kv.first, 1, {(int)kv.second.n}); }
        if (init.size() > 4096) return bad("too many variables");
        if (auto *k = root.get("keep")) for (auto &n : k->a) { auto it = vars.find(n.s); if (it == vars.end()) return bad("keep: no var '" + n.s + "'"); for (int i = 0; i < it->second.size; i++) keep.push_back(it->second.off + i); }
        if (auto *b = root.get("buttons")) for (auto &x : b->a) { Button B; if (auto *n = x.get("name")) B.name = n->s; if (auto *r = x.get("role")) B.role = r->s; if (auto *c = x.get("core")) for (auto &s : c->a) B.core.push_back(s.s); buttons.push_back(B); }
        if (buttons.size() > 24) return bad("too many buttons (24 at most)");
        if (auto *s = root.get("sounds")) for (auto &kv : s->o) { std::vector<Note> n; for (auto &t : kv.second.a) if (t.isArr() && t.a.size() == 2) n.push_back({(int16_t)t.a[0].n, (int16_t)t.a[1].n}); soundNames.push_back(kv.first); sounds.push_back(n); }
        const J *st = root.get("states"); if (!st || !st->isObj() || st->o.empty()) return bad("no states");
        for (auto &kv : st->o) { State S; S.name = kv.first; if (auto *d = kv.second.get("dark")) S.dark = d->b; states.push_back(S); }
        if (auto *s = root.get("start")) { startState = findState(s->s); if (startState < 0) return bad("no start state '" + s->s + "'"); }
        scanLocals(root);
        const J *pr = root.get("procs");
        if (pr) for (auto &kv : pr->o) { Proc P; P.name = kv.first; if (kv.second.isObj()) if (auto *ps = kv.second.get("params")) for (auto &n : ps->a) P.params.push_back(addLocal(n.s)); procs.push_back(P); }
        if (pr) for (size_t i = 0; i < pr->o.size(); i++) { const J &v = pr->o[i].second; procs[i].block = compileBlock(v.isObj() ? v.get("do") : &v); }
        if (auto *d = root.get("displays")) { for (auto &kv : d->o) namedDisplay[kv.first] = (int)displays.size() + 0, displays.emplace_back();
            for (auto &kv : d->o) { int slot = namedDisplay[kv.first]; int di = compileDisplay(&kv.second); displays[slot] = displays[di]; } }
        for (size_t i = 0; i < st->o.size(); i++) { const J &v = st->o[i].second; State &S = states[i];
            S.enter = compileBlock(v.get("enter")); S.frame = compileBlock(v.get("frame")); S.display = compileDisplay(v.get("display"));
            if (auto *t = v.get("tick")) { S.hasTick = true; S.tick.counterLv = compileLv(t->get("counter") ? t->get("counter")->s : ""); S.tick.len = compileExpr(t->get("len")); S.tick.block = compileBlock(t->get("do")); if (S.tick.len < 0) bad("tick needs 'len'"); } }
        everyFrame = compileBlock(root.get("every_frame")); onLoad = compileBlock(root.get("on_load")); always = compileDisplay(root.get("always"));
        if (!err.empty()) return false;
        loc.assign(locals.size() + 1, 0); reset(); return true;
    }

    // ----- running -----
    uint32_t rnd(int n) { rt.rng ^= rt.rng << 13; rt.rng ^= rt.rng >> 17; rt.rng ^= rt.rng << 5; return n > 0 ? rt.rng % (uint32_t)n : 0; }
    int32_t ev(int i) {
        const Node &n = nodes[i];
        switch (n.k) {
        case N_NUM: return n.v;
        case N_VAR: return mem[n.v];
        case N_IDX: { int k = ev(n.a); return k >= 0 && k < n.op ? mem[n.v + k] : 0; }
        case N_LOC: return loc[n.v];
        case N_NEG: return -ev(n.a);
        case N_NOT: return !ev(n.a);
        case N_COND: return ev(n.a) ? ev(n.b) : ev(n.c);
        case N_MIN: { int a = ev(n.a), b = ev(n.b); return a < b ? a : b; }
        case N_MAX: { int a = ev(n.a), b = ev(n.b); return a > b ? a : b; }
        case N_ABS: { int a = ev(n.a); return a < 0 ? -a : a; }
        case N_RND: return (int32_t)rnd(ev(n.a));
        case N_PRESSED: return rt.edge >> n.v & 1;
        case N_HELD: return rt.held >> n.v & 1;
        case N_BUSY: return rt.qi < rt.qn;
        case N_PLAYING: return rt.qi < rt.qn && rt.last == n.v;
        case N_COUNT: { int cnt = ev(n.a), c = 0, was = loc[n.v]; for (int k = 0; k < cnt; k++) { loc[n.v] = k; c += ev(n.b) != 0; } loc[n.v] = was; return c; }
        case N_BIN: {
            if (n.op == 0) return ev(n.a) || ev(n.b); if (n.op == 1) return ev(n.a) && ev(n.b);
            const int64_t a = ev(n.a), b = ev(n.b);
            switch (n.op) { case 2: return a == b; case 3: return a != b; case 4: return a < b; case 5: return a <= b; case 6: return a > b; case 7: return a >= b;
                case 8: return (int32_t)(a + b); case 9: return (int32_t)(a - b); case 10: return (int32_t)(a * b); case 11: return b ? (int32_t)(a / b) : 0; case 12: return b ? (int32_t)(a % b) : 0; }
            return 0; }
        }
        return 0;
    }
    int32_t *ref(int lv) { const Node &n = nodes[lv]; if (n.k == N_VAR) return &mem[n.v]; if (n.k == N_LOC) return &loc[n.v]; int k = ev(n.a); return k >= 0 && k < n.op ? &mem[n.v + k] : nullptr; }
    enum { GO = 0, STOPPED = 1, HALT = 2 };
    void play(int id) { if (!mem[vSound]) return; rt.qn = 0; for (auto &x : sounds[id]) if (rt.qn < MAXQ) rt.q[rt.qn++] = x; rt.qi = rt.qt = 0; rt.last = id; }
    void gotoState(int s) { mem[vState] = s; run(states[s].enter); }
    int run(int block) {
        if (block < 0) return GO;
        for (int ai : blocks[block]) {
            if (++ops > OPS) return HALT; const Act &a = acts[ai]; int r = GO;
            switch (a.op) {
            case Act::SET: { int32_t v = ev(a.ex); if (auto *p = ref(a.lv)) *p = v; } break;
            case Act::ADD: { int32_t v = ev(a.ex); if (auto *p = ref(a.lv)) *p += v; } break;
            case Act::IF: r = run(ev(a.ex) ? a.b1 : a.b2); break;
            case Act::EACH: { int n = ev(a.n); for (int k = 0; k < n && r == GO; k++) { loc[a.loc] = k; r = run(a.b1); } } break;
            case Act::WHILE: for (int k = 0; k < 1000 && r == GO && ev(a.ex); k++) r = run(a.b1); break;
            case Act::PICK: { int n = ev(a.n), fr[64], c = 0; for (int k = 0; k < n && k < 64; k++) { loc[a.loc] = k; if (ev(a.ex)) fr[c++] = k; } if (c) { loc[a.loc] = fr[rnd(c)]; r = run(a.b1); } } break;
            case Act::GOTO: gotoState(a.id); return HALT;
            case Act::CALL: { const Proc &p = procs[a.id]; std::vector<int32_t> was; for (int q : p.params) was.push_back(loc[q]);
                std::vector<int32_t> v; for (auto &x : a.args) v.push_back(ev(x.second)); for (size_t k = 0; k < a.args.size(); k++) loc[a.args[k].first] = v[k];
                r = run(p.block); for (size_t k = 0; k < p.params.size(); k++) loc[p.params[k]] = was[k]; if (r == STOPPED) r = GO; } break;
            case Act::SOUND: play(a.id); break;
            case Act::SILENCE: rt.qn = 0; break;
            case Act::NEWGAME: newGame(); break;
            case Act::STOP: return STOPPED;
            }
            if (r != GO) return r;
        }
        return GO;
    }
    void resetAll() { mem = init; memset(&rt, 0, sizeof rt); rt.magic = MAGIC; rt.hash = hash; rt.rng = seed0; rt.last = -1; mem[vState] = startState; }   // (not the locals: a new game starts inside a proc whose parameters are still in use)
    void reset() { std::vector<int32_t> k; for (int o : keep) k.push_back(mem.empty() ? init[o] : mem[o]); resetAll(); for (auto &l : loc) l = 0; for (size_t i = 0; i < keep.size(); i++) mem[keep[i]] = k[i]; draw(); }
    void newGame() {   // as a real one: all but the kept values start again; the dice are thrown again from the clock
        std::vector<int32_t> k; for (int o : keep) k.push_back(mem[o]); const uint32_t seed = rt.rng ^ (uint32_t)mem[vFrame] * 2654435761u; const int32_t frame = mem[vFrame], prevIn = rt.prevIn, edge = rt.edge, held = rt.held;
        resetAll(); for (size_t i = 0; i < keep.size(); i++) mem[keep[i]] = k[i]; rt.rng = seed ? seed : 1; mem[vFrame] = frame; rt.prevIn = prevIn; rt.edge = edge; rt.held = held; }
    void step(int in) {   // one frame (1/60 s)
        ops = 0; mem[vFrame]++; rt.edge = in & ~rt.prevIn; rt.prevIn = in; rt.held = in;
        if (run(everyFrame) != HALT) { const int s = mem[vState]; if (run(states[s].frame) != HALT && states[s].hasTick) {
            int32_t *c = ref(states[s].tick.counterLv); if (c && ++*c >= ev(states[s].tick.len)) { *c = 0; mem[vTicks]++; run(states[s].tick.block); } } }
        draw();
    }
    void light(int g, int slot, int pose) { const Group &G = groups[g]; if (slot < 0 || slot >= G.slots || pose < 0 || pose >= G.poses) return; seg[(G.key & 15) << 8 | (slot & 15) << 4 | (pose & 15)] = 1; }
    void show(int di, int depth = 0) {
        if (di < 0 || depth > 8) return;
        for (const Disp &d : displays[di]) {
            const int n = d.eachLoc >= 0 ? ev(d.eachN) : 1;
            for (int k = 0; k < n; k++) {
                if (d.eachLoc >= 0) loc[d.eachLoc] = k;
                if (d.cond >= 0 && !ev(d.cond)) continue;
                if (d.k == 2) show(d.list, depth + 1);
                else if (d.k == 0) light(d.group, d.slot >= 0 ? ev(d.slot) : 0, d.pose >= 0 ? ev(d.pose) : 0);
                else { const Group &G = groups[d.group]; int v = ev(d.value); if (v < 0) v = 0; int64_t m = 1; for (int i = 0; i < G.digits; i++) m *= 10; v = (int)(v % m);
                    static const uint8_t D[10] = {0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};
                    int64_t place = m / 10; for (int i = 0; i < G.digits; i++, place /= 10) { if (!d.lead && i < G.digits - 1 && v < place) continue; const int dig = (int)(v / place % 10); for (int b = 0; b < 7; b++) if (D[dig] >> b & 1) light(d.group, i, b); } }
            }
        }
    }
    void draw() { memset(seg, 0, sizeof seg); show(always); show(states[mem[vState]].display); }
    bool dark() const { return states[mem[vState]].dark; }
    void audio(std::vector<float> &out) {   // one frame of the speaker: a square wave
        const int hz = rt.qi < rt.qn ? rt.q[rt.qi].hz : 0;
        for (int i = 0; i < SPF; i++) { if (hz > 0) { rt.ph += (double)hz / RATE; if (rt.ph >= 1) rt.ph -= 1; out.push_back(rt.ph < 0.5 ? 1.f : -1.f); } else out.push_back(-1.f); }
        if (rt.qi < rt.qn && ++rt.qt >= rt.q[rt.qi].frames) { rt.qi++; rt.qt = 0; }
    }
    int stateSize() const { return (int)(sizeof rt + init.size() * 4); }
    void saveState(uint8_t *o) const { memcpy(o, &rt, sizeof rt); memcpy(o + sizeof rt, mem.data(), mem.size() * 4); }
    bool loadState(const uint8_t *i, int n) {
        if (n != stateSize()) return false; Rt t; memcpy(&t, i, sizeof t); if (t.magic != MAGIC || t.hash != hash) return false;
        std::vector<int32_t> m(init.size()); memcpy(m.data(), i + sizeof t, m.size() * 4); if (m[vState] < 0 || m[vState] >= (int)states.size()) return false;
        rt = t; mem = m; for (auto &l : loc) l = 0; ops = 0; run(onLoad); rt.qn = 0; rt.prevIn = (int)((1u << buttons.size()) - 1); return true;   // a button still held from the menu does nothing until let go
    }
};

}   // namespace lcdj
