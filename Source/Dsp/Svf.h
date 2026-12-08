#pragma once

#include <algorithm>
#include <cmath>

namespace mb
{

// 12 dB state-variable filter, trapezoidal integration.
// High resonance eases the damping through zero. A level-dependent
// tanh on the integrators holds the self-oscillation at a finite amplitude
// instead of letting an analog-style pole walk off.
struct Svf
{
    float g = 0.f;
    float k = 1.f;
    float a1 = 1.f;
    float a2 = 0.f;
    float a3 = 0.f;
    float ic1eq = 0.f;
    float ic2eq = 0.f;

    void reset()
    {
        ic1eq = ic2eq = 0.f;
    }

    void set (float cutoff, float reso01, float sampleRate)
    {
        const float ny = std::max (50.f, sampleRate * 0.45f);
        cutoff = std::clamp (cutoff, 8.f, ny);
        reso01 = std::clamp (reso01, 0.f, 1.f);
        // 0 → gentle 12 dB, 1 → negative damping so the filter oscillates.
        k = 1.55f - reso01 * 1.90f;
        g = std::tan (3.14159265358979323846f * cutoff / sampleRate);
        a1 = 1.f / (1.f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    struct Out
    {
        float lp, bp, hp;
    };

    Out tick (float v0)
    {
        if (! std::isfinite (v0))
            v0 = 0.f;

        // A resting integrator never starts. High resonance gets a seed
        // so silence can still ring, matching an analog filter's own noise.
        if (k < 0.02f && std::fabs (ic1eq) < 1.0e-3f && std::fabs (v0) < 1.0e-4f)
            ic1eq += 0.02f;

        const float v3 = v0 - ic2eq;
        float v1 = a1 * ic1eq + a2 * v3;
        float v2 = ic2eq + a2 * ic1eq + a3 * v3;

        ic1eq = 2.f * v1 - ic1eq;
        ic2eq = 2.f * v2 - ic2eq;

        // Compress the stored state only once resonance is high, so a quiet
        // low-pass stays linear and a self-oscillating pole stays bounded.
        const float sat = std::clamp ((0.25f - k) / 0.25f, 0.f, 1.f);
        if (sat > 0.f)
        {
            auto wall = [] (float x)
            {
                const float a = 0.9f;
                const float ax = std::fabs (x);
                if (ax <= a)
                    return x;
                const float s = x > 0.f ? 1.f : -1.f;
                return s * (a + 0.35f * std::tanh ((ax - a) / 0.35f));
            };
            ic1eq += sat * (wall (ic1eq) - ic1eq);
            ic2eq += sat * (wall (ic2eq) - ic2eq);
        }

        if (! std::isfinite (ic1eq) || ! std::isfinite (ic2eq))
        {
            ic1eq = ic2eq = 0.f;
            v1 = v2 = 0.f;
        }
        ic1eq = std::clamp (ic1eq, -2.5f, 2.5f);
        ic2eq = std::clamp (ic2eq, -2.5f, 2.5f);
        if (std::fabs (ic1eq) < 1.0e-15f)
            ic1eq = 0.f;
        if (std::fabs (ic2eq) < 1.0e-15f)
            ic2eq = 0.f;

        Out o;
        o.bp = v1;
        o.lp = v2;
        o.hp = v0 - k * v1 - v2;
        if (! std::isfinite (o.hp))
            o.hp = 0.f;
        o.lp = std::clamp (o.lp, -3.f, 3.f);
        o.bp = std::clamp (o.bp, -3.f, 3.f);
        o.hp = std::clamp (o.hp, -3.f, 3.f);
        return o;
    }
};

} // namespace mb
