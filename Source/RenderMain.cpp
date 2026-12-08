#include "Dsp/Engine.h"
#include "Dsp/Presets.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace
{

constexpr int kRate = 44100;

void writeWav (const std::string& path, const std::vector<float>& mono)
{
    const uint32_t frames = (uint32_t) mono.size();
    const uint16_t channels = 2;
    const uint16_t bits = 16;
    const uint32_t dataBytes = frames * channels * (bits / 8);
    std::ofstream out (path, std::ios::binary);
    auto u16 = [&] (uint16_t v)
    {
        out.put ((char) (v & 0xff));
        out.put ((char) ((v >> 8) & 0xff));
    };
    auto u32 = [&] (uint32_t v)
    {
        for (int i = 0; i < 4; ++i)
            out.put ((char) ((v >> (8 * i)) & 0xff));
    };
    out.write ("RIFF", 4);
    u32 (36 + dataBytes);
    out.write ("WAVE", 4);
    out.write ("fmt ", 4);
    u32 (16);
    u16 (1);
    u16 (channels);
    u32 (kRate);
    u32 (kRate * channels * bits / 8);
    u16 (channels * bits / 8);
    u16 (bits);
    out.write ("data", 4);
    u32 (dataBytes);
    for (float x : mono)
    {
        const float c = std::clamp (x, -1.f, 1.f);
        const int s = (int) std::lrint (c * 32767.f);
        const uint16_t u = (uint16_t) (int16_t) std::clamp (s, -32768, 32767);
        u16 (u);
        u16 (u);
    }
}

float rnd (uint32_t& s)
{
    s = s * 1664525u + 1013904223u;
    return ((s >> 8) & 0xffffff) / 8388607.f - 1.f;
}

std::vector<float> drums (double seconds)
{
    const int n = (int) std::llround (seconds * kRate);
    std::vector<float> y ((size_t) n, 0.f);
    uint32_t rng = 3;
    const double beat = 60.0 / 96.0;
    for (int step = 0; step < (int) (seconds / beat); ++step)
    {
        const int at = (int) std::llround (step * beat * kRate);
        const bool kick = step % 4 == 0 || step % 8 == 6;
        const bool snare = step % 8 == 4;
        const bool hat = true;
        if (kick)
        {
            for (int i = 0; i < kRate / 2 && at + i < n; ++i)
            {
                const float t = i / (float) kRate;
                const float f = 150.f * std::exp (-t * 18.f) + 42.f;
                const float env = std::exp (-t * 10.f);
                y[(size_t) (at + i)] += 0.85f * env * std::sin (2.f * 3.14159265f * f * t);
                if (i < 80)
                    y[(size_t) (at + i)] += 0.3f * (1.f - i / 80.f) * rnd (rng);
            }
        }
        if (snare)
        {
            for (int i = 0; i < kRate / 3 && at + i < n; ++i)
            {
                const float t = i / (float) kRate;
                const float env = std::exp (-t * 16.f);
                y[(size_t) (at + i)] += 0.45f * env * rnd (rng);
                y[(size_t) (at + i)] += 0.25f * env * std::sin (2.f * 3.14159265f * 188.f * t);
            }
        }
        if (hat)
        {
            float prev = 0.f;
            for (int i = 0; i < kRate / 12 && at + i < n; ++i)
            {
                const float t = i / (float) kRate;
                const float env = std::exp (-t * 48.f) * (step % 2 == 0 ? 0.22f : 0.12f);
                const float nse = rnd (rng);
                y[(size_t) (at + i)] += env * (nse - prev);
                prev = nse;
            }
        }
    }
    return y;
}

std::vector<float> sawPhrase (double seconds)
{
    const int n = (int) std::llround (seconds * kRate);
    std::vector<float> y ((size_t) n, 0.f);
    const int notes[] = { 36, 36, 43, 41, 36, 48, 39, 36 };
    const double beat = 60.0 / 110.0;
    for (int i = 0; i < n; ++i)
    {
        const int step = (int) (i / (beat * kRate)) % 8;
        const float hz = 440.f * std::pow (2.f, (notes[step] - 69) / 12.f);
        const float p1 = std::fmod (hz * i / (float) kRate, 1.f);
        const float p2 = std::fmod (hz * 1.007f * i / (float) kRate, 1.f);
        const float saw = (2.f * p1 - 1.f) * 0.35f + (2.f * p2 - 1.f) * 0.2f;
        const float envPos = std::fmod (i / (float) (beat * kRate), 1.f);
        const float env = std::min (1.f, envPos * 20.f) * std::exp (-envPos * 1.4f);
        y[(size_t) i] = saw * (0.45f + 0.55f * env);
    }
    return y;
}

std::vector<float> vocalish (double seconds)
{
    const int n = (int) std::llround (seconds * kRate);
    std::vector<float> y ((size_t) n, 0.f);
    float b1 = 0, b2 = 0, c1 = 0, c2 = 0, d1 = 0, d2 = 0;
    auto reson = [] (float x, float& s1, float& s2, float f, float q, float sr)
    {
        const float w = 2.f * 3.14159265f * f / sr;
        const float a = std::sin (w) / (2.f * q);
        const float cs = std::cos (w);
        const float a0 = a;
        const float a1 = 0.f;
        const float a2 = -a;
        const float b0 = 1.f + a;
        const float b1c = -2.f * cs;
        const float b2c = 1.f - a;
        const float y0 = (a0 * x + a1 * s1 + a2 * s2 - b1c * s1 - b2c * s2) / b0;
        // Direct form is messy with shared state. Use a simple two-pole resonator instead.
        (void) y0;
        (void) a0;
        (void) a1;
        (void) a2;
        (void) b0;
        (void) b1c;
        (void) b2c;
        const float r = std::exp (-3.14159265f * f / (q * sr));
        const float th = 2.f * 3.14159265f * f / sr;
        const float y = 2.f * r * std::cos (th) * s1 - r * r * s2 + x * (1.f - r);
        s2 = s1;
        s1 = y;
        return y;
    };
    for (int i = 0; i < n; ++i)
    {
        const float t = i / (float) kRate;
        const float vib = 1.f + 0.012f * std::sin (2.f * 3.14159265f * 5.2f * t);
        const int note = (i / (int) (0.55f * kRate)) % 2 == 0 ? 62 : 67;
        const float hz = 440.f * std::pow (2.f, (note - 69) / 12.f) * vib;
        const float ph = std::fmod (hz * t, 1.f);
        const float pulse = ph < 0.35f ? 0.6f : -0.25f;
        const float fMove = 0.5f + 0.5f * std::sin (2.f * 3.14159265f * 0.25f * t);
        const float o1 = reson (pulse, b1, b2, 700.f + 80.f * fMove, 8.f, (float) kRate);
        const float o2 = reson (pulse, c1, c2, 1200.f + 150.f * fMove, 9.f, (float) kRate);
        const float o3 = reson (pulse, d1, d2, 2600.f, 10.f, (float) kRate);
        y[(size_t) i] = std::tanh ((o1 * 0.45f + o2 * 0.35f + o3 * 0.2f) * 0.35f);
    }
    return y;
}

std::vector<float> pluck (double seconds)
{
    const int n = (int) std::llround (seconds * kRate);
    std::vector<float> y ((size_t) n, 0.f);
    const int notes[] = { 52, 55, 59, 62, 59, 55, 50, 47 };
    const double beat = 0.42;
    uint32_t rng = 9;
    for (int step = 0; step < 8; ++step)
    {
        const float hz = 440.f * std::pow (2.f, (notes[step] - 69) / 12.f);
        const int N = std::max (8, (int) std::lround (kRate / hz));
        std::vector<float> buf ((size_t) N);
        for (int i = 0; i < N; ++i)
            buf[(size_t) i] = rnd (rng);
        int idx = 0;
        const int at = (int) std::llround (step * beat * kRate);
        for (int i = 0; at + i < n && i < (int) (beat * kRate * 1.4); ++i)
        {
            const float cur = buf[(size_t) idx];
            const int nxt = (idx + 1) % N;
            buf[(size_t) idx] = 0.5f * (cur + buf[(size_t) nxt]) * 0.994f;
            const float env = std::exp (-3.f * i / (float) kRate);
            y[(size_t) (at + i)] += cur * (0.55f + 0.45f * env);
            idx = nxt;
        }
    }
    return y;
}

int findPreset (const char* name)
{
    for (int i = 0; i < mb::presetCount(); ++i)
        if (std::string (mb::preset (i).name) == name)
            return i;
    return -1;
}

std::vector<float> process (const mb::Params& params, const std::vector<float>& in)
{
    mb::Engine e;
    e.setParams (params);
    e.prepare (kRate);
    e.snap();
    std::vector<float> out = in;
    int done = 0;
    while (done < (int) out.size())
    {
        const int n = std::min (256, (int) out.size() - done);
        float* ptr = out.data() + done;
        e.process (&ptr, 1, n);
        done += n;
    }
    return out;
}

void normalisePair (std::vector<float>& a, std::vector<float>& b)
{
    float pk = 1.0e-6f;
    for (float x : a) pk = std::max (pk, std::fabs (x));
    for (float x : b) pk = std::max (pk, std::fabs (x));
    const float g = 0.89f / pk;
    for (float& x : a) x *= g;
    for (float& x : b) x *= g;
}

float diffRms (const std::vector<float>& a, const std::vector<float>& b)
{
    double s = 0;
    const size_t n = std::min (a.size(), b.size());
    for (size_t i = 0; i < n; ++i)
    {
        const double d = (double) a[i] - (double) b[i];
        s += d * d;
    }
    return n ? (float) std::sqrt (s / (double) n) : 0.f;
}

bool renderPair (const std::string& dir, const std::string& stem, const std::vector<float>& src, const char* presetName)
{
    const int idx = findPreset (presetName);
    if (idx < 0)
    {
        std::cerr << "missing preset " << presetName << "\n";
        return false;
    }
    auto wet = process (mb::preset (idx).params, src);
    auto dry = src;
    if (diffRms (dry, wet) < 0.01f)
    {
        std::cerr << stem << " wet is too close to dry\n";
        return false;
    }
    normalisePair (dry, wet);
    writeWav (dir + "/" + stem + "-before.wav", dry);
    writeWav (dir + "/" + stem + "-after.wav", wet);
    std::cout << "wrote " << stem << " (" << presetName << ")\n";
    return true;
}

} // namespace

int main (int argc, char** argv)
{
    std::string dir = "demos";
    for (int i = 1; i < argc; ++i)
    {
        const std::string a (argv[i]);
        if (a == "--demos" && i + 1 < argc)
            dir = argv[++i];
    }
    const double seconds = 8.0;
    bool ok = true;
    ok = renderPair (dir, "drums", drums (seconds), "Beef Parallel") && ok;
    ok = renderPair (dir, "synth", sawPhrase (seconds), "Acid Squash") && ok;
    ok = renderPair (dir, "vocal", vocalish (seconds), "Fifth Harmony") && ok;
    ok = renderPair (dir, "guitar", pluck (seconds), "Follower Wah") && ok;
    return ok ? 0 : 1;
}
