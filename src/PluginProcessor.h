/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DICHT) */
/* DICHT as a plugin and a standalone app: the engine (dsp/), its parameters for the host, sixteen patterns and the
 * song, the kits, undo, live recording, the export of the whole track, its stems and MIDI. */
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "../common/SwtdGesture.h"
#include "../common/SwtdMidiLearn.h"
#include "../common/SwtdLink.h"
#include "../dsp/Engine.h"

class DtProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost, private juce::Timer
{
public:
    DtProcessor();
    ~DtProcessor() override;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DICHT"; }
    bool acceptsMidi() const override { return true; }
    std::optional<juce::String> getNameForMidiNoteNumber(int note, int channel) override;      /* KICK, SNARE ... on the DAW's piano roll */
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return wrapperType == wrapperType_VST3 ? std::numeric_limits<double>::infinity() : 6.0; }
    int getNumPrograms() override { return dt::kits() + userKits.size(); }
    int getCurrentProgram() override { return curKit; }
    void setCurrentProgram(int i) override;
    const juce::String getProgramName(int i) override;
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    swtd::MidiLearn midiLearn;

    juce::RangedAudioParameter *param(int p) const { return prm[(size_t)p]; }
    float value(int p) const { return prm[(size_t)p] != nullptr ? prm[(size_t)p]->getValue() : dt::info(p).def; }
    void setValue(int p, float v);          /* one whole gesture */
    juce::String valueText(int p) const { return textFor(p, value(p)); }
    juce::String textFor(int p, float v) const;

    /* the patterns and the song: the message thread writes through edit() (under the lock), the engine gets a copy */
    const dt::Project &project() const { return pr; }
    void edit(const std::function<void(dt::Project &)> &f, bool newStep = true);   /* newStep false: joins the undo step before (a drag) */
    bool undo(); bool redo();
    void setMany(const std::vector<std::pair<int, float>> &v);                    /* knobs in one go, one UNDO step (RANDOM) */
    bool canUndo() const { return !undos.empty(); } bool canRedo() const { return !redos.empty(); }
    std::atomic<int> curPat{0};
    int shownPattern() const { return songMode.load() && playing() ? patNow.load() : curPat.load(); }

    /* PLAY / STOP. A press of SPACE often reaches the DAW as well: then DICHT stopped and the DAW started with the same
     * press, and it ran on. So: STOP always silences the sequencer, also under a running DAW; a DAW that starts or stops
     * within half a second of our own press belongs to that press. */
    void setPlay(bool on); void togglePlay(bool fromKey = false); void playPart(int part);
    juce::uint32 fakeNow = 0;              /* (the tests' clock) */
    bool playing() const { return hostPlaying.load() || internalPlay.load(); }
    /* PLAY after STOP begins at the 1 again. Only a place chosen while stopped (a click on a song part) counts, once. */
    void locateBar(int bar) { const double s = (double)bar * 16.0; seek.store(s); if (!playing()) { posNow.store(s); startAt.store(s); } }
    void hit(int t, float vel) { pad[t].store(vel); }
    void setTempo(float bpm); void tap();
    double bpm() const { return bpmNow.load(); }
    std::atomic<bool> hostPlaying{false}, internalPlay{false}, songMode{true}, rec{false}, dawMode{false}, ownTempo{false};
    /* DAWLESS: DICHT's own sequencer plays. DAW: it stays quiet, notes play. linked: DAW, and the host is D4WN - its BEAT
     * shows and plays these patterns (common/SwtdLink.h), so no note is ever heard twice */
    std::atomic<bool> linked{false};
    void drainHost();
    void setDaw(bool on) { linked = false; dawMode = on; ++changes; }
    std::atomic<double> jumpTo{-1}, startAt{0}, posNow{0}, bpmNow{127}, seek{-1};
    std::atomic<int> patNow{0};
    dt::Engine engine;
    std::atomic<float> cpu{0};

    /* kits: the factory's, then Documents/DICHT/Kits */
    static juce::File kitFolder(); void readKits(); bool saveKit(const juce::String &name); juce::StringArray userKits; int curKit = 0;
    /* the export: the song (or, without song mode, eight times the pattern), offline, in the background */
    void exportAudio(const juce::File &target, bool stems, std::function<void(bool, juce::String)> done);
    bool exportMidi(const juce::File &f) const;
    std::atomic<float> exportProgress{-1};

    /* the window's state */
    std::atomic<int> uiView{0}, sel{dt::FM}, page{0}; int lane[dt::NTR];
    std::atomic<float> uiScale{0.62f}; std::atomic<bool> uiScaleSet{false};
    std::shared_ptr<void> uiKeep;
    std::atomic<int> changes{0};           /* counts everything that needs a new picture */

private:
    juce::uint32 now() const { return fakeNow != 0 ? fakeNow : juce::Time::getMillisecondCounter(); }
    std::atomic<bool> hostRaw{false}, ignoreHost{false}; std::atomic<juce::uint32> userStopAt{0}, userPlayAt{0}, hostStopAt{0}, keyAt{0};
    static BusesProperties buses(); static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    juce::AudioProcessorValueTreeState apvts; std::vector<juce::RangedAudioParameter *> prm; std::vector<std::atomic<float> *> raw;
    dt::Project pr; juce::SpinLock lock; uint32_t dirty = 0; bool songDirty = false;
    struct Snap { std::vector<std::pair<int, std::shared_ptr<dt::Pattern>>> pats; dt::Song song; std::vector<std::pair<int, float>> par; int kit = -1; }; Snap back(const Snap &s) const; void apply(const Snap &s); std::vector<Snap> undos, redos;
    static void restore(dt::Project &, const Snap &); Snap diff(const dt::Project &from, const dt::Project &to) const;
    juce::ValueTree state(bool kitOnly); void load(const juce::ValueTree &, bool kitOnly); void all() { const juce::SpinLock::ScopedLockType l(lock); dirty = 0xffff; songDirty = true; ++changes; }
    std::atomic<float> pad[dt::NTR];
    struct RecHit { int pat, track, step; float vel; }; juce::AbstractFifo recFifo{256}; std::array<RecHit, 256> recBuf;
    struct HostRow { int kind, pat, to, len; juce::uint8 vel[dt::NSTEP], prob[dt::NSTEP]; }; juce::AbstractFifo hostFifo{128}; std::vector<HostRow> hostBuf = std::vector<HostRow>(128); void writeLink(juce::ValueTree &v) const;
    void timerCallback() override; double lastPpq = -1; std::vector<double> taps; bool wasPlaying = false; std::unique_ptr<juce::ThreadPool> pool;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DtProcessor)
};
