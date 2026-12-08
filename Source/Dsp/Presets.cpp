#include "Presets.h"

namespace mb
{
namespace
{

// Drums. Levels and motions follow the way people describe using the hardware:
// drive sets the dirt, resonance is used sparingly until it isn't, the follower
// or a short AR does the rhythm. Knob values are original.
Params kickThump()
{
    Params p;
    p.inputDb = 14.f;
    p.freq1 = 95.f;
    p.reso1 = 32.f;
    p.freq2 = 220.f;
    p.reso2 = 22.f;
    p.routing = 85.f;
    p.follow1 = 35.f;
    p.folSens = 65.f;
    p.folAttack = 2.f;
    p.folRelease = 90.f;
    p.arAttack = 0.4f;
    p.arRelease = 70.f;
    p.hiEq = 2.f;
    return p;
}

Params snareNotch()
{
    Params p;
    p.inputDb = 6.f;
    p.mode1 = 0.5f;
    p.correct1 = 100.f;
    p.freq1 = 1900.f;
    p.reso1 = 42.f;
    p.mode2 = 0.f;
    p.freq2 = 6500.f;
    p.reso2 = 10.f;
    p.routing = 35.f;
    p.mix = 72.f;
    return p;
}

Params hatGrain()
{
    Params p;
    p.inputDb = 8.f;
    p.hiEq = 1.f;
    p.mode1 = 1.f;
    p.mode2 = 1.f;
    p.freq1 = 5500.f;
    p.freq2 = 9000.f;
    p.reso1 = 28.f;
    p.reso2 = 18.f;
    p.follow1 = 25.f;
    p.folAttack = 1.f;
    p.folRelease = 40.f;
    p.arAttack = 0.3f;
    p.arRelease = 45.f;
    return p;
}

Params loopDirt()
{
    Params p;
    p.inputDb = 22.f;
    p.inputMode = 2.f;
    p.freq1 = 380.f;
    p.freq2 = 980.f;
    p.reso1 = 58.f;
    p.reso2 = 40.f;
    p.routing = 100.f;
    p.fm = 22.f;
    p.lfoRate = 0.35f;
    p.lfoDepth = 18.f;
    return p;
}

Params drumGate()
{
    Params p;
    p.inputDb = 10.f;
    p.mode1 = 0.5f;
    p.mode2 = 0.35f;
    p.freq1 = 900.f;
    p.freq2 = 2400.f;
    p.reso1 = 30.f;
    p.reso2 = 18.f;
    p.routing = 40.f;
    p.arAttack = 0.2f;
    p.arRelease = 35.f;
    return p;
}

Params beefParallel()
{
    Params p;
    p.inputDb = 18.f;
    p.hiEq = 1.f;
    p.freq1 = 1800.f;
    p.freq2 = 5200.f;
    p.reso1 = 24.f;
    p.reso2 = 16.f;
    p.routing = 0.f;
    p.am = 12.f;
    p.mix = 82.f;
    return p;
}

Params tomBody()
{
    Params p;
    p.inputDb = 8.f;
    p.mode1 = 0.5f;
    p.mode2 = 0.5f;
    p.freq1 = 140.f;
    p.freq2 = 280.f;
    p.reso1 = 48.f;
    p.reso2 = 36.f;
    p.routing = 70.f;
    p.follow1 = -55.f;
    p.folSens = 70.f;
    p.folAttack = 3.f;
    p.folRelease = 220.f;
    p.arRelease = 160.f;
    return p;
}

// Synths.
Params serialLadder()
{
    Params p;
    p.inputDb = 4.f;
    p.harmonics = 1.f;
    p.freq1 = 420.f;
    p.freq2 = 18.f;
    p.reso1 = 30.f;
    p.reso2 = 26.f;
    p.routing = 100.f;
    p.adsr1 = 48.f;
    p.attack = 4.f;
    p.decay = 280.f;
    p.sustain = 35.f;
    p.release = 220.f;
    p.trig = 2.f;
    return p;
}

Params acidSquash()
{
    Params p;
    p.inputDb = 12.f;
    p.harmonics = 1.f;
    p.freq1 = 160.f;
    p.freq2 = 18.f;
    p.reso1 = 82.f;
    p.reso2 = 74.f;
    p.routing = 100.f;
    p.adsr1 = 72.f;
    p.follow1 = 18.f;
    p.attack = 1.5f;
    p.decay = 160.f;
    p.sustain = 0.f;
    p.release = 90.f;
    p.fm = 12.f;
    p.trig = 2.f;
    p.arRelease = 120.f;
    return p;
}

Params formantPair()
{
    Params p;
    p.inputDb = 2.f;
    p.mode1 = 0.5f;
    p.mode2 = 0.5f;
    p.freq1 = 680.f;
    p.freq2 = 1450.f;
    p.reso1 = 50.f;
    p.reso2 = 46.f;
    p.lfoRate = 0.18f;
    p.lfoDepth = -16.f;
    return p;
}

Params fmBark()
{
    Params p;
    p.inputDb = 8.f;
    p.mode1 = 0.5f;
    p.mode2 = 0.2f;
    p.freq1 = 280.f;
    p.freq2 = 900.f;
    p.reso1 = 44.f;
    p.reso2 = 30.f;
    p.routing = 80.f;
    p.fm = 58.f;
    p.adsr1 = 30.f;
    p.attack = 2.f;
    p.decay = 140.f;
    p.sustain = 20.f;
    p.release = 100.f;
    p.trig = 2.f;
    return p;
}

Params padSwirl()
{
    Params p;
    p.freq1 = 2800.f;
    p.freq2 = 5200.f;
    p.reso1 = 16.f;
    p.reso2 = 14.f;
    p.lfoRate = 0.12f;
    p.lfoDepth = -34.f;
    p.mix = 62.f;
    p.arAttack = 25.f;
    p.arRelease = 700.f;
    return p;
}

Params octaveBass()
{
    Params p;
    p.inputDb = 8.f;
    p.harmonics = 3.f;
    p.freq1 = 130.f;
    p.freq2 = 18.f;
    p.reso1 = 34.f;
    p.reso2 = 28.f;
    p.routing = 100.f;
    p.follow1 = 28.f;
    p.folSens = 55.f;
    return p;
}

Params fifthLead()
{
    Params p;
    p.inputDb = 6.f;
    p.harmonics = 2.f;
    p.freq1 = 880.f;
    p.freq2 = 18.f;
    p.mode1 = 0.5f;
    p.mode2 = 0.5f;
    p.reso1 = 36.f;
    p.reso2 = 30.f;
    p.routing = 15.f;
    p.adsr1 = 40.f;
    p.attack = 6.f;
    p.decay = 240.f;
    p.sustain = 45.f;
    p.release = 180.f;
    p.trig = 2.f;
    return p;
}

// Vocals.
Params fifthHarmony()
{
    Params p;
    p.inputDb = 6.f;
    p.harmonics = 2.f;
    p.freq1 = 1400.f;
    p.freq2 = 18.f;
    p.mode1 = 0.5f;
    p.mode2 = 0.5f;
    p.reso1 = 18.f;
    p.reso2 = 16.f;
    p.routing = 10.f;
    p.mix = 75.f;
    p.arRelease = 260.f;
    return p;
}

Params telephone()
{
    Params p;
    p.inputDb = 4.f;
    p.mode1 = 1.f;
    p.freq1 = 420.f;
    p.reso1 = 8.f;
    p.mode2 = 0.f;
    p.freq2 = 2600.f;
    p.reso2 = 10.f;
    p.routing = 100.f;
    return p;
}

Params softAir()
{
    Params p;
    p.inputDb = 2.f;
    p.hiEq = 1.f;
    p.mode1 = 1.f;
    p.freq1 = 4200.f;
    p.reso1 = 8.f;
    p.freq2 = 9000.f;
    p.reso2 = 4.f;
    p.mix = 40.f;
    return p;
}

Params radioPush()
{
    Params p;
    p.inputDb = 16.f;
    p.mode1 = 0.5f;
    p.mode2 = 0.5f;
    p.freq1 = 1400.f;
    p.freq2 = 2200.f;
    p.reso1 = 32.f;
    p.reso2 = 20.f;
    p.am = 22.f;
    p.mix = 85.f;
    p.hiEq = 2.f;
    return p;
}

Params whisperGate()
{
    Params p;
    p.inputDb = 8.f;
    p.inputMode = 1.f;
    p.mode1 = 1.f;
    p.freq1 = 1800.f;
    p.reso1 = 12.f;
    p.mode2 = 0.5f;
    p.freq2 = 3200.f;
    p.reso2 = 16.f;
    p.arAttack = 12.f;
    p.arRelease = 130.f;
    p.routing = 50.f;
    return p;
}

Params slowVowel()
{
    Params p;
    p.mode1 = 0.5f;
    p.mode2 = 0.5f;
    p.freq1 = 520.f;
    p.freq2 = 1750.f;
    p.reso1 = 38.f;
    p.reso2 = 34.f;
    p.lfoRate = 0.2f;
    p.lfoDepth = 22.f;
    p.mix = 80.f;
    p.arRelease = 400.f;
    return p;
}

// Guitars.
Params boxOverdrive()
{
    Params p;
    p.inputDb = 20.f;
    p.inputMode = 2.f;
    p.freq1 = 2400.f;
    p.freq2 = 4800.f;
    p.reso1 = 14.f;
    p.reso2 = 10.f;
    p.routing = 65.f;
    return p;
}

Params trackingLead()
{
    Params p;
    p.inputDb = 8.f;
    p.track = 1.f;
    p.transpose = 2.f;
    p.fm = 20.f;
    p.harmonics = 1.f;
    p.freq2 = 18.f;
    p.mode1 = 0.5f;
    p.mode2 = 0.5f;
    p.reso1 = 28.f;
    p.reso2 = 24.f;
    p.routing = 20.f;
    p.freq1 = 400.f;
    return p;
}

Params followerWah()
{
    Params p;
    p.inputDb = 10.f;
    p.freq1 = 350.f;
    p.reso1 = 48.f;
    p.follow1 = 78.f;
    p.folAttack = 4.f;
    p.folRelease = 190.f;
    p.folSens = 72.f;
    p.freq2 = 3200.f;
    p.reso2 = 12.f;
    p.routing = 85.f;
    return p;
}

Params cockedMid()
{
    Params p;
    p.inputDb = 12.f;
    p.mode1 = 0.5f;
    p.mode2 = 0.5f;
    p.freq1 = 900.f;
    p.freq2 = 1600.f;
    p.reso1 = 58.f;
    p.reso2 = 22.f;
    p.mix = 90.f;
    return p;
}

Params octaveFuzz()
{
    Params p;
    p.inputDb = 24.f;
    p.inputMode = 2.f;
    p.harmonics = 3.f;
    p.freq1 = 480.f;
    p.freq2 = 18.f;
    p.reso1 = 42.f;
    p.reso2 = 36.f;
    p.routing = 100.f;
    return p;
}

Params lightColor()
{
    Params p;
    p.inputDb = 3.f;
    p.hiEq = 1.f;
    p.freq1 = 7500.f;
    p.freq2 = 11000.f;
    p.reso1 = 8.f;
    p.reso2 = 6.f;
    p.mix = 35.f;
    return p;
}

// FX / creative.
Params selfOscDrone()
{
    Params p;
    p.mode1 = 0.5f;
    p.mode2 = 0.5f;
    p.freq1 = 110.f;
    p.freq2 = 220.f;
    p.reso1 = 100.f;
    p.reso2 = 92.f;
    p.routing = 25.f;
    p.arAttack = 5.f;
    p.arRelease = 1800.f;
    p.trig = 2.f;
    p.lfoRate = 0.15f;
    p.lfoDepth = 12.f;
    p.adsr1 = 20.f;
    p.attack = 8.f;
    p.decay = 600.f;
    p.sustain = 40.f;
    p.release = 800.f;
    return p;
}

Params phaseSweep()
{
    Params p;
    p.freq1 = 700.f;
    p.freq2 = 1250.f;
    p.reso1 = 18.f;
    p.reso2 = 16.f;
    p.lfoRate = 0.28f;
    p.lfoDepth = -32.f;
    p.mix = 78.f;
    p.arRelease = 500.f;
    return p;
}

Params ringCrush()
{
    Params p;
    p.inputDb = 10.f;
    p.mode2 = 0.5f;
    p.freq1 = 600.f;
    p.freq2 = 1400.f;
    p.reso1 = 22.f;
    p.reso2 = 68.f;
    p.am = 70.f;
    p.fm = 15.f;
    return p;
}

Params transientChop()
{
    Params p;
    p.inputDb = 6.f;
    p.mode1 = 0.5f;
    p.freq1 = 1200.f;
    p.reso1 = 36.f;
    p.freq2 = 3000.f;
    p.reso2 = 20.f;
    p.arAttack = 0.2f;
    p.arRelease = 28.f;
    p.routing = 30.f;
    return p;
}

Params notchDrift()
{
    Params p;
    p.mode1 = 0.5f;
    p.mode2 = 0.5f;
    p.correct1 = 100.f;
    p.correct2 = 80.f;
    p.freq1 = 1000.f;
    p.freq2 = 1800.f;
    p.reso1 = 28.f;
    p.reso2 = 22.f;
    p.lfoRate = 0.22f;
    p.lfoDepth = 40.f;
    p.mix = 68.f;
    return p;
}

Params chaosFm()
{
    Params p;
    p.inputDb = 14.f;
    p.freq1 = 220.f;
    p.freq2 = 540.f;
    p.reso1 = 76.f;
    p.reso2 = 64.f;
    p.routing = 90.f;
    p.fm = 85.f;
    p.mode1 = 0.35f;
    p.mode2 = 0.5f;
    return p;
}

Params feedbackNoise()
{
    Params p;
    p.noise = 62.f;
    p.mode1 = 0.5f;
    p.freq1 = 320.f;
    p.freq2 = 900.f;
    p.reso1 = 52.f;
    p.reso2 = 40.f;
    p.routing = 75.f;
    p.arAttack = 3.f;
    p.arRelease = 400.f;
    // Noise has to open the output even when the detector is looking at the dry input.
    p.trig = 0.f;
    p.inputDb = 6.f;
    return p;
}

Params audioRate()
{
    Params p;
    p.inputDb = 4.f;
    p.mode1 = 0.5f;
    p.mode2 = 0.25f;
    p.freq1 = 1000.f;
    p.freq2 = 2400.f;
    p.reso1 = 34.f;
    p.reso2 = 20.f;
    p.lfoRate = 140.f;
    p.lfoDepth = 46.f;
    return p;
}

Params splitFilters()
{
    Params p;
    p.inputDb = 6.f;
    p.split = 1.f;
    p.freq1 = 420.f;
    p.mode1 = 0.f;
    p.reso1 = 26.f;
    p.freq2 = 2400.f;
    p.mode2 = 1.f;
    p.reso2 = 20.f;
    p.routing = 0.f;
    return p;
}

const Preset kPresets[] = {
    { "Init", "Init", {} },
    { "Kick Thump", "Drums", kickThump() },
    { "Snare Notch", "Drums", snareNotch() },
    { "Hat Grain", "Drums", hatGrain() },
    { "Loop Dirt", "Drums", loopDirt() },
    { "Drum Gate", "Drums", drumGate() },
    { "Beef Parallel", "Drums", beefParallel() },
    { "Tom Body", "Drums", tomBody() },
    { "Serial Ladder", "Synths", serialLadder() },
    { "Acid Squash", "Synths", acidSquash() },
    { "Formant Pair", "Synths", formantPair() },
    { "FM Bark", "Synths", fmBark() },
    { "Pad Swirl", "Synths", padSwirl() },
    { "Octave Bass", "Synths", octaveBass() },
    { "Fifth Lead", "Synths", fifthLead() },
    { "Fifth Harmony", "Vocals", fifthHarmony() },
    { "Telephone", "Vocals", telephone() },
    { "Soft Air", "Vocals", softAir() },
    { "Radio Push", "Vocals", radioPush() },
    { "Whisper Gate", "Vocals", whisperGate() },
    { "Slow Vowel", "Vocals", slowVowel() },
    { "Box Overdrive", "Guitars", boxOverdrive() },
    { "Tracking Lead", "Guitars", trackingLead() },
    { "Follower Wah", "Guitars", followerWah() },
    { "Cocked Mid", "Guitars", cockedMid() },
    { "Octave Fuzz", "Guitars", octaveFuzz() },
    { "Light Color", "Guitars", lightColor() },
    { "Self Osc Drone", "FX/Creative", selfOscDrone() },
    { "Phase Sweep", "FX/Creative", phaseSweep() },
    { "Ring Crush", "FX/Creative", ringCrush() },
    { "Transient Chop", "FX/Creative", transientChop() },
    { "Notch Drift", "FX/Creative", notchDrift() },
    { "Chaos FM", "FX/Creative", chaosFm() },
    { "Feedback Noise", "FX/Creative", feedbackNoise() },
    { "Audio Rate", "FX/Creative", audioRate() },
    { "Split Filters", "FX/Creative", splitFilters() },
};

} // namespace

int presetCount()
{
    return (int) (sizeof (kPresets) / sizeof (kPresets[0]));
}

const Preset& preset (int index)
{
    if (index < 0 || index >= presetCount())
        index = 0;
    return kPresets[index];
}

} // namespace mb
