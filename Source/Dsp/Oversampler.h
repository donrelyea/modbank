#pragma once

#include <algorithm>
#include <cmath>
#include <cstring>

namespace mb
{

// Cascaded linear-phase halfband stages. Factor is 2, 4, or 8.
// Latency is measured from an impulse so the dry path can match it.
class Oversampler
{
public:
    static constexpr int kTaps = 33;

    void setFactor (int factor)
    {
        factor = factor == 8 ? 8 : factor == 4 ? 4 : 2;
        factor_ = factor;
        stages_ = factor == 8 ? 3 : factor == 4 ? 2 : 1;
        reset();
        latency_ = measure();
        reset();
    }

    void reset()
    {
        for (auto& f : up_)
            f.reset();
        for (auto& f : down_)
            f.reset();
    }

    int factor() const { return factor_; }
    int latencySamples() const { return latency_; }

    // Upsample one base-rate sample into factor() values in `dest`.
    void upsample (float x, float* dest)
    {
        float s2[2];
        upsample2 (up_[0], x, s2);
        if (stages_ == 1)
        {
            dest[0] = s2[0];
            dest[1] = s2[1];
            return;
        }
        float s4[4];
        upsample2 (up_[1], s2[0], s4);
        upsample2 (up_[1], s2[1], s4 + 2);
        if (stages_ == 2)
        {
            for (int i = 0; i < 4; ++i)
                dest[i] = s4[i];
            return;
        }
        for (int i = 0; i < 4; ++i)
            upsample2 (up_[2], s4[i], dest + 2 * i);
    }

    float downsample (const float* src)
    {
        if (stages_ == 1)
            return downsample2 (down_[0], src[0], src[1]);
        if (stages_ == 2)
        {
            float s2[2];
            s2[0] = downsample2 (down_[1], src[0], src[1]);
            s2[1] = downsample2 (down_[1], src[2], src[3]);
            return downsample2 (down_[0], s2[0], s2[1]);
        }
        float s4[4];
        for (int i = 0; i < 4; ++i)
            s4[i] = downsample2 (down_[2], src[2 * i], src[2 * i + 1]);
        float s2[2];
        s2[0] = downsample2 (down_[1], s4[0], s4[1]);
        s2[1] = downsample2 (down_[1], s4[2], s4[3]);
        return downsample2 (down_[0], s2[0], s2[1]);
    }

private:
    struct Fir
    {
        float z[kTaps] {};
        int i = 0;
        void reset()
        {
            std::memset (z, 0, sizeof (z));
            i = 0;
        }
        float push (float x)
        {
            z[i] = x;
            float y = 0.f;
            int j = i;
            for (int n = 0; n < kTaps; ++n)
            {
                y += kHalfband[n] * z[j];
                if (--j < 0)
                    j = kTaps - 1;
            }
            if (++i == kTaps)
                i = 0;
            return y;
        }
    };

    static void upsample2 (Fir& fir, float x, float* out)
    {
        // Zero-stuff drops the gain by half. The *2 puts unity DC back.
        out[0] = fir.push (x) * 2.f;
        out[1] = fir.push (0.f) * 2.f;
    }

    static float downsample2 (Fir& fir, float a, float b)
    {
        fir.push (a);
        return fir.push (b);
    }

    int measure()
    {
        reset();
        int peak = 0;
        float best = 0.f;
        float buf[8];
        for (int n = 0; n < 96; ++n)
        {
            upsample (n == 0 ? 1.f : 0.f, buf);
            const float y = downsample (buf);
            const float a = std::fabs (y);
            if (a > best)
            {
                best = a;
                peak = n;
            }
        }
        return peak;
    }

    // Windowed-sinc halfband, cutoff at half the new Nyquist, DC gain 1.
    static constexpr float kHalfband[kTaps] = {
        0.000000000f, -0.000074639f, 0.000000000f, 0.000853940f, 0.000000000f, -0.003229000f,
        0.000000000f, 0.008789360f, 0.000000000f, -0.020170805f, 0.000000000f, 0.042468063f,
        0.000000000f, -0.091911008f, 0.000000000f, 0.313274088f, 0.500000000f, 0.313274088f,
        0.000000000f, -0.091911008f, 0.000000000f, 0.042468063f, 0.000000000f, -0.020170805f,
        0.000000000f, 0.008789360f, 0.000000000f, -0.003229000f, 0.000000000f, 0.000853940f,
        0.000000000f, -0.000074639f, 0.000000000f
    };

    Fir up_[3];
    Fir down_[3];
    int factor_ = 2;
    int stages_ = 1;
    int latency_ = 0;
};

} // namespace mb
