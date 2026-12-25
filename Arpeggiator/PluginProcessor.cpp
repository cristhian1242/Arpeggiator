#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

using namespace juce;

AudioProcessorValueTreeState::ParameterLayout ArpProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto C = [&] (const char* id, const char* n, const StringArray& s, int d) { p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, n, s, d)); };
    auto I = [&] (const char* id, const char* n, int lo, int hi, int d) { p.push_back (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, n, lo, hi, d)); };
    auto B = [&] (const char* id, const char* n, bool d) { p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, n, d)); };

    B ("power", "Device On", true);
    C ("style", "Style", ArpData::styleNames(), 0);
    C ("groove", "Groove", ArpData::grooveNames(), 0);
    B ("hold", "Hold", false);
    I ("offset", "Offset", -8, 8, 0);
    B ("sync", "Sync", true);
    I ("rate", "Rate", 0, 13, 6);
    NormalisableRange<float> rr (10.0f, 1000.0f, 0.1f);
    rr.setSkewForCentre (100.0f);   // 10 ms .. 100 ms en la mitad izquierda, 100 ms .. 1.00 s en la derecha
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "rateMs", 1 }, "Rate (ms)", rr, 125.0f));
    I ("gate", "Gate", 1, 200, 100);
    C ("retrig", "Retrigger", StringArray { "Off", "Note", "Beat" }, 0);
    I ("retInt", "Interval", 0, 10, 7);
    I ("repeats", "Repeats", 0, 16, 0);   // 0 = infinito
    C ("scale", "Scale", ArpData::scaleNames(), 0);
    C ("key", "Root", ArpData::keyNames(), 0);
    I ("steps", "Steps", 0, 8, 1);
    I ("dist", "Distance", -24, 24, 0);
    B ("velOn", "Velocity On", true);
    B ("velRet", "Velocity Retrigger", true);
    NormalisableRange<float> dr (0.01f, 60.0f, 0.001f);
    dr.setSkewForCentre (0.45f);
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "decay", 1 }, "Decay", dr, 1.0f));
    I ("target", "Target", 0, 127, 60);

    AudioProcessorValueTreeState::ParameterLayout layout;
    for (auto& q : p) layout.add (std::move (q));
    return layout;
}

ArpProcessor::ArpProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    auto g = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    pPower = g ("power"); pStyle = g ("style"); pGroove = g ("groove"); pHold = g ("hold"); pOffset = g ("offset");
    pSync = g ("sync"); pRate = g ("rate"); pRateMs = g ("rateMs"); pGate = g ("gate"); pRetrig = g ("retrig");
    pRetInt = g ("retInt"); pRepeats = g ("repeats"); pScale = g ("scale"); pKey = g ("key"); pSteps = g ("steps");
    pDist = g ("dist"); pVelOn = g ("velOn"); pVelRet = g ("velRet"); pDecay = g ("decay"); pTarget = g ("target");
}

void ArpProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate > 0 ? sampleRate : 44100.0;
    held.clear(); sounding.clear(); running = false; physDown = 0; beatClock = 0; holdPrev = false;
}

bool ArpProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo() && l.getMainInputChannelSet().isDisabled();
}

int ArpProcessor::transpose (int m, int d) const
{
    if (d == 0) return m;
    const auto& S = ArpData::scales()[(size_t) jlimit (0, (int) ArpData::scales().size() - 1, (int) pScale->load())].iv;
    const int r = (int) pKey->load(), L = (int) S.size();
    const int rel = m - r, o = (int) std::floor (rel / 12.0), pc = rel - o * 12;
    int i = 0;
    for (int j = 0; j < L; ++j) if (S[(size_t) j] <= pc) i = j;
    const int df = pc - S[(size_t) i], tot = i + d, o2 = (int) std::floor ((double) tot / L), i2 = ((tot % L) + L) % L;
    return r + (o + o2) * 12 + S[(size_t) i2] + df;
}

std::vector<int> ArpProcessor::makePattern (int st, int n, const std::vector<HeldNote>& notes)
{
    if (st != 17) return ArpData::pattern (st, n);
    String key;
    for (auto& h : notes) key << h.note << ",";
    if (key != onceKey || (int) onceSeq.size() != n)
    {
        onceKey = key;
        onceSeq = ArpData::pattern (0, n);
        for (int i = n - 1; i > 0; --i) std::swap (onceSeq[(size_t) i], onceSeq[(size_t) rng.nextInt (i + 1)]);
    }
    return onceSeq;
}

void ArpProcessor::resetPattern (double t, bool first)
{
    pos = 0; cycle = 0; stepN = 0;
    if (first || pVelRet->load() > 0.5f) velT0 = t;
    retrigCount++;
}

void ArpProcessor::handleNoteOn (const MidiMessage& m, double evBeat)
{
    const bool hold = pHold->load() > 0.5f;
    if (hold && physDown == 0) held.clear();
    ++physDown;
    auto it = std::find_if (held.begin(), held.end(), [&] (const HeldNote& h) { return h.note == m.getNoteNumber(); });
    if (hold && physDown > 1 && it != held.end()) held.erase (it);
    else if (it == held.end()) held.push_back ({ m.getNoteNumber(), (int) m.getVelocity(), m.getChannel() });
    if (held.empty()) return;
    if (! running)
    {
        { const SpinLock::ScopedLockType sl (recLock); rec.clear(); }
        recStart = evBeat; recActive = true;
        resetPattern (evBeat, true); lastBlkValid = false; nextStepBeat = evBeat; running = true;
    }
    else if ((int) pRetrig->load() == 1) { resetPattern (evBeat, false); nextStepBeat = evBeat; }
}

void ArpProcessor::handleNoteOff (int note)
{
    physDown = jmax (0, physDown - 1);
    if (pHold->load() <= 0.5f)
        held.erase (std::remove_if (held.begin(), held.end(), [&] (const HeldNote& h) { return h.note == note; }), held.end());
    if (held.empty()) running = false;
}

void ArpProcessor::generateStep (double t, double bpm, double bps, int nSamples, MidiBuffer& out)
{
    if (held.empty()) { running = false; return; }
    const bool sync = pSync->load() > 0.5f;
    const double dB = sync ? ArpData::rates()[jlimit (0, 13, (int) pRate->load())] : (pRateMs->load() / 1000.0) * bpm / 60.0;

    if ((int) pRetrig->load() == 2)
    {
        const double iv = ArpData::retIntervals()[jlimit (0, 10, (int) pRetInt->load())];
        const long long b = (long long) std::floor (t / iv + 1e-6);
        if (! lastBlkValid) { lastBlk = b; lastBlkValid = true; }
        else if (b != lastBlk) { lastBlk = b; resetPattern (t, false); }
    }

    const int style = (int) pStyle->load();
    std::vector<HeldNote> notes = held;
    if (style != 13) std::sort (notes.begin(), notes.end(), [] (const HeldNote& a, const HeldNote& b) { return a.note < b.note; });
    const int nn = (int) notes.size();
    const auto seq = makePattern (style, nn, notes);
    const int L = (int) seq.size();
    if (pos >= L) { pos = 0; ++cycle; }
    const int reps = (int) pRepeats->load();
    if (reps > 0 && cycle >= reps) { nextStepBeat = t + dB; ++stepN; return; }

    int ix = seq[(size_t) ((((pos + (int) pOffset->load()) % L) + L) % L)];
    ++pos;
    if (ix == -2) ix = rng.nextInt (nn);
    else if (ix == -3)
    {
        if (bag.empty() || bagN != nn)
        {
            bag = ArpData::pattern (0, nn); bagN = nn;
            for (int i = nn - 1; i > 0; --i) std::swap (bag[(size_t) i], bag[(size_t) rng.nextInt (i + 1)]);
            if (nn > 1 && bag.back() == lastRnd) std::reverse (bag.begin(), bag.end());
        }
        ix = bag.back(); bag.pop_back(); lastRnd = ix;
    }

    std::vector<const HeldNote*> play;
    if (ix == -1) for (auto& h : notes) play.push_back (&h);
    else play.push_back (&notes[(size_t) ix]);

    const int steps = jmax (0, (int) pSteps->load());   // Steps = veces que se transpone sobre el original
    const int d = (int) pDist->load() * (cycle % (steps + 1));

    double delay = 0.0;
    const double gr = sync ? ArpData::grooveGrid ((int) pGroove->load()) : 0.0;  // Groove solo con Rate en Sync
    if (gr > 0.0)
    {
        const double s = (double) stepN * dB / gr, r = std::round (s);
        if (std::abs (s - r) < 1e-3 && ((long long) r) % 2 != 0) delay = gr / 3.0;
    }

    const bool vOn = pVelOn->load() > 0.5f;
    const double secs = (t - velT0) * 60.0 / bpm;
    const double frac = jlimit (0.0, 1.0, secs / jmax (0.01, (double) pDecay->load()));
    const double tgt = pTarget->load();
    const double len = jmax (0.01, dB * pGate->load() / 100.0);
    const double tOn = t + delay;
    const int sp = jlimit (0, nSamples - 1, (int) ((tOn - beatClock) / bps));

    for (auto* h : play)
    {
        const int m2 = jlimit (0, 127, transpose (h->note, d));
        const double base = h->vel;
        const int v = jlimit (1, 127, vOn ? (int) std::round (base + (tgt - base) * frac) : (int) base);
        for (auto it = sounding.begin(); it != sounding.end();)
        {
            if (it->note == m2 && it->ch == h->ch) { out.addEvent (MidiMessage::noteOff (it->ch, it->note), sp); it = sounding.erase (it); }
            else ++it;
        }
        out.addEvent (MidiMessage::noteOn (h->ch, m2, (uint8) v), sp);
        sounding.push_back ({ m2, h->ch, tOn + len });
        if (recActive && tOn - recStart < 128.0)
        {
            const SpinLock::ScopedLockType sl (recLock);
            if (rec.size() < 4096) rec.push_back ({ tOn - recStart, len, m2, v, h->ch });
        }
    }
    nextStepBeat = t + dB;
    ++stepN;
}

void ArpProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    buffer.clear();

    if (pPower->load() < 0.5f)  // device off: MIDI passes through untouched
    {
        if (running || ! sounding.empty())
        {
            for (auto& s : sounding) midi.addEvent (MidiMessage::noteOff (s.ch, s.note), 0);
            sounding.clear(); held.clear(); physDown = 0; running = false;
        }
        heldCount = 0;
        return;
    }

    const int n = buffer.getNumSamples();
    double bpm = 120.0;
    bool hostPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto pi = ph->getPosition())
        {
            if (auto b = pi->getBpm()) bpm = *b;
            if (pi->getIsPlaying())
                if (auto q = pi->getPpqPosition()) { beatClock = *q; hostPlaying = true; }
        }
    if (bpm < 20.0) bpm = 120.0;
    lastBpm.store (bpm);

    const double bps = bpm / 60.0 / sr, blockEnd = beatClock + n * bps;
    if (running && (nextStepBeat > beatClock + 32.0 || nextStepBeat < beatClock - 8.0)) { nextStepBeat = beatClock; lastBlkValid = false; }

    MidiBuffer out;
    const bool hold = pHold->load() > 0.5f;
    if (holdPrev && ! hold && physDown == 0) { held.clear(); running = false; }
    holdPrev = hold;

    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const double evBeat = beatClock + meta.samplePosition * bps;
        if (m.isNoteOn()) handleNoteOn (m, evBeat);
        else if (m.isNoteOff()) handleNoteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { held.clear(); physDown = 0; running = false; }
        else out.addEvent (m, meta.samplePosition);
    }

    while (running && nextStepBeat < blockEnd)
        generateStep (nextStepBeat, bpm, bps, n, out);

    for (auto it = sounding.begin(); it != sounding.end();)
    {
        if (it->offBeat < blockEnd)
        {
            out.addEvent (MidiMessage::noteOff (it->ch, it->note), jlimit (0, n - 1, (int) ((it->offBeat - beatClock) / bps)));
            it = sounding.erase (it);
        }
        else ++it;
    }

    if (! hostPlaying) beatClock = blockEnd;
    heldCount = (int) held.size();
    midi.swapWith (out);
}

bool ArpProcessor::exportMidi (const File& dest)
{
    std::vector<RecNote> copy;
    { const SpinLock::ScopedLockType sl (recLock); copy = rec; }
    if (copy.empty()) return false;
    const int tpq = 960;
    MidiMessageSequence seq;
    seq.addEvent (MidiMessage::tempoMetaEvent ((int) (60000000.0 / jmax (20.0, lastBpm.load()))), 0.0);
    for (auto& n : copy)
    {
        const double t0 = std::round (n.start * tpq);
        const double t1 = jmax (t0 + 1.0, std::round ((n.start + n.len) * tpq));
        seq.addEvent (MidiMessage::noteOn (n.ch, n.note, (uint8) n.vel), t0);
        seq.addEvent (MidiMessage::noteOff (n.ch, n.note), t1);
    }
    seq.updateMatchedPairs();
    MidiFile mf;
    mf.setTicksPerQuarterNote (tpq);
    mf.addTrack (seq);
    dest.deleteFile();
    FileOutputStream os (dest);
    if (! os.openedOk()) return false;
    return mf.writeTo (os);
}

AudioProcessorEditor* ArpProcessor::createEditor() { return new ArpEditor (*this); }

void ArpProcessor::getStateInformation (MemoryBlock& dest)
{
    auto s = apvts.copyState();
    std::unique_ptr<XmlElement> xml (s.createXml());
    copyXmlToBinary (*xml, dest);
}

void ArpProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<XmlElement> xml (getXmlFromBinary (data, size));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ArpProcessor(); }
