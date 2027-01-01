/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DICHT) */
/* The window. One picture, 1672 x 1240, drawn by scene(): the same code draws every control and notes where it is, so
 * what you see is what you hit. Four views (PATTERN, SOUND, SONG, MIX) share the head, the automation, the song and
 * the bottom row. */
#pragma once
#include "PluginProcessor.h"
#include "TipsText.h"
#include <map>
#include "../common/SwtdPicture.h"

struct DtShared {   /* the font, freed with the last window */
    DtShared(); ~DtShared() { face = nullptr; } juce::Typeface::Ptr face;
};

struct DtPen { float s = 21, ls = 1.4f; char a = 'l'; juce::uint32 c = 0xffa6a6a6; bool nr = false; };

class Face : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    static constexpr int W = 1672, H = 1240;
    enum Kind { KNOB, BTN, STEP, LANE, FADER, NAME, TOGGLE, CELL, PART, TEMPO, SPOTS, HOLD };
    struct Zone { juce::Rectangle<float> r; Kind k; int a = -1, b = -1; std::function<void(const juce::MouseEvent &)> fn; const char *tip = ""; };
    explicit Face(DtProcessor &);
    ~Face() override { stopTimer(); letGo(); }
    void letGo() { if (dragging && drag.k == HOLD) { dragging = false; pr.param(drag.a)->setValueNotifyingHost(0.0f); swtd::gestureEnd(pr.param(drag.a)); } }   /* the window closes under a held FILL */
    void paint(juce::Graphics &) override; void resized() override;
    bool moving() const { return movedAt != 0; } int drawn = 0; juce::uint32 fakeNow = 0;   /* for the self test: how often the picture was really drawn */
    void mouseDown(const juce::MouseEvent &) override; void mouseDrag(const juce::MouseEvent &) override; void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override; void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override; void mouseMove(const juce::MouseEvent &) override;
    bool keyPressed(const juce::KeyPress &) override;
    const std::vector<Zone> &zones() const { return zs; }
    std::vector<juce::String> check();                      /* the self test: texts and controls that touch or leave the panel */
    swtd::Found under(juce::Point<int>) const;
    int view() const { return pr.uiView.load(); } void setView(int v);
    void tick() { timerCallback(); }

private:
    using R = juce::Rectangle<float>; using C = juce::Colour;
    using O = DtPen;
    void scene(); void draw(juce::Graphics &); void ground(juce::Graphics &, float phys); float T(const juce::String &, float x, float y, O o = {});
    void rc(float x, float y, float w, float h, juce::uint32 c) { if (g) { g->setColour(C(c)); g->fillRect(x, y, w, h); } }
    void glow(R r, float a, float size); void led(float x, float y, bool on, float s = 17); void tri(float x, float y, float s, float d, juce::uint32 c); void frameR(R r, juce::uint32 c, float w = 1.3f);
    void vline(float x, float a, float b); void hline(float y); void arrows(float x, float y, juce::uint32 c, std::function<void(int)> f);
    void knobAt(float x, float y, float r, float v, int seed); void K(float x, float y, float r, int param, const juce::String &label = {}, bool strong = false, const juce::String &val = {});
    void stepBox(R r, float v, int seed); void box(R r, const juce::String &t, std::function<void(const juce::MouseEvent &)> f, bool lit = false, const char *tip = "");
    void head(); void names(bool wide); void lane(); void song(); void foot(); void util(); void viewPattern(); void viewSound(); void viewSong(); void viewMix(); void nums(const std::function<juce::String(int)> &, int on, bool strong);
    void zone(R r, Kind k, int a = -1, int b = -1, std::function<void(const juce::MouseEvent &)> f = {}, const char *tip = "") { zs.push_back({r, k, a, b, std::move(f), tip}); }
    const Zone *at(juce::Point<float>) const; juce::Point<float> pos(const juce::MouseEvent &e) const { return e.position / scale(); } float scale() const { return (float)getWidth() / (float)W; }
    float RY(int i) const { return 379.5f + (float)i * 43.9f; } float CX(int i) const { return 247.0f + (float)i * 85.13f + (float)(i / 4) * 16.0f; }
    void timerCallback() override; void stepMenu(int t, int s); void partMenu(int i); void laneMenu(); void kitMenu(); void patternMenu(); void lengthMenu(); void helpMenu(); void saveKit(); void doExport(int what); void nudge(int param, int dir);
    void setStep(int t, int s, int vel, bool first); void setLane(int s, float v, bool first); void setCell(int t, int bl, bool on, bool first); void message(const juce::String &m) { note = m; noteTill = juce::Time::getMillisecondCounter() + 4000; repaint(); }
    const std::vector<float> &wave(int t, int spot = -1);
    DtProcessor &pr; juce::SharedResourcePointer<DtShared> sh; juce::Graphics *g = nullptr; std::vector<Zone> zs; std::vector<std::pair<juce::String, R>> marks; juce::Image back, still; juce::uint32 movedAt = 0; bool seen = false; juce::uint32 now() const { return fakeNow ? fakeNow : juce::jmax(1u, juce::Time::getMillisecondCounter()); }
    std::map<juce::String, juce::GlyphArrangement> glyphs;
    Zone drag; bool dragging = false, moved = false, painting = false, began = false; float dragV = 0; juce::Point<float> dragP; int dragVel = 0, paintTo = 0; int selPart = 0, songPage = 0; juce::uint32 lastSum = 0; juce::String note; juce::uint32 noteTill = 0; int hover = -1;
    std::map<int, std::pair<juce::String, std::vector<float>>> waves; std::unique_ptr<juce::AlertWindow> dlg; std::unique_ptr<juce::FileChooser> chooser; int seenChanges = -1;
};

class DtEditor : public juce::AudioProcessorEditor
{
public:
    explicit DtEditor(DtProcessor &); ~DtEditor() override;
    void paint(juce::Graphics &gr) override { gr.fillAll(juce::Colour(0xff080808)); }
    void resized() override; Face &getFace() { return face; }
private:
    DtProcessor &proc; Face face; bool sized = false;
    swtd::Tips tips{this, "dicht", kTips}; swtd::ValueEntry values{this, tips};
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
};
