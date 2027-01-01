/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DICHT) */
#include "Params.h"
#include <algorithm>
#include <cstdio>

namespace dt
{
const char *const TRACK[NTR] = {"KICK", "SNARE", "CLAP", "HATS", "OPEN HH", "RIDE", "PERC", "FM"};
const char *const SPOT[12] = {"VOID", "DEEP", "WOOD", "PIPE", "TANK", "KNOCK", "TUNNEL", "BELL", "RUST", "CHAIN", "GROWL", "ABYSS"};
static const char *const ENG[NTR][4] = {{"GIANT", "CONCRETE", "RUST", "HOLLOW"}, {"TIGHT", "RAW", "RIM"}, {"DRY", "ROOM", "DIRT"}, {"METAL", "NOISE", "DUST"}, {"METAL", "NOISE", "DUST"}, {"DARK", "RING", "WASH"}, {"WOOD", "METAL", "STAB", "NOISE"}, {"FM"}};
static const int NENG[NTR] = {4, 3, 3, 3, 3, 3, 4, 1};
const char *engineName(int t, int e) { return ENG[t][std::clamp(e, 0, NENG[t] - 1)]; }
int engineCount(int t) { return NENG[t]; }
const KickBase &kickBase(int e) { static const KickBase K[4] = {{200, .040, .150}, {300, .024, .100}, {230, .032, .135}, {95, .060, .190}}; return K[std::clamp(e, 0, 3)]; }
static const char *const NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static std::vector<Info> make()
{
    std::vector<Info> v((size_t)NP);
    static const char *const ID[NTP] = {"level", "pan", "hall", "delay", "pump", "mute", "solo", "engine", "opt", "f1", "f2", "f3", "f4", "f5", "f6", "e1", "e2", "e3", "e4", "e5", "e6", "e7", "f7", "f8", "out", "choke"};
    static const char *const TID[NTR] = {"kick", "snare", "clap", "hats", "open", "ride", "perc", "fm"};
    static const char *const LAB[NTP] = {"LEVEL", "PAN", "HALL", "DELAY", "PUMP", "MUTE", "SOLO", "ENGINE", "FILTER", "PITCH", "ATTACK", "HOLD", "DECAY", "CUTOFF", "RESO", "BODY", "SNAP", "NOISE", "COLOR", "RING", "DIRT", "DRIFT", "SUB", "RUMBLE", "OUTPUT", "CHOKE"};
    static const float DEF[NTP] = {.6f, .5f, .15f, 0, .5f, 0, 0, 0, 0, .5f, 0, 0, .5f, 1, .1f, .5f, .5f, .5f, .5f, .5f, .2f, .25f, .5f, .5f, 0, 0};
    static const char *const KF[8] = {"IMPACT", "KNOCK", "CLICK", "EDGE", "ROOM", "SIZE", "SUB", "RUMBLE"};
    static const char *const KE[7] = {"GIANT", "TUNE", "FALL", "SPEED", "LENGTH", "DRIVE", "WARM"};
    static const char *const FE[7] = {"SPOT", "TUNE", "DEPTH", "LENGTH", "BODY", "DIRT", "DRIFT"};
    for (int t = 0; t < NTR; ++t)
        for (int p = 0; p < NTP; ++p) {
            auto &i = v[(size_t)tp(t, p)];
            i.id = std::string(TID[t]) + "_" + ID[p]; i.label = LAB[p]; i.def = DEF[p];
            if (p == MUTE || p == SOLO || p == OUTP || p == CHOKE) i.steps = 2;
            if (p == OPT) i.steps = 3;
            if (p == ENGINE) { i.steps = std::max(2, NENG[t]); i.used = NENG[t] > 1; }
            if (p == F7 || p == F8) i.used = t == KICK;
            if (t == KICK) {
                if (p >= F1 && p <= F6) { i.label = KF[p - F1]; i.def = .5f; }
                if (p >= E1 && p <= E7) { i.label = KE[p - E1]; i.def = .5f; }
                if (p == OPT) { i.label = "ROOM TYPE"; i.def = 1; }
                if (p == LEVEL) i.def = .86f;
                if (p == HALL || p == PUMPA) i.def = 0;
                if (p == E1) i.def = 2.0f / 3.0f;            /* B */
                if (p == E2) { i.def = .25f; i.steps = 13; }  /* C1 */
            }
            if (t == FM) {
                if (p >= E1 && p <= E7) i.label = FE[p - E1];
                if (p == E1) i.def = 6.0f / 11.0f;
                if (p == E2) { i.def = 6.0f / 14.0f; i.steps = 15; }
                if (p == E4) i.def = .42f;
                if (p == E6) i.def = .3f;
                if (p == F1) i.steps = 11;
            } else if (p == F1 && t != KICK) i.steps = 25;
            if (t == CLAP) { if (p == E1) i.label = "TONE"; if (p == E2) i.label = "SPREAD"; if (p == E5) i.label = "HANDS"; }
            if ((t == HATS || t == OPENHH || t == RIDE) && p == E1) i.label = "METAL";
            if (t == OPENHH && p == CHOKE) i.def = 1;
            i.name = std::string(TRACK[t]) + " " + (p == OPT && t != KICK ? "FILTER TYPE" : i.label);
        }
    static const char *const GID[NGP] = {"swing", "fill", "punch", "pump", "mass", "glue", "master", "hall_size", "hall_decay", "delay_feed", "dark", "delay_width", "delay_dirt", "delay_time", "room", "safe", "tempo", "key", "fill_now"};
    static const char *const GL[NGP] = {"SWING", "FILL", "PUNCH", "PUMP", "MASS", "GLUE", "LEVEL", "SIZE", "DECAY", "FEED", "DARK", "WIDTH", "DIRT", "DELAY TIME", "ROOM", "SAFE", "TEMPO", "KEY", "FILL NOW"};
    static const float GD[NGP] = {.16f, 0, .5f, .6f, .5f, .4f, .86f, .6f, .5f, .5f, .6f, .5f, .3f, .5f, 1, 1, 0, .25f, 0};
    for (int g = 0; g < NGP; ++g) {
        auto &i = v[(size_t)gp(g)];
        i.id = GID[g]; i.label = GL[g]; i.def = GD[g];
        i.name = std::string(g == MASTER ? "MASTER " : g == HSIZE || g == HDECAY ? "HALL " : g == DFEED || g == DWIDTH || g == DDIRT ? "DELAY " : g == ROOM ? "HALL " : g == DARK ? "FX " : "") + GL[g];
        if (g == DTIME || g == ROOM) i.steps = 3;
        if (g == SAFE || g == FILLNOW) i.steps = 2;
        if (g == KEY) i.steps = 13;   /* A up to A, as the kick's TUNE */
        if (g == TEMPO) i.def = bpmTo(127.0f);
    }
    return v;
}
const Info &info(int p) { static const std::vector<Info> v = make(); return v[(size_t)std::clamp(p, 0, NP - 1)]; }
std::string condText(int c)
{
    int a = 0, b = 0; if (condRatio(c, a, b)) return std::to_string(a) + ":" + std::to_string(b);
    static const char *const N[] = {"1ST", "!1ST", "FILL", "!FILL", "PRE", "!PRE", "NEI", "!NEI"};
    return c >= C_FIRST && c < NCOND ? N[c - C_FIRST] : "";
}
bool lockable(int p) { return !(p == MUTE || p == SOLO || p == OUTP || p == CHOKE || p == ENGINE || p == OPT || p == PUMPA); }

std::string text(int p, float v, const float *all)
{
    char b[32]; auto f = [&](const char *fmt, double x) { snprintf(b, sizeof b, fmt, x); return std::string(b); };
    const int pc = (int)std::lround(v * 100.0f);
    if (p >= gp(0)) {
        switch (p - gp(0)) {
        case SWING: return f("%.0f %%", 50.0 + 25.0 * v);
        case FILL: return pc == 0 ? "OFF" : f("%.0f %%", pc);
        case FILLNOW: return v >= .5f ? "ON" : "OFF";
        case KEY: return std::string(NOTE[(9 + (int)std::lround(v * 12.0f)) % 12]) + " MIN";
        case TEMPO: return f("%.1f", bpmOf(v));
        case DTIME: return choice(v, 3) == 0 ? "1/8" : choice(v, 3) == 1 ? "3/16" : "1/4";
        case ROOM: return choice(v, 3) == 0 ? "CLUB" : choice(v, 3) == 1 ? "HALL" : "BUNKER";
        case SAFE: return v >= .5f ? "ON" : "OFF";
        case HDECAY: return f("%.1f s", .4 * std::pow(12.0, (double)v));
        case MASTER: return v < .002f ? "-inf" : f("%.1f dB", 20.0 * std::log10((double)levelGain(v)));
        default: return f("%.0f %%", pc);
        }
    }
    const int t = p / NTP, k = p % NTP;
    auto ms = [&](double s) { return s < 1.0 ? f("%.0f ms", s * 1000.0) : f("%.1f s", s); };
    auto note = [&](int semi) { return std::string(NOTE[((semi % 12) + 12) % 12]) + std::to_string((semi + 1200) / 12 - 100 - 1); };   /* MIDI note */
    const int keySemi = all ? (int)std::lround(all[gp(KEY)] * 12.0f) : 3;
    switch (k) {
    case LEVEL: return v < .002f ? "-inf" : f("%.1f dB", 20.0 * std::log10((double)levelGain(v)));
    case PAN: { const int x = (int)std::lround((v - .5f) * 200.0f); return x == 0 ? "C" : (x < 0 ? "L" : "R") + std::to_string(std::abs(x)); }
    case MUTE: case SOLO: return v >= .5f ? "ON" : "OFF";
    case OUTP: return v >= .5f ? "OUT " + std::to_string(t + 2) : "MIX";
    case CHOKE: return v >= .5f ? "BY HATS" : "OFF";
    case ENGINE: return engineName(t, choice(v, std::max(2, engineCount(t))));
    case OPT: if (t == KICK) return choice(v, 3) == 0 ? "CLUB" : choice(v, 3) == 1 ? "HALL" : "BUNKER"; return choice(v, 3) == 0 ? "LOW" : choice(v, 3) == 1 ? "BAND" : "HIGH";
    default: break;
    }
    if (t == KICK) {
        const KickBase &kb = kickBase(all ? choice(all[tp(KICK, ENGINE)], 4) : 0);
        switch (k) {
        case E2: return note(21 + (int)std::lround(v * 12.0f) );
        case E3: return f("%.0f Hz", kb.fall * std::pow(2.0, (v - .5) * 2.0));
        case E4: return ms(kb.speed * std::pow(2.0, (v - .5) * 2.4));
        case E5: return ms(kb.length * std::pow(2.0, (v - .5) * 2.2));
        default: return f("%.0f %%", pc);
        }
    }
    switch (k) {
    case F1: { const int x = (int)std::lround((v - .5f) * (t == FM ? 10.0f : 24.0f)); return x > 0 ? "+" + std::to_string(x) : std::to_string(x); }
    case F2: return ms(.0025 * std::pow(80.0, (double)v));
    case F3: return ms(.3 * v * v);
    case F4: return f("x %.2f", std::pow(4.0, (v - .5) * 2.0));
    case F5: { const double hz = 40.0 * std::pow(450.0, (double)v); return hz < 1000 ? f("%.0f Hz", hz) : f("%.1f kHz", hz * .001); }
    case E1: if (t == FM) return SPOT[std::clamp((int)std::lround(v * 11.0f), 0, 11)]; break;
    case E2: if (t == FM) { static const int SC[5] = {0, 3, 5, 7, 10}; const int d = (int)std::lround(v * 14.0f); return note(21 + keySemi + 12 + 12 * (d / 5) + SC[d % 5]); } break;
    case E4: if (t == FM) return ms(.05 * std::pow(16.0, (double)v)); break;
    default: break;
    }
    return f("%.0f %%", pc);
}

/* ---- the factory kits: x accent, o normal, . off, g ghost; digits 2-4: ratchets */
static void row(Pattern &p, int t, const char *s)
{
    const int n = (int)std::strlen(s);
    for (int i = 0; i < p.len; ++i) {
        const char c = s[i % n]; Step &x = p.s[t][i]; x = Step();
        if (c == 'x') x.vel = 120; else if (c == 'o') x.vel = 88; else if (c == 'g') x.vel = 50; else if (c >= '2' && c <= '4') { x.vel = 88; x.rat = (uint8_t)(c - '0'); }
        else if (c == '?') { x.vel = 88; x.prob = 50; }
    }
}
static void part(Song &s, const char *n, int pat, int blocks, unsigned mask) { Part p; snprintf(p.name, sizeof p.name, "%s", n); p.pat = pat; p.blocks = blocks; for (auto &o : p.on) o = (uint8_t)mask; s.parts.push_back(p); }
struct Row8 { const char *r[NTR]; };
static void fillPat(Pattern &p, int len, const Row8 &r) { p.clear(); p.len = len; for (int t = 0; t < NTR; ++t) row(p, t, r.r[t]); }
static void ramp(Pattern &p, int t, int k, float a, float b) { for (int i = 0; i < p.len; ++i) { const float x = (float)i / (float)std::max(1, p.len - 1); p.lock[t][k][i] = a + (b - a) * x * x; } }

int kits() { return 4; }
const char *kitName(int k) { static const char *const N[4] = {"TECHNO 01", "BUNKER", "MINIMAL", "INIT"}; return N[std::clamp(k, 0, 3)]; }
void kit(int k, float *q, Project &pr)
{
    for (int i = 0; i < NP; ++i) q[i] = info(i).def;
    for (auto &p : pr.pat) p.clear();
    pr.song.parts.clear();
    auto S = [&](int t, int p, float v) { q[tp(t, p)] = v; };
    auto Gs = [&](int g, float v) { q[gp(g)] = v; };
    /* the dark mix they all start from */
    S(SNARE, LEVEL, .55f); S(SNARE, HALL, .3f); S(SNARE, F5, .72f);
    S(CLAP, LEVEL, .62f); S(CLAP, HALL, .35f); S(CLAP, F5, .7f);
    S(HATS, LEVEL, .52f); S(HATS, HALL, .1f); S(HATS, DLY, .05f); S(HATS, PAN, .44f);
    S(OPENHH, LEVEL, .5f); S(OPENHH, HALL, .15f); S(OPENHH, PAN, .56f);
    S(RIDE, LEVEL, .44f); S(RIDE, HALL, .25f); S(RIDE, PAN, .6f);
    S(PERC, LEVEL, .5f); S(PERC, HALL, .35f); S(PERC, DLY, .3f); S(PERC, PAN, .38f);
    S(FM, LEVEL, .62f); S(FM, HALL, .4f); S(FM, DLY, .4f); S(FM, PUMPA, .7f);
    const unsigned A = 255, Kk = 1u << KICK, Sn = 1u << SNARE, Cl = 1u << CLAP, Ht = 1u << HATS, Oh = 1u << OPENHH, Rd = 1u << RIDE, Pc = 1u << PERC, Fm = 1u << FM;
    auto song = [&](Song &s) {
        part(s, "INTRO", 0, 2, Kk | Ht | Fm); part(s, "TIEFER", 1, 2, Kk | Ht | Pc | Fm); part(s, "DRUCK", 2, 4, A & ~Rd);
        part(s, "LOCH", 3, 2, Cl | Pc | Fm | Oh); part(s, "ABRISS", 4, 4, A); part(s, "ENDE", 0, 2, Kk | Ht | Pc);
        s.parts[2].on[0] = (uint8_t)(A & ~(Rd | Sn)); s.parts[4].on[0] = (uint8_t)(A & ~Sn);
    };
    if (k == 0) {
        fillPat(pr.pat[0], 16, {{"x...x...x...x...", ".", ".", "..o...o...o...o.", ".", ".", ".", "...o..g...o....."}});
        fillPat(pr.pat[1], 16, {{"x...x...x...x...", ".", ".", ".go.g.o..go.g.o.", ".", ".", "......o..g......", "...o..g...o...g."}});
        fillPat(pr.pat[2], 16, {{"x...x...x...x...", ".......g......g.", "....x.......x...", "g.og.gog.go.g.o2", "..x...x...x...x.", ".", "...g..o..g...?..", "...x..g...oo..g."}});
        fillPat(pr.pat[3], 16, {{".", ".", "............g...", ".", "..............o.", ".", "...o..g..o....?.", "o.....g...o..g.."}});
        fillPat(pr.pat[4], 16, {{"x...x...x...x...", ".......g..g...g.", "....x.......x..g", "gogogogogogogog2", "..x...x...x...x.", "o.o.o.o.o.o.o.o.", "...o..o..o...o..", "x..x..x...ox..g."}});
        ramp(pr.pat[3], FM, F5, .35f, .85f); ramp(pr.pat[4], FM, E3, .35f, .8f);
        song(pr.song);
    } else if (k == 1) {
        S(KICK, E1, .85f); S(KICK, F8, .7f); S(KICK, OPT, 1); S(FM, E1, 1.0f); S(FM, E4, .6f); S(FM, DLY, .5f); S(PERC, ENGINE, 1.0f / 3.0f); S(SNARE, ENGINE, .5f); S(CLAP, ENGINE, 1);
        Gs(HSIZE, .85f); Gs(HDECAY, .65f); Gs(DARK, .75f); Gs(MASS, .65f); Gs(PUMP, .75f); Gs(TEMPO, bpmTo(132.0f)); S(HATS, ENGINE, .5f);
        fillPat(pr.pat[0], 16, {{"x...x...x...x...", ".", ".", "..g...g...g...g.", ".", ".", ".", "o.......g......."}});
        fillPat(pr.pat[1], 16, {{"x...x...x...x...", ".", ".", "..o.g.o...o.g.o.", ".", ".", "......o.......g.", "o.....g.....g..."}});
        fillPat(pr.pat[2], 32, {{"x...x...x...x...", "....o.......o...", "............x...", "g.o.g.o.g.o.g.o.", "..o...o...o...o.", ".", "...o.....g..o...", "o.....g..o..g.......o..g....g..."}});
        fillPat(pr.pat[3], 16, {{".", ".", ".", ".", ".", ".", "...o.....g..?...", "o.......o......."}});
        fillPat(pr.pat[4], 16, {{"x...x...x...x.x.", "....x..g....x...", "............x...", "gogogogogogogogo", "..x...x...x...x.", "..o...o...o...o.", "...o..g..o..g...", "o..g..o..g..o..g"}});
        ramp(pr.pat[2], FM, E1, .8f, 1.0f); song(pr.song);
    } else if (k == 2) {
        S(KICK, E1, .3f); S(KICK, E5, .4f); S(KICK, F8, .35f); S(FM, E1, 2.0f / 11.0f); S(FM, E4, .25f); S(PERC, ENGINE, 0); S(CLAP, ENGINE, 0); S(CLAP, LEVEL, .54f);
        Gs(HSIZE, .4f); Gs(HDECAY, .35f); Gs(MASS, .35f); Gs(SWING, .4f); Gs(TEMPO, bpmTo(126.0f)); S(HATS, ENGINE, 1);
        fillPat(pr.pat[0], 16, {{"x...x...x...x...", ".", ".", "..o...o...o...o.", ".", ".", ".", "...o......o....."}});
        fillPat(pr.pat[1], 16, {{"x...x...x...x...", ".", "....g.......g...", "g.o..go.g.o..go.", ".", ".", "......o......g..", "...o..g...o....."}});
        fillPat(pr.pat[2], 32, {{"x...x...x...x...", ".", "....o.......o...", "g.og.go.g.og.go.", "..o...o...o...o.", ".", "...g..o......g.....g..o..g...?..", "...o..g...o.....g..o..g...oo...."}});
        fillPat(pr.pat[3], 16, {{".", ".", ".", "..g...g...g...g.", ".", ".", "......o..g......", "...o..g...o..g.."}});
        fillPat(pr.pat[4], 16, {{"x...x...x...x...", ".......g........", "....o.......o...", "gogog2gogogogog2", "..o...o...o...o.", "..g...g...g...g.", "...g..o..g...o..", "...o..g..go..g.."}});
        song(pr.song);
    } else {
        fillPat(pr.pat[0], 16, {{"x...x...x...x...", ".", ".", ".", ".", ".", ".", "."}});
        part(pr.song, "PART 1", 0, 2, A);
    }
}
}
