/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DICHT) */
/* The sound and the sequencer. House rule: NOTHING CLICKS. Every voice starts at zero with a ramp, a voice struck
 * again fades out under the new one, the pump never jumps, every knob is smoothed (tests/engine_tests.cpp checks it). */
#pragma once
#include <climits>
#include <array>
#include <atomic>
#include <memory>
#include <vector>
#include "Params.h"
#include "../common/swtd_hall.h"

namespace dt
{
struct Rng { uint32_t s = 0x9e3779b9u; uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
             float uni() { return (float)(next() >> 8) * (1.0f / 16777216.0f); } float bi() { return uni() * 2.0f - 1.0f; } };
inline float fsin(float x)   /* sin(2 pi x), x in turns */
{
    x -= std::floor(x); x = x > 0.5f ? x - 1.0f : x;                     /* -0.5..0.5 */
    const float s = x < 0 ? -1.0f : 1.0f; float a = x * s; if (a > 0.25f) a = 0.5f - a;
    const float y = a * 6.2831853f, y2 = y * y;
    return s * y * (1.0f + y2 * (-0.16666667f + y2 * (0.0083333310f + y2 * (-0.00019840874f + y2 * 2.7525562e-06f))));
}
struct TanhAA {              /* tanh with first-order antiderivative anti-aliasing */
    double x1 = 0, F1 = 0;
    static double F(double x) { const double a = std::fabs(x); return a + std::log1p(std::exp(-2.0 * a)) - 0.69314718055994531; }
    float run(float xf) { const double x = xf, f = F(x), d = x - x1; const float y = (float)(std::fabs(d) < 1e-4 ? std::tanh(0.5 * (x + x1)) : (f - F1) / d); x1 = x; F1 = f; return y; }
    void clear() { x1 = F1 = 0; }
};
struct Svf {                 /* topology-preserving state variable filter */
    float a = 0, b = 0, lp = 0, bp = 0, hp = 0;
    void run(float x, float g, float k) { const float h = 1.0f / (1.0f + g * (g + k)); hp = (x - (g + k) * a - b) * h; bp = g * hp + a; a = g * hp + bp; lp = g * bp + b; b = g * bp + lp; }
    void clear() { a = b = lp = bp = hp = 0; }
};
struct Env3 { float a = 0, h = 0, d = 0; };

struct Common { float sr = 48000.0f, isr = 1.0f / 48000.0f; };
struct KickV {
    void start(const Common &c, const float *e, float vel, float kickHz);
    float tick(float &room);
    bool on = false; float vel = 1; int n = 0, nEnd = 0, nFade = 0;
    /* beside GIANT: CONCRETE falls a second time, very fast (zap); RUST has a second, torn body in the mids; HOLLOW a tube that rings */
    int kind = 0, nUp = 1; float zA = 0, zE = 0, kZ = 0, rust = 0, rDr = 0, gR1 = 0, gR2 = 0, rEnv = 0, kRE = 0, tube = 0, tPh = 0, tF = 0, tE = 0, kTu = 0, lvl = 1, grit = 0, gGr = 0; Svf r1, r2; TanhAA ra;
    float ph = 0, f0 = 33, kR = 1, even = 0, xI = 0, xK = 0, xC = 0, ex = 0, A = 200, kA = 0, eA = 1, env = 1, kE = 0, dr = 5, warm = .1f, sub = 0, kS = 0, sEnv = 1, sRamp = 0, dS = 0, imp = 0, iEnv = 1, kI = 0, knock = 0, kPh = 0, kP = 1, kkP = 0, kEnv = 1, kkE = 0, click = 0, cEnv = 1, kC = 0, room = 0, edge = 1, isr = 0, gNoise = 1, outG = 1;
    int nSub = 0; Svf i1, i2, c1, c2, tone; float gI = 0, gI2 = 0, gC1 = 0, gC2 = 0, gT = 0; Rng rng; TanhAA aa;
};
struct FmV {
    void start(const Common &c, const float *e, float vel, float baseHz, int degree, Rng &drift);
    float tick();
    bool on = false; int n = 0, nA = 1, nM = 1, nH = 0; float ph = 0, f0 = 65, drop = 0, eD = 1, kD = 0, env = 1, kE = 0, me = 1, kM = 0, sEnv = 1, kS = 0, sub = 0, subR = 1, g[2] = {}, I[2] = {}, ra[2] = {}, rb[2] = {}, fb[2] = {}, drive = 1, norm = 1, isr = 0, vel = 1, gLp = 0; int iA = 0; Svf l1, l2, hp; float gHp = 0; TanhAA aa;
    float raw(float phase, float mod) const;
};
struct DrumV {
    float bite = 0, bE = 0, kBi = 0, kMet = 1.1f, cMet = 1, cN = 1;
    void start(const Common &c, int track, const float *e, float vel, float kickHz, Rng &drift);
    float tick();
    bool on = false; int track = 0; int n = 0, nA = 1, nH = 0, nBurst = 0, bLen = 1, chord = 0; float ph[3] = {}, mph = 0, f = 200, bend = 0, eB = 1, kB = 0, fmR = 1, fmI = 0, tG = 0, nG = 0, mG = 0, tE = 1, kT = 0, nE = 1, kN = 0, mE = 1, kM = 0, sE = 1, kSn = 0, snap = 0, gN = 0, qN = 1, gM = 0, gLp = 0, gHp = 0, drive = 1, gain = 1, vel = 1, isr = 0, noiseK = 1, sq[6] = {}, sqF[6] = {}; Svf nf, mf, l1, l2, h1; Rng rng; TanhAA aa;
};

class Engine
{
public:
    void prepare(double sampleRate);
    void reset();
    /* the data: the owner writes under its own lock and calls these between blocks (audio thread) */
    Project proj;
    float par[NP] = {};                      /* the knobs, this block */
    /* the transport, this block */
    bool playing = false, songMode = false, seqMute = false, loopSong = true;
    double pos = 0.0, bpm = 127.0;           /* pos: in 16ths from the start */
    int curPat = 0;
    /* a host with SWTD Link leads (D4WN): it plays the steps as notes. The machine adds what notes cannot carry: the step's
     * automation, its ratchet, the swing, and FILL between them. host: that mode; hostPat: the pattern the host is in */
    bool host = false; int hostPat = 0;
    void hostHit(int pattern, int track, float vel);
    uint32_t onlyTrack = 0;                  /* stems: a bit mask of the tracks heard (0: all) */
    /* to another part without breaking the groove: same place inside the 8 bars, hits already on their way still come */
    void jump(double part) { const double d = part - 128.0 * std::floor(pos / 128.0); pos += d; nextStep += (long)d; for (int k = 0; k < nq; ++k) q[k].at += d; }
    void locate(double p) { pos = p; nextStep = (long)std::ceil(p - 1e-6); nq = 0; }
    /* L, R: the main out; outs: 16 channels (8 stereo) or nullptr */
    void render(float *L, float *R, float *const *outs, int n);
    void hit(int track, float vel, int note = -1, int offset = 0);   /* note: FM only, semitones from C3 (-1: its knob) */
    int latency() const { return look; }

    std::atomic<float> meter[NTR] {}, peak { 0 }, lufs { -60 }, reduce { 0 };
    std::atomic<uint32_t> hits[NTR] {};
    std::atomic<float> cutNow[NTR] {};

private:
    struct Slot { KickV k; FmV f; DrumV d; float fade = 1, dFade = 0; };
    struct Ch {
        std::array<Slot, 2> s; int cur = 0; Svf svf; float g = 0, k = 1, gT = 0, kT = 1, w[3] = {1, 0, 0}, lv = 0, pl = .7f, pr = .7f, sh = 0, sd = 0, pu = 0, punch = 0, d[6] = {}; int stepNow = -1; int pn = 0; bool active = false; int idle = 0, o = 0;
    };
    struct Q { double at; int track, step; float vel; };
    void strike(int t, int step, float vel, int note);
    float eff(int t, int p) const;
    void schedule(long step);
    /* chance and conditions of one step, judged once. from: where this pattern was put on (1ST asks) */
    Trigs trigs; bool plays[NTR] = {}; long judged = LONG_MIN, from = 0; int jPat = -1, jShift = 0, fromPat = -1; bool ran = false; long hostAt[NTR] = {};
    void judge(long step, const Pattern &p, int idx, int in, long loop); bool fillRuns(long step) const;
    void swallow() { for (int k = 0; k < nq;) { if (q[k].at <= pos + 1e-9) { const Q x = q[k]; q[k] = q[--nq]; strike(x.track, x.step, x.vel, -1); } else ++k; } }
    int shift[NPAT] = {};                    /* a clip of the host that begins off the pattern's own grid (whole bars) */
    int hostStep(int pat, long step) const { const int len = std::max(1, proj.pat[pat].len); long s = (step - shift[pat]) % len; return (int)(s < 0 ? s + len : s); }
    const Pattern &patAt(long step, int &inPat, uint32_t &mask, int &pidx, long &loop) const;
    float keyHz() const;
    void control();
    Common c;
    Ch ch[NTR];
    Q q[96]; int nq = 0; long nextStep = 0;
    Rng rng;
    int look = 72;
    float a1 = 0, duck = 1, duckFrom = 1; int duckN = -1;
    swtd::Hall hall, kroom, rhall; std::vector<float> dl[2]; int dw = 0; float dT[2] = {}, dX = 1; int dSel = 0, dChoice = -1; float dlp[2] = {}, dhp[2] = {}; TanhAA dsat[2];
    std::vector<float> kd; int kw = 0; Svf r1, r2, r3, kr1, kr2; float rGate = 1, rDrive = 0; TanhAA rsat;
    float G[NGP] = {}, dG[NGP] = {};         /* smoothed: a new target every 16 samples, a straight line between */
    float compE = 0, compHp = 0; TanhAA ms[2]; float dcx[2] = {}, dcy[2] = {}, hfE = 0; Svf hf[2]; float hfG = 1;
    std::vector<float> lim[2], need; std::vector<int> mono; int mh = 0, mt = 0; long ln = 0; double avg = 0; std::vector<float> box;
    float k1[2][4] = {}, lsum = 0; float roomSz = 1.35f; int ctl = 0, rest = 0; float pk = 0, mtr[NTR] = {}; float hfC = 0, kLp = 0;
};
}
