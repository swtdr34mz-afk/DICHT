/* SPDX-License-Identifier: MPL-2.0 */
/* The engine's tests. First of all: NOTHING CLICKS, in no setting. */
#include "../dsp/Engine.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
using namespace dt;
static int bad = 0;
static void ok(bool c, const char *what, double v = 0, double w = 0) { printf("%s %s (%.2f, %.2f)\n", c ? "ok  " : "FAIL", what, v, w); if (!c) ++bad; }
static float hf(const std::vector<float> &x, int a, int b, float sr)   /* the loudest above 6 kHz, 24 dB/oct */
{
    Svf s1, s2; const float g = std::tan(3.14159f * 6000.0f / sr); float m = 0;
    for (int i = std::max(0, a - 2000); i < b && i < (int)x.size(); ++i) { s1.run(x[(size_t)i], g, 1.8478f); s2.run(s1.hp, g, .7654f); if (i >= a) m = std::max(m, std::fabs(s2.hp)); }
    return m;
}
static float pk(const std::vector<float> &x) { float m = 0; for (float v : x) m = std::max(m, std::fabs(v)); return m; }
static double dB(double x) { return 20 * std::log10(x + 1e-9); }
struct Rig {
    std::unique_ptr<Engine> e = std::make_unique<Engine>(); float sr; std::vector<float> l, r;
    explicit Rig(float rate = 48000, int k = 3) : sr(rate) { e->prepare(rate); kit(k, e->par, e->proj); e->reset(); e->bpm = 127; }
    void run(double sec, int block = 128, const std::function<void(int)> &each = {}) { int n = (int)(sec * sr); while (n > 0) { const int m = std::min(block, n); const size_t o = l.size(); l.resize(o + (size_t)m); r.resize(o + (size_t)m); if (each) each((int)o); e->render(&l[o], &r[o], nullptr, m); n -= m; } }
    float &p(int t, int k) { return e->par[tp(t, k)]; }
};
static void dry(Rig &g) { for (int t = 0; t < NTR; ++t) { g.p(t, HALL) = g.p(t, DLY) = 0; } g.p(KICK, F8) = 0; g.e->par[gp(MASS)] = 0; g.e->par[gp(GLUE)] = 0; g.e->par[gp(PUNCH)] = 0; g.e->par[gp(PUMP)] = 0; g.e->reset(); }

int main()
{
    Rng rn; rn.s = 77;
    /* 1 the attack of FM in 400 random settings */
    { double worst = -99; for (int i = 0; i < 400; ++i) { Rig g; for (int k = E1; k <= E7; ++k) g.p(FM, k) = rn.uni(); g.p(FM, F1) = rn.uni(); dry(g); g.run(.02); const int a = (int)g.l.size(); g.e->hit(FM, .3f + .7f * rn.uni()); g.run(.25); worst = std::max(worst, dB(hf(g.l, a, a + 480, g.sr) / pk(g.l))); }
      ok(worst < -24, "FM: no click at the attack, 400 random settings [dB]", worst, -24); }
    /* 1b the TICK in the mids (heard 22.12. on WOOD): 1.2 kHz and up must not flash in the first 12 ms and be gone 30 ms later */
    { auto tick = [&](const float *e, double &lvl, double &fall) { Common c; Rng d; FmV v; v.start(c, e, 1, 65.4f, (int)std::lround(e[E2] * 14), d); Svf a, b; const float g = std::tan(3.14159f * 1200 / 48000); double m1 = 0, m2 = 0, p = 0; for (int i = 0; i < 9600; ++i) { const float x = v.tick(); a.run(x, g, 1.8478f); b.run(a.hp, g, .7654f); const double h = std::fabs(b.hp); p = std::max(p, (double)std::fabs(x)); if (i < 576) m1 = std::max(m1, h); if (i > 1200 && i < 2160) m2 = std::max(m2, h); } lvl = dB(m1 / p); fall = dB((m1 + 1e-7) / (m2 + 1e-7)); };
      float e[NTP]; for (int i = 0; i < NTP; ++i) e[i] = info(tp(FM, i)).def; e[E2] = .4f; e[E7] = 0; double wf = -99, wl = -99, l, f; for (int i = 0; i <= 44; ++i) { e[E1] = (float)i / 44; tick(e, l, f); if (l > -30) wf = std::max(wf, f); wl = std::max(wl, l); } ok(wf < 8 && wl < -11, "FM: no tick along the whole SPOT knob [falls dB, level dB]", wf, wl);
      int n = 0; for (int i = 0; i < 2000; ++i) { for (int k = E1; k <= E7; ++k) e[k] = rn.uni(); tick(e, l, f); n += l > -26 && f > 14; } ok(n < 10, "FM: ticks in 2000 random settings", n, 10); }
    /* 2 tonal drums without their noise */
    { double worst = -99; for (int i = 0; i < 300; ++i) { Rig g; const int t = i & 1 ? PERC : SNARE; g.p(t, E1) = .3f + .7f * rn.uni(); g.p(t, E2) = 0; g.p(t, E3) = 0; g.p(t, E5) = rn.uni() * .6f; g.p(t, E6) = rn.uni(); g.p(t, F1) = rn.uni(); g.p(t, F4) = rn.uni(); g.p(t, ENGINE) = t == PERC ? (float)(rn.next() % 3) / 3.0f : 0; dry(g); g.run(.02); const int a = (int)g.l.size(); g.e->hit(t, 1); g.run(.2); worst = std::max(worst, dB(hf(g.l, a, a + 480, g.sr) / pk(g.l))); }
      ok(worst < -20, "PERC, SNARE: no click at the attack (tone alone) [dB]", worst, -20); }
    /* 3 every track starts at zero */
    for (int t = 0; t < NTR; ++t) { double worst = 0; for (int i = 0; i < 60; ++i) { Rig g; for (int k = F1; k <= E7; ++k) if (k != F5) g.p(t, k) = rn.uni(); dry(g); g.e->hit(t, 1); g.run(.3); const int L = g.e->latency(); float m = 0; for (int k = 0; k < L + 5; ++k) m = std::max(m, std::fabs(g.l[(size_t)k])); worst = std::max(worst, (double)m / (pk(g.l) + 1e-6)); } ok(worst < .12, TRACK[t], worst, .12); }
    /* 4 THE PUMP: a long FM tone under a silent kick must not jump */
    { double worst = -99; for (int i = 0; i < 40; ++i) { Rig g; dry(g); g.e->par[gp(PUMP)] = 1; g.p(FM, PUMPA) = 1; g.p(KICK, LEVEL) = 0; g.p(FM, E1) = (float)i / 39; g.p(FM, E4) = 1; g.p(FM, F4) = 1; g.p(FM, E3) = .2f; g.e->reset(); g.e->hit(FM, 1); g.run(.4 + .01 * rn.uni()); const int a = (int)g.l.size(); g.e->hit(KICK, 1); g.run(.1); worst = std::max(worst, dB(hf(g.l, a, a + 1200, g.sr) / pk(g.l)) - std::max(-60.0, dB(hf(g.l, a - 3000, a, g.sr) / pk(g.l)))); }
      ok(worst < 8, "PUMP: no click where the kick pushes the tail down [dB over the tone itself]", worst, 8); }
    /* 5 struck again while it sounds, ratchets */
    { double worst = -99; for (int i = 0; i < 60; ++i) { Rig g; dry(g); g.p(FM, E1) = 0; g.p(FM, E2) = 0; g.p(FM, E3) = .1f; g.p(FM, E4) = .9f; g.p(FM, E6) = 0; g.e->hit(FM, 1); g.run(.1 + .05 * rn.uni()); const int a = (int)g.l.size(); g.e->hit(FM, .8f); g.run(.1); worst = std::max(worst, dB(hf(g.l, a, a + 1200, g.sr) / pk(g.l))); } ok(worst < -45, "FM: struck again, the old one fades [dB]", worst, -45); }
    /* 6 knobs thrown about while a tone sounds */
    { Rig g; dry(g); g.p(FM, E1) = 0; g.p(FM, E3) = 0; g.p(FM, E4) = 1; g.p(FM, F4) = 1; g.p(FM, E6) = 0; g.e->hit(FM, 1); g.run(.3); const int a = (int)g.l.size(); g.run(1.0, 480, [&](int) { g.p(FM, LEVEL) = .3f + .6f * rn.uni(); g.p(FM, PAN) = rn.uni(); g.p(FM, F5) = .4f + .6f * rn.uni(); g.p(FM, HALL) = rn.uni(); g.p(FM, DLY) = rn.uni(); g.p(FM, OPT) = (float)(rn.next() % 3) * .5f; g.e->par[gp(MASTER)] = .5f + .4f * rn.uni(); g.e->par[gp(MASS)] = rn.uni(); g.e->par[gp(HSIZE)] = rn.uni(); g.e->par[gp(DTIME)] = (float)(rn.next() % 3) * .5f; g.e->par[gp(DFEED)] = rn.uni(); });
      const double v = dB(hf(g.l, a, a + 40000, g.sr) / pk(g.l)); ok(v < -45, "knobs thrown about: no crackle [dB]", v, -45); }
    /* 7 mute, solo and start/stop in the middle of a tone */
    { Rig g; dry(g); g.p(FM, E1) = 0; g.p(FM, E3) = 0; g.p(FM, E4) = 1; g.p(FM, F4) = 1; g.p(FM, E6) = 0; g.e->hit(FM, 1); g.run(.3); const int a = (int)g.l.size(); for (int i = 0; i < 10; ++i) { g.p(FM, MUTE) = (i & 1) ? 0.0f : 1.0f; g.run(.05); } const double v = dB(hf(g.l, a, a + 20000, g.sr) / pk(g.l)); ok(v < -45, "mute: no click [dB]", v, -45); }
    /* 8 anything goes: finite, below the ceiling, three rates, odd blocks */
    { float m = 0; bool fin = true; const float rates[3] = {44100, 48000, 96000}; for (int i = 0; i < 90; ++i) { Rig g(rates[i % 3], i % 3); for (int k = 0; k < NP; ++k) if (k != gp(SAFE)) g.e->par[k] = rn.uni(); g.e->par[gp(SAFE)] = 1; for (int t = 0; t < NTR; ++t) g.p(t, MUTE) = g.p(t, SOLO) = 0; g.e->reset(); g.e->playing = true; g.e->curPat = 2; g.e->bpm = 90 + 100 * rn.uni(); g.run(1.5, 1 + (int)(rn.next() % 700)); for (float x : g.l) { fin &= std::isfinite(x); m = std::max(m, std::fabs(x)); } } ok(fin && m <= .7085f, "90 random machines: finite, never above -3 dBFS", m, .708); }
    /* 9 the sequencer */
    { Rig g; auto &p = g.e->proj.pat[0]; p.clear(); p.len = 12; p.s[FM][3].vel = 100; p.s[FM][3].rat = 3; p.s[PERC][5].vel = 100; p.s[PERC][5].prob = 0; p.s[SNARE][11].vel = 100; g.e->playing = true; g.run(60.0 / 127 / 4 * 36 - .001); ok(g.e->hits[FM] == 9 && g.e->hits[PERC] == 0 && g.e->hits[SNARE] == 3, "length 12, ratchet 3, chance 0", (double)g.e->hits[FM], 9); }
    { Rig g(48000, 0); g.e->songMode = true; g.e->playing = true; g.e->locate(0); const double bar = 240.0 / 127; g.run(bar * 2); const int s0 = (int)g.e->hits[SNARE].load(), k0 = (int)g.e->hits[KICK].load(); g.e->locate(64 * 16.0); g.run(bar * 2); ok(s0 == 0 && k0 == 8 && g.e->hits[KICK] == 8, "the song's parts mute their tracks", k0, (double)g.e->hits[KICK]); }
    { Rig g; auto &p = g.e->proj.pat[0]; p.clear(); p.s[FM][0].vel = p.s[FM][8].vel = 100; p.lock[FM][LEVEL][8] = 0; p.lock[FM][LEVEL][9] = 0; g.p(FM, E4) = 0; g.p(FM, HALL) = 0; g.p(KICK, F8) = 0; g.e->reset(); g.e->playing = true; g.run(1.05); float a = 0, b = 0; for (int i = 0; i < 4800; ++i) a = std::max(a, std::fabs(g.l[(size_t)i])); const int o = (int)(8 * 60.0 / 127 / 4 * 48000) + 1500; for (int i = 0; i < 1500; ++i) b = std::max(b, std::fabs(g.l[(size_t)(o + i)])); ok(b < a * .08f, "a lock on LEVEL silences its step", b, a); }
    /* 9b jumping between parts with the same pattern must sound exactly like not jumping: no hit lost, doubled or late */
    for (int bad1 = 0; bad1 < 2; ++bad1) { Rig g(48000, 0), w(48000, 0); for (Rig *x : {&g, &w}) { auto &pj = x->e->proj; pj.song.parts.assign(4, Part()); auto &q = pj.pat[0]; q.clear(); q.len = 16; for (int t = 0; t < NTR; ++t) for (int i = 0; i < 16; ++i) if ((i + t) % 3 == 0) { q.s[t][i].vel = 100; q.s[t][i].prob = 100; q.s[t][i].rat = (uint8_t)(1 + (i + t) % 4); } x->e->par[gp(SWING)] = .8f; x->e->par[gp(FILL)] = 0; x->e->reset(); x->e->songMode = x->e->playing = true; }
      const int go[8] = {2, 1, 3, 0, 0, 3, 1, 2}; int k = 0; for (int i = 0; i < 400; ++i) { if (i % 7 == 3) { const double to = 256.0 * go[k++ % 8]; if (bad1) g.e->locate(to + std::fmod(g.e->pos, 128.0)); else g.e->jump(to); } g.run(.0137); w.run(.0137); }
      double d = 0; for (size_t i = 0; i < g.l.size(); ++i) d = std::max(d, (double)std::fabs(g.l[i] - w.l[i])); int h = 0; for (int t = 0; t < NTR; ++t) h += std::abs((int)g.e->hits[t].load() - (int)w.e->hits[t].load());
      if (bad1) ok(h > 0, "(counter-check: the plain way loses hits)", h, 1); else ok(h == 0 && d < 1e-3, "57 jumps between parts: every hit there, the sound the same", h, d); }
    /* 9c TUNE must be heard on small speakers too: the kick above 90 Hz follows the note (the tail alone gave 1.2) */
    { double cen[2]; for (int k = 0; k < 2; ++k) { Engine e; e.prepare(48000); kit(0, e.par, e.proj); e.par[tp(KICK, E2)] = (float)k; e.reset(); e.playing = false; std::vector<float> l(24064), r(24064); e.hit(KICK, .9f); for (int i = 0; i < 24000; i += 256) e.render(&l[(size_t)i], &r[(size_t)i], nullptr, 256);
        double num = 0, den = 0; for (double f = 90; f < 900; f *= 1.02) { double a = 0, b = 0; for (int i = 0; i < 24000; i += 4) { a += l[(size_t)i] * std::cos(6.283185307 * f * i / 48000); b += l[(size_t)i] * std::sin(6.283185307 * f * i / 48000); } const double p = (a * a + b * b) * f; num += p * std::log2(f); den += p; } cen[k] = num / den; }
      const double semis = 12 * (cen[1] - cen[0]); ok(semis > 3, "TUNE moves the kick above 90 Hz, semitones (tail only: 1.2)", semis, 3); }
    /* 9d the kick's TUNE moves the kick alone; KEY moves FM and PERC and not the kick; the kick's TUNE lane is played */
    { auto play = [](int only, float tune, float key, bool lane) { Rig g(48000, 0); auto &e = *g.e; e.par[tp(KICK, E2)] = tune; e.par[gp(KEY)] = key; for (int t = 1; t < NTR; ++t) e.par[tp(t, E7)] = 0; e.onlyTrack = 1u << only; e.curPat = 2; for (int s = 0; s < 16; s += 4) e.proj.pat[2].s[only][s].vel = 100; if (lane) for (int s = 0; s < 16; ++s) e.proj.pat[2].lock[KICK][E2][s] = 1; e.reset(); e.playing = true; e.songMode = false; g.run(2); return g.l; };
      auto diff = [](const std::vector<float> &a, const std::vector<float> &b) { double d = 0; for (size_t i = 0; i < a.size(); ++i) d = std::max(d, (double)std::fabs(a[i] - b[i])); return d; };
      double still = 0; for (int t = 1; t < NTR; ++t) still = std::max(still, diff(play(t, 0, .25f, false), play(t, 1, .25f, false))); ok(still == 0, "the kick's TUNE leaves the other seven alone", still, 0);
      const double k = diff(play(KICK, .25f, 0, false), play(KICK, .25f, 1, false)), f = diff(play(FM, .25f, 0, false), play(FM, .25f, 1, false)), p = diff(play(PERC, .25f, 0, false), play(PERC, .25f, 1, false)), l = diff(play(KICK, .25f, .25f, false), play(KICK, .25f, .25f, true)); ok(k == 0 && f > .05 && p > .02, "KEY moves FM and PERC, not the kick", f, p); ok(l > .05, "the lane of the kick's TUNE is played", l, .05); }
    /* 9e the trig conditions: a pattern of 4 steps, 16 rounds; which rounds does step 1 play */
    { using Setup = std::function<void(Engine &, Pattern &)>;
      auto rounds = [](int t, const Setup &set, const std::function<void(Engine &, int)> &each = {}, double startAt = 0) { Rig g(48000, 0); auto &e = *g.e; auto &p = e.proj.pat[0]; p.clear(); p.len = 4; e.songMode = false; e.curPat = 0; set(e, p); e.playing = true; e.locate(startAt); std::string s; uint32_t was = 0; const double r = 60.0 / 127 / 4 * 4; for (int i = 0; i < 16; ++i) { if (each) each(e, i); g.run(i == 0 ? r - .02 : r); s += e.hits[t] != was ? 'x' : '.'; was = e.hits[t]; } return s; };
      auto is = [](const std::string &a, const char *want, const char *what) { ok(a == want, (std::string(what) + " " + a).c_str()); };
      auto one = [](int cond) { return [cond](Engine &, Pattern &p) { p.s[KICK][0] = {100, 100, 1, (uint8_t)cond}; }; };
      bool all = true; for (int b = 2; b <= 8; ++b) for (int a = 1; a <= b; ++a) { const auto s = rounds(KICK, one(condOf(a, b))); int x = 0, y = 0; all &= condRatio(condOf(a, b), x, y) && x == a && y == b && condText(condOf(a, b)) == std::to_string(a) + ":" + std::to_string(b); for (int i = 0; i < 16; ++i) all &= (s[(size_t)i] == 'x') == (i % b == a - 1); } ok(all, "all 35 ratios 1:2 to 8:8 play in their rounds");
      is(rounds(KICK, one(0)), "xxxxxxxxxxxxxxxx", "no condition"); is(rounds(KICK, one(C_FIRST)), "x...............", "1ST"); is(rounds(KICK, one(C_NFIRST)), ".xxxxxxxxxxxxxxx", "not 1ST");
      is(rounds(KICK, one(C_FILL)), "................", "FILL, no fill"); auto knob = [&](int c) { return [c](Engine &e, Pattern &p) { e.par[gp(FILL)] = .5f; p.s[KICK][0] = {100, 100, 1, (uint8_t)c}; }; };
      is(rounds(KICK, knob(C_FILL)), "..............xx", "FILL, the knob's fill"); is(rounds(KICK, knob(C_NFILL)), "xxxxxxxxxxxxxx..", "not FILL");
      auto hold = [](Engine &e, int i) { e.par[gp(FILLNOW)] = i >= 4 && i < 7 ? 1.0f : 0.0f; }; is(rounds(KICK, one(C_FILL), hold), "....xxx.........", "FILL, the button held");
      /* the button: a pattern with FILL steps of its own plays just those, one without gets a fill made up */
      auto sn = [](bool own) { return [own](Engine &, Pattern &p) { p.s[KICK][0] = {100, 100, 1, 0}; if (own) p.s[SNARE][1] = {100, 100, 1, C_FILL}; }; }; auto cnt = [](const std::string &s) { return (int)std::count(s.begin(), s.end(), 'x'); }; auto held = [](Engine &e, int) { e.par[gp(FILLNOW)] = 1; };
      is(rounds(CLAP, sn(true), held), "................", "own FILL steps: nothing made up"); { const auto s = rounds(SNARE, sn(false), held); ok(cnt(s) > 8, ("no FILL steps: a fill made up " + s).c_str(), cnt(s)); } is(rounds(SNARE, sn(false)), "................", "not held: nothing added");
      auto two = [](int c0, int prob, int c1, int t1) { return [=](Engine &, Pattern &p) { p.s[KICK][0] = {100, (uint8_t)prob, 1, (uint8_t)c0}; p.s[t1][1] = {100, 100, 1, (uint8_t)c1}; }; };
      is(rounds(SNARE, two(condOf(2, 4), 100, C_NEI, SNARE)), ".x...x...x...x..", "NEI"); is(rounds(SNARE, two(condOf(2, 4), 100, C_NNEI, SNARE)), "x.xxx.xxx.xxx.xx", "not NEI");
      { bool good = true; int mix = 0; for (int c : {(int)C_PRE, (int)C_NPRE}) { Rig g(48000, 0); auto &e = *g.e; auto &p = e.proj.pat[0]; p.clear(); p.len = 4; e.songMode = false; e.curPat = 0; two(0, 50, c, KICK)(e, p); e.playing = true; for (int i = 0; i < 24; ++i) { const double q = 60.0 / 127 / 4; uint32_t h = e.hits[KICK]; g.run(i == 0 ? q - .02 : q); const bool a = e.hits[KICK] != h; h = e.hits[KICK]; g.run(3 * q); const bool b = e.hits[KICK] != h; good &= b == (c == C_PRE ? a : !a); mix += a; } } ok(good && mix > 10 && mix < 38, "PRE follows the 50 % step, not PRE fills its gaps", mix); }
      /* the pattern put on in round 7 begins its own first round there; STOP and PLAY begin again; a song counts inside the part */
      is(rounds(KICK, [](Engine &e, Pattern &p) { p.s[KICK][2] = {100, 100, 1, C_FIRST}; e.proj.pat[1] = p; p.clear(); p.len = 4; }, [](Engine &e, int i) { e.curPat = i >= 6 ? 1 : 0; }), "......x.........", "1ST after a pattern change");
      { Rig g(48000, 0); auto &e = *g.e; auto &p = e.proj.pat[0]; p.clear(); p.s[KICK][0] = {100, 100, 1, C_FIRST}; e.songMode = false; e.curPat = 0; bool good = true; for (int i = 0; i < 3; ++i) { const uint32_t h = e.hits[KICK]; e.playing = true; e.locate(0); g.run(4); good &= e.hits[KICK] == h + 1; e.playing = false; g.run(i == 1 ? 8 : .2); } ok(good, "1ST plays again after STOP and PLAY"); }
      { Rig g(48000, 0); auto &e = *g.e; auto &p = e.proj.pat[0]; p.clear(); p.s[KICK][0] = {100, 100, 1, (uint8_t)condOf(1, 4)}; p.s[SNARE][0] = {100, 100, 1, C_FIRST}; e.proj.song.parts.assign(2, Part()); for (auto &x : e.proj.song.parts) { x.pat = 0; x.blocks = 1; for (auto &m : x.on) m = 255; } e.songMode = true; e.playing = true; g.run(60.0 / 127 / 4 * 256 - .02); ok(e.hits[KICK] == 4 && e.hits[SNARE] == 2, "a song: rounds count from the start of the part", e.hits[KICK], e.hits[SNARE]); }
      /* D4WN plays the steps: what fails its condition stays silent, PRE knows what its dice said */
      { Rig g(48000, 0); auto &e = *g.e; auto &p = e.proj.pat[0]; p.clear(); p.len = 4; p.s[KICK][0] = {100, 100, 1, (uint8_t)condOf(2, 2)}; p.s[SNARE][0] = {100, 50, 1, 0}; p.s[SNARE][2] = {100, 100, 1, C_NPRE}; e.host = true; e.playing = true; const double q = 60.0 / 127 / 4; bool good = true; std::string s;
        for (int i = 0; i < 64; ++i) { const int in = i % 4, rd = i / 4; const uint32_t k = e.hits[KICK], n = e.hits[SNARE]; const bool dice = rd % 3 == 0; if (in == 0) { e.hostHit(0, KICK, .8f); if (dice) e.hostHit(0, SNARE, .8f); } if (in == 2) e.hostHit(0, SNARE, .8f); g.run(q); if (in == 0) { good &= (e.hits[KICK] != k) == (rd % 2 == 1) && (e.hits[SNARE] != n) == dice; } if (in == 2) { good &= (e.hits[SNARE] != n) == !dice; s += e.hits[SNARE] != n ? 'x' : '.'; } } ok(good, ("conditions with D4WN leading " + s).c_str()); }
    }
    /* 9f the four kicks: no tick before or inside the sound, in all settings; each its own sound; GIANT as it was */
    { bool fin = true; float top = 0, bend = 0, tail = 0; for (int i = 0; i < 400; ++i) { KickV k; Common c; c.sr = i & 1 ? 44100.0f : 96000.0f; c.isr = 1 / c.sr; float e[NTP]; for (float &x : e) x = rn.uni(); const int en = i / 2 % 4; e[ENGINE] = (float)en / 3; k.start(c, e, 1, 27.5f * (1 + rn.uni())); float a = 0, b = 0; const int n = (int)(3 * c.sr); int last = 0; for (int j = 0; j < n; ++j) { float r = 0; const float y = k.tick(r); fin &= std::isfinite(y) && std::isfinite(r); top = std::max(top, std::fabs(y)); if (j < 2) bend = std::max(bend, std::fabs(y)); /* the last 20 ms: gone to nothing, no cut */ if (k.on) { last = j; b = a; a = y; } } tail = std::max(tail, std::max(std::fabs(a), std::fabs(b))); fin &= last > (int)(.1f * c.sr) && !k.on; } ok(fin && top < 3.5f && bend < .08f && tail < .002f, "400 kicks of four kinds: finite, start and end at nothing", bend, tail); }
    { KickV k; Common c; c.sr = 48000; c.isr = 1 / 48000.0f; float e[NTP]; for (int p = 0; p < NTP; ++p) e[p] = info(tp(KICK, p)).def; ok(e[ENGINE] == 0, "a project without the kick's ENGINE plays GIANT"); k.start(c, e, 1, 32.703f); float worst = 0; static const float REF[8] = {0.946039f, 0.969913f, -0.710379f, 0.949803f, 1.004689f, 1.001139f, 0.989568f, -0.744715f}; for (int i = 0; i < 8000; ++i) { float r = 0; const float y = k.tick(r); if (i % 1000 == 500) worst = std::max(worst, std::fabs(y - REF[i / 1000])); } ok(worst < 2e-4f, "GIANT is what it was in 1.6", worst, 2e-4); }
    /* 10 quiet when nothing plays */
    { Rig g(48000, 0); g.e->playing = true; g.run(1); g.e->playing = false; g.run(14); float m = 0; for (size_t i = g.l.size() - 4800; i < g.l.size(); ++i) m = std::max(m, std::fabs(g.l[i])); ok(m < 1e-4, "stopped: silence", m, 1e-4); }
    printf(bad ? "%d FAILED\n" : "all fine\n", bad); return bad ? 1 : 0;
}
