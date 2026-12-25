#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <atomic>
#include <vector>

namespace ArpData
{
inline const double* rates() { static const double r[14] = { 4.0 / 128, 4.0 / 96, 4.0 / 64, 4.0 / 48, 4.0 / 32, 4.0 / 24, 4.0 / 16, 4.0 / 12, 4.0 / 8, 4.0 / 6, 4.0 / 4, 4.0 / 3, 4.0 / 2, 4.0 }; return r; }
inline const char* const* rateNames() { static const char* const n[14] = { "1/128", "1/96", "1/64", "1/48", "1/32", "1/24", "1/16", "1/12", "1/8", "1/6", "1/4", "1/3", "1/2", "1/1" }; return n; }
inline const double* retIntervals() { static const double r[11] = { .25, .5, .75, 1, 1.5, 2, 3, 4, 8, 12, 16 }; return r; }
inline const char* const* retNames() { static const char* const n[11] = { "1/16", "1/8", "3/16", "1/4", "3/8", "1/2", "3/4", "1", "2", "3", "4" }; return n; }
inline double grooveGrid (int g) { static const double v[4] = { 0, .5, .25, .125 }; return v[juce::jlimit (0, 3, g)]; }

inline juce::StringArray styleNames()
{
    return { "Up", "Down", "UpDown", "DownUp", "Up & Down", "Down & Up", "Converge", "Diverge", "Con & Diverge",
             "Pinky Up", "Pinky UpDown", "Thumb Up", "Thumb UpDown", "Play Order", "Chord Trigger",
             "Random", "Random Other", "Random Once" };
}
inline juce::StringArray grooveNames() { return { "Straight", "Swing 8", "Swing 16", "Swing 32" }; }
inline juce::StringArray keyNames() { return { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; }

struct ScaleDef { const char* name; std::vector<int> iv; };
inline const std::vector<ScaleDef>& scales()
{
    static const std::vector<ScaleDef> s = {
        { "Chromatic", { 0,1,2,3,4,5,6,7,8,9,10,11 } }, { "Major", { 0,2,4,5,7,9,11 } }, { "Minor", { 0,2,3,5,7,8,10 } },
        { "Dorian", { 0,2,3,5,7,9,10 } }, { "Mixolydian", { 0,2,4,5,7,9,10 } }, { "Lydian", { 0,2,4,6,7,9,11 } },
        { "Phrygian", { 0,1,3,5,7,8,10 } }, { "Locrian", { 0,1,3,5,6,8,10 } }, { "Whole Tone", { 0,2,4,6,8,10 } },
        { "Half-whole Dim.", { 0,1,3,4,6,7,9,10 } }, { "Whole-half Dim.", { 0,2,3,5,6,8,9,11 } },
        { "Minor Blues", { 0,3,5,6,7,10 } }, { "Minor Pentatonic", { 0,3,5,7,10 } }, { "Major Pentatonic", { 0,2,4,7,9 } },
        { "Harmonic Minor", { 0,2,3,5,7,8,11 } }, { "Harmonic Major", { 0,2,4,5,7,8,11 } }, { "Dorian #4", { 0,2,3,6,7,9,10 } },
        { "Phrygian Dominant", { 0,1,4,5,7,8,10 } }, { "Melodic Minor", { 0,2,3,5,7,9,11 } },
        { "Lydian Augmented", { 0,2,4,6,8,9,11 } }, { "Lydian Dominant", { 0,2,4,6,7,9,10 } },
        { "Super Locrian", { 0,1,3,4,6,8,10 } }, { "8-Tone Spanish", { 0,1,3,4,5,6,8,10 } }, { "Bhairav", { 0,1,4,5,7,8,11 } },
        { "Hungarian Minor", { 0,2,3,6,7,8,11 } }, { "Hirajoshi", { 0,2,3,7,8 } }, { "In-Sen", { 0,1,5,7,10 } },
        { "Iwato", { 0,1,5,6,10 } }, { "Kumoi", { 0,2,3,7,9 } }, { "Pelog Selisir", { 0,1,3,7,8 } },
        { "Pelog Tembung", { 0,1,5,7,8 } }, { "Messiaen 3", { 0,2,3,4,6,7,8,10,11 } }, { "Messiaen 4", { 0,1,2,5,6,7,8,11 } },
        { "Messiaen 5", { 0,1,5,6,7,11 } }, { "Messiaen 6", { 0,2,4,5,6,8,10,11 } }, { "Messiaen 7", { 0,1,2,3,5,6,7,8,9,11 } } };
    return s;
}
inline juce::StringArray scaleNames() { juce::StringArray a; for (auto& s : scales()) a.add (s.name); return a; }

// Indices into the sorted note list. -1 = chord, -2 = random, -3 = random other.
inline std::vector<int> pattern (int st, int n)
{
    std::vector<int> a ((size_t) n), dn ((size_t) n), cv;
    for (int i = 0; i < n; ++i) { a[(size_t) i] = i; dn[(size_t) i] = n - 1 - i; }
    for (int i = 0; i < (n + 1) / 2; ++i) { cv.push_back (i); if (n - 1 - i != i) cv.push_back (n - 1 - i); }
    auto cat = [] (std::vector<int> x, const std::vector<int>& y) { x.insert (x.end(), y.begin(), y.end()); return x; };
    auto mid = [] (const std::vector<int>& v) { return v.size() > 2 ? std::vector<int> (v.begin() + 1, v.end() - 1) : std::vector<int>(); };
    auto one = [n] (const std::vector<int>& v) { return n < 2 ? std::vector<int> { 0 } : v; };
    const int top = n - 1;
    std::vector<int> r;
    // Diverge: los mismos grupos que Converge (grave-agudo) pero del centro hacia afuera
    std::vector<int> dv;
    {
        std::vector<std::vector<int>> gs;
        for (int i = 0; i < (n + 1) / 2; ++i)
        {
            if (n - 1 - i != i) gs.push_back ({ i, n - 1 - i });
            else gs.push_back ({ i });
        }
        for (auto it = gs.rbegin(); it != gs.rend(); ++it) dv.insert (dv.end(), it->begin(), it->end());
    }
    switch (st)
    {
        case 0: case 13: case 17: return a;
        case 1: return dn;
        case 2: return cat (a, mid (dn));   // UpDown: sin repetir extremos
        case 3: return cat (dn, mid (a));   // DownUp
        case 4: return cat (a, dn);         // Up & Down: repite extremos
        case 5: return cat (dn, a);         // Down & Up
        case 6: return cv;
        case 7: return dv;            // Diverge: 2 3 1 4 (con 4 notas)
        case 8: return cat (cv, dv);  // Con & Diverge: 1 4 2 3 2 3 1 4
        case 9: for (int i = 0; i < top; ++i) { r.push_back (i); r.push_back (top); } return one (r);
        case 10: for (int i = 0; i < top; ++i) { r.push_back (i); r.push_back (top); }
                 for (int i = top - 2; i > 0; --i) { r.push_back (i); r.push_back (top); } return one (r);
        case 11: for (int i = 1; i < n; ++i) { r.push_back (0); r.push_back (i); } return one (r);
        case 12: for (int i = 1; i < n; ++i) { r.push_back (0); r.push_back (i); }
                 for (int i = n - 2; i > 1; --i) { r.push_back (0); r.push_back (i); } return one (r);
        case 14: return { -1 };
        case 15: return { -2 };
        case 16: return { -3 };
        default: break;
    }
    return a;
}

// Dibujo del visor (copiado de las capturas de Ableton, 4 notas)
inline std::vector<int> displayPattern (int st)
{
    if (st == 7) return { 2, 1, 3, 0 };
    if (st == 8) return { 0, 3, 1, 2, 1, 3 };
    return pattern (st, 4);
}
} // namespace ArpData

class ArpProcessor : public juce::AudioProcessor
{
public:
    ArpProcessor();
    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Arpeggiator"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    bool exportMidi (const juce::File& dest);   // escribe el MIDI generado en un .mid

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> *pPower, *pStyle, *pGroove, *pHold, *pOffset, *pSync, *pRate, *pRateMs, *pGate, *pRetrig, *pRetInt,
        *pRepeats, *pScale, *pKey, *pSteps, *pDist, *pVelOn, *pVelRet, *pDecay, *pTarget;
    std::atomic<int> retrigCount { 0 };
    std::atomic<int> heldCount { 0 };

private:
    struct HeldNote { int note, vel, ch; };
    struct Sounding { int note, ch; double offBeat; };
    struct RecNote { double start, len; int note, vel, ch; };
    juce::SpinLock recLock;
    std::vector<RecNote> rec;
    double recStart = 0.0;
    bool recActive = false;
    std::atomic<double> lastBpm { 120.0 };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void handleNoteOn (const juce::MidiMessage&, double evBeat);
    void handleNoteOff (int note);
    void resetPattern (double t, bool first);
    void generateStep (double t, double bpm, double bps, int nSamples, juce::MidiBuffer& out);
    std::vector<int> makePattern (int st, int n, const std::vector<HeldNote>& notes);
    int transpose (int m, int d) const;

    double sr = 44100.0, beatClock = 0.0, nextStepBeat = 0.0, velT0 = 0.0;
    std::vector<HeldNote> held;
    std::vector<Sounding> sounding;
    int physDown = 0, pos = 0, cycle = 0, lastRnd = -1, bagN = 0;
    long long stepN = 0, lastBlk = 0;
    bool running = false, lastBlkValid = false, holdPrev = false;
    std::vector<int> bag, onceSeq;
    juce::String onceKey;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArpProcessor)
};
