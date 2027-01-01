/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DICHT) */
/* DICHT's parameters (all 0..1) and the sequencer's data. No JUCE here: the tests and the renderer use it alone. */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

namespace dt
{
constexpr int NTR = 8, NSTEP = 64, NPAT = 16, NBLOCKS = 64;
enum Track { KICK, SNARE, CLAP, HATS, OPENHH, RIDE, PERC, FM };
extern const char *const TRACK[NTR];

/* per track. F1..F8 the bottom row, E1..E7 the SOUND view's big row */
enum TP { LEVEL, PAN, HALL, DLY, PUMPA, MUTE, SOLO, ENGINE, OPT, F1, F2, F3, F4, F5, F6, E1, E2, E3, E4, E5, E6, E7, F7, F8, OUTP, CHOKE, NTP };
enum GP { SWING, FILL, PUNCH, PUMP, MASS, GLUE, MASTER, HSIZE, HDECAY, DFEED, DARK, DWIDTH, DDIRT, DTIME, ROOM, SAFE, TEMPO, KEY, FILLNOW, NGP };   /* KEY: the root of FM and of PERC's tones. Its own since 1.3: the kick's TUNE moved them too */
constexpr int NP = NTR * NTP + NGP;
constexpr int tp(int t, int p) { return t * NTP + p; }
constexpr int gp(int g) { return NTR * NTP + g; }

struct Info { std::string id, name, label; float def = 0.0f; int steps = 0; bool used = true; };   /* steps: 0 smooth, n: n choices */
const Info &info(int p);
std::string text(int p, float v, const float *all);      /* the value as printed under the knob */
const char *engineName(int track, int e);
int engineCount(int track);
extern const char *const SPOT[12];
inline int choice(float v, int n) { int i = (int)(v * (float)(n - 1) + 0.5f); return i < 0 ? 0 : i >= n ? n - 1 : i; }
inline float levelGain(float v) { return v <= 0.001f ? 0.0f : (v / 0.86f) * (v / 0.86f); }
inline float bpmOf(float v) { return std::round((60.0f + 140.0f * v) * 10.0f) * 0.1f; }
inline float bpmTo(float b) { return (b - 60.0f) / 140.0f; }
bool lockable(int p);                                    /* a TP that may be automated per step */

struct Step { uint8_t vel = 0, prob = 100, rat = 1, cond = 0; };   /* vel 0: off, 1..127 */
/* the trig conditions. The numbers are saved in projects: never move them. 1..35: every b-th time, the a-th of them (1:2, 2:2, 1:3 ... 8:8) */
enum Cond { C_NONE = 0, C_FIRST = 36, C_NFIRST, C_FILL, C_NFILL, C_PRE, C_NPRE, C_NEI, C_NNEI, NCOND };
inline int condOf(int a, int b) { int n = 0; for (int k = 2; k < b; ++k) n += k; return n + a; }
inline bool condRatio(int c, int &a, int &b) { if (c < 1 || c > 35) return false; for (b = 2; c > b; ++b) c -= b; a = c; return true; }
struct KickBase { double fall, speed, length; }; const KickBase &kickBase(int engine);   /* the middle of FALL, SPEED, LENGTH: Hz, s, s */
std::string condText(int c);                 /* "1:4", "1ST", "!PRE" */
struct Pattern {
    int len = 16;
    Step s[NTR][NSTEP];
    float lock[NTR][NTP][NSTEP];
    Pattern() { clear(); }
    void clear()
    {
        len = 16;
        for (auto &r : s) for (auto &x : r) x = Step();
        for (auto &a : lock) for (auto &b : a) for (float &x : b) x = std::numeric_limits<float>::quiet_NaN();
    }
    bool empty() const { for (auto &r : s) for (auto &x : r) if (x.vel) return false; return true; }
    bool has(int cond) const { for (auto &r : s) for (auto &x : r) if (x.vel && x.cond == cond) return true; return false; }
    bool anyCond() const { for (auto &r : s) for (auto &x : r) if (x.vel && x.cond) return true; return false; }
    bool hasLane(int t, int p) const { for (float x : lock[t][p]) if (!std::isnan(x)) return true; return false; }
};
/* which steps of one moment play: chance and condition, the tracks from top to bottom. The engine and the MIDI export share it.
 * last: how the track's latest step with a chance or a condition went (PRE and NEI ask for it and do not count themselves) */
struct Trigs {
    bool last[NTR] = {};
    void clear() { for (bool &b : last) b = false; }
    template <class Roll> void run(const Pattern &p, int in, long loop, bool first, bool fill, Roll &&roll, bool (&play)[NTR])
    {
        for (int t = 0; t < NTR; ++t) {
            const Step &s = p.s[t][in]; play[t] = s.vel != 0; if (!play[t]) continue;
            bool c = true, counts = s.prob < 100; int a = 0, b = 0;
            if (condRatio(s.cond, a, b)) { c = ((loop % b) + b) % b == a - 1; counts = true; }
            else switch (s.cond) {
                case C_FIRST: c = first; counts = true; break;   case C_NFIRST: c = !first; counts = true; break;
                case C_FILL: c = fill; counts = true; break;     case C_NFILL: c = !fill; counts = true; break;
                case C_PRE: c = last[t]; counts = false; break;  case C_NPRE: c = !last[t]; counts = false; break;
                case C_NEI: c = t > 0 && last[t - 1]; counts = false; break; case C_NNEI: c = !(t > 0 && last[t - 1]); counts = false; break;
                default: break;
            }
            if (c && s.prob < 100) c = roll((int)s.prob);
            if (counts) last[t] = c;
            play[t] = c;
        }
    }
};
struct Part { char name[12] = "PART"; int pat = 0, blocks = 2; uint8_t on[8] = {255, 255, 255, 255, 255, 255, 255, 255}; };   /* a block: 8 bars; on: a bit per track */
struct Song {
    std::vector<Part> parts;
    int blocks() const { int n = 0; for (auto &p : parts) n += p.blocks; return n; }
    int bars() const { return blocks() * 8; }
    /* the part at a block, and the block inside it */
    int at(int block, int &inside) const
    {
        for (size_t i = 0; i < parts.size(); ++i) { if (block < parts[i].blocks) { inside = block; return (int)i; } block -= parts[i].blocks; }
        inside = 0; return parts.empty() ? -1 : 0;
    }
};
struct Project { Pattern pat[NPAT]; Song song; };

int kits();
const char *kitName(int k);
void kit(int k, float *params, Project &pr);             /* a factory kit: its sounds, patterns and song */
}
