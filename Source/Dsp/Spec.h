#pragma once

#include "Params.h"

#include <cstddef>

namespace mb
{

enum class Kind
{
    Float,
    Bool,
    Choice
};

struct Spec
{
    const char* id;
    const char* name;
    const char* unit;
    Kind kind;
    float min;
    float max;
    float skew;
    float def;
    float Params::* field;
    const char* const* choices;
    int nchoices;
};

inline constexpr const char* kHiEq[] = { "Normal", "Hi Boost", "Hi Cut" };
inline constexpr const char* kInputMode[] = { "Normal", "SensiTrig", "Limit" };
inline constexpr const char* kHarmonics[] = {
    "Free", "1", "1.5", "2", "3", "4", "5", "6", "7", "8", "9", "16"
};
inline constexpr const char* kTrack[] = { "Off", "Track", "Track Low", "MIDI" };
inline constexpr const char* kTranspose[] = { "Off", "+Octave", "+Quint" };
inline constexpr const char* kTrig[] = { "Audio", "MIDI", "Audio+MIDI" };
inline constexpr const char* kLfoDiv[] = {
    "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/8 T", "1/16", "1/16 T", "1/32"
};
inline constexpr const char* kLfoShape[] = { "Triangle", "Saw", "AR Trig" };
inline constexpr const char* kOs[] = { "2x", "4x", "8x" };
inline constexpr const char* kSplit[] = { "Stereo", "Split" };

// One row per host parameter. Field order matches Params.
// skew 1 = linear. Frequencies and times use a low skew so the
// bottom of the knob has more resolution.
inline constexpr Spec kSpecs[] = {
    { "input", "Input Gain", "dB", Kind::Float, -24.f, 36.f, 0.70f, 0.f, &Params::inputDb, nullptr, 0 },
    { "hiEq", "Input EQ", "", Kind::Choice, 0.f, 2.f, 1.f, 0.f, &Params::hiEq, kHiEq, 3 },
    { "inputMode", "Input Mode", "", Kind::Choice, 0.f, 2.f, 1.f, 0.f, &Params::inputMode, kInputMode, 3 },
    { "noise", "Noise", "%", Kind::Float, 0.f, 100.f, 1.f, 0.f, &Params::noise, nullptr, 0 },
    { "freq1", "Filter 1 Frequency", "Hz", Kind::Float, 18.f, 14000.f, 0.30f, 1200.f, &Params::freq1, nullptr, 0 },
    { "reso1", "Filter 1 Resonance", "%", Kind::Float, 0.f, 100.f, 1.f, 12.f, &Params::reso1, nullptr, 0 },
    { "mode1", "Filter 1 Mode", "", Kind::Float, 0.f, 1.f, 1.f, 0.f, &Params::mode1, nullptr, 0 },
    { "correct1", "Filter 1 Correction", "%", Kind::Float, -100.f, 100.f, 1.f, 0.f, &Params::correct1, nullptr, 0 },
    { "adsr1", "Filter 1 ADSR Amount", "%", Kind::Float, -100.f, 100.f, 1.f, 0.f, &Params::adsr1, nullptr, 0 },
    { "follow1", "Filter 1 Follower Amount", "%", Kind::Float, -100.f, 100.f, 1.f, 0.f, &Params::follow1, nullptr, 0 },
    { "freq2", "Filter 2 Frequency", "Hz", Kind::Float, 18.f, 14000.f, 0.30f, 800.f, &Params::freq2, nullptr, 0 },
    { "reso2", "Filter 2 Resonance", "%", Kind::Float, 0.f, 100.f, 1.f, 12.f, &Params::reso2, nullptr, 0 },
    { "mode2", "Filter 2 Mode", "", Kind::Float, 0.f, 1.f, 1.f, 0.f, &Params::mode2, nullptr, 0 },
    { "correct2", "Filter 2 Correction", "%", Kind::Float, -100.f, 100.f, 1.f, 0.f, &Params::correct2, nullptr, 0 },
    { "adsr2", "Filter 2 ADSR Amount", "%", Kind::Float, -100.f, 100.f, 1.f, 0.f, &Params::adsr2, nullptr, 0 },
    { "follow2", "Filter 2 Follower Amount", "%", Kind::Float, -100.f, 100.f, 1.f, 0.f, &Params::follow2, nullptr, 0 },
    { "routing", "Routing", "%", Kind::Float, 0.f, 100.f, 1.f, 0.f, &Params::routing, nullptr, 0 },
    { "harmonics", "Harmonics", "", Kind::Choice, 0.f, 11.f, 1.f, 0.f, &Params::harmonics, kHarmonics, 12 },
    { "track", "Track", "", Kind::Choice, 0.f, 3.f, 1.f, 0.f, &Params::track, kTrack, 4 },
    { "transpose", "Transpose", "", Kind::Choice, 0.f, 2.f, 1.f, 0.f, &Params::transpose, kTranspose, 3 },
    { "fm", "FM Amount", "%", Kind::Float, 0.f, 100.f, 1.f, 0.f, &Params::fm, nullptr, 0 },
    { "folAttack", "Follower Attack", "ms", Kind::Float, 0.5f, 400.f, 0.35f, 8.f, &Params::folAttack, nullptr, 0 },
    { "folSens", "Follower Sensitivity", "%", Kind::Float, 0.f, 100.f, 1.f, 45.f, &Params::folSens, nullptr, 0 },
    { "folRelease", "Follower Release", "ms", Kind::Float, 5.f, 2000.f, 0.35f, 160.f, &Params::folRelease, nullptr, 0 },
    { "attack", "ADSR Attack", "ms", Kind::Float, 0.5f, 4000.f, 0.30f, 12.f, &Params::attack, nullptr, 0 },
    { "decay", "ADSR Decay", "ms", Kind::Float, 5.f, 8000.f, 0.30f, 220.f, &Params::decay, nullptr, 0 },
    { "sustain", "ADSR Sustain", "%", Kind::Float, 0.f, 100.f, 1.f, 60.f, &Params::sustain, nullptr, 0 },
    { "release", "ADSR Release", "ms", Kind::Float, 5.f, 8000.f, 0.30f, 280.f, &Params::release, nullptr, 0 },
    { "trig", "Trigger Source", "", Kind::Choice, 0.f, 2.f, 1.f, 0.f, &Params::trig, kTrig, 3 },
    { "arAttack", "AR Attack", "ms", Kind::Float, 0.2f, 2000.f, 0.30f, 2.f, &Params::arAttack, nullptr, 0 },
    { "arRelease", "AR Release", "ms", Kind::Float, 5.f, 4000.f, 0.30f, 200.f, &Params::arRelease, nullptr, 0 },
    { "lfoRate", "LFO Rate", "Hz", Kind::Float, 0.05f, 800.f, 0.25f, 1.5f, &Params::lfoRate, nullptr, 0 },
    { "lfoSync", "LFO Sync", "", Kind::Bool, 0.f, 1.f, 1.f, 0.f, &Params::lfoSync, nullptr, 0 },
    { "lfoDiv", "LFO Division", "", Kind::Choice, 0.f, 9.f, 1.f, 4.f, &Params::lfoDiv, kLfoDiv, 10 },
    { "lfoShape", "LFO Shape", "", Kind::Choice, 0.f, 2.f, 1.f, 0.f, &Params::lfoShape, kLfoShape, 3 },
    { "lfoDepth", "LFO Depth", "%", Kind::Float, -100.f, 100.f, 1.f, 0.f, &Params::lfoDepth, nullptr, 0 },
    { "am", "AM Amount", "%", Kind::Float, 0.f, 100.f, 1.f, 0.f, &Params::am, nullptr, 0 },
    { "mix", "Mix", "%", Kind::Float, 0.f, 100.f, 1.f, 100.f, &Params::mix, nullptr, 0 },
    { "output", "Output Level", "dB", Kind::Float, -24.f, 12.f, 1.f, 0.f, &Params::outputDb, nullptr, 0 },
    { "limiter", "Limiter", "", Kind::Bool, 0.f, 1.f, 1.f, 1.f, &Params::limiter, nullptr, 0 },
    { "oversample", "Oversampling", "", Kind::Choice, 0.f, 2.f, 1.f, 0.f, &Params::oversample, kOs, 3 },
    { "split", "Output Mode", "", Kind::Choice, 0.f, 1.f, 1.f, 0.f, &Params::split, kSplit, 2 },
};

inline constexpr int kSpecCount = (int) (sizeof (kSpecs) / sizeof (kSpecs[0]));

// UI controls, one per parameter. Coordinates are the unscaled panel grid.
// Flags: bit 0 = drawn as a bat switch, bit 1 = bipolar knob, bit 2 = large primary knob.
struct UiControl
{
    const char* id;
    const char* tooltip;
    int x;
    int y;
    int size;
    int flags;
};

enum UiFlag
{
    UiKnob = 0,
    UiSwitch = 1,
    UiBipolar = 2,
    UiPrimary = 4
};

inline constexpr UiControl kUi[] = {
    { "input", "Input gain into the drive. Higher settings are the aggressive overdrive.", 46, 108, 68, UiPrimary },
    { "hiEq", "Input voicing. Hi Boost is obvious at modest gain. Hi Cut tames a hot input.", 30, 230, 34, UiSwitch },
    { "inputMode", "Normal, SensiTrig (audio trigger twice as sensitive), or Limit (headroom so resonance can still speak when the input is slammed).", 92, 230, 34, UiSwitch },
    { "noise", "Later-hardware noise and feedback into the input. Zero is fully off, so silence stays silent.", 50, 340, 50, UiKnob },

    { "freq1", "Filter 1 cutoff. This is the master frequency when harmonics are synced.", 196, 96, 74, UiPrimary },
    { "reso1", "Filter 1 resonance. The top of the knob self-oscillates.", 168, 206, 46, UiKnob },
    { "mode1", "Continuous mix from low-pass through band-pass to high-pass.", 250, 206, 46, UiKnob },
    { "correct1", "Anti-mix. Left subtracts band-pass (a band-pass nulls). Right builds the notch (low + high).", 168, 300, 44, UiBipolar },
    { "adsr1", "Bipolar ADSR depth for filter 1. Center is off.", 250, 300, 44, UiBipolar },
    { "follow1", "Bipolar envelope-follower depth for filter 1.", 208, 390, 44, UiBipolar },

    { "freq2", "Filter 2 cutoff when harmonics are free. In sync, fully left is classic tracking of filter 1; higher settings engage range extension.", 358, 96, 74, UiPrimary },
    { "reso2", "Filter 2 resonance. The hardware's second filter was a little hotter; this one reaches oscillation slightly sooner.", 330, 206, 46, UiKnob },
    { "mode2", "Continuous mix from low-pass through band-pass to high-pass.", 412, 206, 46, UiKnob },
    { "correct2", "Anti-mix for filter 2. Left subtracts band-pass. Right builds the notch.", 330, 300, 44, UiBipolar },
    { "adsr2", "Bipolar ADSR depth for filter 2. Ignored as a direct cutoff offset while synced; it then feeds range extension.", 412, 300, 44, UiBipolar },
    { "follow2", "Bipolar follower depth for filter 2. In sync it contributes to range extension.", 370, 390, 44, UiBipolar },

    { "routing", "Parallel (both filters hear the input) through to serial (filter 1 feeds filter 2). Two matched 12 dB lows in series are a 24 dB slope.", 517, 100, 62, UiPrimary },
    { "harmonics", "Free, or filter 2 tuned to filter 1 divided by 1, 1.5, 2, 3, 4, 5, 6, 7, 8, 9, or 16. In audio/MIDI track, filter 1 is the harmonic above filter 2.", 523, 198, 50, UiKnob },
    { "track", "Off, audio pitch track, track low (bass), or MIDI note tracking. Audio track tunes filter 2; filter 1 follows the harmonic ratio.", 498, 292, 34, UiSwitch },
    { "transpose", "Shifts a tracked pitch. +Quint is dirtier and wakes up as FM is opened. Off leaves the tracked pitch alone.", 574, 292, 34, UiSwitch },
    { "fm", "Audio-rate frequency modulation of both filters from the driven input. Also the amount of +Quint grit.", 525, 392, 48, UiKnob },

    { "folAttack", "Envelope follower attack.", 666, 108, 48, UiKnob },
    { "folSens", "How easily the follower rises. The hardware used the sustain knob for this when the follower was selected.", 666, 214, 48, UiKnob },
    { "folRelease", "Envelope follower release.", 666, 320, 48, UiKnob },

    { "attack", "ADSR attack. Audio, MIDI, or both can start it.", 786, 100, 44, UiKnob },
    { "decay", "ADSR decay. Not used by the follower.", 856, 100, 44, UiKnob },
    { "sustain", "ADSR sustain level.", 786, 196, 44, UiKnob },
    { "release", "ADSR release.", 856, 196, 44, UiKnob },
    { "trig", "What starts the ADSR and the output AR. Audio stands alone when the host does not route MIDI to effects.", 832, 300, 36, UiSwitch },

    { "lfoRate", "LFO rate from a slow sweep up into audio rate. One log knob covers both ranges.", 948, 96, 58, UiPrimary },
    { "lfoDepth", "Cutoff modulation. To the right both filters move together. To the left filter 1 moves opposite filter 2.", 956, 186, 46, UiBipolar },
    { "lfoShape", "Triangle, saw, or triangle restarted by the AR gate.", 932, 278, 34, UiSwitch },
    { "lfoSync", "Lock the LFO to the host tempo. The division knob is used instead of Hz.", 1002, 278, 34, UiSwitch },
    { "lfoDiv", "Note division used while LFO sync is on.", 964, 372, 44, UiKnob },

    { "mix", "Dry to wet. Dry is the input, delayed to match the oversampler.", 1084, 100, 50, UiKnob },
    { "output", "Output level after the mix.", 1178, 100, 50, UiKnob },
    { "am", "Amplitude modulation of both outputs from filter 2. High resonance on filter 2 makes it obvious. It can override the AR.", 1088, 196, 44, UiKnob },
    { "arAttack", "Output VCA attack. Very short values gate tightly.", 1182, 196, 44, UiKnob },
    { "arRelease", "Output VCA release. Long values let resonance ring after the input stops.", 1088, 286, 44, UiKnob },
    { "limiter", "Soft-clip safety limiter. Off still clamps extreme samples so a host cannot be fed NaNs.", 1190, 286, 34, UiSwitch },
    { "oversample", "Oversampling for the drive and both filters. 2x, 4x, or 8x. Latency is reported to the host.", 1088, 378, 34, UiSwitch },
    { "split", "Stereo is dual-mono. Split sums to mono and sends filter 1 to the left and the main mix to the right.", 1190, 378, 34, UiSwitch },
};

inline constexpr int kUiCount = (int) (sizeof (kUi) / sizeof (kUi[0]));

inline bool sameId (const char* a, const char* b)
{
    if (a == nullptr || b == nullptr)
        return false;
    while (*a != 0 && *a == *b)
    {
        ++a;
        ++b;
    }
    return *a == *b;
}

inline const Spec* findSpec (const char* id)
{
    for (int i = 0; i < kSpecCount; ++i)
        if (sameId (kSpecs[i].id, id))
            return &kSpecs[i];
    return nullptr;
}

} // namespace mb
