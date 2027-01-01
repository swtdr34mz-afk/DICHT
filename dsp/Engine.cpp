/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DICHT) */
#include "Engine.h"
#include <algorithm>
#include <cmath>

namespace dt
{
namespace
{
const float PI = 3.14159265f;
float gOf(float hz, float isr) { return std::tan(PI * std::min(hz * isr, 0.47f)); }
float dec(float tau, float isr) { return std::exp(-isr / std::max(tau, 1e-5f)); }
float ramp01(int n, int len) { return n >= len ? 1.0f : 0.5f - 0.5f * std::cos(PI * (float)n / (float)len); }   /* 0 -> 1, soft at both ends */
float mixf(float a, float b, float u) { return a + (b - a) * u; }
const int SC[5] = {0, 3, 5, 7, 10};     /* minor pentatonic: always in tune with the kick */

/*                      tp    dc    dr    sub  imp  room knock click   (DRY, A, B, C: the approved steps of GIANT) */
const float GI[4][8] = {{.027f, .087f, 3.9f, .00f, .00f, .02f, .22f, .16f}, {.032f, .120f, 4.5f, .25f, .30f, .16f, .30f, .16f},
                        {.040f, .150f, 5.5f, .40f, .45f, .28f, .30f, .16f}, {.050f, .175f, 8.0f, .50f, .65f, .42f, .30f, .16f}};
/* FM: ratio a, ratio b, index, mod decay, feedback, drop (semitones), body */
const float SP[12][7] = {{.5f, 1, 1.0f, .9f, .0f, 0, .9f}, {1, .5f, 1.4f, .7f, .05f, 3, .8f}, {1.5f, 3, 1.0f, .50f, .0f, 2, .5f}, {2, 1, 1.7f, .45f, .05f, 0, .5f},
                         {1.414f, .5f, 1.6f, .55f, .1f, 2, .6f}, {2, 1.5f, 1.3f, .45f, .0f, 3, .6f}, {1.005f, 2, 1.8f, .8f, .15f, 0, .6f}, {3.5f, 1, 1.1f, .6f, .0f, 0, .35f},
                         {2.76f, .5f, 1.0f, .55f, .15f, 1, .6f}, {3, 1.414f, .9f, .50f, .08f, 0, .5f}, {.5f, 2, 2.6f, .6f, .35f, 0, .6f}, {.25f, 1.5f, 2.2f, 1.0f, .1f, 4, .9f}};
/* the drums:  f (<0: times the kick's note) bend bT  tD   tG  fmR fmI | nG nHz nQ nD | mG mHz mD | bursts ms | lp hp gain */
struct DP { float f, bend, bT, tD, tG, r, i, nG, nF, nQ, nD, mG, mF, mD; int bu; float bm, lp, hp, gain; };
const DP DR[7][4] = {
    {{188, 7, .012f, .075f, .75f, 1.6f, .5f, .8f, 2300, .8f, .10f, 0, 6000, .05f, 0, 0, 7000, 120, .60f}, {152, 6, .020f, .15f, .9f, 1.41f, 1.2f, 1.0f, 1500, .7f, .19f, 0, 6000, .05f, 0, 0, 5200, 100, .60f}, {410, 0, .01f, .032f, 1.0f, 2.4f, 1.5f, .25f, 3000, .8f, .03f, 0, 6000, .05f, 0, 0, 5600, 250, .62f}},
    {{0, 0, .01f, .05f, 0, 1, 0, 1.3f, 1350, 1.1f, .10f, 0, 6000, .05f, 3, 10.5f, 6000, 300, .80f}, {0, 0, .01f, .05f, 0, 1, 0, 1.2f, 1150, 1.0f, .22f, 0, 6000, .05f, 4, 13.0f, 5200, 260, .80f}, {0, 0, .01f, .05f, 0, 1, 0, 1.6f, 900, .8f, .15f, .15f, 3000, .05f, 4, 16.0f, 4200, 200, .80f}},
    {{520, 0, .01f, .03f, 1, 1, 0, .30f, 7600, .8f, .030f, 1.0f, 7400, .034f, 0, 0, 9500, 4200, .50f}, {520, 0, .01f, .03f, 1, 1, 0, 1.0f, 7000, .9f, .032f, .25f, 7400, .030f, 0, 0, 9000, 3800, .55f}, {430, 0, .01f, .02f, 1, 1, 0, .8f, 5200, 1.2f, .018f, .3f, 5200, .018f, 0, 0, 7500, 2800, .70f}},
    {{520, 0, .01f, .2f, 1, 1, 0, .35f, 7400, .8f, .16f, 1.0f, 7200, .17f, 0, 0, 9200, 4000, .42f}, {520, 0, .01f, .2f, 1, 1, 0, 1.0f, 6800, .9f, .17f, .25f, 7200, .15f, 0, 0, 8800, 3600, .46f}, {430, 0, .01f, .2f, 1, 1, 0, .8f, 5000, 1.1f, .11f, .3f, 5200, .11f, 0, 0, 7200, 2600, .58f}},
    {{360, 0, .01f, .5f, 1, 1, 0, .25f, 4600, .8f, .30f, 1.0f, 4300, .42f, 0, 0, 7200, 1800, .34f}, {610, 0, .01f, .5f, 1, 1, 0, .10f, 5200, .8f, .20f, 1.0f, 5200, .60f, 0, 0, 8000, 2400, .32f}, {410, 0, .01f, .5f, 1, 1, 0, .9f, 5200, .7f, .50f, .5f, 4800, .50f, 0, 0, 7600, 2000, .32f}},
    {{-8, 5, .010f, .070f, 1.0f, 2.3f, .9f, .10f, 1800, .8f, .012f, 0, 3000, .05f, 0, 0, 4200, 130, .62f}, {-12, 0, .010f, .17f, .9f, 1.73f, 2.0f, .05f, 3000, .8f, .02f, 0, 3000, .1f, 0, 0, 4600, 180, .55f}, {-4, 0, .010f, .13f, .9f, 1.0f, 1.4f, .03f, 900, .8f, .03f, 0, 3000, .1f, 0, 0, 2400, 150, .55f}, {-4, 0, .010f, .10f, .1f, 1.0f, .5f, 1.2f, 850, 1.3f, .26f, 0, 3000, .1f, 0, 0, 3600, 180, .60f}},
    {}};
}

/* ------------------------------------------------------------------ KICK */
/* the other three along the knob GIANT, as GI: fall s, body s, drive, sub, impact, room, knock, click */
const float GX[3][4][8] = {
    {{.018f, .070f, 3.6f, .04f, .20f, .03f, .40f, .24f}, {.021f, .085f, 5.0f, .10f, .32f, .07f, .52f, .28f}, {.024f, .100f, 6.6f, .18f, .46f, .12f, .64f, .32f}, {.029f, .118f, 9.0f, .28f, .62f, .22f, .74f, .36f}},
    {{.026f, .095f, 4.5f, .10f, .15f, .05f, .18f, .10f}, {.029f, .115f, 6.5f, .20f, .28f, .11f, .22f, .12f}, {.032f, .135f, 9.0f, .32f, .42f, .18f, .26f, .14f}, {.038f, .160f, 13.0f, .42f, .60f, .30f, .30f, .16f}},
    {{.046f, .125f, .9f, .05f, .05f, .12f, .05f, .03f}, {.053f, .155f, 1.15f, .15f, .09f, .22f, .07f, .035f}, {.060f, .190f, 1.45f, .25f, .14f, .32f, .09f, .04f}, {.070f, .240f, 2.0f, .36f, .22f, .46f, .11f, .05f}}};
/* a knob with its sound's own value in the middle, off on the left, and on the right always enough to be heard */
/* RUMBLE under each kick: as loud as under GIANT its echoes were heard as a second hit under the others */
static const float RU[4] = {1, .42f, .75f, .62f};
static const float KL[4] = {1, 1.12f, 1, 1};   /* as loud as GIANT */
static inline float up(float base, float e, float top) { return e <= .5f ? base * 2.0f * e : mixf(base, std::max(top, 2.0f * base), 2.0f * e - 1.0f); }
void KickV::start(const Common &c, const float *e, float v, float hz)
{
    const float x = e[E1] * 3.0f; const int i = std::min(2, (int)x); const float u = x - (float)i;
    kind = choice(e[ENGINE], 4); const auto &tb = kind == 0 ? GI : GX[kind - 1]; const KickBase &kb = kickBase(kind);
    float g[8]; for (int k = 0; k < 8; ++k) g[k] = mixf(tb[i][k], tb[i + 1][k], u);
    auto two = [](float k, float o) { return std::pow(2.0f, (k - .5f) * o); };
    isr = c.isr; n = 0; on = true; vel = .35f + .65f * v; ph = 0; kPh = 0; f0 = hz;
    /* TUNE moves the whole kick, not only its tail: a tail of 27 to 55 Hz alone is not heard as a change. C1 = 1 */
    const float rt = hz / 32.703f; kR = rt; A = (float)kb.fall * rt * two(e[E3], 2.0f); eA = 1; kA = dec(g[0] * two(e[E4], 2.4f), isr);
    const float dc = g[1] * two(e[E5], 2.2f); env = 1; kE = dec(dc, isr);
    dr = g[2] * two(e[E6], 2.6f); warm = .2f * e[E7]; even = .70f * std::max(0.0f, 2.0f * e[E7] - 1.0f);
    sub = up(g[3], e[F7], 1.0f); sEnv = 1; nSub = (int)(.16f * dc / .15f * c.sr); kS = dec(.13f * dc / .15f, isr); dS = .05f * c.sr;
    /* IMPACT, KNOCK, CLICK and WARM: inside the driven body they drown, so what the right half adds goes on top of it */
    imp = g[4] * 1.1f * e[F1]; auto xt = [](float k, float a) { return a * std::max(0.0f, 2.0f * k - 1.0f); }; xI = xt(e[F1], .85f); xK = xt(e[F2], .80f); xC = xt(e[F3], 1.1f); iEnv = 1; kI = dec(.045f, isr); gNoise = std::sqrt(c.sr / 48000.0f) * .8f;
    knock = g[6] * 2.0f * e[F2]; kP = 1; kkP = dec(.009f, isr); kEnv = 1; kkE = dec(.022f, isr);
    click = g[7] * 2.0f * e[F3]; cEnv = 1; kC = dec(.003f, isr); room = up(g[5], e[F5], 3.0f);
    edge = 1.3f * two(e[F4], 2.0f); outG = 1.0f / std::tanh(edge * 1.35f);
    nEnd = (int)(.455f * std::max(.75f, dc / .15f) * c.sr); nFade = nEnd / 6;
    gI = gOf(210 * rt, isr); gI2 = gOf(45 * rt, isr); gC1 = gOf(500, isr); gC2 = gOf(2600, isr); gT = gOf(2200.0f + 9000.0f * e[F4], isr);
    /* in denser sounds the same right half of a knob would drown: more of it */
    if (kind == 1) { xC *= 2.4f; xI *= 1.3f; even *= 1.35f; sub = up(g[3], e[F7], 1.9f); }
    if (kind == 2) { xC *= 3.2f; xI *= 2.6f; xK *= 1.7f; even *= 1.9f; sub = up(g[3], e[F7], 2.6f); }
    nUp = (int)((kind == 3 ? .0030f : .0006f) / isr) + 1; zA = zE = rust = tube = grit = 0; lvl = 1;
    if (kind == 1) { zA = 450.0f * rt * two(e[E3], 1.6f); zE = 1; kZ = dec(.0045f * two(e[E4], 1.2f), isr); lvl = KL[1]; }
    if (kind == 2) { rust = .80f; rDr = 7.0f * two(e[E6], 3.0f); rEnv = 1; kRE = dec(dc * .9f, isr); gR1 = gOf(330 * rt, isr); gR2 = gOf(2400.0f * two(e[F4], 1.6f), isr); gGr = gOf(900, isr); r1.clear(); r2.clear(); ra.clear(); lvl = KL[2]; }
    if (kind == 3) { tube = .28f + .12f * e[E1]; tF = 172.0f * rt; tPh = 0; tE = 1; kTu = dec(.060f * two(e[E5], 1.4f), isr); lvl = KL[3]; }
    i1.clear(); i2.clear(); c1.clear(); c2.clear(); tone.clear(); aa.clear(); rng.s = 0x1234567u;
}
float KickV::tick(float &rm)
{
    if (!on) return 0;
    const float t = (float)n * isr;
    const float s = fsin(ph); ph += (f0 + A * eA + zA * zE) * isr; if (zE > 1e-5f) zE *= kZ; if (ph > 1) ph -= 1; eA *= kA;
    float y = aa.run(dr * (s * env + warm * env * env * env * s * s)); ex = even > 0 ? even * env * fsin(2.0f * ph) : 0.0f; env *= kE;
    if (n > nSub) sEnv *= kS;
    y += s * std::min((float)n / dS, 1.0f) * sEnv * sub;
    const float w = rng.bi() * gNoise;
    if (rust > 0) { grit += (w - grit) * gGr; const float q = ra.run(1.6f * std::sin(rDr * (s + .22f * std::min(1.0f, t / .006f)) * rEnv) + grit * 2.2f * rEnv * s); r1.run(q, gR1, 1.2f); r2.run(r1.hp + .5f * r1.bp, gR2, 1.41f); y *= .85f; ex += r2.lp * rust; rEnv *= kRE; }
    if (tE > 1e-4f && tube > 0) { ex += fsin(tPh) * tE * tube; tPh += tF * (1.0f + .25f * eA) * isr; if (tPh > 1) tPh -= 1; tE *= kTu; }
    if (iEnv > 1e-4f) { i1.run(w * 12.0f, gI, 1.0f); i2.run(i1.lp, gI2, 1.41f); const float z = std::tanh(i2.hp * iEnv); y += z * imp; ex += z * xI; iEnv *= kI; }
    if (kEnv > 1e-4f) { const float z = fsin(kPh) * kEnv; y += z * knock; ex += z * xK; kPh += (120.0f + 330.0f * kP) * kR * isr; kP *= kkP; kEnv *= kkE; }
    if (cEnv > 1e-4f) { c1.run(w * cEnv * 1.6f, gC1, 1.41f); c2.run(c1.hp, gC2, 1.41f); y += c2.lp * click * 1.6f; ex += (c2.lp + 1.4f * c2.bp) * xC * 1.6f; cEnv *= kC; }
    float rp = ramp01(n, nUp);
    if (n > nEnd - nFade) rp *= 1.0f - ramp01(n - (nEnd - nFade), nFade);
    y *= rp; ex *= rp;
    tone.run(y, gT, 1.41f); y = tone.lp;
    if (++n >= nEnd) on = false;
    (void)t;
    y *= vel; rm += y * room * lvl;
    const float o = std::tanh(edge * y) * outG + ex * vel;
    return kind == 2 ? 1.5f * std::tanh(o * .85f) : kind == 1 ? 2.4f * std::tanh(o * lvl / 2.4f) : o * lvl;
}

/* ------------------------------------------------------------------ FM */
float FmV::raw(float p, float mod) const
{
    float y = 0;
    for (int k = 0; k < 2; ++k) {
        if (g[k] < 1e-3f) continue;
        const float a = p * ra[k]; const float m = fsin(a + fb[k] * .15915494f * fsin(a)) + .45f * fsin(p * rb[k]);
        y += g[k] * fsin(p + I[k] * .15915494f * mod * m);
    }
    return y;
}
void FmV::start(const Common &c, const float *e, float v, float base, int degree, Rng &dr)
{
    const float dA = e[E7];
    const float sp = std::clamp(e[E1] + dr.bi() * .05f * dA, 0.0f, 1.0f) * 11.0f; const int i = std::min(10, (int)sp); float u = sp - (float)i; u = u * u * (3 - 2 * u);
    int d = degree + 100; const int oct = d / 5 - 20, st = SC[d % 5];
    f0 = base * std::pow(2.0f, (float)oct + ((float)st + dr.bi() * .12f * dA) / 12.0f);
    f0 = std::clamp(f0, 24.0f, 1400.0f);
    isr = c.isr; n = 0; on = true; vel = v; ph = 0; drive = 1.0f + 3.0f * e[E6];
    const float T = .05f * std::pow(16.0f, e[E4]) * std::pow(4.0f, (e[F4] - .5f) * 2.0f) * (1.0f + .25f * dr.bi() * dA);
    env = 1; kE = dec(T, isr); me = 1; const float md = std::max(.040f, T * mixf(SP[i][3], SP[i + 1][3], u)); kM = dec(md, isr); sEnv = 1; kS = dec(T * .8f, isr);
    drop = mixf(SP[i][5], SP[i + 1][5], u) / 12.0f; eD = 1; kD = dec(.034f, isr);
    sub = mixf(SP[i][6], SP[i + 1][6], u) * e[E5]; subR = f0 > 120 ? .5f : 1.0f;
    for (int k = 0; k < 2; ++k) {
        const float *s = SP[i + k]; g[k] = std::sqrt(k ? u : 1 - u); ra[k] = s[0]; rb[k] = s[1]; fb[k] = s[4];
        const float ix = mixf(SP[i][2], SP[i + 1][2], u) * (.35f + 1.5f * e[E3]) * (.7f + .3f * v);
        I[k] = std::min(ix, std::max(.4f, (3600.0f / f0 - 1.0f) / std::max(s[0], s[1] * .6f) - 1.0f));   /* the top sideband stays below ~3.6 kHz */
    }
    nA = (int)(std::max(std::clamp(.5f / f0, .0025f, .006f), .0025f * std::pow(80.0f, e[F2])) * c.sr) + 1; nM = std::max(nA * 8 / 5, (int)(.014f * c.sr));     /* the FM opens over 14 ms: at full depth from the first moment it ticks */ nH = (int)(.3f * e[F3] * e[F3] * c.sr) + (e[F2] > .01f ? nA : 0);
    gLp = gOf(3000.0f - 900.0f * e[E6], isr); gHp = gOf(52, isr); l1.clear(); l2.clear(); hp.clear(); aa.clear();
    /* every setting equally loud: the level of its first 120 ms, measured once with few samples (before it sounds) */
    float p = 0, en = 1, m = 1, sq = 0; const int N = 720; const float ds = .12f / N; const float ke = dec(T, ds), km = dec(md, ds);
    for (int k = 0; k < N; ++k) { p += f0 * ds; const float y = raw(p, m) * en + fsin(p * subR) * en * sub; const float z = y / (1.0f + std::fabs(y) * (drive - 1.0f) * .3f); sq += z * z; en *= ke; m *= km; }
    norm = .22f / std::max(.05f, std::sqrt(sq / N)) ;
}
float FmV::tick()
{
    if (!on) return 0;
    const float r = ramp01(n, nA), rm = ramp01(n, nM);
    const float y0 = raw(ph, me * rm) * env + fsin(ph * subR) * sEnv * sub;
    ph += f0 * (drop > 0 ? std::pow(2.0f, drop * eD) : 1.0f) * isr; if (ph > 16384.0f) ph -= 16384.0f;
    eD *= kD; me *= kM; if (eD < 1e-3f) drop = 0;
    if (n > nH) { env *= kE; sEnv *= kS; }
    float y = aa.run(y0 * r * drive) / drive * (1.0f + (drive - 1.0f) * .3f);
    l1.run(y, gLp, 1.8478f); l2.run(l1.lp, gLp, .7654f); hp.run(l2.lp, gHp, 1.41f);
    ++n; if (env < 2e-5f) on = false;
    return hp.hp * norm * (.35f + .65f * vel) * 1.15f;
}

/* ------------------------------------------------------------------ the other six */
void DrumV::start(const Common &c, int t, const float *e, float v, float kickHz, Rng &dr)
{
    track = t; const DP &d = DR[t - 1][choice(e[ENGINE], std::max(2, engineCount(t))) % 4]; const float dA = e[E7];
    auto two = [](float k, float o) { return std::pow(2.0f, (k - .5f) * o); };
    isr = c.isr; n = 0; on = true; vel = v; noiseK = std::sqrt(c.sr / 48000.0f);
    const float semi = std::round((e[F1] - .5f) * 24.0f) + dr.bi() * .25f * dA, col = two(e[E4], 2.0f) * (1.0f + .08f * dr.bi() * dA), dk = std::pow(4.0f, (e[F4] - .5f) * 2.0f) * (1.0f + .2f * dr.bi() * dA);
    f = (d.f < 0 ? -d.f * kickHz : d.f) * std::pow(2.0f, semi / 12.0f); chord = t == PERC && d.r == 1.0f && d.i > 1.0f;
    const bool metal = t == HATS || t == OPENHH || t == RIDE, clap = t == CLAP;
    bend = d.bend / 12.0f * 2.0f * e[E2]; eB = 1; kB = dec(d.bT, isr); fmR = d.r; fmI = (t == SNARE ? up(d.i, e[E5], 2.6f) : d.i * 2.0f * e[E5]) * (t == PERC || t == SNARE ? two(e[E4], 2.0f) : 1.0f) * .15915494f;
    tG = metal ? 0.0f : up(d.tG, e[E1], .8f); nG = up(d.nG, e[E3], t == PERC ? .9f : 1.2f); mG = metal ? up(d.mG, e[E1], 1.6f) : d.mG; if (metal && e[E1] > .5f) nG *= 1.0f - .8f * (2 * e[E1] - 1);
    if (clap) { nG = d.nG; mG = d.mG; }
    tE = nE = mE = sE = 1; kT = dec(d.tD * dk, isr); kN = dec(d.nD * dk * (t == PERC ? 1.0f + 5.0f * std::max(0.0f, 2.0f * e[E3] - 1.0f) : 1.0f), isr); kM = dec(d.mD * dk, isr); kSn = dec(.004f, isr); snap = metal || clap ? 0.0f : up(.25f, e[E2], 1.0f);
    bite = clap ? 0.0f : e[E2] > .5f ? (2 * e[E2] - 1) * 1.6f : (2 * e[E2] - 1) * .6f; bE = 1; kBi = dec(.007f, isr);     /* SNAP: the first milliseconds up or down, for every sound */
    /* sounds without a tone: PITCH moves their filters, RING (the clap: NOISE) makes these narrow or wide at the same loudness */
    const bool toneless = metal || clap || (t == PERC && d.tG < .2f); const float pf = toneless ? std::pow(2.0f, semi / 12.0f) : 1.0f, top = .42f * c.sr;
    const float ring = clap ? two(e[E3], 4.0f) : metal || t == SNARE || toneless ? two(e[E5], -5.0f) : 1.0f; qN = ring / d.nQ; cN = 1.0f / std::sqrt(ring); kMet = 1.1f * ring; cMet = std::sqrt(ring);
    gN = gOf(std::min(top, d.nF * col * pf * (clap ? two(e[E1], -1.0f) : 1.0f)), isr); gM = gOf(std::min(top, d.mF * col * pf), isr);
    gLp = gOf(std::min(top, d.lp * (metal ? std::max(1.0f, pf) : t == SNARE || t == PERC ? two(e[E4], 3.0f) : 1.0f)), isr); gHp = gOf(d.hp * (metal ? pf : 1.0f), isr);
    drive = 1.0f + 4.0f * e[E6]; gain = d.gain * (.3f + .7f * v) / (1.0f + .9f * e[E6]);
    nBurst = clap ? 2 + (int)std::lround(e[E5] * 2.0f * (float)(d.bu - 2)) : 0; bLen = clap ? (int)(d.bm * .001f * two(e[E2], 1.6f) * (1.0f + .1f * dr.bi() * dA) * c.sr) + 1 : 1;
    nA = (int)(std::max(clap || metal ? .0010f : .0014f, .0025f * std::pow(80.0f, e[F2]) * (e[F2] > .01f ? 1.0f : 0.0f)) * c.sr) + 1; nH = (int)(.3f * e[F3] * e[F3] * c.sr) + (e[F2] > .01f ? nA : 0);
    static const float M[6] = {1.0f, 1.342f, 1.2312f, 1.6532f, 1.9523f, 2.1523f};
    for (int i = 0; i < 6; ++i) { sq[i] = (float)i * .137f; sqF[i] = std::min(f * M[i] * (1.0f + (e[E5] - .5f) * .25f * (float)(i & 1)) * isr, .2f); }
    ph[0] = ph[1] = ph[2] = mph = 0; nf.clear(); mf.clear(); l1.clear(); l2.clear(); h1.clear(); aa.clear(); rng.s = dr.next() | 1u;
}
float DrumV::tick()
{
    if (!on) return 0;
    const float r = ramp01(n, nA); float y = 0;
    const float w = rng.bi() * noiseK;
    if (tG > 0 && tE > 1e-5f) {
        const float fr = f * (bend > 0 ? std::pow(2.0f, bend * eB) : 1.0f) * isr; eB *= kB; if (eB < 1e-3f) bend = 0;
        const float m = fsin(mph) * fmI * tE; mph += fr * fmR; mph -= std::floor(mph);
        y += fsin(ph[0] + m) * tE * tG; ph[0] += fr; ph[0] -= std::floor(ph[0]);
        if (chord) { y = .6f * y + .45f * tG * tE * (fsin(ph[1] + m) + fsin(ph[2] + m)); ph[1] += fr * 1.189207f; ph[2] += fr * 1.498307f; ph[1] -= std::floor(ph[1]); ph[2] -= std::floor(ph[2]); }
        if (snap > 0) { y += w * snap * sE * tG; sE *= kSn; }
    }
    float ne = nE;
    if (nBurst > 0) {   /* the clap: soft bursts (each its own ramp), then the tail */
        const int k = n / bLen, in = n % bLen; const int up = std::min(bLen / 5, (int)(.0012f / isr)) + 1;
        if (k < nBurst) { ne = ramp01(in, up) * std::exp(-4.0f * (float)in / (float)bLen); if (in > bLen - up) ne *= 1.0f - ramp01(in - (bLen - up), up); ne *= .8f; }
        else ne = nE * ramp01(n - nBurst * bLen, up);
        if (k >= nBurst && n > nBurst * bLen + nH) nE *= kN;
    } else if (n > nH) nE *= kN;
    if (nG > 0 && ne > 1e-5f) { nf.run(w, gN, qN); y += nf.bp * qN * cN * ne * nG * 1.4f; }
    if (mG > 0 && mE > 1e-5f) {
        float s = 0;
        for (int i = 0; i < 6; ++i) {   /* band-limited squares */
            float &p = sq[i]; const float dt = sqF[i]; float v = p < .5f ? 1.0f : -1.0f;
            auto blep = [dt](float x) { if (x < dt) { x /= dt; return x + x - x * x - 1.0f; } if (x > 1.0f - dt) { x = (x - 1.0f) / dt; return x * x + x + x + 1.0f; } return 0.0f; };
            v += blep(p); float q = p + .5f; q -= std::floor(q); v -= blep(q); s += v; p += dt; p -= std::floor(p);
        }
        mf.run(s * .22f, gM, kMet); y += mf.bp * cMet * mE * mG * 1.6f; if (n > nH) mE *= kM;
    }
    if (n > nH) tE *= kT;
    y = aa.run(y * r * drive);
    l1.run(y, gLp, 1.8478f); l2.run(l1.lp, gLp, .7654f); h1.run(l2.lp, gHp, 1.41f);
    ++n; if (std::max({tG > 0 ? tE : 0.0f, nE, mG > 0 ? mE : 0.0f}) < 2e-5f) on = false;
    const float bi = 1.0f + bite * bE; bE *= kBi;
    return h1.hp * gain * bi;
}

/* ------------------------------------------------------------------ the machine */
void Engine::prepare(double rate)
{
    c.sr = (float)rate; c.isr = 1.0f / c.sr; look = (int)std::lround(.0015 * rate);
    hall.prepare(c.sr, 1.8f); kroom.prepare(c.sr, .7f); rhall.prepare(c.sr, .8f);
    for (auto &d : dl) d.assign((size_t)(rate * 1.6) + 8, 0.0f);
    kd.assign((size_t)(rate * 1.2) + 8, 0.0f);
    for (auto &l : lim) l.assign((size_t)look + 1, 0.0f);
    need.assign((size_t)look + 2, 1.0f); mono.assign((size_t)look + 4, 0); box.assign((size_t)look + 1, 1.0f);
    hfC = gOf(5000, c.isr); kLp = 1.0f - std::exp(-2 * PI * 90 * c.isr);
    reset();
}
void Engine::reset()
{
    for (int t = 0; t < NTR; ++t) { ch[t] = Ch(); mtr[t] = 0; }
    hall.clear(); kroom.clear(); rhall.clear(); for (auto &d : dl) std::fill(d.begin(), d.end(), 0.0f); std::fill(kd.begin(), kd.end(), 0.0f);
    r1.clear(); r2.clear(); kr1.clear(); kr2.clear(); r3.clear(); rsat.clear(); duck = 1; duckN = -1; compE = compHp = 0; hfE = 0; pk = 0; lsum = 0; dChoice = -1; dX = 1;
    for (int i = 0; i < 2; ++i) { dlp[i] = dhp[i] = dcx[i] = dcy[i] = 0; hf[i].clear(); ms[i].clear(); dsat[i].clear(); std::fill(lim[i].begin(), lim[i].end(), 0.0f); for (float &x : k1[i]) x = 0; }
    std::fill(need.begin(), need.end(), 1.0f); std::fill(box.begin(), box.end(), 1.0f); avg = (double)box.size(); mh = mt = 0; ln = 0; nq = 0; rGate = 1; ctl = 0;
    for (int g = 0; g < NGP; ++g) G[g] = par[gp(g)];
}
float Engine::eff(int t, int p) const
{
    const int s = ch[t].stepNow;
    if (s >= 0 && lockable(p)) { const float l = proj.pat[ch[t].pn].lock[t][p][s]; if (!std::isnan(l)) return l; }
    return par[tp(t, p)];
}
static float rootHz(float v) { return 27.5f * std::pow(2.0f, std::round(v * 12.0f) / 12.0f); }
float Engine::keyHz() const { return rootHz(par[gp(KEY)]); }

void Engine::strike(int t, int step, float vel, int note)
{
    if (onlyTrack != 0 && !(onlyTrack & (1u << t)) && t != KICK) return;
    Ch &h = ch[t];
    float e[NTP]; h.stepNow = step; for (int p = 0; p < NTP; ++p) e[p] = eff(t, p);
    auto &old = h.s[(size_t)h.cur];
    old.dFade = -1.0f / (.006f * c.sr);                       /* the one before fades out under the new one */
    h.cur ^= 1; auto &s = h.s[(size_t)h.cur];
    s.fade = 1; s.dFade = 0; s.k.on = s.f.on = s.d.on = false;
    const float hz = t == KICK ? rootHz(e[E2]) : keyHz();      /* the kick's own note, with its automation; all others: KEY */
    if (t == KICK) { s.k.start(c, e, vel, hz); duckN = 0; duckFrom = duck; }
    else if (t == FM) {
        int deg = (int)std::lround(e[E2] * 14.0f) + (int)std::lround((e[F1] - .5f) * 10.0f);
        if (note >= 0) { const int st = note % 12, o = note / 12; int k = 0; for (int i = 0; i < 5; ++i) if (SC[i] <= st) k = i; deg = 5 * (o + 1) + k; }
        s.f.start(c, e, vel, hz * 2.0f, deg, rng);
    } else s.d.start(c, t, e, vel, hz, rng);
    if (t == HATS) for (int o = 0; o < NTR; ++o) if (o != HATS && par[tp(o, CHOKE)] >= .5f) for (auto &x : ch[o].s) if (x.dFade == 0) x.dFade = -1.0f / (.010f * c.sr);
    h.punch = 1; h.active = true; h.idle = 0;
    hits[t].fetch_add(1, std::memory_order_relaxed);
}
void Engine::hit(int t, float vel, int note, int) { const int keep = ch[t].stepNow; strike(t, -1, vel, note); if (keep >= 0) ch[t].stepNow = -1; }

const Pattern &Engine::patAt(long step, int &in, uint32_t &mask, int &idx, long &loop) const
{
    mask = 255; idx = curPat; auto fl = [](long a, long b) { return a >= 0 ? a / b : -((-a + b - 1) / b); };
    if (host) { idx = hostPat; in = hostStep(idx, step); loop = fl(step - shift[idx], std::max(1, proj.pat[idx].len)); return proj.pat[idx]; }
    if (songMode && !proj.song.parts.empty()) {
        const long total = (long)proj.song.bars() * 16; long s = total > 0 ? step % total : 0; if (s < 0) s += total;
        int inside = 0; const int pi = proj.song.at((int)(s / 128), inside); const Part &p = proj.song.parts[(size_t)std::max(0, pi)];
        idx = std::clamp(p.pat, 0, NPAT - 1); mask = p.on[std::clamp(inside, 0, 7)]; s = s % 128 + 128L * inside;
        in = (int)(s % std::max(1, proj.pat[idx].len)); loop = s / std::max(1, proj.pat[idx].len); return proj.pat[idx];
    }
    const int len = std::max(1, proj.pat[idx].len); long s = step % len; if (s < 0) s += len; in = (int)s; loop = fl(step, len); return proj.pat[idx];
}
bool Engine::fillRuns(long step) const { return par[gp(FILLNOW)] >= .5f || (par[gp(FILL)] > .01f && (step % 64 + 64) % 64 >= 56); }   /* the last half bar of every fourth, or the button */
void Engine::judge(long step, const Pattern &p, int idx, int in, long loop)
{
    if (judged == step && jPat == idx && jShift == shift[idx]) return;
    judged = step; jPat = idx; jShift = shift[idx];
    const bool song = !host && songMode && !proj.song.parts.empty(); const int key = song ? -2 : idx;
    if (fromPat != key) { fromPat = key; from = step; }
    trigs.run(p, in, loop, song ? loop == 0 : step >= from && step - from < p.len, fillRuns(step), [this](int c) { return host || rng.uni() * 100.0f < (float)c; }, plays);   /* a host rolls the chance itself */
}
void Engine::schedule(long step)
{
    int in = 0, idx = 0; uint32_t mask = 255; long loop = 0; const Pattern &p = patAt(step, in, mask, idx, loop);
    if (!loopSong && songMode && step >= (long)proj.song.bars() * 16) return;
    const double sw = (step & 1) ? par[gp(SWING)] * .5 : 0.0; const bool fz = fillRuns(step);
    /* the button alone plays the pattern's own FILL steps; a pattern without any gets a fill made up */
    const float fill = par[gp(FILLNOW)] >= .5f && par[gp(FILL)] < .6f && !p.has(C_FILL) ? .6f : par[gp(FILL)];
    if (host) for (int t = 0; t < NTR; ++t) { const Step &s = p.s[t][(in + p.len - 1) % std::max(1, p.len)]; if (s.vel && s.prob < 100 && hostAt[t] != step - 1) trigs.last[t] = false; }   /* its dice said no */
    judge(step, p, idx, in, loop);
    for (int t = 0; t < NTR; ++t) {
        ch[t].pn = idx;
        if (!(mask & (1u << t))) { if (ch[t].stepNow >= 0) ch[t].stepNow = in; continue; }
        ch[t].stepNow = in;
        if (host && p.s[t][in].vel != 0) continue;                               /* the host plays this one */
        const Step &s = p.s[t][in]; float v = (float)s.vel / 127.0f; int r = std::clamp((int)s.rat, 1, 4);
        if (s.vel == 0 && !(fz && t != KICK && t != RIDE && t != OPENHH && !p.empty() && rng.uni() < fill * (t == SNARE || t == PERC ? .7f : .35f))) continue;
        if (s.vel == 0) { v = .3f + .35f * rng.uni(); if (rng.uni() < fill * .3f) r = 2; }
        else if (!plays[t]) continue;
        for (int k = 0; k < r && nq < 96; ++k) q[nq++] = {(double)step + sw + (1.0 - sw) * k / r, t, in, v * (k ? .8f : 1.0f)};
    }
}
void Engine::hostHit(int pattern, int t, float vel)
{
    pattern = std::clamp(pattern, 0, NPAT - 1); hostPat = pattern;
    const Pattern &p = proj.pat[pattern]; const long step = (long)std::floor(pos + .06); const bool free = pos - (double)step > .06; int in = hostStep(pattern, step);
    if (p.s[t][in].vel == 0 && p.len > 16)          /* not where the pattern has it: the clip was moved by some bars */
        for (int b = 16; b < p.len; b += 16) { const int k = (in + b) % p.len; if (p.s[t][k].vel != 0) { shift[pattern] = (int)((step - k) % p.len); in = k; break; } }
    ch[t].pn = pattern; ch[t].stepNow = in;
    if (!free && p.s[t][in].vel != 0) { hostAt[t] = step; int i2 = 0, id = 0; uint32_t m = 0; long loop = 0; patAt(step, i2, m, id, loop); judge(step, p, pattern, in, loop); if (!plays[t]) return; }
    const double sw = free ? pos - (double)step : (step & 1) ? par[gp(SWING)] * .5 : 0.0; const int r = std::clamp((int)p.s[t][in].rat, 1, 4);
    for (int k = 0; k < r && nq < 96; ++k) q[nq++] = {(double)step + sw + (1.0 - sw) * k / r, t, in, vel * (k ? .8f : 1.0f)};
}
void Engine::control()   /* every 16 samples: the knobs, smoothed */
{
    const float a = 1.0f - std::exp(-16.0f * c.isr / .012f), b = 1.0f - std::exp(-16.0f * c.isr / .25f);
    for (int g = 0; g < NGP; ++g) dG[g] = (par[gp(g)] - G[g]) * (g == HSIZE ? b : a) / 16.0f;
    bool solo = false; for (int t = 0; t < NTR; ++t) solo |= par[tp(t, SOLO)] >= .5f;
    for (int t = 0; t < NTR; ++t) {
        Ch &h = ch[t];
        bool m = par[tp(t, MUTE)] >= .5f || (solo && par[tp(t, SOLO)] < .5f) || (onlyTrack != 0 && !(onlyTrack & (1u << t)));
        const float a16 = a / 16.0f; h.d[0] = ((m ? 0.0f : levelGain(eff(t, LEVEL))) - h.lv) * a16;
        const float pan = eff(t, PAN); h.d[1] = (std::cos(pan * PI * .5f) * 1.41421f - h.pl) * a16; h.d[2] = (std::sin(pan * PI * .5f) * 1.41421f - h.pr) * a16;
        h.d[3] = (eff(t, HALL) * eff(t, HALL) * .9f - h.sh) * a16; h.d[4] = (eff(t, DLY) * eff(t, DLY) * .9f - h.sd) * a16;
        h.d[5] = (par[tp(t, PUMPA)] * 2.0f * par[gp(PUMP)] - h.pu) * a16;
        if (t != KICK) {
            const float cut = eff(t, F5); cutNow[t].store(cut, std::memory_order_relaxed); h.gT = gOf(40.0f * std::pow(450.0f, cut), c.isr); h.kT = 2.0f / (1.0f + 11.0f * eff(t, F6) * eff(t, F6));
            const int o = choice(par[tp(t, OPT)], 3); h.o = o;
            if (h.g == 0) { h.g = h.gT; h.k = h.kT; }
        }
    }
    static const float RS[3] = {.6f, 1.0f, 1.35f}; const int room = choice(par[gp(ROOM)], 3); roomSz += ((.55f + .45f * G[HSIZE] / .5f * .5f + .1f) * RS[room] - roomSz) * b;
    hall.flush(); kroom.flush(); rhall.flush();
}
void Engine::render(float *L, float *R, float *const *outs, int n)
{
    if (playing && !ran) { trigs.clear(); judged = LONG_MIN; fromPat = -1; } ran = playing;
    /* nothing plays and everything has rung out: no work at all */
    bool any = playing; for (auto &x : ch) any |= x.active;
    if (any || lsum > 1e-11f) rest = 0; else rest = std::min(rest + n, 1 << 28);
    if (rest > (int)c.sr * 3) { std::fill(L, L + n, 0.0f); std::fill(R, R + n, 0.0f); if (outs != nullptr) for (int k = 0; k < NTR * 2; ++k) if (outs[k] != nullptr) std::fill(outs[k], outs[k] + n, 0.0f); peak.store(0); for (auto &m : meter) m.store(0); return; }
    const double inc = bpm / 60.0 * 4.0 * (double)c.isr;
    const float ceil = par[gp(SAFE)] >= .5f ? .70795f : .966f;
    const float stepS = (float)(60.0 / bpm / 4.0) * c.sr;
    const float dTimes[3] = {2.0f, 3.0f, 4.0f}; const int dc = choice(par[gp(DTIME)], 3);
    const float want = std::min(dTimes[dc] * stepS, (float)dl[0].size() - 4.0f);
    const float kr = par[tp(KICK, F6)], kopt = (float)choice(par[tp(KICK, OPT)], 3);
    const float roomT = (.18f + .5f * kr) * (1.0f + .45f * kopt), roomSize = std::clamp(.22f + .12f * kopt, .1f, .7f), roomDamp = 900.0f - 200.0f * kopt;
    const float ka = 1.0f - std::exp(-c.isr / .010f), krl = 1.0f - std::exp(-c.isr / .130f);
    const float g95 = gOf(95, c.isr), g28 = gOf(28, c.isr), g170 = gOf(170, c.isr), g240 = gOf(200.0f + 60.0f * kopt, c.isr), g50 = gOf(50, c.isr); const float kPun = dec(.020f, c.isr), sm = 1.0f - std::exp(-c.isr / .006f);
    const int nDuck = (int)(.004f * c.sr);
    for (int i = 0; i < n; ++i) {
        if (ctl-- <= 0) { control(); ctl = 15; }
        for (int g = 0; g < NGP; ++g) G[g] += dG[g];
        if (playing) {
            if (!seqMute) {
                while ((double)nextStep <= pos + 1e-9) { schedule(nextStep); ++nextStep; }
                swallow();
            }
            pos += inc;
        }
        /* the pump: down over 4 ms (never a jump: that was the click), held, then up */
        if (duckN >= 0) {
            const float t = (float)duckN * c.isr;
            if (duckN < nDuck) duck = duckFrom * (1.0f - ramp01(duckN, nDuck));
            else { const float x = std::clamp((t - .05f) / .33f, 0.0f, 1.0f); duck = x * std::sqrt(x); }
            if (++duckN > (int)(.4f * c.sr)) { duckN = -1; duck = 1; }
        }
        float l = 0, r = 0, sh = 0, sd = 0, kickOut = 0;
        for (int t = 0; t < NTR; ++t) {
            Ch &h = ch[t]; float ol = 0, or_ = 0;
            h.lv += h.d[0]; h.pl += h.d[1]; h.pr += h.d[2]; h.sh += h.d[3]; h.sd += h.d[4]; h.pu += h.d[5];
            if (h.active) {
                float x = 0, room = 0; bool any = false;
                for (auto &s : h.s) {
                    if (s.fade <= 0) continue;
                    float y = t == KICK ? s.k.tick(room) : t == FM ? s.f.tick() : s.d.tick();
                    any |= t == KICK ? s.k.on : t == FM ? s.f.on : s.d.on;
                    if (s.dFade != 0) { y *= s.fade * s.fade * (3 - 2 * s.fade); s.fade += s.dFade; if (s.fade <= 0) { s.fade = 0; s.k.on = s.f.on = s.d.on = false; } }
                    x += y;
                }
                if (t == KICK) {
                    float a = 0, b = 0; kr1.run(room, g240, 1.41f); kroom.run(kr1.lp, roomT, roomDamp, a, b, roomSize, .018f); kr2.run(a + b, g50, 1.41f); x = (x + kr2.hp * .14f) * .80f;
                } else {
                    h.g += (h.gT - h.g) * sm; h.k += (h.kT - h.k) * sm; for (int j = 0; j < 3; ++j) h.w[j] += ((j == h.o ? 1.0f : 0.0f) - h.w[j]) * sm;
                    h.svf.run(x, h.g, h.k); x = h.w[0] * h.svf.lp + h.w[1] * h.svf.bp * h.k + h.w[2] * h.svf.hp;
                }
                x *= 1.0f + G[PUNCH] * (t == KICK ? .45f : .9f) * h.punch * 1.0f; h.punch *= kPun;
                x *= h.lv; if (t == KICK) kickOut = x;
                const float pd = std::min(h.pu, 1.0f); x *= 1.0f - pd * (1.0f - duck);
                ol = x * h.pl; or_ = x * h.pr; sh += x * h.sh; sd += x * h.sd;
                const float m = std::fabs(x); if (m > mtr[t]) mtr[t] = m;
                if (any) h.idle = 0; else if (++h.idle > (int)c.sr * 2) { h.active = false; h.svf.clear(); }
            }
            if (outs != nullptr && par[tp(t, OUTP)] >= .5f && outs[t * 2] != nullptr) { outs[t * 2][i] = ol; outs[t * 2 + 1][i] = or_; }
            else { if (outs != nullptr && outs[t * 2] != nullptr) outs[t * 2][i] = outs[t * 2 + 1][i] = 0; l += ol; r += or_; }
        }
        /* RUMBLE: the kick again two and three sixteenths later, through a dark hall, pressed, breathing against the kick */
        {
            const float ru = par[tp(KICK, F8)] * RU[choice(par[tp(KICK, ENGINE)], 4)]; rDrive += (ru - rDrive) * ka * .2f;
            kd[(size_t)kw] = kickOut; const int kn = (int)kd.size(); auto tap = [&](float s) { int k = kw - (int)std::min(s * stepS, (float)kn - 2.0f); if (k < 0) k += kn; return kd[(size_t)k]; };
            const float in = kickOut * .8f + tap(2) * .4f + tap(3) * .8f; if (++kw >= kn) kw = 0;
            float a = 0, b = 0; rhall.run(in, 1.5f, 160.0f, a, b, .7f, .004f);
            r1.run((a + b) * 3.2f, g95, 1.0f); r2.run(r1.lp, g28, 1.41f); const float y = rsat.run(r2.hp); r3.run(y, g170, 1.41f);
            const float fr = (float)(pos - std::floor(pos)), gt = playing ? .45f + .55f * std::exp(-fr / .9f) : 1.0f; rGate += (gt - rGate) * ka * .5f;
            const float x = r3.lp * rDrive * rDrive * 1.1f * rGate * duck; if (onlyTrack == 0 || (onlyTrack & 1u)) { l += x; r += x; }
        }
        /* DELAY: in time, dark, a little dirt in the loop; a new time fades over */
        {
            if (dChoice < 0) { dT[0] = dT[1] = want; dChoice = 0; dX = 1; }
            if (std::fabs(dT[dSel] - want) > 1.0f && dX >= 1) { dSel ^= 1; dT[dSel] = want; dX = 0; }
            if (dX < 1) dX = std::min(1.0f, dX + c.isr / .05f);
            const int dn = (int)dl[0].size(); float w[2];
            for (int k = 0; k < 2; ++k) {
                auto rd = [&](float d) { float q0 = (float)dw - d; if (q0 < 0) q0 += (float)dn; const int i0 = (int)q0; const float fr = q0 - (float)i0; return mixf(dl[k][(size_t)(i0 % dn)], dl[k][(size_t)((i0 + 1) % dn)], fr); };
                w[k] = rd(dT[dSel]) * dX + (dX < 1 ? rd(dT[dSel ^ 1]) * (1 - dX) : 0);
            }
            const float kl = 1.0f - std::exp(-2 * PI * (G[DARK] < .6f ? mixf(9000.0f, 2620.0f, G[DARK] / .6f) : mixf(2620.0f, 500.0f, (G[DARK] - .6f) / .4f)) * c.isr), kh = 2 * PI * 180 * c.isr, fb = G[DFEED] * .86f, dd = 1.0f + 3.0f * G[DDIRT] + 24.0f * std::max(0.0f, G[DDIRT] - .3f);
            float wr[2] = {sd + w[1] * fb, w[0] * fb};   /* ping-pong */
            for (int k = 0; k < 2; ++k) { dlp[k] += (wr[k] - dlp[k]) * kl; dhp[k] += (dlp[k] - dhp[k]) * kh; dl[k][(size_t)dw] = dsat[k].run((dlp[k] - dhp[k]) * dd) / dd + 1e-20f; }
            if (++dw >= dn) dw = 0;
            const float mid = (w[0] + w[1]) * .5f, sid = (w[0] - w[1]) * G[DWIDTH]; const float p = 1.0f - .8f * std::min(1.0f, 1.2f * G[PUMP]) * (1.0f - duck);
            l += (mid + sid) * p; r += (mid - sid) * p; sh += mid * .25f;
        }
        {
            const int room = choice(par[gp(ROOM)], 3); static const float RT[3] = {.6f, 1.0f, 1.35f};
            float a = 0, b = 0; hall.run(sh, .4f * std::pow(12.0f, G[HDECAY]) * RT[room], G[DARK] < .6f ? mixf(9000.0f, 3380.0f, G[DARK] / .6f) : mixf(3380.0f, 900.0f, (G[DARK] - .6f) / .4f), a, b, std::clamp(roomSz, .3f, 1.75f), .012f + .02f * G[HSIZE]);
            const float p = 1.0f - .85f * std::min(1.0f, 1.2f * G[PUMP]) * (1.0f - duck); l += a * p * 1.5f; r += b * p * 1.5f;
        }
        /* the sum: GLUE (listens above 90 Hz, the kick does not shake it), MASS, LEVEL */
        {
            const float m = (l + r) * .5f; compHp += (m - compHp) * kLp; const float d = std::fabs(m - compHp); compE += (d - compE) * (d > compE ? ka : krl);
            const float th = .30f - .24f * G[GLUE]; const float gr = compE > th ? std::pow(th / compE, .55f * std::min(1.0f, G[GLUE] * 2.0f)) : 1.0f; const float mk = 1.0f + .35f * G[GLUE]; l *= gr * mk; r *= gr * mk;
            const float dr = .30f + 1.5f * G[MASS] * G[MASS] + .4f * G[MASS], no = 1.0f / std::tanh(dr), lv = levelGain(G[MASTER]);
            l = ms[0].run(l * .60f * dr) * no * lv * .90f; r = ms[1].run(r * .60f * dr) * no * lv * .90f;
        }
        /* clean: no DC, no broken numbers; EAR SAFE holds shrill highs down */
        float o[2] = {l, r};
        for (int k = 0; k < 2; ++k) { if (!std::isfinite(o[k])) { o[k] = 0; reset(); } const float y = o[k] - dcx[k] + (1.0f - 2 * PI * 5 * c.isr) * dcy[k]; dcx[k] = o[k]; dcy[k] = y; o[k] = y; }
        hf[0].run(o[0], hfC, 1.41f); hf[1].run(o[1], hfC, 1.41f);
        { const float e = std::max(std::fabs(hf[0].hp), std::fabs(hf[1].hp)); hfE += (e - hfE) * (e > hfE ? ka : krl); const float t = par[gp(SAFE)] >= .5f && hfE > .11f ? .11f / hfE : 1.0f; hfG += (t - hfG) * ka; o[0] -= hf[0].hp * (1 - hfG); o[1] -= hf[1].hp * (1 - hfG); }
        /* the limiter: it sees the peak 1.5 ms before it comes (a minimum over the window, then its mean: never over, never a jump) */
        {
            const int N = look + 1; const float p = std::max(std::fabs(o[0]), std::fabs(o[1])), g = p > ceil ? ceil / p : 1.0f;
            const int M = (int)mono.size(), at = (int)(ln % (long)need.size()); need[(size_t)at] = g;
            auto val = [&](int idx) { return need[(size_t)idx]; };
            while (mt != mh && val(mono[(size_t)((mt + M - 1) % M)]) >= g) mt = (mt + M - 1) % M;
            mono[(size_t)mt] = at; mt = (mt + 1) % M;
            const int out = (int)((ln + 1) % (long)need.size()); const float mn = val(mono[(size_t)mh]); if (mono[(size_t)mh] == out) mh = (mh + 1) % M;
            const size_t bi = (size_t)(ln % (long)box.size()); avg += (double)mn - box[bi]; box[bi] = mn; const float gg = (float)(avg / (double)box.size());
            const size_t li = (size_t)(ln % (long)N); const size_t ri = (size_t)((ln + 1) % (long)N);
            lim[0][li] = o[0]; lim[1][li] = o[1]; o[0] = std::clamp(lim[0][ri] * gg, -ceil, ceil); o[1] = std::clamp(lim[1][ri] * gg, -ceil, ceil); ++ln;
            if (ln % 48000 == 0) { double s = 0; for (float x : box) s += x; avg = s; }
        }
        L[i] = o[0]; R[i] = o[1]; pk = std::max(pk, std::max(std::fabs(o[0]), std::fabs(o[1])));
        { float z = 0; for (int k = 0; k < 2; ++k) { k1[k][0] += (o[k] - k1[k][0]) * kLp * .45f; const float y = o[k] - k1[k][0]; z += y * y; } lsum += (z - lsum) * (c.isr / 1.2f); }
    }
    for (int t = 0; t < NTR; ++t) { meter[t].store(mtr[t], std::memory_order_relaxed); mtr[t] *= std::exp(-(float)n * c.isr / .12f); }
    peak.store(pk); pk *= std::exp(-(float)n * c.isr / 1.5f); lufs.store(-.691f + 10.0f * std::log10(lsum + 1e-9f));
}
}
