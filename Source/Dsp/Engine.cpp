#include "Engine.h"

#include "Oversampler.h"
#include "Svf.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace mb
{
namespace
{

constexpr float kPi = 3.14159265358979323846f;

int clampInt (float x, int lo, int hi)
{
    const int i = (int) std::lround (x);
    return std::clamp (i, lo, hi);
}

float dbToLin (float db)
{
    return std::pow (10.f, db / 20.f);
}

float coefFromMs (float ms, float sr)
{
    ms = std::max (ms, 0.05f);
    return 1.f - std::exp (-1.f / (0.001f * ms * sr));
}

// About 95% of the way to the target in `ms`.
float envCoef (float ms, float sr)
{
    ms = std::max (ms, 0.05f);
    return 1.f - std::exp (-3.f / (0.001f * ms * sr));
}

float flushTiny (float x)
{
    return std::fabs (x) < 1.0e-15f ? 0.f : x;
}

struct Smooth
{
    float y = 0.f;
    float target = 0.f;
    float c = 0.05f;

    void setTime (float ms, float sr)
    {
        c = coefFromMs (ms, sr);
    }

    float next()
    {
        y += (target - y) * c;
        if (std::fabs (target - y) < 1.0e-6f)
            y = target;
        return y;
    }

    void snap() { y = target; }
};

struct LogHz
{
    Smooth s;

    void setTime (float ms, float sr) { s.setTime (ms, sr); }
    void setHz (float hz) { s.target = std::log2 (std::max (hz, 1.f)); }
    void snapHz (float hz) { setHz (hz); s.snap(); }
    float nextHz() { return std::exp2 (s.next()); }
};

struct DcBlock
{
    float x1 = 0.f;
    float y1 = 0.f;
    float r = 0.995f;

    void set (float sr)
    {
        r = std::exp (-2.f * kPi * 18.f / sr);
    }

    void reset() { x1 = y1 = 0.f; }

    float process (float x)
    {
        const float y = x - x1 + r * y1;
        x1 = x;
        y1 = flushTiny (y);
        return y1;
    }
};

struct Adsr
{
    enum Stage { Idle, Attack, Decay, Sustain, Release };
    Stage stage = Idle;
    float value = 0.f;
    bool gate = false;

    void reset()
    {
        stage = Idle;
        value = 0.f;
        gate = false;
    }

    void setGate (bool g)
    {
        if (g && ! gate)
            stage = Attack;
        else if (! g && gate && stage != Idle)
            stage = Release;
        gate = g;
    }

    float next (float attackMs, float decayMs, float sustain, float releaseMs, float sr)
    {
        if (stage == Attack)
        {
            value += (1.02f - value) * envCoef (attackMs, sr);
            if (value >= 1.f)
            {
                value = 1.f;
                stage = Decay;
            }
        }
        else if (stage == Decay)
        {
            value += (sustain - value) * envCoef (decayMs, sr);
            if (std::fabs (value - sustain) < 0.002f)
            {
                value = sustain;
                stage = Sustain;
            }
        }
        else if (stage == Sustain)
        {
            value += (sustain - value) * envCoef (15.f, sr);
        }
        else if (stage == Release)
        {
            value += (0.f - value) * envCoef (releaseMs, sr);
            if (value < 0.0008f)
            {
                value = 0.f;
                stage = Idle;
            }
        }
        return value;
    }
};

struct Ar
{
    float value = 0.f;
    bool gate = false;

    void reset() { value = 0.f; gate = false; }

    bool setGate (bool g)
    {
        const bool rising = g && ! gate;
        gate = g;
        return rising;
    }

    float next (float attackMs, float releaseMs, float sr)
    {
        const float target = gate ? 1.f : 0.f;
        const float c = envCoef (gate ? attackMs : releaseMs, sr);
        value += (target - value) * c;
        if (std::fabs (value - target) < 0.0008f)
            value = target;
        if (value < 0.f)
            value = 0.f;
        if (value > 1.f)
            value = 1.f;
        return value;
    }
};

struct Follower
{
    float value = 0.f;

    void reset() { value = 0.f; }

    float next (float peak, float sens, float attackMs, float releaseMs, float sr)
    {
        sens = std::clamp (sens, 0.f, 1.f);
        const float gain = 1.f + sens * 24.f;
        float target = peak * gain;
        target = target / (1.f + target);
        const bool rising = target > value;
        const float c = envCoef (rising ? attackMs : releaseMs, sr);
        value += (target - value) * c;
        value = std::clamp (value, 0.f, 1.f);
        return value;
    }
};

struct Channel
{
    Oversampler os;
    Svf f1, f2;
    DcBlock dc;
    float hiState = 0.f;
    float emph = 0.f;
    float dry[512] {};
    int dryW = 0;
    int dryDelay = 0;
    uint32_t rng = 0xA341316Cu;

    void reset()
    {
        os.reset();
        f1.reset();
        f2.reset();
        dc.reset();
        hiState = emph = 0.f;
        std::memset (dry, 0, sizeof (dry));
        dryW = 0;
    }

    float white()
    {
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        return ((rng >> 8) & 0x00ffffff) / 8388607.f - 1.f;
    }

    float pushDry (float x)
    {
        dry[dryW] = x;
        int r = dryW - dryDelay;
        if (r < 0)
            r += 512;
        const float y = dry[r];
        dryW = (dryW + 1) & 511;
        return y;
    }
};

float modeMix (const Svf::Out& o, float mode, float correct)
{
    mode = std::clamp (mode, 0.f, 1.f);
    correct = std::clamp (correct, -1.f, 1.f);
    float lpW, bpW, hpW;
    if (mode < 0.5f)
    {
        const float t = mode * 2.f;
        lpW = 1.f - t;
        bpW = t;
        hpW = 0.f;
    }
    else
    {
        const float t = (mode - 0.5f) * 2.f;
        lpW = 0.f;
        bpW = 1.f - t;
        hpW = t;
    }
    float y = lpW * o.lp + bpW * o.bp + hpW * o.hp;
    // Manual algebra: left is "-band", right is "-band + low + high".
    if (correct < 0.f)
        y += (-correct) * (-o.bp);
    else
        y += correct * (-o.bp + o.lp + o.hp);
    return y;
}

// Gearbox ratios. Index 0 is free and unused.
constexpr float kRatios[12] = {
    1.f, 1.f, 1.5f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f, 16.f
};

// Quarter-note lengths of one LFO cycle.
constexpr float kDivBeats[10] = {
    16.f, 8.f, 4.f, 2.f, 1.f, 0.5f, 1.f / 3.f, 0.25f, 1.f / 6.f, 0.125f
};

float logNormFreq (float hz)
{
    const float lo = std::log2 (18.f);
    const float hi = std::log2 (14000.f);
    return std::clamp ((std::log2 (std::max (hz, 18.f)) - lo) / (hi - lo), 0.f, 1.f);
}

} // namespace

struct Engine::Impl
{
    double sr = 48000.0;
    bool prepared = false;
    Params target {};
    int latency = 0;
    double bpm = 120.0;

    Smooth inDb, reso1, reso2, mode1, mode2, cor1, cor2;
    Smooth adsr1, adsr2, fol1, fol2, routing, fm, am, mix, outDb, noise;
    Smooth lfoDepth, lfoRate;
    LogHz hz1, hz2;

    Channel ch[2];
    Adsr adsr;
    Ar ar;
    Follower follower;
    float peakEnv = 0.f;
    bool gate = false;
    float lfoPhase = 0.f;
    float shPhase = 0.f;
    float shHold = 0.f;
    float feedback = 0.f;

    bool held[128] {};
    int heldCount = 0;
    int lastNote = -1;
    float bendSemis = 0.f;
    float modWheel = 0.f;

    float trackHz = 0.f;
    float trackConf = 0.f;
    float trackRing[2048] {};
    int trackPos = 0;
    int trackFill = 0;

    float mIn = 0.f, mOut = 0.f, mAdsr = 0.f, mFol = 0.f, mAr = 0.f, mLfo = 0.f;

    void setSmoothTimes()
    {
        const float srf = (float) sr;
        inDb.setTime (12.f, srf);
        outDb.setTime (12.f, srf);
        reso1.setTime (18.f, srf);
        reso2.setTime (18.f, srf);
        mode1.setTime (10.f, srf);
        mode2.setTime (10.f, srf);
        cor1.setTime (10.f, srf);
        cor2.setTime (10.f, srf);
        adsr1.setTime (12.f, srf);
        adsr2.setTime (12.f, srf);
        fol1.setTime (12.f, srf);
        fol2.setTime (12.f, srf);
        routing.setTime (12.f, srf);
        fm.setTime (12.f, srf);
        am.setTime (12.f, srf);
        mix.setTime (10.f, srf);
        noise.setTime (15.f, srf);
        lfoDepth.setTime (12.f, srf);
        lfoRate.setTime (20.f, srf);
        hz1.setTime (15.f, srf);
        hz2.setTime (15.f, srf);
    }

    void pushTargets()
    {
        inDb.target = target.inputDb;
        outDb.target = target.outputDb;
        reso1.target = target.reso1;
        reso2.target = target.reso2;
        mode1.target = target.mode1;
        mode2.target = target.mode2;
        cor1.target = target.correct1 / 100.f;
        cor2.target = target.correct2 / 100.f;
        adsr1.target = target.adsr1 / 100.f;
        adsr2.target = target.adsr2 / 100.f;
        fol1.target = target.follow1 / 100.f;
        fol2.target = target.follow2 / 100.f;
        routing.target = target.routing / 100.f;
        fm.target = target.fm / 100.f;
        am.target = target.am / 100.f;
        mix.target = target.mix / 100.f;
        noise.target = target.noise / 100.f;
        lfoDepth.target = target.lfoDepth / 100.f;
        lfoRate.target = std::log2 (std::max (target.lfoRate, 0.05f));
        hz1.setHz (target.freq1);
        hz2.setHz (target.freq2);
    }

    void snapAll()
    {
        pushTargets();
        inDb.snap();
        outDb.snap();
        reso1.snap();
        reso2.snap();
        mode1.snap();
        mode2.snap();
        cor1.snap();
        cor2.snap();
        adsr1.snap();
        adsr2.snap();
        fol1.snap();
        fol2.snap();
        routing.snap();
        fm.snap();
        am.snap();
        mix.snap();
        noise.snap();
        lfoDepth.snap();
        lfoRate.snap();
        hz1.s.snap();
        hz2.s.snap();
    }

    int osFactor() const
    {
        const int i = clampInt (target.oversample, 0, 2);
        return i == 2 ? 8 : i == 1 ? 4 : 2;
    }

    void applyOversampling()
    {
        const int f = osFactor();
        if (ch[0].os.factor() == f && latency > 0)
            return;
        for (int c = 0; c < 2; ++c)
        {
            ch[c].os.setFactor (f);
            ch[c].dryDelay = ch[c].os.latencySamples();
            ch[c].dryW = 0;
            std::memset (ch[c].dry, 0, sizeof (ch[c].dry));
        }
        latency = ch[0].os.latencySamples();
    }

    void resetDsp()
    {
        for (auto& c : ch)
            c.reset();
        adsr.reset();
        ar.reset();
        follower.reset();
        peakEnv = 0.f;
        gate = false;
        lfoPhase = 0.f;
        shPhase = 0.f;
        shHold = 0.f;
        feedback = 0.f;
        trackHz = 0.f;
        trackConf = 0.f;
        trackPos = trackFill = 0;
        std::memset (trackRing, 0, sizeof (trackRing));
        heldCount = 0;
        lastNote = -1;
        std::memset (held, 0, sizeof (held));
        bendSemis = 0.f;
        modWheel = 0.f;
        mIn = mOut = mAdsr = mFol = mAr = mLfo = 0.f;
    }

    float lfoSample (float phase, int shape) const
    {
        if (shape == 1)
            return phase * 2.f - 1.f;
        if (phase < 0.5f)
            return phase * 4.f - 1.f;
        return 3.f - phase * 4.f;
    }

    void trackPush (float x)
    {
        trackRing[trackPos & 2047] = x;
        ++trackPos;
        ++trackFill;
        if (trackFill < 512)
            return;
        if ((trackPos & 255) != 0)
            return;
        analyseTrack();
    }

    float ringAt (int age) const
    {
        int i = (trackPos - 1 - age) & 2047;
        return trackRing[i];
    }

    void analyseTrack()
    {
        const int mode = clampInt (target.track, 0, 3);
        const float maxHz = mode == 2 ? 220.f : 1000.f;
        const float srf = (float) sr;
        const int window = 480;
        const int minLag = std::max (4, (int) (srf / maxHz));
        const int maxLag = std::min (900, (int) (srf / (mode == 2 ? 40.f : 50.f)));
        float energy = 0.f;
        for (int i = 0; i < window; i += 2)
        {
            const float s = ringAt (i);
            energy += s * s;
        }
        if (energy < 2.0e-4f)
        {
            trackConf *= 0.9f;
            return;
        }
        float best = 1.0e30f;
        int bestLag = minLag;
        for (int lag = minLag; lag <= maxLag; lag += 2)
        {
            float sum = 0.f;
            for (int i = 0; i < window; i += 2)
            {
                const float d = ringAt (i) - ringAt (i + lag);
                sum += d * d;
            }
            if (sum < best)
            {
                best = sum;
                bestLag = lag;
            }
        }
        const float conf = std::clamp (1.f - best / (energy * 3.5f + 1.0e-6f), 0.f, 1.f);
        trackConf = trackConf * 0.5f + conf * 0.5f;
        if (conf > 0.32f && bestLag > 0)
        {
            const float hz = srf / (float) bestLag;
            if (trackHz <= 1.f)
                trackHz = hz;
            else
                trackHz = trackHz * 0.85f + hz * 0.15f;
        }
    }

    float softOut (float x, bool limit) const
    {
        if (! std::isfinite (x))
            return 0.f;
        if (! limit)
            return std::clamp (x, -4.f, 4.f);
        return std::tanh (x * 1.15f) * 0.9f;
    }
};

Engine::Engine() : impl (new Impl) {}
Engine::~Engine() { delete impl; }

void Engine::prepare (double sampleRate)
{
    impl->sr = sampleRate > 1.0 ? sampleRate : 44100.0;
    impl->setSmoothTimes();
    for (int c = 0; c < 2; ++c)
        impl->ch[c].dc.set ((float) impl->sr);
    impl->resetDsp();
    impl->prepared = true;
    impl->applyOversampling();
    impl->snapAll();
}

void Engine::reset()
{
    if (impl->prepared)
        prepare (impl->sr);
}

void Engine::setParams (const Params& params) { impl->target = params; }

void Engine::snap()
{
    impl->pushTargets();
    impl->snapAll();
    impl->applyOversampling();
}

void Engine::setTempo (double bpm)
{
    if (bpm > 1.0 && bpm < 999.0)
        impl->bpm = bpm;
}

int Engine::latencySamples() const { return impl->latency; }

void Engine::noteOn (int note, float)
{
    if (note < 0 || note > 127)
        return;
    if (! impl->held[note])
    {
        impl->held[note] = true;
        ++impl->heldCount;
    }
    impl->lastNote = note;
}

void Engine::noteOff (int note)
{
    if (note < 0 || note > 127)
        return;
    if (impl->held[note])
    {
        impl->held[note] = false;
        --impl->heldCount;
        if (impl->heldCount < 0)
            impl->heldCount = 0;
        if (impl->lastNote == note)
        {
            impl->lastNote = -1;
            for (int n = 127; n >= 0; --n)
                if (impl->held[n])
                {
                    impl->lastNote = n;
                    break;
                }
        }
    }
}

void Engine::allNotesOff()
{
    std::memset (impl->held, 0, sizeof (impl->held));
    impl->heldCount = 0;
    impl->lastNote = -1;
}

void Engine::allSoundOff()
{
    allNotesOff();
    impl->adsr.reset();
    impl->ar.reset();
    impl->follower.reset();
    impl->gate = false;
    impl->peakEnv = 0.f;
    impl->feedback = 0.f;
    impl->shHold = 0.f;
    for (auto& c : impl->ch)
    {
        c.f1.reset();
        c.f2.reset();
        c.dc.reset();
        c.os.reset();
    }
}

void Engine::pitchBend (float semitones)
{
    impl->bendSemis = std::clamp (semitones, -24.f, 24.f);
}

void Engine::modWheel (float amount01)
{
    impl->modWheel = std::clamp (amount01, 0.f, 1.f);
}

float Engine::meterInput() const { return impl->mIn; }
float Engine::meterOutput() const { return impl->mOut; }
float Engine::meterAdsr() const { return impl->mAdsr; }
float Engine::meterFollower() const { return impl->mFol; }
float Engine::meterAr() const { return impl->mAr; }
float Engine::meterLfo() const { return impl->mLfo; }
float Engine::meterTrack() const { return impl->trackConf; }
bool Engine::meterSync() const { return clampInt (impl->target.harmonics, 0, 11) != 0; }
bool Engine::meterGate() const { return impl->gate; }

void Engine::process (float** channels, int numChannels, int numSamples)
{
    if (! impl->prepared || channels == nullptr || numSamples <= 0 || numChannels <= 0)
        return;

    impl->applyOversampling();
    const int nCh = std::clamp (numChannels, 1, 2);
    const float srf = (float) impl->sr;
    const bool limit = impl->target.limiter >= 0.5f;
    const int harm = clampInt (impl->target.harmonics, 0, 11);
    const int trackMode = clampInt (impl->target.track, 0, 3);
    const int transpose = clampInt (impl->target.transpose, 0, 2);
    const int trig = clampInt (impl->target.trig, 0, 2);
    const int shape = clampInt (impl->target.lfoShape, 0, 2);
    const int hiEq = clampInt (impl->target.hiEq, 0, 2);
    const int inputMode = clampInt (impl->target.inputMode, 0, 2);
    const bool split = impl->target.split >= 0.5f && nCh == 2;
    const bool syncLfo = impl->target.lfoSync >= 0.5f;
    const int divIndex = clampInt (impl->target.lfoDiv, 0, 9);
    const float thresh = inputMode == 1 ? 0.01f : 0.02f;
    const float hiCoef = 1.f - std::exp (-2.f * kPi * 2800.f / srf);
    const int factor = impl->ch[0].os.factor();
    const float osSr = srf * (float) factor;

    float blockPeakIn = 0.f;
    float blockPeakOut = 0.f;

    for (int i = 0; i < numSamples; ++i)
    {
        impl->pushTargets();
        const float inDb = impl->inDb.next();
        const float outDb = impl->outDb.next();
        const float r1 = impl->reso1.next() / 100.f;
        const float r2 = std::min (1.f, impl->reso2.next() / 100.f + 0.04f);
        const float m1 = impl->mode1.next();
        const float m2 = impl->mode2.next();
        const float c1 = impl->cor1.next();
        const float c2 = impl->cor2.next();
        const float aAmt1 = impl->adsr1.next();
        const float aAmt2 = impl->adsr2.next();
        const float fAmt1 = impl->fol1.next();
        const float fAmt2 = impl->fol2.next();
        const float ser = std::clamp (impl->routing.next(), 0.f, 1.f);
        const float fmAmt = impl->fm.next();
        const float amAmt = impl->am.next();
        const float wetMix = std::clamp (impl->mix.next(), 0.f, 1.f);
        const float noiseAmt = std::clamp (impl->noise.next(), 0.f, 1.f);
        const float depth = impl->lfoDepth.next();
        const float rateHz = syncLfo
                                 ? (float) (impl->bpm / 60.0) / kDivBeats[divIndex]
                                 : std::exp2 (impl->lfoRate.next());
        float base1 = impl->hz1.nextHz();
        float base2 = impl->hz2.nextHz();

        float inS[2] = { channels[0][i], nCh > 1 ? channels[1][i] : channels[0][i] };
        if (split)
        {
            const float mono = 0.5f * (inS[0] + inS[1]);
            inS[0] = inS[1] = mono;
        }

        const float gain = dbToLin (inDb);
        float det = noiseAmt * 0.3f;
        for (int c = 0; c < nCh; ++c)
            det = std::max (det, std::fabs (inS[c] * gain));
        if (det > impl->peakEnv)
            impl->peakEnv = det;
        else
            impl->peakEnv += (det - impl->peakEnv) * coefFromMs (6.f, srf);

        const bool audioHot = impl->peakEnv > (impl->gate ? thresh * 0.45f : thresh);
        const bool midiHot = impl->heldCount > 0;
        bool want = false;
        if (trig != 1)
            want = want || audioHot;
        if (trig != 0)
            want = want || midiHot;
        impl->gate = want;
        impl->adsr.setGate (impl->gate);

        const float env = impl->adsr.next (impl->target.attack, impl->target.decay,
                                            std::clamp (impl->target.sustain / 100.f, 0.f, 1.f),
                                            impl->target.release, srf);
        const bool rising = impl->ar.setGate (impl->gate);
        const float ar = impl->ar.next (impl->target.arAttack, impl->target.arRelease, srf);
        const float fol = impl->follower.next (impl->peakEnv, impl->target.folSens / 100.f,
                                                impl->target.folAttack, impl->target.folRelease, srf);
        if (rising && shape == 2)
            impl->lfoPhase = 0.f;

        // Pitch sources. Audio track locks filter 2; MIDI does the same from the note.
        float tracked = 0.f;
        bool haveTrack = false;
        if (trackMode == 3 && impl->lastNote >= 0 && impl->heldCount > 0)
        {
            tracked = 440.f * std::exp2 ((impl->lastNote - 69) / 12.f);
            haveTrack = true;
            impl->trackConf = 1.f;
        }
        else if (trackMode == 1 || trackMode == 2)
        {
            float sum = 0.f;
            for (int c = 0; c < nCh; ++c)
                sum += inS[c];
            impl->trackPush (0.5f * sum);
            if (impl->trackConf > 0.35f && impl->trackHz > 20.f)
            {
                tracked = impl->trackHz;
                haveTrack = true;
            }
        }
        else
        {
            impl->trackConf *= 0.995f;
        }

        if (haveTrack)
        {
            if (transpose == 1)
                tracked *= 2.f;
            else if (transpose == 2)
                tracked *= 1.5f;
            tracked *= std::exp2 (impl->bendSemis / 12.f);
        }

        const float ratio = kRatios[harm];
        const float f2Knob = logNormFreq (base2);
        // Later units (serial 8280+): a non-zero filter-2 knob in harmonic mode
        // transposes both filters and gradually collapses the ratio.
        float ext = 0.f;
        if (harm != 0)
        {
            const float fromKnob = std::clamp ((f2Knob - 0.08f) / 0.92f, 0.f, 1.f);
            const float fromEnv = std::min (1.f, std::fabs (aAmt2) * env + std::fabs (fAmt2) * fol * 0.5f);
            ext = std::clamp (std::max (fromKnob, fromEnv * 0.85f) + impl->modWheel * 0.35f, 0.f, 1.f);
        }
        const float usedRatio = 1.f + (ratio - 1.f) * (1.f - ext);

        float f1Hz, f2Hz;
        if (haveTrack)
        {
            f2Hz = tracked;
            f1Hz = harm == 0 ? base1 * std::exp2 (impl->bendSemis / 12.f) : tracked * usedRatio;
        }
        else if (harm == 0)
        {
            f1Hz = base1 * std::exp2 (impl->bendSemis / 12.f);
            f2Hz = base2 * std::exp2 (impl->bendSemis / 12.f);
        }
        else
        {
            f1Hz = base1 * std::exp2 (impl->bendSemis / 12.f);
            f2Hz = f1Hz / usedRatio;
            if (ext > 0.f)
            {
                const float trans = std::exp2 (ext * (0.35f + 0.9f * f2Knob));
                f1Hz *= trans;
                f2Hz *= trans;
            }
        }
        if (harm != 0 && ext > 0.f)
        {
            const float envOct = (aAmt2 * env + fAmt2 * fol * 0.5f) * ext * 2.0f;
            const float w = std::exp2 (std::clamp (envOct, -2.5f, 2.5f));
            f1Hz *= w;
            f2Hz *= w;
        }

        const float mag = std::fabs (depth);
        const float sign1 = depth >= 0.f ? 1.f : -1.f;

        float up[2][8];
        for (int c = 0; c < nCh; ++c)
            impl->ch[c].os.upsample (inS[c], up[c]);

        for (int k = 0; k < factor; ++k)
        {
            impl->lfoPhase += rateHz / osSr;
            while (impl->lfoPhase >= 1.f)
                impl->lfoPhase -= 1.f;
            const float lfo = impl->lfoSample (impl->lfoPhase, shape == 1 ? 1 : 0);

            for (int c = 0; c < nCh; ++c)
            {
                if (split && c > 0)
                    break;
                Channel& ch = impl->ch[c];
                float x = up[c][k];

                // Hi shelf / cut, then the asymmetric drive.
                ch.hiState += (x - ch.hiState) * (hiCoef / (float) factor);
                if (hiEq == 1)
                    x = x + 0.9f * (x - ch.hiState);
                else if (hiEq == 2)
                    x = 0.45f * x + 0.55f * ch.hiState;

                if (noiseAmt > 0.0008f)
                    x += noiseAmt * (0.28f * ch.white() + 0.22f * impl->shHold);

                const float drivenIn = x * gain;
                float y = std::tanh (drivenIn + 0.18f * drivenIn * std::fabs (drivenIn));
                if (inputMode == 2)
                    y = std::tanh (y * 0.7f) * 0.8f;

                const float fmSig = std::tanh (y * 2.2f);
                float oct1 = aAmt1 * env * 3.0f + fAmt1 * fol * 3.0f + sign1 * mag * lfo * 2.0f;
                float oct2 = (harm == 0 ? aAmt2 * env * 3.0f + fAmt2 * fol * 3.0f : 0.f) + mag * lfo * 2.0f;
                oct1 += fmAmt * fmSig * 1.35f;
                oct2 += fmAmt * fmSig * 1.35f;
                if (transpose == 2)
                {
                    // +Quint's extra grit, scaled by the FM knob the manual tells you to open.
                    const float grit = std::fabs (y) * 2.f - 1.f;
                    const float q = fmAmt * grit * 0.45f;
                    oct1 += q;
                    oct2 += q;
                }
                const float cHz1 = std::clamp (f1Hz * std::exp2 (std::clamp (oct1, -5.5f, 5.5f)), 12.f, osSr * 0.45f);
                const float cHz2 = std::clamp (f2Hz * std::exp2 (std::clamp (oct2, -5.5f, 5.5f)), 12.f, osSr * 0.45f);

                ch.f1.set (cHz1, std::clamp (r1 * 0.96f, 0.f, 1.f), osSr);
                ch.f2.set (cHz2, r2, osSr);
                const auto o1 = ch.f1.tick (y);
                float y1 = modeMix (o1, m1, c1);

                const float f2in = y * (1.f - ser) + y1 * ser;
                const auto o2 = ch.f2.tick (f2in);
                float y2 = modeMix (o2, m2, c2);

                if (ext > 0.001f)
                {
                    // Thinner low-pass / band-pass, fuller high-pass, plus a little cross modulation.
                    if (m1 < 0.75f)
                        y1 = y1 * (1.f - 0.45f * ext) + o1.hp * 0.45f * ext;
                    else
                        y1 += o1.lp * 0.35f * ext;
                    if (m2 < 0.75f)
                        y2 = y2 * (1.f - 0.45f * ext) + o2.hp * 0.45f * ext;
                    else
                        y2 += o2.lp * 0.35f * ext;
                    const float cross = ext * 0.12f * std::tanh (y1 * y2);
                    y1 += cross;
                    y2 += cross;
                }

                const float parallel = 0.5f * (y1 + y2);
                const float main = parallel * (1.f - ser) + y2 * ser;

                const float amSrc = std::tanh (y2 * 2.5f);
                float vca = ar * (1.f - 0.85f * amAmt) + amAmt * amSrc;
                vca = std::clamp (vca, -1.25f, 1.25f);
                if (split)
                {
                    // One mono path. Left is filter 1, right is the main mix,
                    // both still running through the oversampler.
                    if (c == 0)
                    {
                        up[0][k] = y1 * vca;
                        if (nCh > 1)
                            up[1][k] = main * vca;
                        impl->feedback = std::tanh (main);
                    }
                }
                else
                {
                    up[c][k] = main * vca;
                    if (c == 0)
                        impl->feedback = std::tanh (main);
                }
            }
        }

        if (noiseAmt > 0.0008f)
        {
            const float clock = std::max (f1Hz, 20.f) / srf;
            impl->shPhase += clock;
            if (impl->shPhase >= 1.f)
            {
                impl->shPhase -= std::floor (impl->shPhase);
                impl->shHold = impl->feedback;
            }
        }

        const float outGain = dbToLin (outDb);
        for (int c = 0; c < nCh; ++c)
        {
            float wet = impl->ch[c].os.downsample (up[c]);
            wet = impl->ch[c].dc.process (wet);
            const float dry = impl->ch[c].pushDry (inS[c]);
            float y = dry * (1.f - wetMix) + wet * wetMix;
            y *= outGain;
            y = impl->softOut (y, limit);
            if (std::fabs (y) < 1.0e-12f)
                y = 0.f;
            channels[c][i] = y;
            blockPeakOut = std::max (blockPeakOut, std::fabs (y));
        }
        blockPeakIn = std::max (blockPeakIn, impl->peakEnv);
        impl->mAdsr = env;
        impl->mFol = fol;
        impl->mAr = ar;
        impl->mLfo = impl->lfoSample (impl->lfoPhase, shape == 1 ? 1 : 0);
    }

    impl->mIn = blockPeakIn;
    impl->mOut = blockPeakOut;
    if (nCh == 1)
    {
        // nothing
    }
}

} // namespace mb
