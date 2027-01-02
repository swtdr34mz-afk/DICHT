/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DICHT) */
#include "PluginEditor.h"
#include "WindowSize.h"
#include <BinaryData.h>
using namespace dt;
namespace { constexpr float ML = 42, MR = 1630, CW = 58; const juce::uint32 TXT = 0xffb0b0b0, HI = 0xffe2e2e2, LO = 0xff848484, WH = 0xffffffff; juce::uint32 grey(float v, float a = 1) { const auto x = (juce::uint32)juce::jlimit(0.0f, 255.0f, v); return ((juce::uint32)(a * 255.0f) << 24) | (x << 16) | (x << 8) | x; }
    float rnd(int s) { juce::uint32 x = (juce::uint32)s * 2654435761u + 12345u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (float)(x & 0xffff) / 65535.0f; }
    juce::String two(int n) { return juce::String(n).paddedLeft('0', 2); } }
DtShared::DtShared() { face = juce::Typeface::createSystemTypefaceFor(BinaryData::ShareTechMonoRegular_ttf, BinaryData::ShareTechMonoRegular_ttfSize); }

Face::Face(DtProcessor &p) : pr(p) { setWantsKeyboardFocus(true); setTitle("DICHT"); setOpaque(true); startTimerHz(30); }

/* ---------------------------------------------------------------- the pen */
float Face::T(const juce::String &t, float x, float y, O o)
{
    const juce::String key = t + "|" + juce::String(o.s, 1) + "|" + juce::String(o.ls, 1);
    auto it = glyphs.find(key);
    if (it == glyphs.end()) {
        if (glyphs.size() > 1500) glyphs.clear();
        juce::Font f(juce::FontOptions(sh->face).withPointHeight(o.s)); f.setExtraKerningFactor(o.ls / f.getHeight());
        juce::GlyphArrangement a; a.addLineOfText(f, t, 0, 0); it = glyphs.emplace(key, a).first;
    }
    const float w = it->second.getBoundingBox(0, -1, true).getRight() - o.ls, X = o.a == 'c' ? x - w / 2 : o.a == 'r' ? x - w : x;
    if (g) { g->setColour(C(o.c)); it->second.draw(*g, juce::AffineTransform::translation(X, y + o.s * .335f)); }
    if (!o.nr) marks.push_back({t, {X, y - o.s * .35f, w, o.s * .7f}});
    return X + w;
}
void Face::glow(R r, float a, float size) { if (!g || a <= 0) return; for (int i = 7; i > 0; --i) { const float e = size * (float)i / 7.0f; g->setColour(C(0xffebebeb).withAlpha(a * .16f * (1.0f - (float)i / 8.5f))); g->fillRoundedRectangle(r.expanded(e), e * .8f + 1); } }
void Face::led(float x, float y, bool on, float s) { const R r(x - s / 2, y - s / 2, s, s); rc(r.getX() - 1, r.getY() - 1, s + 2, s + 2, 0xff060606); if (on) { glow(r, .75f, 9); rc(r.getX(), r.getY(), s, s, 0xffe0e0e0); } else rc(r.getX(), r.getY(), s, s, 0xff2c2c2c); }
void Face::tri(float x, float y, float s, float d, juce::uint32 c) { if (!g) return; juce::Path p; p.addTriangle(x - d * s, y - s, x + d * s, y, x - d * s, y + s); g->setColour(C(c)); g->fillPath(p); }
void Face::frameR(R r, juce::uint32 c, float w) { if (g) { g->setColour(C(c)); g->drawRect(r, w); } }
void Face::vline(float x, float a, float b) { rc(x - .8f, a, 1.7f, b - a, 0xff8f8f8f); }
void Face::hline(float y) { if (!g) return; juce::ColourGradient q(C(0xff161616), 0, 0, C(0xff161616), (float)W, 0, false); q.addColour(.1, C(0xff2a2a2a)); q.addColour(.9, C(0xff2a2a2a)); g->setGradientFill(q); g->fillRect(0.0f, y, (float)W, 1.3f); }
void Face::arrows(float x, float y, juce::uint32 c, std::function<void(int)> f) { tri(x - 7, y, 6.5f, -.72f, c); tri(x + 7, y, 6.5f, .72f, c); if (f) { zone({x - 19, y - 16, 19, 32}, BTN, -1, -1, [f](auto &) { f(-1); }); zone({x, y - 16, 19, 32}, BTN, -1, -1, [f](auto &) { f(1); }); } }
void Face::knobAt(float x, float y, float r, float v, int seed)
{
    if (!g) return; auto &G = *g; auto el = [](float cx, float cy, float q) { return R(cx - q, cy - q, 2 * q, 2 * q); };
    juce::ColourGradient s(C(0xe6000000), x + r * .05f, y + r * .3f, C(0x00000000), x + r * .05f, y + r * 1.75f, true); s.addColour(.55, C(0xc8000000)); G.setGradientFill(s); G.fillEllipse(el(x + r * .05f, y + r * .3f, r * 1.45f));
    G.setColour(C(0xff050505)); G.fillEllipse(el(x, y, r + 3)); G.setColour(C(0x12ffffff)); G.drawEllipse(el(x, y, r + 3), 1);
    juce::ColourGradient b(C(0xff212121), x - r * .5f, y - r, C(0xff171717), x + r * .4f, y + r, false); b.addColour(.5, C(0xff1d1d1d)); G.setGradientFill(b); G.fillEllipse(el(x, y, r));
    juce::ColourGradient e(C(0x4dffffff), x - r * .4f, y - r, C(0x21ffffff), x + r * .3f, y + r, false); e.addColour(.42, C(0x24ffffff)); G.setGradientFill(e); const float w = r > 20 ? 2.2f : 1.4f; G.drawEllipse(el(x, y, r - w / 2), w);
    if (r > 20) for (int i = 0; i < (int)(r * .9f); ++i) { const float a = rnd(seed * 131 + i) * 6.283f, d = std::sqrt(rnd(seed * 71 + i * 3)) * (r - 5); G.setColour(C(0xffffffff).withAlpha(.012f + .03f * rnd(seed + i * 7))); G.fillRect(x + std::cos(a) * d, y + std::sin(a) * d, .6f + .6f * rnd(i), 1.0f); }
    juce::Path p; const float lw = r > 38 ? 3.4f : r > 20 ? 3.0f : 2.2f; p.addRectangle(-lw / 2, -r * .86f, lw, r * (r > 20 ? .64f : .6f));
    G.setColour(C(0xffe6e6e6)); G.fillPath(p, juce::AffineTransform::rotation((v - .5f) * 4.712f + (rnd(seed) - .5f) * .012f).translated(x, y));
}
void Face::K(float x, float y, float r, int p, const juce::String &label, bool strong, const juce::String &val)
{
    knobAt(x, y, r, pr.value(p), p); const bool big = r > 38; const juce::String l = label.isEmpty() ? juce::String(info(p).label) : label;
    T(l, x, y + r + (big ? 27 : 25), {big ? 21.0f : 19.5f, 1.4f, 'c', strong ? WH : 0xffb8b8b8}); T(val.isEmpty() ? pr.valueText(p) : val, x, y + r + (big ? 49 : 45), {17, .6f, 'c', LO});
    zone(R(x - r - 6, y - r - 6, 2 * r + 12, 2 * r + 12), KNOB, p);
}
void Face::stepBox(R r, float v, int seed)
{
    if (!g) return; auto &G = *g; const float b = 26 + (rnd(seed) - .5f) * 5; rc(r.getX() - 1, r.getY() - 1, r.getWidth() + 2, r.getHeight() + 2, 0xff050505); rc(r.getX(), r.getY(), r.getWidth(), r.getHeight(), grey(b)); rc(r.getX(), r.getY(), r.getWidth(), 1, 0x09ffffff);
    if (v > 0) { const R q = r.reduced(3, 2.5f); if (v > .5f) glow(q, v * .9f, 13); juce::ColourGradient k(C(grey(228, v)), r.getCentreX(), r.getCentreY(), C(grey(188, v)), r.getCentreX() + r.getWidth() * .6f, r.getCentreY(), true); G.setGradientFill(k); G.fillRect(q); G.setColour(C(grey(250, .55f * v))); G.drawRect(q, 1); }
}
void Face::box(R r, const juce::String &t, std::function<void(const juce::MouseEvent &)> f, bool lit, const char *tip)
{
    if (lit) { glow(r, .5f, 8); rc(r.getX(), r.getY(), r.getWidth(), r.getHeight(), 0xff191919); frameR(r, 0xffd8d8d8, 1.6f); } else frameR(r, 0xff3a3a3a);
    T(t, r.getCentreX(), r.getCentreY(), {19, 1, 'c', lit ? WH : 0xffbcbcbc}); zone(r, BTN, -1, -1, std::move(f), tip);
}

/* ---------------------------------------------------------------- the picture */
/* While the window is being resized the last picture is only stretched; it is drawn anew once the hand rests. */
void Face::resized() { if (seen) movedAt = now(); }
void Face::paint(juce::Graphics &gr)
{
    if (movedAt != 0) {
        if (!still.isValid()) {   /* the picture to stretch: once per movement */
            const float s = juce::jlimit(.6f, 1.25f, scale() * gr.getInternalContext().getPhysicalPixelScaleFactor()); juce::Image im(juce::Image::RGB, juce::roundToInt((float)W * s), juce::roundToInt((float)H * s), false, juce::SoftwareImageType());
            { juce::Graphics q(im); q.addTransform(juce::AffineTransform::scale(s)); ground(q, s); draw(q); } still = juce::NativeImageType().convert(im);
        }
        gr.setImageResamplingQuality(juce::Graphics::lowResamplingQuality); gr.fillAll(C(0xff080808)); gr.drawImage(still, getLocalBounds().toFloat()); return;
    }
    const float s = scale(), phys = s * gr.getInternalContext().getPhysicalPixelScaleFactor(); gr.fillAll(C(0xff080808)); gr.addTransform(juce::AffineTransform::scale(s)); ground(gr, phys); draw(gr); seen = true;
}
void Face::draw(juce::Graphics &gr) { ++drawn; g = &gr; zs.clear(); marks.clear(); scene(); g = nullptr; }
void Face::ground(juce::Graphics &gr, float phys)
{
    const int bw = juce::jmax(1, juce::roundToInt((float)W * phys)), bh = juce::jmax(1, juce::roundToInt((float)H * phys));
    if (!back.isValid() || back.getWidth() != bw || back.getHeight() != bh) {
        juce::Image im(juce::Image::RGB, bw, bh, false, juce::SoftwareImageType()); juce::Random rn(5); std::vector<float> ex((size_t)bw); for (int x = 0; x < bw; ++x) { const float a = ((float)x / phys - 1150) / 900; ex[(size_t)x] = 8.0f * std::exp(-a * a); }
        { juce::Image::BitmapData d(im, juce::Image::BitmapData::writeOnly); for (int y = 0; y < bh; ++y) { const float b = ((float)y / phys - 110) / 330, ey = std::exp(-b * b); auto *q = d.getLinePointer(y); for (int x = 0; x < bw; ++x, q += d.pixelStride) q[0] = q[1] = q[2] = (juce::uint8)(8.0f + ex[(size_t)x] * ey + (rn.nextFloat() - .5f) * 3.2f + .5f); } }
        { juce::Graphics bg(im); for (int i = 0; i < 26; ++i) { bg.setColour(juce::Colour(0xffbebebe).withAlpha(.05f + .1f * rn.nextFloat())); const float q = (.4f + .5f * rn.nextFloat()) * phys, x = rn.nextFloat() * (float)bw, y = rn.nextFloat() * (float)bh; bg.fillEllipse(x, y, q * 2, q * 2); } }
        back = juce::NativeImageType().convert(im);
    }
    gr.drawImage(back, R(0, 0, (float)W, (float)H));
}
void Face::scene()
{
    selPart = juce::jlimit(0, juce::jmax(0, (int)pr.project().song.parts.size() - 1), selPart);
    if (!pr.songMode.load() && view() != 2 && !pr.project().song.parts.empty()) { const auto &v = pr.project().song.parts; const int c = pr.curPat.load(); if (v[(size_t)selPart].pat != c) for (int i = 0; i < (int)v.size(); ++i) if (v[(size_t)i].pat == c) { selPart = i; break; } }   /* the part of the pattern that loops lights up */
    head(); switch (view()) { case 0: viewPattern(); break; case 1: viewSound(); break; case 2: viewSong(); break; default: viewMix(); break; }
    for (float y : {294.5f, 736.0f, 848.0f, 1016.0f, 1196.0f}) hline(y);
    lane(); song(); foot(); util();
}
void Face::head()
{
    auto wide = [&](const char *t, float x, float y, float z, float p) { for (int i = 0; t[i]; ++i) { juce::String c = juce::String::charToString(t[i]); if (g) { juce::Font f(juce::FontOptions(sh->face).withPointHeight(z)); juce::GlyphArrangement a; a.addLineOfText(f, c, 0, 0); g->setColour(C(0xff8d8d8d)); a.draw(*g, juce::AffineTransform::scale(1.2f, 1.0f).translated(x + (float)i * p - 1, y + z * .335f)); } } marks.push_back({t, {x, y - z * .35f, p * (float)(juce::String(t).length() - 1) + z * .6f, z * .7f}}); };
    wide("DICHT", ML, 51, 37, 47.4f); wide("D4WN", 1522, 51, 34, 29.4f);
    const juce::String kit = pr.getProgramName(pr.getCurrentProgram()).substring(0, 14); if (pr.wrapperType == juce::AudioProcessor::wrapperType_Standalone) rc(290, 50, 610, 1.8f, 0xffa2a2a2);
    else {   /* who plays: DICHT's own sequencer, or the DAW */
        const bool daw = pr.dawMode.load(); rc(290, 50, 264, 1.8f, 0xffa2a2a2); led(588, 51, !daw, 13); T("DAWLESS", 604, 51, {19.5f, 1.4f, 'l', daw ? LO : HI}); led(732, 51, daw, 13); T("DAW", 748, 51, {19.5f, 1.4f, 'l', daw ? HI : LO}); rc(812, 50, 88, 1.8f, 0xffa2a2a2);
        zone({574, 34, 140, 34}, BTN, -1, -1, [this](auto &) { pr.setDaw(false); message("DICHT PLAYS ITS OWN PATTERNS"); }, "DAWLESS"); zone({718, 34, 84, 34}, BTN, -1, -1, [this](auto &) { if (!pr.linked.load()) pr.setDaw(true); message(pr.linked.load() ? "THE BEAT VIEW OF D4WN PLAYS THESE PATTERNS" : "THE DAW PLAYS: DICHT'S SEQUENCER IS QUIET"); }, "DAW");
    } T("KIT", 924, 51, {19.5f, 1.4f, 'l', LO}); const float x = T(kit, 972, 51, {23.5f, 1.4f, 'l', HI}); zone({918, 34, x - 912, 34}, BTN, -1, -1, [this](auto &) { kitMenu(); }, "KIT");
    arrows(1174, 51, 0xffa2a2a2, [this](int d) { const int n = pr.getNumPrograms(); pr.setCurrentProgram((pr.getCurrentProgram() + d + n) % n); }); T("SAVE", 1208, 51, {19.5f}); zone({1200, 34, 60, 34}, BTN, -1, -1, [this](auto &) { saveKit(); }, "SAVE"); rc(1276, 50, 218, 1.8f, 0xffa2a2a2);
    /* the display */
    const float bw = CX(1) + CW - ML; rc(ML, 111, bw, 151, 0xff070707); frameR({ML, 111, bw, 151}, 0xff303030);
    struct Row { juce::String a, b; std::function<void(int)> f; std::function<void()> m; int kind; }; std::vector<Row> rows; const int sp = pr.shownPattern(); auto &P = pr.project();
    const Row tempo{"TEMPO", juce::String(pr.bpm(), 1), [this](int d) { pr.setTempo((float)std::round(pr.bpm()) + (float)d); }, nullptr, 1};
    if (view() == 1) {
        const int t = pr.sel.load(); rows = {{"SOUND", TRACK[t], [this](int d) { pr.sel = (pr.sel.load() + d + NTR) % NTR; }, nullptr, 0}, {"OUTPUT", pr.valueText(tp(t, OUTP)), [this, t](int) { pr.setValue(tp(t, OUTP), pr.value(tp(t, OUTP)) >= .5f ? 0.0f : 1.0f); }, nullptr, 0}};
        if (t == FM) rows.push_back({"KEY", pr.valueText(gp(KEY)), [this](int d) { pr.setValue(gp(KEY), (float)juce::jlimit(0, 12, (int)std::lround(pr.value(gp(KEY)) * 12.0f) + d) / 12.0f); if (!pr.playing()) pr.hit(FM, .9f); }, nullptr, 0}); else rows.push_back({"CHOKE", t == KICK || t == HATS ? juce::String("-") : pr.valueText(tp(t, CHOKE)), t == KICK || t == HATS ? std::function<void(int)>() : [this, t](int) { pr.setValue(tp(t, CHOKE), pr.value(tp(t, CHOKE)) >= .5f ? 0.0f : 1.0f); }, nullptr, 0});
    } else if (view() == 3) { const float pk = pr.engine.peak.load(); const bool q = pk > 1e-4f; rows = {{"PEAK", q ? juce::String(20.0f * std::log10(pk), 1) + " dB" : "-inf", nullptr, nullptr, 0}, {"LOUD", q ? juce::String((int)std::lround(pr.engine.lufs.load())) + " LUFS" : "-", nullptr, nullptr, 0}, {"SAFE", pr.valueText(gp(SAFE)), [this](int) { pr.setValue(gp(SAFE), pr.value(gp(SAFE)) >= .5f ? 0.0f : 1.0f); }, nullptr, 0}}; }
    else if (view() == 2) { const bool have = !P.song.parts.empty(); rows = {{"PART", have ? two(selPart + 1) + " " + juce::String(P.song.parts[(size_t)selPart].name).substring(0, 8) : juce::String("-"), [this](int d) { const int n = (int)pr.project().song.parts.size(); if (n) selPart = (selPart + d + n) % n; }, [this] { partMenu(selPart); }, 0}, tempo, {"BARS", juce::String(P.song.bars()), [this](int d) { if (!pr.project().song.parts.empty()) pr.edit([this, d](Project &q) { auto &b = q.song.parts[(size_t)selPart].blocks; b = juce::jlimit(1, 8, b + d); }); }, nullptr, 0}}; }
    else rows = {{"PATTERN", two(sp + 1), [this](int d) { pr.curPat = (pr.shownPattern() + d + NPAT) % NPAT; if (pr.playing()) pr.songMode = false; }, [this] { patternMenu(); }, 0}, tempo, {"LENGTH", juce::String(P.pat[sp].len), [this, sp](int d) { pr.edit([=](Project &q) { auto &l = q.pat[sp].len; l = juce::jlimit(1, NSTEP, l + d); }); }, [this] { lengthMenu(); }, 0}};
    for (int i = 0; i < 3; ++i) { const float y = i == 0 ? 146.0f : i == 1 ? 187.0f : 228.0f; auto &r = rows[(size_t)i]; T(r.a, 66, y, {22, 1.4f, 'l', i ? 0xffa0a0a0 : 0xffc4c4c4}); T(r.b, 206, y, {24, 1.4f, 'l', i ? 0xffd0d0d0 : WH}); if (r.f) arrows(362, y, i ? 0xff767676 : 0xffb0b0b0, r.f); if (r.kind == 1) zone({200, y - 18, 140, 36}, TEMPO, -1, -1, {}, "TEMPO"); else if (r.m) { auto m = r.m; zone({200, y - 18, 140, 36}, BTN, -1, -1, [m](auto &) { m(); }, r.a == "PART" ? "PART" : "PATTERN"); } }
    vline(436, 111, 262); const int gk[5] = {gp(SWING), gp(FILL), gp(PUNCH), gp(PUMP), gp(MASS)}; for (int i = 0; i < 5; ++i) K(530 + (float)i * 150, 159, 43, gk[i]);
    vline(1224, 111, 262); static const char *const VN[4] = {"PATTERN", "SOUND", "SONG", "MIX"}; for (int i = 0; i < 4; ++i) { const float y = 127 + (float)i * 39; led(1271, y, view() == i); T(VN[i], 1300, y, {23, 1.4f, 'l', view() == i ? WH : 0xffa0a0a0}); zone({1256, y - 19, 166, 38}, BTN, -1, -1, [this, i](auto &) { setView(i); }); } vline(1440, 111, 262);
    if (g) { juce::Path p; const float P1[3][8] = {{-150, 0, -52, -98, -14, -98, -112, 0}, {-98, 0, 0, -98, 0, -60, -60, 0}, {-46, 0, 0, -46, 0, 0, 0, 0}}; for (auto &q : P1) { p.startNewSubPath(q[0], q[1]); for (int k = 1; k < 4; ++k) p.lineTo(q[k * 2], q[k * 2 + 1]); p.closeSubPath(); } p.applyTransform(juce::AffineTransform::scale(.98f).translated(1630, 224)); g->setGradientFill(juce::ColourGradient(C(0xff505050), 1528, 224, C(0xff666666), 1630, 155, false)); g->fillPath(p); }
}
void Face::nums(const std::function<juce::String(int)> &f, int on, bool strong) { for (int i = 0; i < 16; ++i) { const bool o = i == on; const auto t = f(i); if (t.isEmpty()) continue; T(t, CX(i) + CW / 2, 338, {i % 4 || !strong ? 18.5f : 20.5f, 1.4f, 'c', o ? WH : i % 4 ? 0xff848484 : 0xffc6c6c6}); if (o) { glow({CX(i), 352, CW, 2.4f}, .8f, 5); rc(CX(i), 352, CW, 2.4f, WH); } } }
void Face::names(bool wide)
{
    const int sel = pr.sel.load(); bool solo = false; for (int t = 0; t < NTR; ++t) solo |= pr.value(tp(t, SOLO)) >= .5f;
    rc(ML - 14, RY(sel) - 20, wide ? MR - ML + 28 : 192, 40, 0x0affffff);
    for (int i = 0; i < NTR; ++i) {
        const bool s = pr.value(tp(i, SOLO)) >= .5f, m = pr.value(tp(i, MUTE)) >= .5f || (solo && !s); const float y = RY(i);
        if (m) frameR({ML, y - 2.5f, 24, 5}, 0xff5a5a5a, 1); else { if (i == sel || s) glow({ML, y - 1.3f, 24, 2.6f}, .8f, 6); rc(ML, y - (s ? 3.0f : 1.3f), 24, s ? 6.0f : 2.6f, i == sel || s ? WH : 0xffa8a8a8); }
        T(TRACK[i], 87, y, {23.5f, 1.4f, 'l', i == sel ? WH : m ? 0xff666666 : 0xffb4b4b4}); zone({ML - 10, y - 21, 50, 42}, BTN, i, -1, [this, i](const juce::MouseEvent &e) { const int p = tp(i, e.mods.isShiftDown() || e.mods.isAltDown() || e.mods.isPopupMenu() ? SOLO : MUTE); pr.setValue(p, pr.value(p) >= .5f ? 0.0f : 1.0f); }, "TRACK"); zone({ML + 40, y - 21, 150, 42}, NAME, i, -1, {}, "TRACK");
    }
}
void Face::viewPattern()
{
    const int sp = pr.shownPattern(); const auto &P = pr.project().pat[sp]; const int pages = juce::jmax(1, (P.len + 15) / 16); if (pr.page.load() >= pages) pr.page = pages - 1; const int pg = pr.page.load();
    int now = -1; if (pr.playing() && (!pr.dawMode.load() || pr.linked.load())) { const long k = (long)std::floor(pr.posNow.load()); long s = k; if (!pr.engine.host && pr.songMode.load() && !pr.project().song.parts.empty()) { const long tot = (long)pr.project().song.bars() * 16; s = tot > 0 ? k % tot : 0; int in = 0; pr.project().song.at((int)(s / 128), in); s = s % 128 + 128L * in; } now = (int)(((s % P.len) + P.len) % P.len) - pg * 16; }
    names(true); if (pages > 1) { T("PAGE " + juce::String(pg + 1) + "/" + juce::String(pages), ML, 338, {18.5f, 1.4f, 'l', LO}); arrows(174, 338, 0xff8a8a8a, [this, pages](int d) { pr.page = (pr.page.load() + d + pages) % pages; }); }
    nums([&](int i) { return juce::String(pg * 16 + i + 1); }, now, true);
    bool solo = false; for (int t = 0; t < NTR; ++t) solo |= pr.value(tp(t, SOLO)) >= .5f;
    for (int t = 0; t < NTR; ++t) { const bool m = pr.value(tp(t, MUTE)) >= .5f || (solo && pr.value(tp(t, SOLO)) < .5f); for (int i = 0; i < 16; ++i) {
        const int s = pg * 16 + i; const R r(CX(i), RY(t) - 17, CW, 34); const auto &x = P.s[t][s]; const bool in = s < P.len; float v = x.vel ? .24f + .76f * std::pow((float)x.vel / 127.0f, 1.6f) : 0; if (m) v *= .35f;
        if (!in) { frameR(r, 0xff181818, 1); continue; } stepBox(r, v, t * 16 + i);
        if (i == now && !x.vel) frameR(r, 0x30ffffff, 1);
        if (x.vel) {
            /* chance, condition: one line or two; the ratchet's cuts then shrink to ticks at the bottom */
            const juce::uint32 ink = v > .5f ? 0xff0a0a0a : WH; const bool pc = x.prob < 100, cd = x.cond != 0, rt = x.rat > 1; const float cy = r.getCentreY() - (rt && (pc || cd) ? 3.5f : 0);
            for (int k = 1; k < x.rat; ++k) { const float rx = r.getX() + r.getWidth() * (float)k / (float)x.rat - 1.5f; if (pc || cd) rc(rx, r.getBottom() - 8, 3, 6, ink); else rc(rx, r.getY() + 2, 3, r.getHeight() - 4, 0xff0b0b0b); }
            if (pc && cd) { T(juce::String(condText(x.cond)), r.getCentreX(), cy - (rt ? 6 : 7), {rt ? 13.5f : 15, 0, 'c', ink, true}); T(juce::String(x.prob) + "%", r.getCentreX(), cy + (rt ? 6 : 8), {rt ? 13.5f : 15, 0, 'c', ink, true}); }
            else if (pc || cd) T(cd ? juce::String(condText(x.cond)) : juce::String(x.prob) + "%", r.getCentreX(), cy, {17, 0, 'c', ink, true});
        }
        zone(r.expanded(0, 4), STEP, t, s, {}, "STEP"); } }
}
void Face::viewSong()
{
    const auto &S = pr.project().song; const int tot = S.blocks(), pages = juce::jmax(1, (tot + 15) / 16); songPage = juce::jlimit(0, pages - 1, songPage); names(true);
    if (pages > 1) { T("PAGE " + juce::String(songPage + 1) + "/" + juce::String(pages), ML, 338, {18.5f, 1.4f, 'l', LO}); arrows(174, 338, 0xff8a8a8a, [this, pages](int d) { songPage = (songPage + d + pages) % pages; }); }
    const int now = tot > 0 ? (int)((long)(pr.posNow.load() / 128.0) % tot) - songPage * 16 : -1; nums([&](int i) { const int b = songPage * 16 + i; return b < tot ? juce::String(b * 8 + 1) : juce::String(); }, now, false);
    for (int i = 0; i < 16; ++i) { const int b = songPage * 16 + i; if (b >= tot) { for (int t = 0; t < NTR; ++t) frameR({CX(i), RY(t) - 17, CW, 34}, 0xff181818, 1); continue; } int in = 0; const auto &p = S.parts[(size_t)S.at(b, in)]; for (int t = 0; t < NTR; ++t) { const R r(CX(i), RY(t) - 17, CW, 34); stepBox(r, p.on[in] & (1u << t) ? (i == now ? 1.0f : .46f) : 0.0f, t * 16 + i); zone(r.expanded(0, 4), CELL, t, b, {}, "SONG"); } }
}
const std::vector<float> &Face::wave(int t, int spot)
{
    float e[NTP]; juce::String key; for (int p = 0; p < NTP; ++p) { e[p] = pr.value(tp(t, p)); if ((p >= E1 && p <= F8) || p == ENGINE || (p >= F1 && p <= F4) || p == F6) key << (int)(e[p] * 500) << ","; } if (spot >= 0) { e[E1] = (float)spot / 11.0f; e[E7] = 0; } const float hz = 27.5f * std::pow(2.0f, std::round(pr.value(t == KICK ? tp(KICK, E2) : gp(KEY)) * 12.0f) / 12.0f); key << hz;
    auto &w = waves[t * 100 + spot + 1]; if (w.first == key) return w.second; w.first = key; Common c; c.sr = 32000; c.isr = 1.0f / 32000; Rng rn; std::vector<float> v; const int n = (int)((spot >= 0 ? .30f : .45f) * c.sr); v.reserve((size_t)n);
    if (t == KICK) { KickV k; k.start(c, e, 1, hz); for (int i = 0; i < n; ++i) { float r = 0; v.push_back(k.tick(r)); } } else if (t == FM) { FmV k; k.start(c, e, 1, hz * 2, (int)std::lround(e[E2] * 14) + (int)std::lround((e[F1] - .5f) * 10), rn); for (int i = 0; i < n; ++i) v.push_back(k.tick()); } else { DrumV k; k.start(c, t, e, 1, hz, rn); for (int i = 0; i < n; ++i) v.push_back(k.tick()); }
    float m = 1e-6f; for (float x : v) m = juce::jmax(m, std::fabs(x)); std::vector<float> o; const int N = spot >= 0 ? 120 : 700; for (int i = 0; i < N; ++i) { float hi = -9, lo = 9; const size_t a = (size_t)((juce::int64)i * n / N), b = juce::jmax(a + 1, (size_t)((juce::int64)(i + 1) * n / N)); for (size_t k = a; k < b && k < v.size(); ++k) { hi = juce::jmax(hi, v[k]); lo = juce::jmin(lo, v[k]); } o.push_back(hi / m); o.push_back(lo / m); } w.second = o; return w.second;
}
void Face::viewSound()
{
    names(false); const int t = pr.sel.load(); auto shape = [&](const std::vector<float> &w, R r, float m, juce::uint32 c, bool gl) { if (!g) return; juce::Path p; const int n = (int)w.size() / 2; for (int i = 0; i < n; ++i) { const float x = r.getX() + r.getWidth() * (float)i / (float)(n - 1), y = m - w[(size_t)i * 2] * r.getHeight() / 2; if (i) p.lineTo(x, y); else p.startNewSubPath(x, y); } for (int i = n - 1; i >= 0; --i) p.lineTo(r.getX() + r.getWidth() * (float)i / (float)(n - 1), m - w[(size_t)i * 2 + 1] * r.getHeight() / 2); p.closeSubPath();
        if (gl) for (int k = 4; k > 0; --k) { g->setColour(C(0xffebebeb).withAlpha(.045f)); g->strokePath(p, juce::PathStrokeType((float)k * 5.0f)); } g->setColour(C(c)); g->fillPath(p); g->strokePath(p, juce::PathStrokeType(gl ? 2.0f : 1.3f)); };
    if (t == FM) {
        const float w = (MR - 247 + 10) / 12, sp = pr.value(tp(FM, E1)) * 11.0f; for (int i = 0; i < 12; ++i) { const R r(247 + (float)i * w, 360, w - 10, 184); const bool c = i == (int)std::lround(sp); const float v = juce::jmax(0.0f, 1.0f - std::fabs((float)i - sp) / 1.6f); if (c) glow(r, .45f, 9); rc(r.getX(), r.getY(), r.getWidth(), r.getHeight(), c ? 0xff181818 : 0xff0d0d0d); frameR(r, c ? 0xffdadada : 0xff262626, c ? 1.5f : 1.1f); T(SPOT[i], r.getCentreX(), 338, {18.5f, 1.4f, 'c', c ? WH : 0xff8a8a8a}); shape(wave(FM, i), r.reduced(9, 18), 452, grey(92 + 138 * v), false); }
        const float x = 247 + sp * w + (w - 10) / 2; glow({x - 1.2f, 352, 2.4f, 200}, .7f, 6); rc(x - 1.2f, 352, 2.4f, 200, WH); zone({247, 324, MR - 247, 228}, SPOTS, tp(FM, E1), -1, {}, "SPOT");
    } else {
        for (int k = 0; k < 9; ++k) { const float x = 247 + (float)k / 9.0f * (MR - 247); rc(x, 356, 1, 192, 0xff1b1b1b); T(k ? juce::String(k * 50) : juce::String("0 ms"), k ? x : x + 22, 338, {18.5f, 1.4f, 'c', 0xff848484}); } rc(247, 452, MR - 247, 1, 0xff222222); shape(wave(t), {247, 364, MR - 247, 176}, 452, 0xffd8d8d8, true); zone({247, 356, MR - 247, 192}, BTN, -1, -1, [this, t](auto &) { pr.hit(t, 1.0f); });
    }
    for (int i = 0; i < 7; ++i) K(330 + (float)i * 203, 621, 43, tp(t, E1 + i), {}, i == 0);
}
void Face::viewMix()
{
    names(true); T("LEVEL", 247, 338, {18.5f}); static const int KP[4] = {PAN, HALL, DLY, PUMPA}; for (int i = 0; i < 4; ++i) T(info(tp(1, KP[i])).label, 1010 + (float)i * 88, 338, {18.5f, 1.4f, 'c'}); T("MUTE", 1383, 338, {18.5f, 1.4f, 'c'}); T("SOLO", 1467, 338, {18.5f, 1.4f, 'c'}); T("dB", MR, 338, {18.5f, 1.4f, 'r'});
    for (int t = 0; t < NTR; ++t) {
        const float y = RY(t), x = 247, w = 690; const bool m = pr.value(tp(t, MUTE)) >= .5f; const float mt = pr.engine.meter[t].load(), lv = mt < 1e-4f ? 0 : juce::jlimit(0.0f, 1.0f, 1.0f + 20.0f * std::log10(mt) / 48.0f), v = pr.value(tp(t, LEVEL));
        for (int i = 0; i < 46; ++i) { const float q = (float)i / 46; rc(x + (float)i * w / 46, y - 4, w / 46 - 3, 8, q < lv ? grey(215, .4f + .5f * q) : 0xff1b1b1b); }
        const float fx = x + v * (w - 26); if (g) { g->setColour(C(0x90000000)); g->fillRect(fx - 3, y - 13, 32.0f, 36.0f); } rc(fx, y - 17, 26, 34, 0xff262626); frameR({fx, y - 17, 26, 34}, 0x2effffff, 1); rc(fx + 11.3f, y - 14, 3.4f, 28, m ? 0xff777777 : 0xffe6e6e6); zone({x - 4, y - 21, w + 8, 42}, FADER, tp(t, LEVEL));
        for (int i = 0; i < 4; ++i) { const float kx = 1010 + (float)i * 88; knobAt(kx, y, 15, pr.value(tp(t, KP[i])), t * 9 + i); zone({kx - 24, y - 21, 48, 42}, KNOB, tp(t, KP[i])); }
        const R a(1354, y - 17, CW, 34), b(1438, y - 17, CW, 34); stepBox(a, m ? 1.0f : 0.0f, t + 300); stepBox(b, pr.value(tp(t, SOLO)) >= .5f ? 1.0f : 0.0f, t + 320); zone(a, TOGGLE, tp(t, MUTE)); zone(b, TOGGLE, tp(t, SOLO)); T(pr.valueText(tp(t, LEVEL)).upToFirstOccurrenceOf(" ", false, false), MR, y, {21, 1.4f, 'r', m ? 0xff666666 : 0xffb0b0b0});
    }
}
void Face::lane()
{
    const int t = pr.sel.load(), k = pr.lane[t], sp = pr.shownPattern(), pg = view() == 0 ? pr.page.load() : 0; const auto &P = pr.project().pat[sp]; const float base = pr.value(tp(t, k)); T(TRACK[t], ML, 768, {23.5f, 1.4f, 'l', WH}); const juce::String val = pr.textFor(tp(t, k), base); if (juce::String(TRACK[t]).length() + val.length() < 13) T(val, 204, 768, {18, 1.4f, 'r', LO});
    box({ML, 790, 162, 34}, info(tp(t, k)).label, [this](auto &) { laneMenu(); }, false, "AUTOMATION"); int now = -1; if (pr.playing()) { const long s = (long)std::floor(pr.posNow.load()); now = (int)(((s % P.len) + P.len) % P.len) - pg * 16; }
    for (int i = 0; i < 16; ++i) { const float x = CX(i); const int s = pg * 16 + i; if (s >= P.len) { frameR({x, 753, CW, 80}, 0xff141414, 1); continue; } const float l = P.lock[t][k][s]; const bool on = !std::isnan(l); const float h = juce::jmax(2.2f, 78 * (on ? l : base)); rc(x, 753, CW, 80, 0xff0e0e0e); rc(x, 793, CW, 1, 0xff181818);
        if (on) { if (g) { g->setGradientFill(juce::ColourGradient(C(i == now ? 0xffc8c8c8 : 0xff868686), 0, 833 - h, C(i == now ? 0xff555555 : 0xff262626), 0, 833, false)); g->fillRect(x, 833 - h, CW, h); } glow({x, 833 - h, CW, 2.2f}, i == now ? .8f : .4f, 4); rc(x, 833 - h, CW, 2.2f, i == now ? WH : 0xffd6d6d6); } else rc(x, 833 - h, CW, 1.4f, i == now ? 0xffa0a0a0 : 0xff4a4a4a);
        zone({x - 6, 750, CW + 12, 86}, LANE, s, -1, {}, "AUTOMATION"); }
}
void Face::song()
{
    const bool away = pr.linked.load() && pr.hostPlaying.load();   /* D4WN leads: the song is over there */
    const auto &S = pr.project().song; const int tot = S.blocks(), bars = S.bars(); const double bpm = pr.bpm(); auto mmss = [&](double b) { const int s = (int)(b * 240.0 / bpm); return juce::String(s / 60) + ":" + two(s % 60); };
    const double bar = bars > 0 ? std::fmod(pr.posNow.load() / 16.0, (double)bars) : 0; const bool sm = pr.songMode.load() && !away; T("SONG", ML, 877, {23.5f}); T(mmss(sm ? bar : bars), 204, 877, {18, 1.4f, 'r', LO});
    const R b(ML, 896, 162, 34); if (sm) { glow(b, .5f, 8); rc(ML, 896, 162, 34, 0xff191919); frameR(b, 0xffd8d8d8, 1.6f); } else frameR(b, 0xff3a3a3a); led(ML + 20, 913, sm, 11); T(pr.linked.load() ? "IN BEAT" : "PLAY SONG", ML + 38, 913, {19, 1, 'l', sm ? WH : 0xffbcbcbc}); zone(b, BTN, -1, -1, [this](auto &) { const bool was = pr.songMode.load(); if (was && pr.playing()) { const auto &q = pr.project().song; const int n = q.blocks(); int in = 0; if (n > 0) { selPart = juce::jmax(0, q.at((int)((long)(pr.posNow.load() / 128.0) % n), in)); pr.curPat = q.parts[(size_t)selPart].pat; } } pr.songMode = !was; }, "PLAY SONG");
    box({ML, 940, 76, 34}, "+PART", [this](auto &) { pr.edit([this](Project &q) { if (q.song.parts.size() >= 32) return; Part p; juce::String("PART " + juce::String(q.song.parts.size() + 1)).copyToUTF8(p.name, sizeof p.name); p.pat = pr.curPat.load(); q.song.parts.insert(q.song.parts.begin() + (q.song.parts.empty() ? 0 : selPart + 1), p); }); if (pr.project().song.parts.size() > 1) ++selPart; });
    box({128, 940, 76, 34}, "COPY", [this](auto &) { if (pr.project().song.parts.empty()) return; pr.edit([this](Project &q) { if (q.song.parts.size() < 32) { const Part p = q.song.parts[(size_t)selPart]; q.song.parts.insert(q.song.parts.begin() + selPart + 1, p); } }); ++selPart; });
    T(sm ? "BAR " + juce::String((int)bar + 1) : juce::String("LOOPS"), ML, 994, {18, 1.4f, 'l', LO}); T(sm ? "OF " + juce::String(bars) : "PAT " + two(pr.curPat.load() + 1), 204, 994, {18, 1.4f, 'r', LO}); if (tot == 0) { T("NO PARTS YET: +PART ADDS THE PATTERN YOU HEAR", 262, 932, {20, 1.4f, 'l', LO}); return; }
    const float U = (MR - 247 + 8) / (float)tot; float x = 247; int blk = 0; const int nowB = (int)(bar / 8.0);
    for (int i = 0; i < (int)S.parts.size(); ++i) {
        const auto &p = S.parts[(size_t)i]; const float w = (float)p.blocks * U - 8; const bool c = sm ? nowB >= blk && nowB < blk + p.blocks : i == selPart && p.pat == pr.curPat.load(), s = i == selPart; const R r(x, 862, w, 141); if (c) glow(r, .4f, 9); rc(x, 862, w, 141, c ? 0xff191919 : 0xff0c0c0c); frameR(r, c ? 0xffdadada : s ? 0xff6a6a6a : 0xff2b2b2b, c ? 1.6f : 1.2f);
        const juce::String nm(p.name); const float nw = (float)nm.length() * 12.4f; if (w > nw + 50) T(two(p.pat + 1), x + w - 12, 880, {18, 1.4f, 'r', LO}); if (w > nw + 20) T(nm, x + 12, 880, {20, 1.4f, 'l', c ? WH : 0xffacacac}); else if (w > 44) T(nm.substring(0, juce::jmax(1, (int)((w - 20) / 12.4f))), x + 12, 880, {20, 1.4f, 'l', c ? WH : 0xffacacac});
        const int n = p.blocks * 2; const float in = w > 60 ? 12.0f : 5.0f, bw = (w - 2 * in + 3) / (float)n; for (int k = 0; k < NTR; ++k) for (int j = 0; j < n; ++j) { const bool on = p.on[j / 2] & (1u << k); const bool past = sm && (blk * 2 + j) < (int)(bar / 4.0); rc(x + in + (float)j * bw, 898 + (float)k * 9.6f, juce::jmax(1.0f, bw - 3), 6, on ? (c ? (past ? 0xff8a8a8a : 0xffd2d2d2) : past ? 0xff4a4a4a : 0xff666666) : 0xff161616); }
        if (w > 90) T(juce::String(p.blocks * 8) + " BARS", x + 12, 989, {17, 1.4f, 'l', LO}); zone(r, PART, i, blk, {}, "PART"); x += w + 8; blk += p.blocks;
    }
    if (!sm) return; const float X = 247 + (float)(bar / 8.0) * U; glow({X, 893, 2.2f, 82}, .7f, 5); rc(X, 893, 2.2f, 82, WH);
}
void Face::foot()
{
    const bool mix = view() == 3; const int t = pr.sel.load(); const bool kick = t == KICK, fm = t == FM; T(mix ? "MASTER" : TRACK[t], ML, 1050, {23.5f, 1.4f, 'l', WH}); if (mix || juce::String(TRACK[t]).length() < 7) T(mix ? "ROOM" : fm ? "SPOT" : "ENGINE", 204, 1050, {17, 1.4f, 'r', LO});
    const juce::String eng = mix ? pr.valueText(gp(ROOM)) : fm ? pr.valueText(tp(FM, E1)) : juce::String(engineName(t, choice(pr.value(tp(t, ENGINE)), juce::jmax(2, engineCount(t))))); frameR({ML, 1072, 162, 38}, 0xff3a3a3a); T(eng, ML + 81, 1091, {20, 1.4f, 'c', 0xffd0d0d0});
    auto turn = [this, mix, fm, t](int d) { if (mix) pr.setValue(gp(ROOM), (float)((choice(pr.value(gp(ROOM)), 3) + d + 3) % 3) / 2.0f); else if (fm) pr.setValue(tp(FM, E1), (float)(((int)std::lround(pr.value(tp(FM, E1)) * 11) + d + 12) % 12) / 11.0f); else if (engineCount(t) > 1) { const int n = engineCount(t); pr.setValue(tp(t, ENGINE), (float)((choice(pr.value(tp(t, ENGINE)), n) + d + n) % n) / (float)(n - 1)); } if (!mix && !pr.playing()) pr.hit(t, .9f); };
    tri(ML + 15, 1091, 6.5f, -.72f, 0xffa0a0a0); tri(ML + 147, 1091, 6.5f, .72f, 0xffa0a0a0); zone({ML, 1072, 81, 38}, BTN, -1, -1, [turn](auto &) { turn(-1); }); zone({ML + 81, 1072, 81, 38}, BTN, -1, -1, [turn](auto &) { turn(1); });
    if (mix) box({ML, 1122, 162, 32}, "MUTES OFF", [this](auto &) { for (int k = 0; k < NTR; ++k) for (int p : {MUTE, SOLO}) if (pr.value(tp(k, p)) >= .5f) pr.setValue(tp(k, p), 0); });
    else if (view() == 1) box({ML, 1122, 162, 32}, "RANDOM", [this, t](auto &) { juce::Random r; std::vector<std::pair<int, float>> many; for (int k = E1; k <= E7; ++k) if (!(t == KICK && k == E2)) { const float d = info(tp(t, k)).def; many.push_back({tp(t, k), t == FM ? r.nextFloat() : juce::jlimit(0.0f, 1.0f, d + (r.nextFloat() - .5f) * .7f)}); } pr.setMany(many); if (!pr.playing()) pr.hit(t, .9f); });
    else box({ML, 1122, 162, 32}, "EDIT SOUND", [this](auto &) { setView(1); });
    static const char *const CP[3][3] = {{"ENVELOPE", "FILTER", "SEND"}, {"ATTACK", "ROOM", "LOW END"}, {"HALL + DELAY", "DELAY TIME", "SUM"}}; const int w = mix ? 2 : kick ? 1 : 0; const float VX[3] = {236, 762, 1150}, X[8] = {322, 442, 562, 682, 848, 968, 1236, 1356};
    for (int i = 0; i < 3; ++i) { vline(VX[i], 1036, 1176); T(CP[w][i], VX[i] + 26, 1040, {17, 2.4f, 'l', LO}); }
    const int PM[8] = {gp(HSIZE), gp(HDECAY), gp(DFEED), gp(DARK), gp(DWIDTH), gp(DDIRT), gp(GLUE), gp(MASTER)}, PT[8] = {F1, F2, F3, F4, F5, F6, kick ? (int)F7 : (int)HALL, kick ? (int)F8 : (int)DLY}; for (int i = 0; i < 8; ++i) K(X[i], 1097, 31, mix ? PM[i] : tp(t, PT[i]));
    const int op = mix ? gp(DTIME) : tp(t, OPT); for (int i = 0; i < 3; ++i) { const float y = 1070 + (float)i * 33; const bool on = choice(pr.value(op), 3) == i; led(1040, y, on, 15); T(pr.textFor(op, (float)i / 2), 1060, y, {19.5f, 1.4f, 'l', on ? WH : 0xff9c9c9c}); zone({1028, y - 16, 116, 32}, BTN, op, -1, [this, op, i](auto &) { pr.setValue(op, (float)i / 2); }); }
    vline(1424, 1036, 1176); const bool pl = pr.playing(); const R r(1450, 1050, 180, 68); if (pl) { glow(r, .5f, 9); rc(1450, 1050, 180, 68, 0xff191919); frameR(r, 0xffd8d8d8, 1.6f); glow({1494, 1078, 12, 12}, .7f, 8); } else frameR(r, 0xff4a4a4a, 1.4f);
    if (pl) { rc(1489, 1074, 20, 20, WH); T("STOP", 1524, 1084, {25, 2, 'l', WH}); } else { tri(1500, 1084, 11, .9f, pl ? WH : HI); T("PLAY", 1524, 1084, {25, 2, 'l', pl ? WH : HI}); } zone(r, BTN, -1, -1, [this](auto &) { pr.togglePlay(); }, pl ? "STOP" : "PLAY");
    box({1450, 1132, 50, 34}, "REC", [this](auto &) { pr.rec = !pr.rec.load(); if (pr.rec.load() && pr.songMode.load()) { pr.songMode = false; message("REC PLAYS INTO THE PATTERN"); } }, pr.rec.load()); box({1508, 1132, 50, 34}, "TAP", [this](auto &) { pr.tap(); });
    box({1566, 1132, 64, 34}, "FILL", {}, pr.value(gp(FILLNOW)) >= .5f, "FILL NOW"); zs.back().k = HOLD; zs.back().a = gp(FILLNOW);
}
void Face::util()
{
    const float y = 1219; const O o{18, 1.4f, 'l', 0xff929292}; float x = ML; auto item = [&](const char *t, std::function<void(const juce::MouseEvent &)> f, bool on = true) { O q = o; if (!on) q.c = 0xff555555; const float e = T(t, x, y, q); zone({x - 8, y - 16, e - x + 16, 34}, BTN, -1, -1, std::move(f)); x = e + 26; };
    item("UNDO", [this](auto &) { pr.undo(); }, pr.canUndo()); item("REDO", [this](auto &) { pr.redo(); }, pr.canRedo()); rc(x - 8, y - 8, 1.3f, 16, 0xff3c3c3c); x += 14; item("EXPORT TRACK", [this](auto &) { doExport(0); }); item("STEMS", [this](auto &) { doExport(1); }); item("MIDI", [this](auto &) { doExport(2); });
    const float ex = pr.exportProgress.load(); if (ex >= 0) T("EXPORT " + juce::String((int)(ex * 100)) + " %", x + 20, y, {18, 1.4f, 'l', WH}); else if (note.isNotEmpty() && juce::Time::getMillisecondCounter() < noteTill) T(note, x + 20, y, {18, 1.4f, 'l', WH});
    O r = o; r.a = 'r'; T("SWTDR34MZ", MR, y, r); if (g) { auto &G = *g; const float cx = 1486; G.setColour(C(0xff929292)); juce::Path c; c.addRoundedRectangle(cx, y - 7, 15, 13, 5, 5, false, false, true, true); G.strokePath(c, juce::PathStrokeType(1.7f)); juce::Path h; h.addCentredArc(cx + 16, y - 2, 3.6f, 3.6f, 0, .17f, 3.07f, true); G.strokePath(h, juce::PathStrokeType(1.6f)); G.fillEllipse(cx + 3.6f, y - 4.6f, 4, 4); G.fillEllipse(cx + 7.3f, y - 4.6f, 4, 4); juce::Path v; v.addTriangle(cx + 3.7f, y - 1.7f, cx + 11.2f, y - 1.7f, cx + 7.45f, y + 2.8f); G.fillPath(v); }
    zone({1476, y - 16, 38, 34}, BTN, -1, -1, [](auto &) { juce::URL(swtd::KofiButton::url).launchInDefaultBrowser(); }, "KO-FI"); O q = o; q.a = 'c'; q.s = 20; T("?", 1458, y, q); zone({1442, y - 16, 32, 34}, BTN, -1, -1, [this](auto &) { helpMenu(); }, "HELP"); rc(1430, y - 8, 1.3f, 16, 0xff3c3c3c); r.c = 0xff767676; T("CPU " + juce::String((int)std::lround(pr.cpu.load() * 100)) + " %", 1412, y, r);
}

/* ---------------------------------------------------------------- the hand */
void Face::setView(int v) { pr.uiView = juce::jlimit(0, 3, v); repaint(); }
const Face::Zone *Face::at(juce::Point<float> p) const { for (auto i = zs.rbegin(); i != zs.rend(); ++i) if (i->r.contains(p)) return &*i; return nullptr; }
void Face::setStep(int t, int s, int vel, bool first) { const int sp = pr.shownPattern(); pr.edit([=](Project &q) { auto &x = q.pat[sp].s[t][s]; if (x.vel == 0 && vel > 0) { x.prob = 100; x.rat = 1; x.cond = 0; } x.vel = (juce::uint8)juce::jlimit(0, 127, vel); }, first); }
void Face::setLane(int s, float v, bool first) { const int t = pr.sel.load(), k = pr.lane[t], sp = pr.shownPattern(); const auto &i = info(tp(t, k)); if (!std::isnan(v)) { v = juce::jlimit(0.0f, 1.0f, v); if (i.steps > 1) v = std::round(v * (float)(i.steps - 1)) / (float)(i.steps - 1); } pr.edit([=](Project &q) { q.pat[sp].lock[t][k][s] = v; }, first); }
void Face::setCell(int t, int b, bool on, bool first) { pr.edit([=](Project &q) { int in = 0; const int i = q.song.at(b, in); if (i >= 0) { auto &m = q.song.parts[(size_t)i].on[in]; m = (juce::uint8)(on ? m | (1u << t) : m & ~(1u << t)); } }, first); }
void Face::mouseDown(const juce::MouseEvent &e)
{
    grabKeyboardFocus(); dragging = false; const auto p = pos(e); const Zone *z = at(p); if (z == nullptr) return; drag = *z; dragging = true; moved = false; painting = false; dragP = p; const bool menu = e.mods.isPopupMenu();
    switch (drag.k) {
    case BTN: { auto f = drag.fn; dragging = false; if (f) f(e); break; }
    case KNOB: case FADER: case SPOTS: { auto *q = pr.param(drag.a); if (menu) { dragging = false; swtd::MidiLearn::showMenuFor(*this, q); break; } if (e.mods.isCommandDown()) { dragging = false; break; } dragV = pr.value(drag.a); swtd::gestureBegin(q); if (drag.k == SPOTS) { mouseDrag(e); if (!pr.playing()) pr.hit(FM, .9f); } break; }
    case HOLD: if (menu) { dragging = false; swtd::MidiLearn::showMenuFor(*this, pr.param(drag.a)); break; } swtd::gestureBegin(pr.param(drag.a)); pr.param(drag.a)->setValueNotifyingHost(1.0f); repaint(); break;
    case TOGGLE: dragging = false; if (menu) swtd::MidiLearn::showMenuFor(*this, pr.param(drag.a)); else pr.setValue(drag.a, pr.value(drag.a) >= .5f ? 0.0f : 1.0f); break;
    case STEP: { const int v = pr.project().pat[pr.shownPattern()].s[drag.a][drag.b].vel; if (menu) { dragging = false; pr.sel = drag.a; stepMenu(drag.a, drag.b); break; } if (drag.a != pr.sel.load() && v == 0) pr.sel = drag.a; dragVel = v; paintTo = v ? 0 : e.mods.isShiftDown() ? 127 : 96; began = v == 0; if (!v) setStep(drag.a, drag.b, paintTo, true); break; }
    case LANE: if (menu) { setLane(drag.a, std::numeric_limits<float>::quiet_NaN(), true); painting = true; dragVel = -1; } else { dragVel = 0; setLane(drag.a, 1.0f - (p.y - 755) / 78.0f, true); } break;
    case CELL: { int in = 0; const auto &S = pr.project().song; const int i = S.at(drag.b, in); if (i < 0) break; selPart = i; if (menu) { dragging = false; partMenu(i); break; } paintTo = S.parts[(size_t)i].on[in] & (1u << drag.a) ? 0 : 1; setCell(drag.a, drag.b, paintTo != 0, true); break; }
    case NAME: dragging = false; pr.sel = drag.a; if (!pr.playing() && !menu) pr.hit(drag.a, .9f); else if (pr.rec.load() && !menu) pr.hit(drag.a, .9f); break;
    case PART: dragging = false; selPart = drag.a; if (menu) partMenu(drag.a); else pr.playPart(drag.a); break;
    case TEMPO: dragV = (float)pr.bpm(); break;
    }
    repaint();
}
void Face::mouseDrag(const juce::MouseEvent &e)
{
    if (!dragging) return; const auto p = pos(e); if (!moved && p.getDistanceFrom(dragP) > 4) moved = true; const float fine = e.mods.isShiftDown() ? .2f : 1.0f;
    switch (drag.k) {
    case KNOB: { auto *q = pr.param(drag.a); dragV = juce::jlimit(0.0f, 1.0f, dragV + (dragP.y - p.y + (p.x - dragP.x) * .3f) / 260.0f * fine); dragP = p; if (q) { const float v = q->getNormalisableRange().snapToLegalValue(dragV); if (std::fabs(v - q->getValue()) > 1e-6f) q->setValueNotifyingHost(v); } break; }
    case FADER: { dragV = juce::jlimit(0.0f, 1.0f, dragV + (p.x - dragP.x) / 664.0f * fine); dragP = p; pr.param(drag.a)->setValueNotifyingHost(dragV); break; }
    case SPOTS: { const float w = (MR - 247 + 10) / 12; pr.param(drag.a)->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, (p.x - 247 - (w - 10) / 2) / w / 11.0f)); break; }
    case TEMPO: if (moved) pr.setTempo(std::round((dragV + (dragP.y - p.y) / 4.0f * fine) * 10.0f) / 10.0f); break;
    case STEP: { if (!moved) break; const Zone *z = at(p); if (!painting && std::fabs(p.x - dragP.x) > 30) { painting = true; if (dragVel) { setStep(drag.a, drag.b, 0, !began); began = true; } } if (painting) { if (z && z->k == STEP && z->a == drag.a && pr.project().pat[pr.shownPattern()].s[z->a][z->b].vel != paintTo) setStep(z->a, z->b, paintTo, false); } else if (std::fabs(p.y - dragP.y) > 5) { const int v = juce::jlimit(8, 127, (dragVel ? dragVel : 96) + (int)(dragP.y - p.y)); setStep(drag.a, drag.b, v, !began); began = true; } break; }
    case LANE: { const Zone *z = at({p.x, juce::jlimit(753.0f, 832.0f, p.y)}); if (z && z->k == LANE) setLane(z->a, dragVel < 0 ? std::numeric_limits<float>::quiet_NaN() : 1.0f - (p.y - 755) / 78.0f, false); break; }
    case CELL: { const Zone *z = at(p); if (z && z->k == CELL) setCell(z->a, z->b, paintTo != 0, false); break; }
    default: break;
    }
    repaint();
}
void Face::mouseUp(const juce::MouseEvent &)
{
    if (!dragging) return; dragging = false; if (drag.k == HOLD) { pr.param(drag.a)->setValueNotifyingHost(0.0f); swtd::gestureEnd(pr.param(drag.a)); }
    else if (drag.k == KNOB || drag.k == FADER || drag.k == SPOTS) swtd::gestureEnd(pr.param(drag.a));
    else if (drag.k == STEP && !moved && dragVel) setStep(drag.a, drag.b, 0, true);
    repaint();
}
void Face::mouseDoubleClick(const juce::MouseEvent &e)
{
    const Zone *z = at(pos(e)); if (z == nullptr || e.mods.isPopupMenu()) return;
    if (z->k == KNOB || z->k == FADER) { pr.setValue(z->a, info(z->a).def); dragV = info(z->a).def; } else if (z->k == NAME) setView(1); repaint();
}
void Face::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    const Zone *z = at(pos(e)); if (z == nullptr) return;
    if (z->k == KNOB || z->k == FADER || z->k == SPOTS) { const int n = swtd::wheelSteps(this, w); if (n == 0) return; auto *q = pr.param(z->a); if (q == nullptr) return; swtd::gestureTouch(this, q); const int st = info(z->a).steps; const float v = juce::jlimit(0.0f, 1.0f, q->getValue() + (float)n * (st > 1 ? 1.0f / (float)(st - 1) : e.mods.isShiftDown() ? .005f : .02f)); q->setValueNotifyingHost(q->getNormalisableRange().snapToLegalValue(v)); repaint(); }
    else if (z->k == TEMPO) { const int n = swtd::wheelSteps(this, w); if (n) pr.setTempo((float)pr.bpm() + (float)n); }
}
void Face::mouseMove(const juce::MouseEvent &e) { const Zone *z = at(pos(e)); setMouseCursor(z == nullptr ? juce::MouseCursor::NormalCursor : z->k == KNOB || z->k == TEMPO ? juce::MouseCursor::UpDownResizeCursor : z->k == FADER || z->k == SPOTS ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::PointingHandCursor); }
bool Face::keyPressed(const juce::KeyPress &k)
{
    const auto c = juce::ModifierKeys::commandModifier; if (k == juce::KeyPress::spaceKey) { pr.togglePlay(true); return true; }
    if (k == juce::KeyPress('z', c, 0)) return pr.undo(); if (k == juce::KeyPress('y', c, 0) || k == juce::KeyPress('z', c | juce::ModifierKeys::shiftModifier, 0)) return pr.redo();
    const int n = (int)k.getTextCharacter() - '1'; if (!k.getModifiers().isCommandDown() && n >= 0 && n < NTR) { pr.sel = n; pr.hit(n, .9f); return true; } return false;
}
swtd::Found Face::under(juce::Point<int> q) const { swtd::Found f; if (const Zone *z = at(q.toFloat() / scale())) { if (z->k == KNOB || z->k == FADER || z->k == SPOTS || z->k == TOGGLE || z->k == HOLD) { f.param = pr.param(z->a); f.label = info(z->a).label; } else f.label = z->tip; } return f; }

/* ---------------------------------------------------------------- the menus */
static juce::PopupMenu::Options here(juce::Component &c) { return juce::PopupMenu::Options().withParentComponent(nullptr).withTargetComponent(&c).withMousePosition(); }
void Face::stepMenu(int t, int s)
{
    const int sp = pr.shownPattern(); const auto x = pr.project().pat[sp].s[t][s]; juce::PopupMenu m, a, b; m.addSectionHeader(juce::String(TRACK[t]) + "  STEP " + juce::String(s + 1)); m.addItem(1, "Accent", true, x.vel > 110); m.addItem(2, "Normal", true, x.vel > 60 && x.vel <= 110); m.addItem(3, "Ghost", true, x.vel > 0 && x.vel <= 60); m.addItem(4, "Off", true, x.vel == 0);
    for (int p : {100, 90, 75, 50, 33, 25, 10}) a.addItem(100 + p, juce::String(p) + " %", true, x.prob == p); for (int r = 1; r <= 4; ++r) b.addItem(300 + r, r == 1 ? "Off" : juce::String(r) + " x", true, x.rat == r); m.addSubMenu("Chance", a); m.addSubMenu("Ratchet", b);
    { juce::PopupMenu c; c.addItem(400, "Off", true, x.cond == 0); c.addSeparator();
      static const char *const ORD[8] = {"1st", "2nd", "3rd", "4th", "5th", "6th", "7th", "8th"};
      for (int n = 2; n <= 8; ++n) { juce::PopupMenu e; for (int k = 1; k <= n; ++k) e.addItem(400 + condOf(k, n), juce::String(k) + ":" + juce::String(n) + "   the " + ORD[k - 1] + " of " + juce::String(n) + " rounds", true, x.cond == condOf(k, n)); int ca = x.cond, a1 = 0, b1 = 0; c.addSubMenu("Every " + juce::String(n) + " rounds", e, true, nullptr, condRatio(ca, a1, b1) && b1 == n); }
      c.addSeparator(); static const char *const CN[8] = {"1ST   only the first round", "!1ST   never in the first round", "FILL   only during a fill", "!FILL   never during a fill", "PRE   if this track's last condition played", "!PRE   if it did not", "NEI   if the track above's last condition played", "!NEI   if it did not"};
      for (int k = 0; k < 8; ++k) c.addItem(400 + C_FIRST + k, CN[k], k < 6 || t > 0, x.cond == C_FIRST + k);
      m.addSubMenu("Condition", c, true, nullptr, x.cond != 0); } m.addSeparator(); m.addItem(5, "Clear this track"); m.addItem(6, "Clear all automation of this track");
    m.showMenuAsync(here(*this), [this, sp, t, s](int r) { if (r == 0) return; pr.edit([=](Project &q) { auto &P = q.pat[sp]; auto &y = P.s[t][s]; if (r <= 4) y.vel = (juce::uint8)(r == 1 ? 120 : r == 2 ? 88 : r == 3 ? 50 : 0); else if (r == 5) for (auto &z : P.s[t]) z = Step(); else if (r == 6) for (auto &l : P.lock[t]) for (float &f : l) f = std::numeric_limits<float>::quiet_NaN(); else { if (y.vel == 0) y.vel = 88; if (r >= 400) y.cond = (juce::uint8)(r - 400); else if (r > 300) y.rat = (juce::uint8)(r - 300); else y.prob = (juce::uint8)(r - 100); } }); repaint(); });
}
void Face::partMenu(int i)
{
    if (i < 0 || i >= (int)pr.project().song.parts.size()) return; const auto p = pr.project().song.parts[(size_t)i]; juce::PopupMenu m, a, b; m.addSectionHeader(p.name); m.addItem(1, "Rename..."); for (int k = 0; k < NPAT; ++k) a.addItem(100 + k, "Pattern " + two(k + 1) + (pr.project().pat[k].empty() ? "  (empty)" : ""), true, p.pat == k); m.addSubMenu("Pattern", a); for (int k = 1; k <= 8; ++k) b.addItem(200 + k, juce::String(k * 8) + " bars", true, p.blocks == k); m.addSubMenu("Length", b); m.addSeparator(); m.addItem(2, "Earlier", i > 0); m.addItem(3, "Later", i + 1 < (int)pr.project().song.parts.size()); m.addItem(4, "Duplicate"); m.addItem(5, "Delete", pr.project().song.parts.size() > 1);
    m.showMenuAsync(here(*this), [this, i](int r) {
        if (r == 0) return; if (r == 1) { dlg = std::make_unique<juce::AlertWindow>("PART", "Its name:", juce::MessageBoxIconType::NoIcon); dlg->addTextEditor("n", pr.project().song.parts[(size_t)i].name); dlg->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey)); dlg->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey)); juce::Component::SafePointer<Face> sp(this); dlg->enterModalState(true, juce::ModalCallbackFunction::create([sp, i](int k) { if (sp == nullptr) return; const auto n = sp->dlg->getTextEditorContents("n").trim().toUpperCase().substring(0, 11); sp->dlg->setVisible(false); juce::MessageManager::callAsync([sp] { if (sp) sp->dlg.reset(); }); if (k == 1 && n.isNotEmpty()) sp->pr.edit([=](Project &q) { n.copyToUTF8(q.song.parts[(size_t)i].name, sizeof(Part::name)); }); }), false); return; }
        pr.edit([=](Project &q) { auto &v = q.song.parts; auto &x = v[(size_t)i]; if (r >= 200) x.blocks = r - 200; else if (r >= 100) x.pat = r - 100; else if (r == 2) std::swap(v[(size_t)i], v[(size_t)i - 1]); else if (r == 3) std::swap(v[(size_t)i], v[(size_t)i + 1]); else if (r == 4 && v.size() < 32) { const Part c = x; v.insert(v.begin() + i, c); } else if (r == 5) v.erase(v.begin() + i); }); if (r == 2) selPart = i - 1; if (r == 3) selPart = i + 1; repaint(); });
}
void Face::laneMenu()
{
    const int t = pr.sel.load(); juce::PopupMenu m; m.addSectionHeader(juce::String(TRACK[t]) + ": automate"); const auto &P = pr.project().pat[pr.shownPattern()]; for (int p = 0; p < NTP; ++p) if (lockable(p) && info(tp(t, p)).used && !(t == KICK && (p == F8 || p == F6))) m.addItem(1 + p, juce::String(info(tp(t, p)).label) + (P.hasLane(t, p) ? "  *" : ""), true, pr.lane[t] == p); m.addSeparator(); m.addItem(900, "Clear this lane", P.hasLane(t, pr.lane[t]));
    m.showMenuAsync(here(*this), [this, t, here = juce::Component::SafePointer<juce::Component>(this)](int r) { if (r == 0 || here == nullptr) return; if (r == 900) { const int sp = pr.shownPattern(), k = pr.lane[t]; pr.edit([=](Project &q) { for (float &f : q.pat[sp].lock[t][k]) f = std::numeric_limits<float>::quiet_NaN(); }); } else if (r > 0) pr.lane[t] = r - 1; repaint(); });
}
void Face::patternMenu()
{
    juce::PopupMenu m, c; const int sp = pr.shownPattern(); for (int i = 0; i < NPAT; ++i) { m.addItem(1 + i, "Pattern " + two(i + 1) + (pr.project().pat[i].empty() ? "  (empty)" : ""), true, i == sp); c.addItem(100 + i, two(i + 1) + (pr.project().pat[i].empty() ? "  (empty)" : ""), i != sp); } m.addSeparator(); m.addSubMenu("Copy this pattern to", c); m.addItem(50, "Clear this pattern");
    m.showMenuAsync(here(*this), [this, sp, here = juce::Component::SafePointer<juce::Component>(this)](int r) { if (r == 0 || here == nullptr) return; if (r >= 100) { pr.edit([=](Project &q) { q.pat[r - 100] = q.pat[sp]; }); pr.curPat = r - 100; } else if (r == 50) pr.edit([=](Project &q) { q.pat[sp].clear(); }); else if (r > 0) { pr.curPat = r - 1; if (pr.playing()) pr.songMode = false; } repaint(); });
}
void Face::lengthMenu() { juce::PopupMenu m; const int sp = pr.shownPattern(); for (int n : {8, 12, 16, 24, 32, 48, 64}) m.addItem(n, juce::String(n) + " steps", true, pr.project().pat[sp].len == n); m.addSeparator(); m.addItem(100, "Double (copy the first half)", pr.project().pat[sp].len <= 32); m.showMenuAsync(here(*this), [this, sp](int r) { if (r == 0) return; pr.edit([=](Project &q) { auto &P = q.pat[sp]; if (r < 100) { P.len = r; return; } for (int s = 0; s < P.len; ++s) for (int t = 0; t < NTR; ++t) { P.s[t][s + P.len] = P.s[t][s]; for (auto &l : P.lock[t]) l[s + P.len] = l[s]; } P.len *= 2; }); repaint(); }); }
void Face::kitMenu()
{
    juce::PopupMenu m; for (int i = 0; i < pr.getNumPrograms(); ++i) { if (i == kits()) m.addSectionHeader("YOUR KITS"); m.addItem(1 + i, pr.getProgramName(i), true, i == pr.getCurrentProgram()); } m.addSeparator(); m.addItem(1000, "Save this kit..."); m.addItem(1001, "Open the kits folder"); m.addItem(1002, "Read the kits folder again"); m.showMenuAsync(here(*this), [this, here = juce::Component::SafePointer<juce::Component>(this)](int r) { if (r == 0 || here == nullptr) return; if (r == 1000) saveKit(); else if (r == 1001) { DtProcessor::kitFolder().createDirectory(); DtProcessor::kitFolder().startAsProcess(); } else if (r == 1002) pr.readKits(); else if (r > 0) pr.setCurrentProgram(r - 1); repaint(); });
}
void Face::saveKit()
{
    dlg = std::make_unique<juce::AlertWindow>("SAVE KIT", "The sounds, the patterns and the song:", juce::MessageBoxIconType::NoIcon); dlg->addTextEditor("n", pr.getCurrentProgram() < kits() ? juce::String("MY KIT") : pr.getProgramName(pr.getCurrentProgram())); dlg->addButton("SAVE", 1, juce::KeyPress(juce::KeyPress::returnKey)); dlg->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey)); juce::Component::SafePointer<Face> sp(this);
    dlg->enterModalState(true, juce::ModalCallbackFunction::create([sp](int k) { if (sp == nullptr) return; const auto n = sp->dlg->getTextEditorContents("n"); sp->dlg->setVisible(false); juce::MessageManager::callAsync([sp] { if (sp) sp->dlg.reset(); }); if (k == 1) sp->message(sp->pr.saveKit(n) ? "SAVED" : "COULD NOT SAVE"); }), false);
}
void Face::doExport(int what)
{
    if (what < 2 && pr.exportProgress.load() >= 0) return; auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("DICHT").getChildFile("Export"); dir.createDirectory(); const auto f = dir.getNonexistentChildFile("DICHT " + pr.getProgramName(pr.getCurrentProgram()), what == 2 ? ".mid" : ".wav");
    chooser = std::make_unique<juce::FileChooser>(what == 0 ? "Export the track" : what == 1 ? "Export the stems (a file per track)" : "Export as MIDI", f, what == 2 ? "*.mid" : "*.wav"); juce::Component::SafePointer<Face> sp(this);
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [sp, what](const juce::FileChooser &c) { if (sp == nullptr) return; const auto r = c.getResult(); if (r == juce::File()) return; if (what == 2) sp->message(sp->pr.exportMidi(r.withFileExtension("mid")) ? "MIDI SAVED" : "COULD NOT WRITE THE FILE"); else sp->pr.exportAudio(r.withFileExtension("wav"), what == 1, [sp](bool ok, juce::String) { if (sp) sp->message(ok ? "EXPORT DONE" : "COULD NOT WRITE THE FILE"); }); });
}
void Face::helpMenu()
{
    juce::PopupMenu m; m.addItem(1, "Tooltips", true, swtd::HelpSettings::tips()); m.addItem(2, "DAW: the sequencer stays quiet, MIDI notes play", true, pr.dawMode.load()); m.addItem(3, "Follow the DAW's tempo", true, !pr.ownTempo.load()); m.addSeparator(); m.addSectionHeader("MIDI: 36 kick, 38 snare, 39 clap, 42 hats, 46 open, 51 ride, 43 perc, 60 and up FM"); m.addItem(5, "The manual"); m.addItem(4, "The homepage"); m.showMenuAsync(here(*this), [this](int r) { if (r == 5) juce::URL("https://swtdr34mz-afk.github.io/manuals/dicht/").launchInDefaultBrowser(); if (r == 1) swtd::HelpSettings::setTips(!swtd::HelpSettings::tips()); else if (r == 2) pr.setDaw(!pr.dawMode.load()); else if (r == 3) pr.ownTempo = !pr.ownTempo.load(); else if (r == 4) juce::URL("https://swtdr34mz-afk.github.io").launchInDefaultBrowser(); });
}

/* draws only when something moved */
void Face::timerCallback()
{
    if (movedAt != 0) { if (now() - movedAt < 140) return; movedAt = 0; still = {}; winsize::remember((double)scale()); repaint(); }
    juce::uint32 h = 2166136261u; auto mix = [&h](int x) { h = (h ^ (juce::uint32)x) * 16777619u; }; const bool pl = pr.playing(); mix(pl); mix(pl ? (int)std::floor(pr.posNow.load()) : (int)(pr.posNow.load() / 16)); mix(pr.changes.load()); mix(pr.shownPattern()); mix(pr.sel.load()); mix(pr.uiView.load()); mix(pr.page.load()); mix(pr.songMode.load()); mix(pr.rec.load()); mix((int)(pr.bpm() * 10)); mix((int)(pr.exportProgress.load() * 100)); mix(pr.canUndo() * 2 + pr.canRedo()); mix(note.isNotEmpty() && juce::Time::getMillisecondCounter() < noteTill); mix((int)(pr.cpu.load() * 50));
    for (int p = 0; p < NP; ++p) mix((int)(pr.value(p) * 4000)); if (view() == 3) { for (auto &m : pr.engine.meter) { const float v = m.load(); mix(v < 1e-4f ? 0 : (int)(20 * std::log10(v))); } mix((int)(pr.engine.peak.load() * 200)); }
    if (h != lastSum) { lastSum = h; repaint(); }
}
std::vector<juce::String> Face::check()
{
    std::vector<juce::String> bad; auto say = [&](const juce::String &s) { bad.push_back(s); }; for (size_t i = 0; i < marks.size(); ++i) { const auto &a = marks[i]; if (a.second.getX() < 20 || a.second.getRight() > (float)W - 20 || a.second.getBottom() > (float)H - 6) say("EDGE " + a.first); for (size_t j = i + 1; j < marks.size(); ++j) if (a.second.reduced(1).intersects(marks[j].second.reduced(1))) say(a.first + " x " + marks[j].first); }
    for (auto &z : zs) { if (z.k != STEP && z.k != KNOB && z.k != BTN && z.k != CELL) continue; const R r = z.k == STEP || z.k == CELL ? z.r.reduced(2, 5) : z.r.reduced(2); for (auto q : {juce::Point<float>(r.getX(), r.getCentreY()), juce::Point<float>(r.getRight() - .5f, r.getCentreY()), juce::Point<float>(r.getCentreX(), r.getY()), juce::Point<float>(r.getCentreX(), r.getBottom() - .5f)}) { const auto *h = at(q); if (h != &z) { say("HIT " + juce::String((int)z.k) + "/" + juce::String(z.a) + "/" + juce::String(z.b) + " at " + q.toString()); break; } } } return bad;
}

/* ---------------------------------------------------------------- the window */
DtEditor::DtEditor(DtProcessor &p) : AudioProcessorEditor(p), proc(p), face(p)
{
    addAndMakeVisible(face); const double W = Face::W, H = Face::H; auto area = juce::Rectangle<int>(0, 0, 1920, 1080); if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) area = d->userArea;
    const double fit = juce::jlimit(.35, 2.0, juce::jmin((area.getWidth() - 40) / W, (area.getHeight() - 90) / H)); const double kept = proc.uiScale.load(); const bool set = proc.uiScaleSet.load();
    setResizable(true, true); setResizeLimits((int)(W * .35), (int)(H * .35), (int)(W * fit), (int)(H * fit)); if (auto *c = getConstrainer()) c->setFixedAspectRatio(W / H);
    double s = set ? kept : winsize::last(juce::jmin(1.0, fit * .78)); s = juce::jlimit(.35, fit, s); sized = true; setSize((int)std::lround(W * s), (int)std::lround(H * s));
    tips.setFinder([this](juce::Component &c, juce::Point<int> q) -> swtd::Found { if (&c == &face) return face.under(q); return {}; }); swtd::fitToScreen(*this);
}
DtEditor::~DtEditor() { winsize::remember((double)proc.uiScale.load()); }
void DtEditor::resized() { face.setBounds(getLocalBounds()); if (!sized) return; const float s = (float)getWidth() / (float)Face::W; proc.uiScale = s; proc.uiScaleSet = true; }   /* the file is written when the hand rests: Face::timerCallback */
juce::AudioProcessorEditor *DtProcessor::createEditor() { if (!uiKeep) uiKeep = std::make_shared<juce::SharedResourcePointer<DtShared>>(); return new DtEditor(*this); }
