#include "PluginEditor.h"
#include "Dsp/Presets.h"
#include "Dsp/Spec.h"

#include <algorithm>
#include <cmath>

namespace mb
{
namespace
{

juce::Font face (float height, bool bold = false)
{
    auto opts = juce::FontOptions (height);
    if (bold)
        opts = opts.withStyle ("Bold");
    return juce::Font (opts);
}

const char* shortLabel (const char* id)
{
    struct Pair { const char* id; const char* label; };
    static constexpr Pair pairs[] = {
        { "input", "GAIN" }, { "hiEq", "EQ" }, { "inputMode", "MODE" }, { "noise", "NOISE" },
        { "freq1", "FREQ" }, { "reso1", "RESO" }, { "mode1", "MODE" }, { "correct1", "CORR" },
        { "adsr1", "ADSR" }, { "follow1", "FOLL" },
        { "freq2", "FREQ" }, { "reso2", "RESO" }, { "mode2", "MODE" }, { "correct2", "CORR" },
        { "adsr2", "ADSR" }, { "follow2", "FOLL" },
        { "routing", "PAR / SER" }, { "harmonics", "HARM" }, { "track", "TRACK" },
        { "transpose", "TRANS" }, { "fm", "FM" },
        { "folAttack", "ATK" }, { "folSens", "SENS" }, { "folRelease", "REL" },
        { "attack", "ATK" }, { "decay", "DEC" }, { "sustain", "SUS" }, { "release", "REL" },
        { "trig", "TRIG" },
        { "lfoRate", "RATE" }, { "lfoDepth", "DEPTH" }, { "lfoShape", "WAVE" },
        { "lfoSync", "SYNC" }, { "lfoDiv", "DIV" },
        { "mix", "MIX" }, { "output", "LEVEL" }, { "am", "AM" },
        { "arAttack", "AR ATK" }, { "arRelease", "AR REL" },
        { "limiter", "LIMIT" }, { "oversample", "OS" }, { "split", "OUT" },
    };
    for (const auto& p : pairs)
        if (sameId (p.id, id))
            return p.label;
    return "";
}

juce::String formatValue (const Spec& s, double raw)
{
    if (s.kind == Kind::Choice && s.choices != nullptr)
    {
        const int i = std::clamp ((int) std::lround (raw), 0, s.nchoices - 1);
        return s.choices[i];
    }
    if (s.kind == Kind::Bool)
        return raw >= 0.5 ? "On" : "Off";

    const juce::String id (s.id);
    if (id == "mode1" || id == "mode2")
    {
        if (raw < 0.18) return "LP";
        if (raw < 0.38) return "LP BP";
        if (raw < 0.62) return "BP";
        if (raw < 0.82) return "BP HP";
        return "HP";
    }
    if (id == "routing")
    {
        if (raw < 33.0) return "PAR";
        if (raw > 67.0) return "SER";
        return "Blend";
    }
    if (id == "trig")
    {
        if (raw < 0.5) return "Audio";
        if (raw < 1.5) return "MIDI";
        return "Both";
    }
    if (id == "track")
    {
        if (raw < 0.5) return "Off";
        if (raw < 1.5) return "Track";
        if (raw < 2.5) return "Low";
        return "MIDI";
    }
    if (id == "transpose")
    {
        if (raw < 0.5) return "Off";
        if (raw < 1.5) return "+Oct";
        return "+5th";
    }
    if (id == "inputMode")
    {
        if (raw < 0.5) return "Norm";
        if (raw < 1.5) return "Sens";
        return "Limit";
    }
    if (id == "hiEq")
    {
        if (raw < 0.5) return "Flat";
        if (raw < 1.5) return "Boost";
        return "Cut";
    }
    if (id == "lfoShape")
    {
        if (raw < 0.5) return "Tri";
        if (raw < 1.5) return "Saw";
        return "AR";
    }
    if (juce::String (s.unit) == "Hz")
    {
        if (raw >= 1000.0) return juce::String (raw / 1000.0, 2) + "k";
        return juce::String (raw, raw < 100.0 ? 1 : 0);
    }
    if (juce::String (s.unit) == "dB")
        return juce::String (raw, 1);
    if (juce::String (s.unit) == "ms")
    {
        if (raw >= 1000.0) return juce::String (raw / 1000.0, 2) + "s";
        if (raw < 10.0) return juce::String (raw, 1);
        return juce::String (std::lround (raw));
    }
    if (juce::String (s.unit) == "%")
        return juce::String (std::lround (raw));
    return juce::String (raw, 2);
}

struct Face
{
    int x, w;
    const char* name;
    juce::uint32 stripe;
    bool metal;
};

const Face kFaces[] = {
    { 14, 136, "INPUT", 0xffc23b3b, true },
    { 156, 156, "FILTER 1", 0xffe0a04a, false },
    { 318, 156, "FILTER 2", 0xffe0a04a, true },
    { 480, 146, "ROUTING", 0xff3f8f62, false },
    { 632, 124, "FOLLOW", 0xffd2b15a, true },
    { 762, 148, "ADSR", 0xffd2b15a, false },
    { 916, 136, "LFO", 0xff4c7fd6, true },
    { 1058, 208, "OUTPUT", 0xffc23b3b, false },
};

void screw (juce::Graphics& g, float x, float y, float s)
{
    g.setColour (juce::Colour (0xff2a2c30));
    g.fillEllipse (x, y, s, s);
    g.setColour (juce::Colour (0xff8a8e94));
    g.drawEllipse (x + 0.5f, y + 0.5f, s - 1.f, s - 1.f, 1.f);
    g.setColour (juce::Colour (0xffd9dde2));
    g.drawLine (x + s * 0.22f, y + s * 0.5f, x + s * 0.78f, y + s * 0.5f, 1.1f);
}

void jack (juce::Graphics& g, float x, float y, float s)
{
    g.setColour (juce::Colour (0xff3a3e44));
    g.fillEllipse (x, y, s, s);
    g.setColour (juce::Colour (0xff101114));
    g.fillEllipse (x + s * 0.22f, y + s * 0.22f, s * 0.56f, s * 0.56f);
    g.setColour (juce::Colour (0xffc6a15e));
    g.drawEllipse (x + s * 0.36f, y + s * 0.36f, s * 0.28f, s * 0.28f, 1.2f);
}

void led (juce::Graphics& g, float x, float y, float s, juce::Colour colour, float amount)
{
    amount = std::clamp (amount, 0.f, 1.f);
    g.setColour (juce::Colour (0xff0c0d10));
    g.fillEllipse (x - 2.f, y - 2.f, s + 4.f, s + 4.f);
    auto c = colour.withMultipliedBrightness (0.25f + 0.75f * amount);
    g.setColour (c.withAlpha (0.35f + 0.4f * amount));
    g.fillEllipse (x - s * 0.35f, y - s * 0.35f, s * 1.7f, s * 1.7f);
    g.setColour (c);
    g.fillEllipse (x, y, s, s);
    g.setColour (juce::Colours::white.withAlpha (0.35f + 0.4f * amount));
    g.fillEllipse (x + s * 0.22f, y + s * 0.18f, s * 0.28f, s * 0.22f);
}

} // namespace

struct Editor::PanelControl : juce::Slider
{
    PanelControl (const UiControl& uiIn, const Spec& specIn)
        : ui (uiIn), spec (specIn)
    {
        setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        setScrollWheelEnabled (true);
        setWantsKeyboardFocus (false);
        setTooltip (ui.tooltip);
        setName (spec.name);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const bool fine = e.mods.isShiftDown() || e.mods.isCtrlDown() || e.mods.isCommandDown() || e.mods.isAltDown();
        setMouseDragSensitivity (fine ? 980 : 210);
        juce::Slider::mouseDown (e);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const bool fine = e.mods.isShiftDown() || e.mods.isCtrlDown() || e.mods.isCommandDown() || e.mods.isAltDown();
        setMouseDragSensitivity (fine ? 980 : 210);
        juce::Slider::mouseDrag (e);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        juce::Slider::mouseUp (e);
        if ((ui.flags & UiSwitch) == 0 || ! e.mouseWasClicked() || e.getNumberOfClicks() != 1)
            return;
        const double iv = getInterval();
        if (iv <= 0.0)
            return;
        const int positions = (int) std::lround ((getMaximum() - getMinimum()) / iv) + 1;
        int cur = (int) std::lround ((getValue() - getMinimum()) / iv);
        cur = (cur + 1) % std::max (1, positions);
        setValue (getMinimum() + cur * iv);
    }

    void paint (juce::Graphics& g) override
    {
        if ((ui.flags & UiSwitch) != 0)
            paintSwitch (g);
        else
            paintKnob (g);
    }

    void paintKnob (juce::Graphics& g)
    {
        auto b = getLocalBounds().toFloat().reduced (2.f);
        const float radius = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        auto c = b.getCentre();
        const bool primary = (ui.flags & UiPrimary) != 0;
        const bool bipolar = (ui.flags & UiBipolar) != 0;

        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - radius + 1.5f, c.y - radius + 2.5f, radius * 2.f, radius * 2.f);

        if (primary)
        {
            g.setColour (juce::Colour (0xffb08d57));
            g.fillEllipse (c.x - radius, c.y - radius, radius * 2.f, radius * 2.f);
        }

        const float body = radius * (primary ? 0.78f : 0.86f);
        juce::ColourGradient grad (juce::Colour (0xff3a3d42), c.x - body, c.y - body,
                                    juce::Colour (0xff0e0f12), c.x + body * 0.4f, c.y + body, true);
        g.setGradientFill (grad);
        g.fillEllipse (c.x - body, c.y - body, body * 2.f, body * 2.f);
        g.setColour (juce::Colour (0xff6a6e74));
        g.drawEllipse (c.x - body, c.y - body, body * 2.f, body * 2.f, 1.f);

        const float start = juce::MathConstants<float>::pi * 1.22f;
        const float end = juce::MathConstants<float>::pi * 2.78f;
        const float prop = (float) valueToProportionOfLength (getValue());
        const float ang = start + prop * (end - start);

        g.setColour (juce::Colour (0xffc8c2b4).withAlpha (0.85f));
        for (int i = 0; i <= 8; ++i)
        {
            const float a = start + (end - start) * (i / 8.f);
            const float r0 = radius * 0.90f;
            const float r1 = radius * 0.98f;
            g.drawLine (c.x + std::cos (a) * r0, c.y + std::sin (a) * r0,
                        c.x + std::cos (a) * r1, c.y + std::sin (a) * r1, 1.f);
        }
        if (bipolar)
        {
            const float a = start + (end - start) * 0.5f;
            g.setColour (juce::Colour (0xffe7dcc8));
            g.drawLine (c.x + std::cos (a) * radius * 0.86f, c.y + std::sin (a) * radius * 0.86f,
                        c.x + std::cos (a) * radius, c.y + std::sin (a) * radius, 1.6f);
        }

        juce::Path pointer;
        pointer.addRoundedRectangle (-1.15f, -body * 0.78f, 2.3f, body * 0.62f, 1.f);
        g.setColour (juce::Colour (0xfff4efe4));
        g.fillPath (pointer, juce::AffineTransform::rotation (ang).translated (c.x, c.y));

        g.setColour (juce::Colour (0xff1a1c20));
        g.fillEllipse (c.x - body * 0.18f, c.y - body * 0.18f, body * 0.36f, body * 0.36f);
    }

    void paintSwitch (juce::Graphics& g)
    {
        auto b = getLocalBounds().toFloat().reduced (4.f, 2.f);
        g.setColour (juce::Colour (0xff2c3036));
        g.fillRoundedRectangle (b.reduced (b.getWidth() * 0.28f, 0.f), 3.f);
        g.setColour (juce::Colour (0xff8d9298));
        g.drawRoundedRectangle (b.reduced (b.getWidth() * 0.28f, 0.f), 3.f, 1.f);

        const double iv = std::max (0.0001, getInterval());
        const int positions = std::max (2, (int) std::lround ((getMaximum() - getMinimum()) / iv) + 1);
        const int cur = std::clamp ((int) std::lround ((getValue() - getMinimum()) / iv), 0, positions - 1);
        const float t = positions == 1 ? 0.f : (float) cur / (float) (positions - 1);
        const float batH = b.getHeight() * 0.34f;
        const float y = b.getY() + t * (b.getHeight() - batH);

        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (b.getX() + 2.f, y + 1.5f, b.getWidth() - 4.f, batH, 2.f);
        juce::ColourGradient grad (juce::Colour (0xfff2efe8), b.getX(), y,
                                    juce::Colour (0xff8a8175), b.getX(), y + batH, false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (b.getX() + 1.f, y, b.getWidth() - 2.f, batH, 2.f);
        g.setColour (juce::Colour (0xff3a342c));
        g.drawLine (b.getX() + 4.f, y + batH * 0.5f, b.getRight() - 4.f, y + batH * 0.5f, 1.f);
    }

    const UiControl& ui;
    const Spec& spec;
};

struct Editor::MetalButton : juce::TextButton
{
    MetalButton (const juce::String& text) { setButtonText (text); setTooltip ({}); }

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat();
        juce::Colour fill = lit ? juce::Colour (0xff6a3a28) : juce::Colour (0xff23262b);
        if (down) fill = fill.brighter (0.15f);
        else if (over) fill = fill.brighter (0.08f);
        g.setColour (fill);
        g.fillRoundedRectangle (b, 3.f);
        g.setColour (juce::Colour (0xffc8b89a));
        g.drawRoundedRectangle (b.reduced (0.5f), 3.f, 1.f);
        g.setColour (juce::Colour (0xfff3eadc));
        g.setFont (face (juce::jmax (10.f, getHeight() * 0.42f), true));
        g.drawFittedText (getButtonText(), getLocalBounds().reduced (2, 0), juce::Justification::centred, 1);
    }

    bool lit = false;
};

struct Editor::TipLayer : juce::Component, private juce::Timer
{
    TipLayer()
    {
        setInterceptsMouseClicks (false, false);
        setOpaque (false);
        startTimerHz (24);
    }

    void timerCallback() override
    {
        auto* parent = getParentComponent();
        if (parent == nullptr)
            return;
        const auto pos = getMouseXYRelative();
        juce::String next;
        if (parent->getLocalBounds().contains (pos))
        {
            if (auto* c = parent->getComponentAt (pos))
            {
                while (c != nullptr && c != parent)
                {
                    if (auto* tip = dynamic_cast<juce::TooltipClient*> (c))
                        next = tip->getTooltip();
                    if (next.isNotEmpty())
                        break;
                    c = c->getParentComponent();
                }
            }
        }
        if (next != text || pos.getDistanceFrom (anchor) > 2)
        {
            text = next;
            anchor = pos;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        if (text.isEmpty())
            return;
        juce::GlyphArrangement glyphs;
        glyphs.addJustifiedText (face (13.f), text, 0.f, 0.f, 240.f, juce::Justification::left);
        const auto bounds = glyphs.getBoundingBox (0, -1, true);
        const float w = juce::jmin (250.f, bounds.getWidth() + 16.f);
        const float h = bounds.getHeight() + 12.f;
        float x = (float) anchor.x - w * 0.5f;
        float y = (float) anchor.y - h - 14.f;
        x = juce::jlimit (4.f, (float) getWidth() - w - 4.f, x);
        if (y < 4.f)
            y = (float) anchor.y + 18.f;
        y = juce::jlimit (4.f, (float) getHeight() - h - 4.f, y);

        g.setColour (juce::Colour (0xff14120f).withAlpha (0.94f));
        g.fillRoundedRectangle (x, y, w, h, 4.f);
        g.setColour (juce::Colour (0xffc8b89a));
        g.drawRoundedRectangle (x, y, w, h, 4.f, 1.f);
        g.setColour (juce::Colour (0xfff4efe4));
        g.setFont (face (13.f));
        g.drawFittedText (text, juce::Rectangle<int> ((int) x + 8, (int) y + 4, (int) w - 16, (int) h - 8),
                          juce::Justification::centredLeft, 6);
    }

    juce::String text;
    juce::Point<int> anchor;
};

struct Editor::Bound
{
    std::unique_ptr<PanelControl> control;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

Editor::Editor (Processor& processor)
    : juce::AudioProcessorEditor (processor), proc (processor)
{
    setOpaque (true);
    for (int i = 0; i < kUiCount; ++i)
    {
        const auto* spec = findSpec (kUi[i].id);
        jassert (spec != nullptr);
        Bound b;
        b.control = std::make_unique<PanelControl> (kUi[i], *spec);
        addAndMakeVisible (*b.control);
        b.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, spec->id, *b.control);
        b.control->setDoubleClickReturnValue (true, spec->def);
        controls.push_back (std::move (b));
    }

    auto addBtn = [this] (const juce::String& text, const juce::String& tip)
    {
        auto* btn = new MetalButton (text);
        btn->setTooltip (tip);
        addAndMakeVisible (btn);
        return btn;
    };
    prevBtn = addBtn ("<", "Previous preset in this category.");
    nextBtn = addBtn (">", "Next preset in this category.");
    slotA = addBtn ("A", "Compare slot A. Click to recall it.");
    slotB = addBtn ("B", "Compare slot B. Click to recall it.");
    copyBtn = addBtn ("Copy", "Copy the sounding preset onto the other compare slot.");

    prevBtn->onClick = [this] { stepProgram (-1); };
    nextBtn->onClick = [this] { stepProgram (1); };
    slotA->onClick = [this] { proc.selectSlot (0); };
    slotB->onClick = [this] { proc.selectSlot (1); };
    copyBtn->onClick = [this] { proc.copyToOtherSlot(); };

    const char* cats[] = { "Init", "Drums", "Synths", "Vocals", "Guitars", "FX/Creative" };
    for (int i = 0; i < 6; ++i)
        category.addItem (cats[i], i + 1);
    category.setTooltip ("Jump to the first preset in a category.");
    category.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1a1c20));
    category.setColour (juce::ComboBox::textColourId, juce::Colour (0xfff3eadc));
    category.setColour (juce::ComboBox::outlineColourId, juce::Colour (0xffc8b89a));
    category.setColour (juce::ComboBox::arrowColourId, juce::Colour (0xffe7dcc8));
    category.onChange = [this]
    {
        if (! updatingCategory)
            jumpCategory (category.getText());
    };
    addAndMakeVisible (category);

    tips = std::make_unique<TipLayer>();
    addAndMakeVisible (*tips);

    shownProgram = proc.getCurrentProgram();
    updatingCategory = true;
    for (int i = 0; i < category.getNumItems(); ++i)
        if (category.getItemText (i) == juce::String (preset (shownProgram).category))
            category.setSelectedItemIndex (i, juce::dontSendNotification);
    updatingCategory = false;

    constrainer.setFixedAspectRatio ((double) designW / (double) designH);
    constrainer.setMinimumSize (designW / 2, designH / 2);
    constrainer.setMaximumSize (designW * 2, designH * 2);
    setConstrainer (&constrainer);
    setResizable (true, true);
    setSize (designW, designH);
    startTimerHz (30);
}

Editor::~Editor()
{
    cancelWindowRecovery();
    stopTimer();
    tips.reset();
    delete prevBtn;
    delete nextBtn;
    delete slotA;
    delete slotB;
    delete copyBtn;
}

void Editor::parentHierarchyChanged()
{
    if (isShowing())
        scheduleWindowRecovery();
    else if (windowRecoveryArmed)
        cancelWindowRecovery();
}

void Editor::visibilityChanged()
{
    if (isShowing())
        scheduleWindowRecovery();
    else if (windowRecoveryArmed)
        cancelWindowRecovery();
}

void Editor::scheduleWindowRecovery()
{
    if (windowRecoveryArmed)
        return;

    // Reason (and other hosts) restore the saved screen position just after
    // the editor is attached, so a single check in the constructor loses.
    // A short series of one-shot callbacks covers that restore, then stops.
    // Component::SafePointer is a WeakReference: if the editor closes first,
    // the callback does not touch it. The generation drops callbacks from a
    // previous show, so a later drag is not pulled back.
    windowRecoveryArmed = true;
    windowRecoveryYield = false;
    windowRecoveryMemory = {};
    const int generation = ++windowRecoveryGeneration;
    juce::Component::SafePointer<Editor> safe (this);
    static constexpr int delaysMs[] = { 0, 100, 300, 700, 1400 };
    for (int delay : delaysMs)
    {
        juce::Timer::callAfterDelay (delay, [safe, generation]
        {
            if (safe == nullptr || safe->windowRecoveryGeneration != generation)
                return;
            safe->recoverWindow();
        });
    }
}

void Editor::cancelWindowRecovery()
{
    windowRecoveryArmed = false;
    ++windowRecoveryGeneration;
}

void Editor::recoverWindow()
{
    if (! isShowing() || getPeer() == nullptr || windowRecoveryYield)
        return;

    // A press means the user has the window. Stop correcting for this open,
    // including the checks still queued from scheduleWindowRecovery.
    if (juce::ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown())
    {
        windowRecoveryYield = true;
        return;
    }

    windowRecoveryMemory = recoverEditorWindow (*this,
                                                constrainer.getMinimumWidth(),
                                                constrainer.getMinimumHeight(),
                                                constrainer.getMaximumWidth(),
                                                constrainer.getMaximumHeight(),
                                                designW,
                                                designH,
                                                windowRecoveryMemory);
}

void Editor::stepProgram (int direction)
{
    const int count = presetCount();
    const int cur = proc.getCurrentProgram();
    const juce::String cat (preset (cur).category);
    int matches[64];
    int n = 0;
    for (int i = 0; i < count && n < 64; ++i)
        if (cat == preset (i).category)
            matches[n++] = i;
    if (n == 0)
        return;
    int pos = 0;
    for (int i = 0; i < n; ++i)
        if (matches[i] == cur)
            pos = i;
    const int next = matches[(pos + direction + n) % n];
    proc.setCurrentProgram (next);
}

void Editor::jumpCategory (const juce::String& cat)
{
    for (int i = 0; i < presetCount(); ++i)
        if (cat == preset (i).category)
        {
            proc.setCurrentProgram (i);
            return;
        }
}

void Editor::timerCallback()
{
    const int prog = proc.getCurrentProgram();
    if (prog != shownProgram)
    {
        shownProgram = prog;
        updatingCategory = true;
        category.setText (preset (prog).category, juce::dontSendNotification);
        updatingCategory = false;
    }
    if (slotA != nullptr)
        slotA->lit = proc.activeSlotIndex() == 0;
    if (slotB != nullptr)
        slotB->lit = proc.activeSlotIndex() == 1;
    repaint();
}

void Editor::resized()
{
    scale = (float) getWidth() / (float) designW;
    auto place = [this] (juce::Component& c, int x, int y, int w, int h)
    {
        c.setBounds (juce::roundToInt (x * scale), juce::roundToInt (y * scale),
                     juce::roundToInt (w * scale), juce::roundToInt (h * scale));
    };
    for (auto& b : controls)
    {
        const auto& ui = b.control->ui;
        const int h = (ui.flags & UiSwitch) ? juce::roundToInt (ui.size * 1.45f) : ui.size;
        place (*b.control, ui.x, ui.y, ui.size, h);
    }
    place (*prevBtn, 560, 12, 32, 26);
    place (category, 600, 12, 150, 26);
    place (*nextBtn, 918, 12, 32, 26);
    place (*slotA, 968, 12, 36, 26);
    place (*slotB, 1010, 12, 36, 26);
    place (*copyBtn, 1052, 12, 58, 26);
    tips->setBounds (getLocalBounds());
    tips->toFront (false);
}

void Editor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff101114));
    auto S = [this] (float v) { return v * scale; };

    // Rack rails.
    g.setColour (juce::Colour (0xff1b1e24));
    g.fillRect (0.f, 0.f, S (1280.f), S (50.f));
    g.fillRect (0.f, S (618.f), S (1280.f), S (22.f));
    g.setColour (juce::Colour (0xff3a3e46));
    g.drawLine (0.f, S (50.f), S (1280.f), S (50.f), 2.f);

    g.setColour (juce::Colour (0xfff3eadc));
    g.setFont (face (S (22.f), true));
    g.drawText ("MODBANK", juce::Rectangle<float> (S (18.f), S (6.f), S (210.f), S (26.f)), juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffb7aa96));
    g.setFont (face (S (10.f)));
    g.drawText ("DUAL MULTIMODE FILTER", juce::Rectangle<float> (S (18.f), S (28.f), S (240.f), S (14.f)), juce::Justification::centredLeft);

    const int prog = proc.getCurrentProgram();
    g.setColour (juce::Colour (0xff1a1c20));
    g.fillRoundedRectangle (S (760.f), S (10.f), S (148.f), S (30.f), 3.f);
    g.setColour (juce::Colour (0xffc8b89a));
    g.drawRoundedRectangle (S (760.f), S (10.f), S (148.f), S (30.f), 3.f, 1.f);
    g.setColour (juce::Colour (0xfff3eadc));
    g.setFont (face (S (13.f), true));
    g.drawFittedText (preset (prog).name, juce::Rectangle<int> (juce::roundToInt (S (766.f)), juce::roundToInt (S (10.f)),
                                                                juce::roundToInt (S (136.f)), juce::roundToInt (S (30.f))),
                      juce::Justification::centred, 1);

    for (const auto& faceMod : kFaces)
    {
        const float x = S ((float) faceMod.x);
        const float y = S (56.f);
        const float w = S ((float) faceMod.w);
        const float h = S (556.f);
        auto area = juce::Rectangle<float> (x, y, w, h);
        if (faceMod.metal)
        {
            juce::ColourGradient grad (juce::Colour (0xffe4e7eb), x, y, juce::Colour (0xff9aa0a6), x, y + h, false);
            g.setGradientFill (grad);
            g.fillRect (area);
            g.setColour (juce::Colours::black.withAlpha (0.08f));
            for (float yy = y; yy < y + h; yy += S (3.f))
                g.drawLine (x, yy, x + w, yy, 1.f);
            g.setColour (juce::Colours::white.withAlpha (0.05f));
            for (float yy = y + S (1.f); yy < y + h; yy += S (4.f))
                g.drawLine (x, yy, x + w, yy, 0.6f);
        }
        else
        {
            juce::ColourGradient grad (juce::Colour (0xff22262c), x, y, juce::Colour (0xff121418), x, y + h, false);
            g.setGradientFill (grad);
            g.fillRect (area);
        }
        g.setColour (juce::Colour (faceMod.stripe));
        g.fillRect (x + S (8.f), y + S (28.f), w - S (16.f), S (3.f));
        g.setColour (faceMod.metal ? juce::Colour (0xff1c140e) : juce::Colour (0xffe7dcc8));
        g.setFont (face (S (12.f), true));
        g.drawText (faceMod.name, juce::Rectangle<float> (x, y + S (6.f), w, S (18.f)), juce::Justification::centred);

        const float sc = S (9.f);
        screw (g, x + S (6.f), y + S (6.f), sc);
        screw (g, x + w - S (15.f), y + S (6.f), sc);
        screw (g, x + S (6.f), y + h - S (16.f), sc);
        screw (g, x + w - S (15.f), y + h - S (16.f), sc);

        const float jy = y + h - S (42.f);
        const float js = S (16.f);
        jack (g, x + w * 0.22f, jy, js);
        jack (g, x + w * 0.48f, jy, js);
        jack (g, x + w * 0.72f, jy, js);
    }

    // A couple of decorative patch cables along the bottom, not wired to anything.
    {
        juce::Path cable;
        cable.startNewSubPath (S (14.f + 136.f * 0.48f + 8.f), S (56.f + 556.f - 34.f));
        cable.quadraticTo (S (240.f), S (610.f), S (318.f + 156.f * 0.22f + 8.f), S (56.f + 556.f - 34.f));
        g.setColour (juce::Colour (0xff8e2d2d));
        g.strokePath (cable, juce::PathStrokeType (S (4.5f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path cable2;
        cable2.startNewSubPath (S (480.f + 146.f * 0.72f + 8.f), S (56.f + 556.f - 34.f));
        cable2.quadraticTo (S (760.f), S (600.f), S (916.f + 136.f * 0.22f + 8.f), S (56.f + 556.f - 34.f));
        g.setColour (juce::Colour (0xff1a1c20));
        g.strokePath (cable2, juce::PathStrokeType (S (4.5f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    for (const auto& b : controls)
    {
        const auto& ui = b.control->ui;
        const int h = (ui.flags & UiSwitch) ? (int) (ui.size * 1.45f) : ui.size;
        const bool metal = (ui.x < 150) || (ui.x >= 318 && ui.x < 470) || (ui.x >= 632 && ui.x < 756) || (ui.x >= 916 && ui.x < 1050);
        const auto ink = metal ? juce::Colour (0xff1c140e) : juce::Colour (0xffd9d0c0);
        auto nameR = juce::Rectangle<float> (S ((float) ui.x - 8), S ((float) ui.y + h), S ((float) ui.size + 16), S (11.f));
        auto valR = juce::Rectangle<float> (S ((float) ui.x - 8), S ((float) ui.y + h + 11), S ((float) ui.size + 16), S (12.f));
        g.setColour (ink.withAlpha (0.85f));
        g.setFont (face (S (8.5f), true));
        g.drawFittedText (shortLabel (ui.id), nameR.toNearestInt(), juce::Justification::centred, 1);
        g.setColour (ink);
        g.setFont (face (S (10.f)));
        g.drawFittedText (formatValue (b.control->spec, b.control->getValue()), valR.toNearestInt(), juce::Justification::centred, 1);
    }

    const float inAmt = std::clamp (proc.lampInput() * 2.5f, 0.f, 1.f);
    led (g, S (120.f), S (128.f), S (11.f), juce::Colour (0xffff3b3b), inAmt);
    led (g, S (644.f), S (468.f), S (11.f), juce::Colour (0xffffb020), proc.lampFollower());
    led (g, S (888.f), S (248.f), S (11.f), juce::Colour (0xffffc14a), proc.lampAdsr());
    led (g, S (1028.f), S (78.f), S (10.f), juce::Colour (0xff7dff9a), 0.35f + 0.65f * std::fabs (proc.lampLfo()));
    led (g, S (586.f), S (214.f), S (9.f), juce::Colour (0xff4aa3ff), proc.lampSync() ? 1.f : 0.15f);
    led (g, S (602.f), S (214.f), S (9.f), juce::Colour (0xfff4f1ea), proc.lampTrack());
    led (g, S (1236.f), S (78.f), S (11.f), juce::Colour (0xffff3b3b), std::clamp (proc.lampOutput() * 2.f, 0.f, 1.f));

    g.setColour (juce::Colour (0xff8a8175));
    g.setFont (face (S (10.f)));
    g.drawText ("RELYEA", juce::Rectangle<float> (S (1140.f), S (620.f), S (120.f), S (16.f)), juce::Justification::centredRight);
}

} // namespace mb
