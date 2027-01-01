/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DICHT) */
#include "PluginProcessor.h"
using namespace dt;
static const int NOTE[NTR] = {36, 38, 39, 42, 46, 51, 43, 60};
static int trackOf(int note) { for (int t = 0; t < NTR; ++t) if (NOTE[t] == note) return t; return -1; }

juce::AudioProcessor::BusesProperties DtProcessor::buses()
{
    auto b = BusesProperties().withOutput("Main", juce::AudioChannelSet::stereo(), true);
    for (int t = 0; t < NTR; ++t) b = b.withOutput(TRACK[t], juce::AudioChannelSet::stereo(), false);
    return b;
}
juce::AudioProcessorValueTreeState::ParameterLayout DtProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NP; ++p) {
        const auto &i = info(p); if (!i.used) continue;
        const float st = i.steps > 1 ? 1.0f / (float)(i.steps - 1) : 0.0f;
        l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID(i.id, 1), i.name, juce::NormalisableRange<float>(0.0f, 1.0f, st), i.def,
              juce::AudioParameterFloatAttributes().withStringFromValueFunction([p](float v, int) { return juce::String(text(p, v, nullptr)); })));
    }
    return l;
}
DtProcessor::DtProcessor() : AudioProcessor(buses()), apvts(*this, nullptr, "DICHT", layout())
{
    prm.resize((size_t)NP); raw.resize((size_t)NP);
    for (int p = 0; p < NP; ++p) { prm[(size_t)p] = apvts.getParameter(info(p).id); raw[(size_t)p] = apvts.getRawParameterValue(info(p).id); }
    for (auto &x : pad) x = -1.0f;
    for (int t = 0; t < NTR; ++t) lane[t] = t == KICK ? E1 : F5;
    engine.proj.song.parts.reserve(32); engine.prepare(48000);
    float q[NP]; kit(0, q, pr);                              /* the first kit, sounds and all: a fresh window plays at once */
    for (int p = 0; p < NP; ++p) if (prm[(size_t)p] != nullptr) prm[(size_t)p]->setValueNotifyingHost(q[p]);
    all(); readKits(); startTimerHz(30);
}
DtProcessor::~DtProcessor() { stopTimer(); if (pool) pool->removeAllJobs(true, 20000); }

bool DtProcessor::isBusesLayoutSupported(const BusesLayout &l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i) if (!l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false;
    return l.inputBuses.isEmpty() || l.getMainInputChannelSet().isDisabled();
}
void DtProcessor::prepareToPlay(double sr, int)
{
    for (int p = 0; p < NP; ++p) engine.par[p] = raw[(size_t)p] != nullptr ? raw[(size_t)p]->load() : info(p).def;
    engine.prepare(sr); setLatencySamples(engine.latency()); lastPpq = -1; wasPlaying = false; all();
}
void DtProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); const auto t0 = juce::Time::getHighResolutionTicks();
    for (int p = 0; p < NP; ++p) if (raw[(size_t)p] != nullptr) engine.par[p] = raw[(size_t)p]->load(std::memory_order_relaxed);
    { const juce::SpinLock::ScopedTryLockType l(lock);
      if (l.isLocked() && (dirty != 0 || songDirty)) { for (int i = 0; i < NPAT; ++i) if (dirty & (1u << i)) engine.proj.pat[i] = pr.pat[i]; if (songDirty) engine.proj.song.parts = pr.song.parts; dirty = 0; songDirty = false; } }
    /* the transport: the host's while it plays, ours otherwise */
    bool hostRuns = false; double tempo = bpmOf(engine.par[gp(TEMPO)]), ppq = -1;
    if (auto *ph = getPlayHead()) if (auto po = ph->getPosition()) {
        hostRuns = po->getIsPlaying(); if (auto b = po->getBpm()) if (*b > 20.0 && (hostRuns || !ownTempo.load())) tempo = *b;
        if (hostRuns) if (auto q = po->getPpqPosition()) ppq = *q;
    }
    if (wrapperType == wrapperType_Standalone) { hostRuns = false; tempo = bpmOf(engine.par[gp(TEMPO)]); }
    {
        const auto t = now(); const bool was = hostRaw.load();
        if (hostRuns && !was) { if (t - userStopAt.load() < 500) ignoreHost = true; else internalPlay = false; }                     /* the DAW starts: it leads - unless our STOP was the same press */
        if (!hostRuns && was) { if (!ignoreHost.load()) hostStopAt = t; ignoreHost = false; if (t - userPlayAt.load() >= 500) { internalPlay = false; startAt = 0.0; posNow = 0.0; } }        /* the DAW stops: all stops - unless our PLAY was the same press */
        hostRaw = hostRuns; hostRuns = hostRuns && !ignoreHost.load();
    }
    hostPlaying = hostRuns; bpmNow = tempo; engine.bpm = tempo;
    const bool run = hostRuns || internalPlay.load();
    engine.songMode = songMode.load() && !engine.proj.song.parts.empty(); engine.curPat = curPat.load(); engine.host = linked.load() && hostRuns; engine.seqMute = dawMode.load() && !linked.load();   /* linked and the DAW stands: PLAY plays DICHT's own, to try things */
    if (hostRuns && ppq >= 0) { const double want = ppq * 4.0; if (!wasPlaying || std::fabs(want - engine.pos) > 0.02) engine.locate(want); else engine.pos = want; }
    else { const double s = seek.exchange(-1.0); if (s >= 0) engine.locate(s); else if (run && !wasPlaying) engine.locate(posNow.load()); const double j = jumpTo.exchange(-1.0); if (j >= 0 && run) engine.jump(j); }
    engine.playing = run; wasPlaying = run;
    float *outs[NTR * 2]; for (int t = 0; t < NTR; ++t) { auto *b = getBus(false, t + 1); const bool on = b != nullptr && b->isEnabled(); const int c0 = on ? getChannelIndexInProcessBlockBuffer(false, t + 1, 0) : 0; for (int k = 0; k < 2; ++k) outs[t * 2 + k] = on && c0 + k < buf.getNumChannels() ? buf.getWritePointer(c0 + k) : nullptr; }
    auto record = [&](int t, float v) {
        if (!rec.load() || !engine.playing || engine.songMode) return;
        const auto &p = engine.proj.pat[engine.curPat]; const long s = (long)std::floor(engine.pos + 0.5); int a, x, b, y; recFifo.prepareToWrite(1, a, x, b, y);
        if (x > 0) { recBuf[(size_t)a] = {engine.curPat, t, (int)(((s % p.len) + p.len) % p.len), v}; recFifo.finishedWrite(1); }
    };
    for (int t = 0; t < NTR; ++t) { const float v = pad[t].exchange(-1.0f); if (v >= 0) { engine.hit(t, v); record(t, v); } }
    float *L = buf.getWritePointer(0), *R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : L; int at = 0;
    auto go = [&](int to) { if (to <= at) return; float *o[NTR * 2]; for (int k = 0; k < NTR * 2; ++k) o[k] = outs[k] != nullptr ? outs[k] + at : nullptr; engine.render(L + at, R + at, o, to - at); at = to; };
    for (const auto m : midi) {
        const auto msg = m.getMessage(); go(juce::jlimit(0, n, m.samplePosition));
        if (msg.isSysEx()) {
            HostRow h; int note = 0; h.kind = swtd::link::readHost(msg, h.pat, note, h.len, h.vel, h.prob, NSTEP); if (h.kind == 0) continue; h.to = h.kind == 3 ? note : trackOf(note); if (h.to < 0) continue;
            int a, x, b, y; hostFifo.prepareToWrite(1, a, x, b, y); if (x > 0) { hostBuf[(size_t)a] = h; hostFifo.finishedWrite(1); } continue;
        }
        if (midiLearn.handle(msg, *this)) continue;
        if (engine.host && msg.isNoteOn()) if (const int t = trackOf(msg.getNoteNumber()); t >= 0) { engine.hostHit(msg.getChannel() - 1, t, msg.getFloatVelocity()); if (curPat.exchange(msg.getChannel() - 1) != msg.getChannel() - 1) ++changes; continue; }
        if (msg.isNoteOn()) {
            const int k = msg.getNoteNumber(); const float v = msg.getFloatVelocity(); int t = -1;
            switch (k) { case 35: case 36: t = KICK; break; case 38: case 40: t = SNARE; break; case 39: t = CLAP; break; case 42: case 44: t = HATS; break; case 46: t = OPENHH; break; case 51: case 53: case 59: t = RIDE; break; case 37: case 41: case 43: case 45: case 47: case 48: case 50: case 56: t = PERC; break; default: break; }
            if (t >= 0) { engine.hit(t, v); record(t, v); } else if (k >= 60) { engine.hit(FM, v, k - 60); record(FM, v); }
        } else if (msg.isAllSoundOff()) engine.reset();
    }
    go(n); midi.clear();
    if (run) { if (playing()) posNow = engine.pos; int in = 0; uint32_t mk = 0; juce::ignoreUnused(in, mk); if (engine.host) patNow = engine.hostPat; else if (engine.songMode) { const int bl = engine.proj.song.blocks(); if (bl > 0) { int ins = 0; const int pi = engine.proj.song.at((int)((long)(engine.pos / 128.0) % bl), ins); patNow = engine.proj.song.parts[(size_t)juce::jmax(0, pi)].pat; } } else patNow = curPat.load(); }
    const double sec = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - t0), have = n / juce::jmax(1.0, getSampleRate());
    if (n > 0) cpu = cpu.load() * 0.95f + 0.05f * (float)(sec / have);
}

/* one name per track, on the note the export writes; FM on the five notes per octave that are its own scale steps */
std::optional<juce::String> DtProcessor::getNameForMidiNoteNumber(int note, int)
{
    for (int t = 0; t < NTR; ++t) if (t != FM && NOTE[t] == note) return juce::String(TRACK[t]);
    if (note < NOTE[FM] || note > 96) return {};
    static const int step[12] = {1, 0, 0, 2, 0, 3, 0, 4, 0, 0, 5, 0}; const int k = note - NOTE[FM], s = step[k % 12]; if (s == 0) return {};
    return juce::String(TRACK[FM]) + " " + juce::String(s + 5 * (k / 12));
}

/* ---- parameters */
juce::String DtProcessor::textFor(int p, float v) const { float q[NP] = {}; q[gp(KEY)] = value(gp(KEY)); q[tp(KICK, ENGINE)] = value(tp(KICK, ENGINE)); return text(p, v, q); }
void DtProcessor::setValue(int p, float v) { auto *x = param(p); if (x == nullptr) return; swtd::gestureBegin(x); x->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, v)); swtd::gestureEnd(x); ++changes; }
void DtProcessor::setTempo(float b) { setValue(gp(TEMPO), bpmTo(juce::jlimit(60.0f, 200.0f, b))); ownTempo = true; }
void DtProcessor::tap()
{
    const double now = juce::Time::getMillisecondCounterHiRes(); if (!taps.empty() && now - taps.back() > 1500) taps.clear(); taps.push_back(now); if (taps.size() > 6) taps.erase(taps.begin());
    if (taps.size() >= 3) setTempo((float)(60000.0 * (double)(taps.size() - 1) / (taps.back() - taps.front())));
}
void DtProcessor::setPlay(bool on)
{
    if (on) { if (!playing()) { const double s = songMode.load() ? startAt.load() : 0.0; startAt = 0.0; posNow = s; seek = s; } userPlayAt = now(); userStopAt = now() - 10000; ignoreHost = false; if (!hostRaw.load() || !playing()) internalPlay = true; }
    else { userStopAt = now(); internalPlay = false; if (hostRaw.load()) ignoreHost = true; hostPlaying = false; startAt = 0.0; posNow = 0.0; }
    ++changes;
}
void DtProcessor::togglePlay(bool fromKey)
{
    const auto t = now(); if (fromKey) { if (t - keyAt.load() < 150) return; keyAt = t; }      /* some hosts deliver a key twice */
    if (playing()) setPlay(false); else if (fromKey && t - hostStopAt.load() < 400) return;      /* the DAW was quicker: it has just stopped with this very press */ else setPlay(true);
}
void DtProcessor::playPart(int i)
{
    if (i < 0 || i >= (int)pr.song.parts.size()) return; curPat = pr.song.parts[(size_t)i].pat;
    if (songMode.load()) { int b = 0; for (int k = 0; k < i; ++k) b += pr.song.parts[(size_t)k].blocks; if (internalPlay.load()) jumpTo = b * 128.0; else if (!hostPlaying.load()) locateBar(b * 8); }
    if (!playing()) setPlay(true);
    ++changes;
}

/* ---- editing */
DtProcessor::Snap DtProcessor::diff(const Project &a, const Project &b) const
{
    Snap s; s.song = a.song; for (int i = 0; i < NPAT; ++i) if (std::memcmp(&a.pat[i], &b.pat[i], sizeof(Pattern)) != 0) s.pats.push_back({i, std::make_shared<Pattern>(a.pat[i])}); return s;
}
void DtProcessor::restore(Project &p, const Snap &s) { for (auto &x : s.pats) p.pat[x.first] = *x.second; p.song = s.song; }
void DtProcessor::edit(const std::function<void(Project &)> &f, bool newStep)
{
    auto was = std::make_unique<Project>(pr); auto now = std::make_unique<Project>(pr); f(*now); if (now->song.parts.size() > 32) now->song.parts.resize(32);
    Snap s = diff(*was, *now);
    if (newStep || undos.empty()) { undos.push_back(s); if (undos.size() > 100) undos.erase(undos.begin()); }
    else for (auto &x : s.pats) { bool have = false; for (auto &y : undos.back().pats) have |= y.first == x.first; if (!have) undos.back().pats.push_back(x); }
    redos.clear();
    { const juce::SpinLock::ScopedLockType l(lock); for (auto &x : s.pats) { pr.pat[x.first] = now->pat[x.first]; dirty |= 1u << x.first; } std::swap(pr.song.parts, now->song.parts); songDirty = true; }
    ++changes;
}
/* what takes s back: the patterns and the song, and the knobs s holds */
DtProcessor::Snap DtProcessor::back(const Snap &s) const
{
    auto n = std::make_unique<Project>(pr); restore(*n, s); Snap b = diff(pr, *n); for (auto &x : s.par) b.par.push_back({x.first, value(x.first)}); if (s.kit >= 0) b.kit = curKit; return b;
}
void DtProcessor::apply(const Snap &s)
{
    { const juce::SpinLock::ScopedLockType l(lock); restore(pr, s); } for (auto &x : s.par) setValue(x.first, x.second); if (s.kit >= 0 && s.kit < getNumPrograms()) curKit = s.kit; all();
}
bool DtProcessor::undo() { if (undos.empty()) return false; const Snap s = undos.back(); undos.pop_back(); redos.push_back(back(s)); apply(s); return true; }
bool DtProcessor::redo() { if (redos.empty()) return false; const Snap s = redos.back(); redos.pop_back(); undos.push_back(back(s)); apply(s); return true; }
void DtProcessor::setMany(const std::vector<std::pair<int, float>> &v)
{
    edit([](Project &) {}); for (auto &x : v) { undos.back().par.push_back({x.first, value(x.first)}); } for (auto &x : v) setValue(x.first, x.second); ++changes;
}
/* what the host (D4WN's BEAT) changed: into the patterns, not into UNDO (the host has its own) */
void DtProcessor::drainHost()
{
    int a, x, b, y; hostFifo.prepareToRead(hostFifo.getNumReady(), a, x, b, y); if (x + y == 0) return;
    {
        const juce::SpinLock::ScopedLockType l(lock);
        for (int i = 0; i < x + y; ++i) {
            const HostRow &h = hostBuf[(size_t)(i < x ? a + i : b + i - x)];
            if (h.kind == 3) { pr.pat[h.to] = pr.pat[h.pat]; dirty |= 1u << h.to; continue; }
            auto &p = pr.pat[h.pat]; p.len = juce::jlimit(1, NSTEP, h.len); dirty |= 1u << h.pat;
            for (int s = 0; s < h.len; ++s) { auto &q = p.s[h.to][s]; if (q.vel == 0) q.cond = 0; q.vel = h.vel[s]; if (h.vel[s] != 0) q.prob = h.prob[s]; }
        }
    }
    hostFifo.finishedRead(x + y); ++changes;
}
/* SWTD Link: the voices, every pattern in use and the song, for a host that shows them (D4WN) */
void DtProcessor::writeLink(juce::ValueTree &v) const
{
    std::vector<swtd::link::Voice> vs((size_t)NTR); const auto &cp = pr.pat[juce::jlimit(0, NPAT - 1, curPat.load())];
    for (int t = 0; t < NTR; ++t) {
        auto &x = vs[(size_t)t]; x.name = TRACK[t]; x.note = NOTE[t]; x.length = cp.len;
        for (int k = 0; k < NTP; ++k) if (prm[(size_t)tp(t, k)] != nullptr) x.params.add(prm[(size_t)tp(t, k)]->getName(128));
        for (int s = 0; s < cp.len; ++s) x.steps.push_back(cp.s[t][s].vel);
    }
    swtd::link::write(v, vs, "dawMode", "2");
    std::vector<swtd::link::Pattern> ps; std::vector<swtd::link::Part> song; juce::uint32 used = 1u << curPat.load();
    for (auto &p : pr.song.parts) {
        used |= 1u << p.pat;
        for (int b = 0; b < juce::jlimit(1, 8, p.blocks); ++b) {   /* the same tracks on: one part, however long */
            swtd::link::Part q; q.name = p.name; q.pattern = p.pat; q.bars = 8; for (int t = 0; t < NTR; ++t) if (!(p.on[b] & (1u << t))) q.off.push_back(NOTE[t]);
            if (b > 0 && song.back().off == q.off) song.back().bars += 8; else song.push_back(q);
        }
    }
    for (int i = 0; i < NPAT; ++i) {
        const auto &p = pr.pat[i]; if (p.empty() && !(used & (1u << i))) continue;
        swtd::link::Pattern q; q.n = i; q.length = p.len; for (int t = 0; t < NTR; ++t) { swtd::link::Row r; r.note = NOTE[t]; for (int s = 0; s < p.len; ++s) { r.steps.push_back(p.s[t][s].vel); r.chance.push_back(p.s[t][s].vel ? p.s[t][s].prob : 100); } q.rows.push_back(r); }
        ps.push_back(q);
    }
    swtd::link::whole(v, ps, song);
}
void DtProcessor::timerCallback()
{
    drainHost();
    int a, x, b, y; recFifo.prepareToRead(recFifo.getNumReady(), a, x, b, y); if (x + y == 0) return;
    std::vector<RecHit> h; for (int i = 0; i < x; ++i) h.push_back(recBuf[(size_t)(a + i)]); for (int i = 0; i < y; ++i) h.push_back(recBuf[(size_t)(b + i)]); recFifo.finishedRead(x + y);
    edit([&](Project &p) { for (auto &r : h) p.pat[r.pat].s[r.track][r.step].vel = (uint8_t)juce::jlimit(1, 127, (int)(r.vel * 127.0f)); });
}

/* ---- kits and the state */
juce::File DtProcessor::kitFolder() { return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("DICHT").getChildFile("Kits"); }
void DtProcessor::readKits() { userKits.clear(); for (auto &f : kitFolder().findChildFiles(juce::File::findFiles, false, "*.dicht")) userKits.add(f.getFileNameWithoutExtension()); userKits.sortNatural(); }
const juce::String DtProcessor::getProgramName(int i) { return i < kits() ? juce::String(kitName(juce::jmax(0, i))) : i - kits() < userKits.size() ? userKits[i - kits()] : juce::String(); }
bool DtProcessor::saveKit(const juce::String &name)
{
    const auto n = juce::File::createLegalFileName(name.trim().toUpperCase()); if (n.isEmpty()) return false; kitFolder().createDirectory(); const auto f = kitFolder().getChildFile(n + ".dicht");
    if (!f.replaceWithText(state(true).toXmlString())) return false; readKits(); curKit = kits() + userKits.indexOf(n); ++changes; updateHostDisplay(); return true;
}
void DtProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms() || i == curKit) return;
    auto knobs = [this] { auto &u = undos.back(); u.kit = curKit; for (int p = 0; p < NP; ++p) if (prm[(size_t)p] != nullptr && p != gp(FILLNOW)) u.par.push_back({p, value(p)}); };   /* a kit change is taken back whole */
    if (i < kits()) { auto n = std::make_unique<Project>(); float q[NP]; kit(i, q, *n); q[gp(MASTER)] = value(gp(MASTER)); edit([&](Project &p) { p = *n; }); knobs(); for (int p = 0; p < NP; ++p) if (prm[(size_t)p] != nullptr) prm[(size_t)p]->setValueNotifyingHost(q[p]); }
    else if (auto x = juce::parseXML(kitFolder().getChildFile(userKits[i - kits()] + ".dicht"))) { edit([](Project &) {}); knobs(); load(juce::ValueTree::fromXml(*x), true); }
    curKit = i; ++changes;
}
static juce::String packPattern(const Pattern &p)
{
    juce::StringArray a; a.add(juce::String(p.len));
    for (int t = 0; t < NTR; ++t) for (int s = 0; s < NSTEP; ++s) { const auto &x = p.s[t][s]; if (x.vel != 0 || x.prob != 100 || x.rat != 1 || x.cond != 0) a.add("s" + juce::String(t) + "," + juce::String(s) + "," + juce::String(x.vel) + "," + juce::String(x.prob) + "," + juce::String(x.rat) + (x.cond ? "," + juce::String(x.cond) : juce::String())); }
    for (int t = 0; t < NTR; ++t) for (int k = 0; k < NTP; ++k) if (p.hasLane(t, k)) for (int s = 0; s < NSTEP; ++s) if (!std::isnan(p.lock[t][k][s])) a.add("l" + juce::String(info(tp(t, k)).id) + "," + juce::String(s) + "," + juce::String(p.lock[t][k][s], 4));
    return a.joinIntoString(";");
}
static void unpackPattern(const juce::String &t, Pattern &p)
{
    p.clear(); auto a = juce::StringArray::fromTokens(t, ";", ""); if (a.isEmpty()) return; p.len = juce::jlimit(1, NSTEP, a[0].getIntValue());
    for (int i = 1; i < a.size(); ++i) {
        auto f = juce::StringArray::fromTokens(a[i].substring(1), ",", "");
        if (a[i][0] == 's' && f.size() >= 5) { const int tr = f[0].getIntValue(), s = f[1].getIntValue(); if (tr >= 0 && tr < NTR && s >= 0 && s < NSTEP) p.s[tr][s] = {(uint8_t)juce::jlimit(0, 127, f[2].getIntValue()), (uint8_t)juce::jlimit(0, 100, f[3].getIntValue()), (uint8_t)juce::jlimit(1, 4, f[4].getIntValue()), (uint8_t)(f.size() > 5 ? juce::jlimit(0, (int)NCOND - 1, f[5].getIntValue()) : 0)}; }
        else if (a[i][0] == 'l' && f.size() >= 3) { const int s = f[1].getIntValue(); for (int q = 0; q < NTR * NTP; ++q) if (f[0] == juce::String(info(q).id) && s >= 0 && s < NSTEP) p.lock[q / NTP][q % NTP][s] = juce::jlimit(0.0f, 1.0f, f[2].getFloatValue()); }
    }
}
juce::ValueTree DtProcessor::state(bool kitOnly)
{
    juce::ValueTree v("DICHTSTATE"); v.setProperty("version", 1, nullptr); juce::ValueTree q("PARAMS");
    for (int p = 0; p < NP; ++p) if (prm[(size_t)p] != nullptr) q.setProperty(juce::Identifier(juce::String(info(p).id)), value(p), nullptr);
    v.appendChild(q, nullptr);
    for (int i = 0; i < NPAT; ++i) { juce::ValueTree x("PATTERN"); x.setProperty("n", i, nullptr); x.setProperty("d", packPattern(pr.pat[i]), nullptr); v.appendChild(x, nullptr); }
    for (auto &p : pr.song.parts) { juce::ValueTree x("PART"); x.setProperty("name", juce::String(p.name), nullptr); x.setProperty("pat", p.pat, nullptr); x.setProperty("blocks", p.blocks, nullptr); juce::String m; for (auto o : p.on) m << (int)o << ","; x.setProperty("on", m, nullptr); v.appendChild(x, nullptr); }
    if (!kitOnly) {
        v.setProperty("kit", getProgramName(curKit), nullptr); v.setProperty("curPat", curPat.load(), nullptr); v.setProperty("songMode", songMode.load(), nullptr); v.setProperty("dawMode", linked.load() ? 2 : dawMode.load() ? 1 : 0, nullptr); writeLink(v); v.setProperty("ownTempo", ownTempo.load(), nullptr);
        v.setProperty("view", uiView.load(), nullptr); v.setProperty("sel", sel.load(), nullptr); v.setProperty("uiScale", uiScale.load(), nullptr); v.setProperty("uiScaleSet", uiScaleSet.load(), nullptr);
        juce::String l; for (int x : lane) l << x << ","; v.setProperty("lanes", l, nullptr); midiLearn.save(v, *this);
    }
    return v;
}
void DtProcessor::load(const juce::ValueTree &v, bool kitOnly)
{
    if (!v.hasType("DICHTSTATE")) return;
    const auto q = v.getChildWithName("PARAMS");
    for (int p = 0; p < NP; ++p) if (prm[(size_t)p] != nullptr) { const juce::Identifier id{juce::String(info(p).id)}; const float x = p == gp(FILLNOW) ? 0.0f /* held, never kept */ : q.hasProperty(id) ? (float)q[id] : p == gp(KEY) ? (float)q.getProperty(juce::Identifier(juce::String(info(tp(KICK, E2)).id)), info(p).def) /* before 1.3 the kick's TUNE was the key */ : info(p).def; prm[(size_t)p]->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, x)); }
    auto n = std::make_unique<Project>();
    for (const auto &c : v) {
        if (c.hasType("PATTERN")) { const int i = c["n"]; if (i >= 0 && i < NPAT) unpackPattern(c["d"].toString(), n->pat[i]); }
        else if (c.hasType("PART") && n->song.parts.size() < 32) { Part p; c["name"].toString().copyToUTF8(p.name, sizeof p.name); p.pat = juce::jlimit(0, NPAT - 1, (int)c["pat"]); p.blocks = juce::jlimit(1, 8, (int)c["blocks"]); auto m = juce::StringArray::fromTokens(c["on"].toString(), ",", ""); for (int i = 0; i < 8 && i < m.size(); ++i) p.on[i] = (uint8_t)m[i].getIntValue(); n->song.parts.push_back(p); }
    }
    { const juce::SpinLock::ScopedLockType l(lock); std::swap(pr, *n); }
    if (!kitOnly) {
        undos.clear(); redos.clear(); const auto k = v["kit"].toString(); for (int i = 0; i < getNumPrograms(); ++i) if (getProgramName(i) == k) curKit = i;
        curPat = juce::jlimit(0, NPAT - 1, (int)v["curPat"]); songMode = (bool)v.getProperty("songMode", true); { const int d = (int)v["dawMode"]; dawMode = d != 0; linked = d == 2; } ownTempo = (bool)v["ownTempo"];
        uiView = juce::jlimit(0, 3, (int)v["view"]); sel = juce::jlimit(0, NTR - 1, (int)v.getProperty("sel", (int)FM)); uiScale = (float)v.getProperty("uiScale", 0.62f); uiScaleSet = (bool)v["uiScaleSet"];
        auto l = juce::StringArray::fromTokens(v["lanes"].toString(), ",", ""); for (int t = 0; t < NTR && t < l.size(); ++t) { const int x = l[t].getIntValue(); if (x >= 0 && x < NTP && lockable(x)) lane[t] = x; } midiLearn.load(const_cast<juce::ValueTree &>(v), *this);
    }
    all();
}
void DtProcessor::getStateInformation(juce::MemoryBlock &m) { drainHost(); if (auto x = state(false).createXml()) copyXmlToBinary(*x, m); }
void DtProcessor::setStateInformation(const void *d, int n) { if (auto x = getXmlFromBinary(d, n)) load(juce::ValueTree::fromXml(*x), false); }

/* ---- the export */
void DtProcessor::exportAudio(const juce::File &target, bool stems, std::function<void(bool, juce::String)> done)
{
    if (exportProgress.load() >= 0) return; exportProgress = 0; if (!pool) pool = std::make_unique<juce::ThreadPool>(1);
    auto job = std::make_shared<Project>(pr); std::array<float, NP> q; for (int p = 0; p < NP; ++p) q[(size_t)p] = value(p);
    const bool song = songMode.load() && !pr.song.parts.empty(); const int pat = curPat.load(); const double tempo = bpmNow.load(), sr = 48000.0;
    pool->addJob([this, job, q, song, pat, tempo, sr, target, stems, done] {
        bool good = true; const double bars = song ? job->song.bars() : juce::jmax(8.0, 8.0 * job->pat[pat].len / 16.0); const juce::int64 body = (juce::int64)(bars * 240.0 / tempo * sr), len = body + (juce::int64)(5.0 * sr);
        const int files = stems ? NTR : 1;
        for (int f = 0; f < files && good; ++f) {
            if (stems && song == false && !job->pat[pat].empty()) { bool any = false; for (auto &x : job->pat[pat].s[f]) any |= x.vel != 0; if (!any) continue; }
            auto e = std::make_unique<Engine>(); e->proj = *job; std::copy(q.begin(), q.end(), e->par); e->par[gp(SAFE)] = 1; e->prepare(sr); e->bpm = tempo; e->songMode = song; e->loopSong = false; e->curPat = pat; e->playing = true; e->locate(0); e->onlyTrack = stems ? 1u << f : 0;
            const auto file = stems ? target.getSiblingFile(target.getFileNameWithoutExtension() + " " + TRACK[f] + ".wav") : target; file.deleteFile();
            std::unique_ptr<juce::OutputStream> os = file.createOutputStream(); if (!os) { good = false; break; }
            juce::WavAudioFormat wav; auto w = wav.createWriterFor(os, juce::AudioFormatWriterOptions{}.withSampleRate(sr).withNumChannels(2).withBitsPerSample(24)); if (!w) { good = false; break; }
            juce::AudioBuffer<float> b(2, 512); const int lat = e->latency();
            for (juce::int64 at = -lat; at < len; at += 512) { if (juce::ThreadPoolJob::getCurrentThreadPoolJob()->shouldExit()) { good = false; break; } if (at >= body) e->playing = false; e->render(b.getWritePointer(0), b.getWritePointer(1), nullptr, 512); const int skip = at < 0 ? (int)-at : 0; if (at + 512 > len - 9600) for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.getWritePointer(c)[i] *= juce::jlimit(0.0f, 1.0f, (float)(len - at - i) / 9600.0f); w->writeFromAudioSampleBuffer(b, skip, 512 - skip); exportProgress = ((float)f + (float)juce::jmax((juce::int64)0, at) / (float)len) / (float)files; }
        }
        exportProgress = -1; ++changes; juce::MessageManager::callAsync([done, good, target] { done(good, target.getFullPathName()); });
    });
}
bool DtProcessor::exportMidi(const juce::File &f) const
{
    juce::MidiMessageSequence s; const bool song = songMode.load() && !pr.song.parts.empty();
    const long steps = song ? (long)pr.song.bars() * 16 : (long)pr.pat[curPat.load()].len * (pr.pat[curPat.load()].anyCond() ? 8 : 1); Trigs trigs; bool plays[NTR];   /* with conditions: 8 rounds, as 1:8 needs */ const double sw = value(gp(SWING)) * .5; juce::Random rnd(1);
    s.addEvent(juce::MidiMessage::tempoMetaEvent((int)(60000000.0 / bpmNow.load())), 0);
    for (long k = 0; k < steps; ++k) {
        int pi = curPat.load(), in = (int)(k % juce::jmax(1, pr.pat[pi].len)); unsigned mask = 255; long loop = k / juce::jmax(1, pr.pat[pi].len); if (song) { int ins = 0; const auto &p = pr.song.parts[(size_t)pr.song.at((int)(k / 128), ins)]; pi = p.pat; mask = p.on[ins]; in = (int)((k % 128 + 128L * ins) % juce::jmax(1, pr.pat[pi].len)); loop = (k % 128 + 128L * ins) / juce::jmax(1, pr.pat[pi].len); }
        trigs.run(pr.pat[pi], in, loop, loop == 0, value(gp(FILL)) > .01f && k % 64 >= 56, [&](int c) { return rnd.nextInt(100) < c; }, plays);
        for (int t = 0; t < NTR; ++t) { const auto &x = pr.pat[pi].s[t][in]; if (!plays[t] || !(mask & (1u << t))) continue; const double o = (k & 1) ? sw : 0; for (int r = 0; r < x.rat; ++r) { const double at = ((double)k + o + (1 - o) * r / x.rat) * 240.0; s.addEvent(juce::MidiMessage::noteOn(10, NOTE[t], (juce::uint8)x.vel), at); s.addEvent(juce::MidiMessage::noteOff(10, NOTE[t]), at + 200.0 / x.rat); } }
    }
    s.updateMatchedPairs(); juce::MidiFile m; m.setTicksPerQuarterNote(960); m.addTrack(s); f.deleteFile(); auto os = f.createOutputStream(); return os != nullptr && m.writeTo(*os);
}
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new DtProcessor(); }
