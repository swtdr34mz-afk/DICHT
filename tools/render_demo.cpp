/* SPDX-License-Identifier: MPL-2.0 */
/* render_demo out.wav [kit] [bars] [pattern|-1 song] [track mask] [startbar] [param value]...: a kit, rendered without a DAW */
#include "../dsp/Engine.h"
#include <cstdio>
#include <cstdlib>
int main(int c, char **v)
{
    static dt::Engine e; e.prepare(48000); const int k = c > 2 ? atoi(v[2]) : 0, bars = c > 3 ? atoi(v[3]) : 16, pat = c > 4 ? atoi(v[4]) : -1;
    dt::kit(k, e.par, e.proj); for (int i = 7; i + 1 < c; i += 2) e.par[atoi(v[i])] = (float)atof(v[i + 1]);
    e.reset(); e.onlyTrack = c > 5 ? (uint32_t)atoi(v[5]) : 0; e.playing = true; e.songMode = pat < 0; e.curPat = pat < 0 ? 0 : pat; e.bpm = dt::bpmOf(e.par[dt::gp(dt::TEMPO)]); e.locate(c > 6 ? atoi(v[6]) * 16.0 : 0.0);
    const int n = (int)(bars * 240.0 / e.bpm * 48000); std::vector<float> l((size_t)n), r((size_t)n);
    for (int i = 0; i < n; i += 256) e.render(&l[(size_t)i], &r[(size_t)i], nullptr, std::min(256, n - i));
    FILE *f = fopen(v[1], "wb"); if (!f) return 1; auto u4 = [&](uint32_t x) { fwrite(&x, 4, 1, f); }; auto u2 = [&](uint16_t x) { fwrite(&x, 2, 1, f); };
    fwrite("RIFF", 1, 4, f); u4(36 + (uint32_t)n * 8); fwrite("WAVEfmt ", 1, 8, f); u4(16); u2(3); u2(2); u4(48000); u4(48000 * 8); u2(8); u2(32); fwrite("data", 1, 4, f); u4((uint32_t)n * 8);
    for (int i = 0; i < n; ++i) { fwrite(&l[(size_t)i], 4, 1, f); fwrite(&r[(size_t)i], 4, 1, f); } fclose(f); printf("%s %.1f s, %.1f LUFS\n", v[1], n / 48000.0, (double)e.lufs.load()); return 0;
}
