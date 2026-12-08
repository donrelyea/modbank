#pragma once

namespace mb
{

// Panel values in the same units as the host parameters.
// Defaults are the Init program: silence in, silence out, no self-oscillation.
struct Params
{
    float inputDb = 0.f;
    float hiEq = 0.f;       // 0 normal, 1 hi boost, 2 hi cut
    float inputMode = 0.f;  // 0 normal, 1 sensitrig, 2 limit
    float noise = 0.f;      // 0..100
    float freq1 = 1200.f;   // Hz
    float reso1 = 12.f;     // percent
    float mode1 = 0.f;      // 0 low-pass .. 0.5 band-pass .. 1 high-pass
    float correct1 = 0.f;   // -100 subtract band, +100 notch side
    float adsr1 = 0.f;      // percent, bipolar
    float follow1 = 0.f;
    float freq2 = 800.f;
    float reso2 = 12.f;
    float mode2 = 0.f;
    float correct2 = 0.f;
    float adsr2 = 0.f;
    float follow2 = 0.f;
    float routing = 0.f;    // 0 parallel .. 100 serial
    float harmonics = 0.f;  // choice index, 0 = free
    float track = 0.f;      // 0 off, 1 track, 2 track low, 3 MIDI
    float transpose = 0.f;  // 0 off, 1 +octave, 2 +quint
    float fm = 0.f;         // percent
    float folAttack = 8.f;  // ms
    float folSens = 45.f;   // percent
    float folRelease = 160.f;
    float attack = 12.f;
    float decay = 220.f;
    float sustain = 60.f;   // percent
    float release = 280.f;
    float trig = 0.f;       // 0 audio, 1 MIDI, 2 both
    float arAttack = 2.f;
    float arRelease = 200.f;
    float lfoRate = 1.5f;   // Hz
    float lfoSync = 0.f;
    float lfoDiv = 4.f;     // index, 4 = 1/4
    float lfoShape = 0.f;   // 0 triangle, 1 saw, 2 AR restart
    float lfoDepth = 0.f;   // percent, bipolar. Negative flips filter 1.
    float am = 0.f;
    float mix = 100.f;      // 0 dry .. 100 wet
    float outputDb = 0.f;
    float limiter = 1.f;
    float oversample = 0.f; // 0 = 2x, 1 = 4x, 2 = 8x
    float split = 0.f;      // 0 stereo, 1 split (L = filter 1, R = main)
};

} // namespace mb
