#include "Dsp/Engine.h"
#include "Dsp/Oversampler.h"
#include "Dsp/Presets.h"
#include "Dsp/Spec.h"
#include "WindowFit.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace
{

int fails = 0;

void check (bool ok, const char* expr, int line)
{
    if (! ok)
    {
        std::cerr << "FAIL line " << line << ": " << expr << "\n";
        ++fails;
    }
}

#define CHECK(cond) check ((cond), #cond, __LINE__)

float rms (const std::vector<float>& b, int a, int z)
{
    double s = 0.0;
    int n = 0;
    for (int i = a; i < z && i < (int) b.size(); ++i)
    {
        s += (double) b[(size_t) i] * (double) b[(size_t) i];
        ++n;
    }
    return n > 0 ? (float) std::sqrt (s / n) : 0.f;
}

float peak (const std::vector<float>& b)
{
    float m = 0.f;
    for (float x : b)
        m = std::max (m, std::fabs (x));
    return m;
}

bool finiteBuffer (const std::vector<float>& b)
{
    for (float x : b)
        if (! std::isfinite (x))
            return false;
    return true;
}

int countCat (const char* cat)
{
    int n = 0;
    for (int i = 0; i < mb::presetCount(); ++i)
        if (std::string (mb::preset (i).category) == cat)
            ++n;
    return n;
}

mb::Params openFilter()
{
    mb::Params p;
    p.limiter = 0.f;
    p.arAttack = 0.2f;
    p.arRelease = 500.f;
    p.mix = 100.f;
    p.reso1 = 5.f;
    p.reso2 = 5.f;
    p.inputDb = 0.f;
    p.outputDb = 0.f;
    p.noise = 0.f;
    p.fm = 0.f;
    p.am = 0.f;
    p.lfoDepth = 0.f;
    p.oversample = 0.f;
    return p;
}

std::vector<float> render (const mb::Params& p, const std::vector<float>& in, double sr = 48000.0)
{
    mb::Engine e;
    e.setParams (p);
    e.prepare (sr);
    e.snap();
    std::vector<float> out = in;
    float* ch = out.data();
    int done = 0;
    while (done < (int) out.size())
    {
        const int n = std::min (128, (int) out.size() - done);
        float* ptr = ch + done;
        e.process (&ptr, 1, n);
        done += n;
    }
    return out;
}

std::vector<float> sine (float hz, float amp, int n, double sr)
{
    std::vector<float> v ((size_t) n);
    for (int i = 0; i < n; ++i)
        v[(size_t) i] = amp * std::sin (2.0 * 3.141592653589793 * hz * i / sr);
    return v;
}

float zeroCrossHz (const std::vector<float>& b, int a, int z, double sr)
{
    int crosses = 0;
    float prev = b[(size_t) a];
    for (int i = a + 1; i < z; ++i)
    {
        const float x = b[(size_t) i];
        if (prev <= 0.f && x > 0.f)
            ++crosses;
        prev = x;
    }
    const double seconds = (z - a) / sr;
    return seconds > 0.0 ? (float) (crosses / seconds) : 0.f;
}

void testSpecAndUi()
{
    CHECK (mb::kSpecCount == mb::kUiCount);
    CHECK (mb::kSpecCount == 42);
    for (int i = 0; i < mb::kSpecCount; ++i)
    {
        CHECK (mb::kSpecs[i].id != nullptr);
        CHECK (mb::kSpecs[i].name != nullptr && mb::kSpecs[i].name[0] != 0);
        CHECK (mb::findSpec (mb::kUi[i].id) != nullptr);
        bool seen = false;
        for (int j = 0; j < mb::kSpecCount; ++j)
            if (mb::sameId (mb::kSpecs[j].id, mb::kUi[i].id))
                seen = true;
        CHECK (seen);
        for (int j = i + 1; j < mb::kSpecCount; ++j)
            CHECK (! mb::sameId (mb::kSpecs[i].id, mb::kSpecs[j].id));
        const mb::Params def;
        const float field = def.*(mb::kSpecs[i].field);
        CHECK (std::fabs (field - mb::kSpecs[i].def) < 1.0e-4f);
        CHECK (mb::kSpecs[i].min < mb::kSpecs[i].max);
        CHECK (mb::kSpecs[i].def >= mb::kSpecs[i].min - 1.0e-4f);
        CHECK (mb::kSpecs[i].def <= mb::kSpecs[i].max + 1.0e-4f);
        if (mb::kSpecs[i].kind == mb::Kind::Choice)
            CHECK (mb::kSpecs[i].nchoices >= 2);
        CHECK (mb::kUi[i].tooltip != nullptr && mb::kUi[i].tooltip[0] != 0);
    }
    for (int i = 0; i < mb::kSpecCount; ++i)
    {
        bool seen = false;
        for (int j = 0; j < mb::kUiCount; ++j)
            if (mb::sameId (mb::kSpecs[i].id, mb::kUi[j].id))
                seen = true;
        CHECK (seen);
    }
}

void testPresets()
{
    CHECK (mb::presetCount() >= 32);
    CHECK (countCat ("Drums") >= 6);
    CHECK (countCat ("Synths") >= 6);
    CHECK (countCat ("Vocals") >= 6);
    CHECK (countCat ("Guitars") >= 6);
    CHECK (countCat ("FX/Creative") >= 4);
    CHECK (countCat ("Init") >= 1);
    for (int i = 0; i < mb::presetCount(); ++i)
    {
        CHECK (mb::preset (i).name != nullptr && mb::preset (i).name[0] != 0);
        for (int j = i + 1; j < mb::presetCount(); ++j)
            CHECK (std::string (mb::preset (i).name) != mb::preset (j).name);
        const mb::Params& p = mb::preset (i).params;
        for (int s = 0; s < mb::kSpecCount; ++s)
        {
            const float v = p.*(mb::kSpecs[s].field);
            CHECK (v >= mb::kSpecs[s].min - 0.02f);
            CHECK (v <= mb::kSpecs[s].max + 0.02f);
        }
    }
}

void testSilence()
{
    std::vector<float> z (4000, 0.f);
    auto y = render ({}, z);
    CHECK (finiteBuffer (y));
    CHECK (peak (y) < 1.0e-5f);
}

void testLowpass()
{
    auto p = openFilter();
    p.freq1 = 250.f;
    p.freq2 = 250.f;
    p.routing = 100.f;
    p.harmonics = 1.f;
    p.freq2 = 18.f;
    const int n = 48000;
    auto low = render (p, sine (80.f, 0.2f, n, 48000.0));
    auto high = render (p, sine (2500.f, 0.2f, n, 48000.0));
    const float rLow = rms (low, 8000, 20000);
    const float rHigh = rms (high, 8000, 20000);
    if (! (rHigh < rLow * 0.25f))
        std::cerr << "  lowpass rms low " << rLow << " high " << rHigh << "\n";
    CHECK (rHigh < rLow * 0.25f);
    CHECK (rLow > 0.01f);
}

void testHighpass()
{
    auto p = openFilter();
    p.mode1 = 1.f;
    p.mode2 = 1.f;
    p.freq1 = 800.f;
    p.freq2 = 800.f;
    p.routing = 100.f;
    p.harmonics = 1.f;
    p.freq2 = 18.f;
    const int n = 48000;
    auto low = render (p, sine (80.f, 0.2f, n, 48000.0));
    auto high = render (p, sine (4000.f, 0.2f, n, 48000.0));
    const float rLow = rms (low, 8000, 20000);
    const float rHigh = rms (high, 8000, 20000);
    if (! (rLow < rHigh * 0.35f))
        std::cerr << "  highpass rms low " << rLow << " high " << rHigh << "\n";
    CHECK (rLow < rHigh * 0.35f);
}

void testNotch()
{
    auto p = openFilter();
    p.mode1 = 0.5f;
    p.correct1 = 100.f;
    p.freq1 = 1000.f;
    p.reso1 = 35.f;
    p.routing = 0.f;
    p.mode2 = 0.5f;
    p.correct2 = 100.f;
    p.freq2 = 1000.f;
    p.reso2 = 35.f;
    const int n = 48000;
    auto center = render (p, sine (1000.f, 0.2f, n, 48000.0));
    auto side = render (p, sine (250.f, 0.2f, n, 48000.0));
    const float rC = rms (center, 8000, 20000);
    const float rS = rms (side, 8000, 20000);
    if (! (rC < rS * 0.5f))
        std::cerr << "  notch center " << rC << " side " << rS << "\n";
    CHECK (rC < rS * 0.5f);
}

void testSerialSteeper()
{
    auto p = openFilter();
    p.freq1 = 300.f;
    p.harmonics = 1.f;
    p.freq2 = 18.f;
    p.reso1 = 4.f;
    p.reso2 = 4.f;
    p.routing = 0.f;
    const int n = 36000;
    auto parallel = render (p, sine (2400.f, 0.2f, n, 48000.0));
    p.routing = 100.f;
    auto serial = render (p, sine (2400.f, 0.2f, n, 48000.0));
    const float rP = rms (parallel, 6000, 18000);
    const float rS = rms (serial, 6000, 18000);
    if (! (rS < rP * 0.55f))
        std::cerr << "  serial " << rS << " parallel " << rP << "\n";
    CHECK (rS < rP * 0.55f);
}

void testSelfOsc()
{
    auto p = openFilter();
    p.mode1 = 0.5f;
    p.reso1 = 100.f;
    p.freq1 = 440.f;
    p.routing = 0.f;
    p.reso2 = 0.f;
    p.mode2 = 0.f;
    p.freq2 = 40.f;
    p.arRelease = 2000.f;
    p.limiter = 0.f;
    std::vector<float> in (48000, 0.f);
    for (int i = 0; i < 400; ++i)
        in[(size_t) i] = 0.4f * std::sin (2.0 * 3.141592653589793 * 440.0 * i / 48000.0);
    auto y = render (p, in);
    CHECK (finiteBuffer (y));
    const float tail = rms (y, 12000, 28000);
    const float hz = zeroCrossHz (y, 12000, 28000, 48000.0);
    if (! (tail > 0.02f) || std::fabs (hz - 440.f) > 50.f)
        std::cerr << "  self osc rms " << tail << " hz " << hz << "\n";
    CHECK (tail > 0.02f);
    CHECK (std::fabs (hz - 440.f) < 50.f);
}

void testHarmonicRatio()
{
    auto p = openFilter();
    p.harmonics = 3.f; // octave, f2 = f1 / 2
    p.freq1 = 880.f;
    p.freq2 = 18.f;
    p.adsr2 = 0.f;
    p.follow2 = 0.f;
    p.reso1 = 0.f;
    p.mode1 = 0.f;
    p.reso2 = 100.f;
    p.mode2 = 0.5f;
    p.routing = 100.f;
    p.arRelease = 2000.f;
    std::vector<float> in (48000, 0.f);
    for (int i = 0; i < 600; ++i)
        in[(size_t) i] = ((i * 17) % 100) / 100.f - 0.5f;
    auto y = render (p, in);
    const float hz = zeroCrossHz (y, 14000, 30000, 48000.0);
    const float tail = rms (y, 14000, 30000);
    if (tail < 0.02f || std::fabs (hz - 440.f) > 70.f)
        std::cerr << "  ratio rms " << tail << " hz " << hz << "\n";
    CHECK (tail > 0.02f);
    CHECK (std::fabs (hz - 440.f) < 70.f);
}

void testDriveCompresses()
{
    auto p = openFilter();
    p.freq1 = 8000.f;
    p.freq2 = 8000.f;
    p.routing = 0.f;
    p.inputDb = 0.f;
    auto quiet = render (p, sine (220.f, 0.25f, 24000, 48000.0));
    p.inputDb = 28.f;
    auto hot = render (p, sine (220.f, 0.25f, 24000, 48000.0));
    const float rQ = rms (quiet, 4000, 16000);
    const float rH = rms (hot, 4000, 16000);
    if (! (rH < rQ * 10.f && rH > rQ))
        std::cerr << "  drive quiet " << rQ << " hot " << rH << "\n";
    CHECK (rH > rQ);
    CHECK (rH < rQ * 10.f);
}

void testSmoothing()
{
    auto p = openFilter();
    p.freq1 = 200.f;
    p.freq2 = 200.f;
    p.routing = 100.f;
    p.harmonics = 1.f;
    p.freq2 = 18.f;
    mb::Engine e;
    e.setParams (p);
    e.prepare (48000.0);
    e.snap();
    std::vector<float> y (8000);
    for (int i = 0; i < 2000; ++i)
        y[(size_t) i] = 0.2f * std::sin (2.0 * 3.141592653589793 * 150.0 * i / 48000.0);
    float* ptr = y.data();
    e.process (&ptr, 1, 2000);
    p.freq1 = 8000.f;
    e.setParams (p);
    for (int i = 2000; i < 8000; ++i)
        y[(size_t) i] = 0.2f * std::sin (2.0 * 3.141592653589793 * 150.0 * i / 48000.0);
    ptr = y.data() + 2000;
    e.process (&ptr, 1, 6000);
    float maxd = 0.f;
    for (int i = 1800; i < 6000; ++i)
        maxd = std::max (maxd, std::fabs (y[(size_t) i] - y[(size_t) i - 1]));
    if (maxd > 0.35f)
        std::cerr << "  max delta " << maxd << "\n";
    CHECK (maxd < 0.35f);
    CHECK (finiteBuffer (y));
}

void testLimiter()
{
    auto p = openFilter();
    p.limiter = 1.f;
    p.inputDb = 36.f;
    p.freq1 = 1000.f;
    p.freq2 = 1000.f;
    auto y = render (p, sine (150.f, 0.8f, 12000, 48000.0));
    CHECK (finiteBuffer (y));
    CHECK (peak (y) < 1.01f);
}

void testLatency()
{
    mb::Oversampler os2, os4, os8;
    os2.setFactor (2);
    os4.setFactor (4);
    os8.setFactor (8);
    CHECK (os2.latencySamples() > 0);
    CHECK (os4.latencySamples() > os2.latencySamples());
    CHECK (os8.latencySamples() > os4.latencySamples());
    CHECK (os8.latencySamples() < 200);

    auto p = openFilter();
    p.mix = 0.f;
    p.limiter = 0.f;
    mb::Engine e;
    e.setParams (p);
    e.prepare (48000.0);
    e.snap();
    const int lat = e.latencySamples();
    CHECK (lat == os2.latencySamples());
    std::vector<float> in (4000, 0.f);
    in[10] = 0.5f;
    float* ptr = in.data();
    e.process (&ptr, 1, (int) in.size());
    int peakAt = 0;
    float best = 0.f;
    for (int i = 0; i < (int) in.size(); ++i)
        if (std::fabs (in[(size_t) i]) > best)
        {
            best = std::fabs (in[(size_t) i]);
            peakAt = i;
        }
    if (peakAt != 10 + lat)
        std::cerr << "  dry peak at " << peakAt << " expected " << (10 + lat) << " amp " << best << "\n";
    CHECK (peakAt == 10 + lat);
    CHECK (std::fabs (best - 0.5f) < 0.02f);
}

void testOversampleSine()
{
    mb::Oversampler os;
    os.setFactor (2);
    const int n = 2000;
    double sumIn = 0, sumOut = 0;
    int counted = 0;
    for (int i = 0; i < n; ++i)
    {
        const float x = 0.5f * std::sin (2.0 * 3.141592653589793 * 1000.0 * i / 48000.0);
        float buf[8];
        os.upsample (x, buf);
        const float y = os.downsample (buf);
        if (i > 400)
        {
            sumIn += (double) x * x;
            sumOut += (double) y * y;
            ++counted;
        }
    }
    const float ri = (float) std::sqrt (sumIn / counted);
    const float ro = (float) std::sqrt (sumOut / counted);
    if (std::fabs (ro - ri) > 0.05f)
        std::cerr << "  os sine in " << ri << " out " << ro << "\n";
    CHECK (std::fabs (ro - ri) < 0.05f);
}

void testMidiTriggersOsc()
{
    auto p = openFilter();
    p.trig = 1.f; // MIDI only
    p.mode1 = 0.5f;
    p.reso1 = 100.f;
    p.freq1 = 330.f;
    p.freq2 = 18.f;
    p.track = 3.f;
    p.harmonics = 1.f; // unison: both filters sit on the MIDI note
    p.arRelease = 800.f;
    p.limiter = 0.f;
    mb::Engine e;
    e.setParams (p);
    e.prepare (48000.0);
    e.snap();
    std::vector<float> z (24000, 0.f);
    float* ptr = z.data();
    e.process (&ptr, 1, 2000);
    CHECK (rms (z, 0, 2000) < 1.0e-4f);
    e.noteOn (69, 0.8f); // A4 = 440
    ptr = z.data() + 2000;
    e.process (&ptr, 1, 16000);
    const float hz = zeroCrossHz (z, 8000, 16000, 48000.0);
    const float body = rms (z, 8000, 16000);
    if (body < 0.02f || std::fabs (hz - 440.f) > 60.f)
        std::cerr << "  midi osc rms " << body << " hz " << hz << "\n";
    CHECK (body > 0.02f);
    CHECK (std::fabs (hz - 440.f) < 60.f);
    e.noteOff (69);
    e.allSoundOff();
    std::vector<float> tail (2000, 0.f);
    ptr = tail.data();
    e.process (&ptr, 1, 2000);
    CHECK (peak (tail) < 0.05f);
}

void testFuzz()
{
    std::srand (1);
    for (int trial = 0; trial < 30; ++trial)
    {
        mb::Params p;
        for (int s = 0; s < mb::kSpecCount; ++s)
        {
            const float u = (float) (std::rand() % 1000) / 999.f;
            p.*(mb::kSpecs[s].field) = mb::kSpecs[s].min + u * (mb::kSpecs[s].max - mb::kSpecs[s].min);
        }
        std::vector<float> in (1500);
        for (int i = 0; i < 800; ++i)
            in[(size_t) i] = ((std::rand() % 2000) - 1000) / 1000.f;
        auto y = render (p, in);
        CHECK (finiteBuffer (y));
        CHECK (peak (y) <= 4.01f);
    }
}

void testPresetsFinite()
{
    std::vector<float> in (12000);
    for (int i = 0; i < 8000; ++i)
    {
        const float kick = i % 6000 < 200 ? std::sin (2.0 * 3.141592653589793 * 60.0 * i / 48000.0) : 0.f;
        const float saw = 0.2f * (2.f * std::fmod (220.f * i / 48000.f, 1.f) - 1.f);
        in[(size_t) i] = 0.4f * kick + 0.25f * saw;
    }
    for (int i = 0; i < mb::presetCount(); ++i)
    {
        auto y = render (mb::preset (i).params, in);
        if (! finiteBuffer (y) || peak (y) > 1.05f)
            std::cerr << "  preset " << mb::preset (i).name << " peak " << peak (y) << "\n";
        CHECK (finiteBuffer (y));
        if (mb::preset (i).params.limiter >= 0.5f)
            CHECK (peak (y) < 1.05f);
    }
}

mb::WindowFitRequest pluginWindow (int x, int y, int contentW = 1280, int contentH = 640, int title = 28)
{
    mb::WindowFitRequest request;
    request.window = { x, y, contentW, contentH + title };
    request.content = { x, y + title, contentW, contentH };
    request.titleBar = title;
    request.minContentW = 640;
    request.minContentH = 320;
    request.maxContentW = 2560;
    request.maxContentH = 1280;
    request.aspectW = 1280;
    request.aspectH = 640;
    request.margin = 8;
    request.minGrabW = 120;
    request.minGrabH = 8;
    return request;
}

bool sameRect (mb::ScreenRect a, mb::ScreenRect b)
{
    return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

bool inside (mb::ScreenRect outer, mb::ScreenRect inner)
{
    return inner.x >= outer.x && inner.y >= outer.y
        && inner.right() <= outer.right() && inner.bottom() <= outer.bottom();
}

void testWindowPlacement()
{
    CHECK (mb::chromeBelongsToPluginWindow (0, 28, 0, 0, 1280, 640));
    CHECK (mb::chromeBelongsToPluginWindow (8, 32, 8, 8, 1280, 640));
    CHECK (! mb::chromeBelongsToPluginWindow (400, 80, 400, 80, 1280, 640));
    CHECK (! mb::chromeBelongsToPluginWindow (-20, 28, 0, 0, 1280, 640));
    CHECK (! mb::chromeBelongsToPluginWindow (0, 28, 0, 0, 0, 640));

    const mb::DisplayArea laptop { { 0, 0, 1920, 1080 }, { 0, 25, 1920, 1000 }, true };
    auto onScreen = pluginWindow (160, 80);
    auto stayed = mb::fitWindowToDisplays (onScreen, &laptop, 1);
    CHECK (! stayed.changed);
    CHECK (sameRect (stayed.window, onScreen.window));
    CHECK (sameRect (stayed.content, onScreen.content));

    // Saved on a display that is no longer connected.
    auto lost = pluginWindow (8000, 100);
    auto broughtBack = mb::fitWindowToDisplays (lost, &laptop, 1);
    CHECK (broughtBack.changed);
    CHECK (inside (laptop.work, broughtBack.window));
    CHECK (broughtBack.content.w == 1280);
    CHECK (broughtBack.content.h == 640);
    CHECK (broughtBack.window.x == 320);
    CHECK (broughtBack.window.y == 191);

    // A few pixels of the title bar are not enough to drag the window back.
    auto sliver = pluginWindow (-1240, 80);
    auto recovered = mb::fitWindowToDisplays (sliver, &laptop, 1);
    CHECK (recovered.changed);
    CHECK (recovered.window.x == 8);
    CHECK (recovered.window.y == 80);
    CHECK (recovered.content.w == 1280);

    // Most of the window is off the right edge, but the title can still be grabbed.
    auto grabbable = pluginWindow (-1080, 80);
    auto leftAlone = mb::fitWindowToDisplays (grabbable, &laptop, 1);
    CHECK (! leftAlone.changed);
    CHECK (leftAlone.window.x == -1080);

    // Title bar is up under the menu bar. The body is on screen.
    auto underBar = pluginWindow (100, 0);
    auto lowered = mb::fitWindowToDisplays (underBar, &laptop, 1);
    CHECK (lowered.changed);
    CHECK (lowered.window.y >= laptop.work.y);
    CHECK (lowered.content.w == 1280);

    // Title is reachable and the size fits, even though the bottom hangs off.
    auto low = pluginWindow (100, 700);
    auto notNudged = mb::fitWindowToDisplays (low, &laptop, 1);
    CHECK (! notNudged.changed);

    const mb::DisplayArea small { { 0, 0, 1024, 768 }, { 0, 40, 1024, 700 }, true };
    auto tooWide = pluginWindow (20, 40);
    auto shrunk = mb::fitWindowToDisplays (tooWide, &small, 1);
    CHECK (shrunk.changed);
    CHECK (shrunk.content.w == 1008);
    CHECK (shrunk.content.h == 504);
    CHECK (shrunk.content.w == shrunk.content.h * 2);
    CHECK (shrunk.window.x == 8);
    CHECK (shrunk.window.y == 48);
    CHECK (inside (small.work, shrunk.window));

    const mb::DisplayArea tiny { { 0, 0, 400, 300 }, { 0, 0, 400, 300 }, true };
    auto minSize = pluginWindow (1000, 1000);
    auto pinned = mb::fitWindowToDisplays (minSize, &tiny, 1);
    CHECK (pinned.changed);
    CHECK (pinned.content.w == 640);
    CHECK (pinned.content.h == 320);
    CHECK (pinned.window.x == 8);
    CHECK (pinned.window.y == 8);

    // A window that really is on a connected secondary display stays there,
    // including when the primary is too small for the default size.
    const mb::DisplayArea displays[] = {
        { { 0, 0, 1440, 900 }, { 0, 25, 1440, 840 }, true },
        { { 1440, 0, 2560, 1440 }, { 1440, 0, 2560, 1400 }, false },
    };
    auto secondary = pluginWindow (2000, 100);
    auto kept = mb::fitWindowToDisplays (secondary, displays, 2);
    CHECK (! kept.changed);
    CHECK (kept.window.x == 2000);
    CHECK (kept.content.w == 1280);

    auto pastSecondary = pluginWindow (5000, 80);
    auto nearest = mb::fitWindowToDisplays (pastSecondary, displays, 2);
    CHECK (nearest.changed);
    CHECK (nearest.window.x >= displays[1].work.x);
    CHECK (inside (displays[1].work, nearest.window));

    const mb::DisplayArea left { { -2560, 0, 2560, 1440 }, { -2560, 25, 2560, 1380 }, true };
    auto onLeft = pluginWindow (-2000, 100, 800, 400);
    auto stillLeft = mb::fitWindowToDisplays (onLeft, &left, 1);
    CHECK (! stillLeft.changed);
    CHECK (stillLeft.window.x == -2000);

    auto nowhere = pluginWindow (100, 100);
    auto unchanged = mb::fitWindowToDisplays (nowhere, nullptr, 0);
    CHECK (! unchanged.changed);
}

void testSampleAccurateNote()
{
    auto p = openFilter();
    p.trig = 1.f;
    p.reso1 = 100.f;
    p.mode1 = 0.5f;
    p.freq1 = 220.f;
    p.arAttack = 0.2f;
    p.arRelease = 400.f;
    mb::Engine e;
    e.setParams (p);
    e.prepare (48000.0);
    e.snap();
    std::vector<float> y (1000, 0.f);
    float* a = y.data();
    e.process (&a, 1, 200);
    e.noteOn (60, 1.f);
    float* b = y.data() + 200;
    e.process (&b, 1, 800);
    CHECK (rms (y, 0, 200) < 1.0e-5f);
    CHECK (rms (y, 400, 900) > 0.01f);
}

} // namespace

int main()
{
    testSpecAndUi();
    testPresets();
    testSilence();
    testOversampleSine();
    testLatency();
    testLowpass();
    testHighpass();
    testNotch();
    testSerialSteeper();
    testDriveCompresses();
    testSmoothing();
    testLimiter();
    testSelfOsc();
    testHarmonicRatio();
    testMidiTriggersOsc();
    testSampleAccurateNote();
    testFuzz();
    testPresetsFinite();
    testWindowPlacement();
    if (fails != 0)
        std::cerr << fails << " checks failed\n";
    else
        std::cout << "ok\n";
    return fails == 0 ? 0 : 1;
}
