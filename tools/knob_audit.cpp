/* SPDX-License-Identifier: MPL-2.0 */
/* knob_audit [min dB]: turns every sound knob of every track and engine from left over the middle to right and measures what is heard:
 * the mean change of a 24 band, 10 ms spectrogram in dB. "all" everything, "small" only above 90 Hz (small speakers).
 * A knob under the limit on small speakers does nothing worth its place. Returns how many. */
#include "../dsp/Engine.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <string>
#include <vector>
using namespace dt;
static constexpr int NB = 24, HOP = 480;
using Spec = std::vector<float>;
static Spec spec(const std::vector<float> &l, const std::vector<float> &r)
{
    const int F = (int)l.size() / HOP; Spec s((size_t)(2 * NB * F));
    for (int c = 0; c < 2; ++c) for (int b = 0; b < NB; ++b) {
        const float f = 30.0f * std::pow(500.0f, (float)b / (NB - 1)), g = std::tan(3.14159265f * f / 48000.0f), k = .38f, h = 1.0f / (1.0f + g * (g + k)); float a = 0, d = 0; const auto &x = c ? r : l;
        for (int m = 0; m < F; ++m) { float e = 0; for (int i = 0; i < HOP; ++i) { const float hp = (x[(size_t)(m * HOP + i)] - (g + k) * a - d) * h, bp = g * hp + a; a = g * hp + bp; const float lp = g * bp + d; d = g * bp + lp; e += bp * k * bp * k; } s[(size_t)((c * NB + b) * F + m)] = e / HOP; }
    }
    return s;
}
static float dist(const Spec &a, const Spec &b, bool small)
{
    const int F = (int)a.size() / (2 * NB); float mx = 1e-12f; for (int b2 = small ? 5 : 0; b2 < NB; ++b2) for (int c = 0; c < 2; ++c) for (int m = 0; m < F; ++m) { const size_t i = (size_t)((c * NB + b2) * F + m); mx = std::max({mx, a[i], b[i]}); }
    /* per 10 ms, loud ones count more; then the 30 ms (or 4 % of a long take) that changed most: a click is short and still heard */
    const float fl = mx * 1e-4f; std::vector<double> D((size_t)F), W((size_t)F); double wm = 1e-9;
    for (int m = 0; m < F; ++m) { for (int b2 = small ? 5 : 0; b2 < NB; ++b2) for (int c = 0; c < 2; ++c) { const size_t i = (size_t)((c * NB + b2) * F + m); const float hi = std::max(a[i], b[i]); if (hi < fl) continue; const double q = std::pow((double)hi / mx, .3); D[(size_t)m] += q * std::fabs(10 * std::log10((a[i] + fl) / (b[i] + fl))); W[(size_t)m] += q; } wm = std::max(wm, W[(size_t)m]); }
    for (int m = 0; m < F; ++m) D[(size_t)m] /= std::max(W[(size_t)m], .4 * wm);
    std::sort(D.begin(), D.end(), std::greater<double>()); const int k = F < 400 ? 3 : F / 25; double r = 0; for (int m = 0; m < k; ++m) r += D[(size_t)m]; return (float)(r / k);
}
int main(int ac, char **av)
{
    const float lim = ac > 1 ? (float)atof(av[1]) : 1.0f; int bad = 0;
    auto one = [](const std::function<void(Engine &)> &set, int t, float sec) { auto own = std::make_unique<Engine>(); Engine &e = *own; e.prepare(48000); kit(3, e.par, e.proj); for (int p = 0; p < NTP; ++p) e.par[tp(t, p)] = info(tp(t, p)).def; if (t != KICK) e.par[tp(t, E7)] = 0; e.playing = false; e.bpm = 127; set(e); e.reset(); const int n = (int)(sec * 48000) / 480 * 480; std::vector<float> l((size_t)n), r((size_t)n); e.render(l.data(), r.data(), nullptr, 480); e.hit(t, .8f); for (int i = 480; i < n; i += 480) e.render(&l[(size_t)i], &r[(size_t)i], nullptr, 480); return spec(l, r); };
    auto show = [&](const std::string &name, const std::string &val, const std::function<Spec(float)> &f) { const Spec a = f(0), b = f(.5f), c = f(1); const float s1 = dist(a, b, true), s2 = dist(b, c, true), s3 = dist(a, c, true), all = dist(a, c, false); const bool shot = name == "KICK IMPACT" || name == "KICK KNOCK" || name == "KICK CLICK", no = s3 < (shot ? .5f * lim : lim); bad += no;   /* those three only shape the first milliseconds of a loud body */ printf("%s %-22s %-10s small: left %5.1f right %5.1f whole %5.1f | all %5.1f\n", no ? "DEAD" : s1 < .5f || s2 < .5f ? "half" : "  ok", name.c_str(), val.c_str(), s1, s2, s3, all); };
    for (int t = 0; t < NTR; ++t) for (int en = 0; en < std::max(1, engineCount(t)); ++en) for (int p = 0; p < NTP; ++p) {
        if (!info(tp(t, p)).used || p == ENGINE || p == MUTE || p == SOLO || p == OUTP || p == CHOKE || p == PUMPA || p == OPT || (p == E7 && t != KICK)) continue;
        show(info(tp(t, p)).name, engineCount(t) > 1 ? engineName(t, en) : "", [&](float v) { return one([&](Engine &e) { if (engineCount(t) > 1) e.par[tp(t, ENGINE)] = (float)en / (float)(engineCount(t) - 1); if (t == KICK) { e.par[tp(t, F8)] = 0; if (p == F6) e.par[tp(t, F5)] = .8f; } if (p == F6 && t != KICK) e.par[tp(t, F5)] = t == PERC ? .45f : .6f; if (p == F5) e.par[tp(t, F6)] = .5f; e.par[tp(t, p)] = v; }, t, 1.5f); });
    }
    for (int t = 0; t < NTR; ++t) for (int en = 0; en + 1 < engineCount(t); ++en) { const float k = (float)(engineCount(t) - 1); const Spec a = one([&](Engine &e) { e.par[tp(t, ENGINE)] = (float)en / k; }, t, 1), b = one([&](Engine &e) { e.par[tp(t, ENGINE)] = (float)(en + 1) / k; }, t, 1); const float d = dist(a, b, true); bad += d < lim; printf("%s %s engine %s/%s %.1f\n", d < lim ? "DEAD" : "  ok", TRACK[t], engineName(t, en), engineName(t, en + 1), d); }
    /* the whole machine: the first kit, two bars of the full pattern */
    auto song = [](int p, float v, int only = -1) { auto own = std::make_unique<Engine>(); Engine &e = *own; e.prepare(48000); kit(0, e.par, e.proj); for (int t = 0; t < NTR; ++t) { if (t != KICK) e.par[tp(t, E7)] = 0; if (p >= gp(HSIZE) && p <= gp(ROOM)) { e.par[tp(t, F8)] = 0; e.par[tp(t, DLY)] = t == SNARE && p != gp(HSIZE) && p != gp(HDECAY) && p != gp(ROOM) ? .9f : 0; e.par[tp(t, HALL)] = t == SNARE && e.par[tp(t, DLY)] == 0 ? .9f : 0; } } if (p >= gp(HSIZE) && p <= gp(ROOM)) only = SNARE; if (only >= 0) e.onlyTrack = 1u << only; if (only >= 0) for (int q = 0; q < 16; ++q) if (q % 4 == 2 || q == 4) e.proj.pat[2].s[only][q].vel = 100; if (only >= 0) e.par[tp(only, LEVEL)] = .8f; e.par[p] = v; e.reset(); e.playing = true; e.songMode = false; e.curPat = 2; e.bpm = 127; const int n = 48000 * 8 / 480 * 480; std::vector<float> l((size_t)n), r((size_t)n); for (int i = 0; i < n; i += 480) e.render(&l[(size_t)i], &r[(size_t)i], nullptr, 480); return spec(l, r); };
    for (int g : {KEY}) show(info(gp(g)).name, "", [&](float v) { return song(gp(g), v, FM); });
    for (int g = 0; g < SAFE; ++g) /* SAFE only works on peaks: engine_tests */ show(info(gp(g)).name, "", [&](float v) { return song(gp(g), v); });
    for (int t = 0; t < NTR; ++t) { if (t != KICK) show(info(tp(t, PUMPA)).name, "", [&](float v) { return song(tp(t, PUMPA), v, t); }); show(info(tp(t, OPT)).name, "cut .5", [&](float v) { return one([&](Engine &e) { e.par[tp(t, OPT)] = v; if (t != KICK) e.par[tp(t, F5)] = .5f; else { e.par[tp(t, F8)] = 0; e.par[tp(t, F5)] = .8f; } }, t, 1.5f); }); }
    /* DRIFT: how different eight hits are */
    for (int t = 1; t < NTR; ++t) { float d[3]; for (int k = 0; k < 3; ++k) { double s = 0; auto own = std::make_unique<Engine>(); Engine &e = *own; e.prepare(48000); kit(3, e.par, e.proj); for (int p = 0; p < NTP; ++p) e.par[tp(t, p)] = info(tp(t, p)).def; e.par[tp(t, E7)] = .5f * (float)k; e.playing = false; e.reset(); Spec last; for (int i = 0; i < 8; ++i) { std::vector<float> l(24000), r(24000); e.hit(t, .8f); for (int j = 0; j < 24000; j += 480) e.render(&l[(size_t)j], &r[(size_t)j], nullptr, 480); Spec q = spec(l, r); if (i > 1) s += dist(last, q, true); last = q; } d[k] = (float)(s / 6); } const bool no = d[2] - d[0] < .5f; bad += no; printf("%s %s DRIFT hit to hit %.1f %.1f %.1f\n", no ? "DEAD" : "  ok", TRACK[t], d[0], d[1], d[2]); }
    printf("%d dead\n", bad); return bad;
}
