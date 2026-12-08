#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Dsp/Oversampler.h"
#include "Dsp/Presets.h"
#include "Dsp/Spec.h"

#include <cmath>

namespace mb
{

Processor::Processor()
    : juce::AudioProcessor (BusesProperties()
                                .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ModBank", createLayout())
{
    for (int i = 0; i < kSpecCount; ++i)
        atoms[i] = apvts.getRawParameterValue (kSpecs[i].id);
    slotA = apvts.copyState();
    slotB = slotA.createCopy();

    // Default program is 2x. The delay is a fixed number of samples, so it
    // can be reported before the host calls prepareToPlay.
    Oversampler os;
    os.setFactor (2);
    setLatencySamples (os.latencySamples());
}

Processor::~Processor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& s : kSpecs)
    {
        const juce::ParameterID id { s.id, 1 };
        if (s.kind == Kind::Bool)
        {
            layout.add (std::make_unique<juce::AudioParameterBool> (id, s.name, s.def >= 0.5f));
        }
        else if (s.kind == Kind::Choice)
        {
            juce::StringArray choices;
            for (int i = 0; i < s.nchoices; ++i)
                choices.add (s.choices[i]);
            layout.add (std::make_unique<juce::AudioParameterChoice> (id, s.name, choices, (int) std::lround (s.def)));
        }
        else
        {
            juce::NormalisableRange<float> range (s.min, s.max, 0.f, s.skew);
            layout.add (std::make_unique<juce::AudioParameterFloat> (
                id, s.name, range, s.def,
                juce::AudioParameterFloatAttributes().withLabel (s.unit == nullptr ? "" : s.unit)));
        }
    }
    return layout;
}

Params Processor::readParams() const
{
    Params p;
    for (int i = 0; i < kSpecCount; ++i)
        if (atoms[i] != nullptr)
            p.*(kSpecs[i].field) = atoms[i]->load();
    return p;
}

void Processor::prepareToPlay (double sampleRate, int)
{
    engine.setParams (readParams());
    engine.prepare (sampleRate);
    engine.snap();
    setLatencySamples (engine.latencySamples());
}

void Processor::releaseResources() {}

bool Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in = layouts.getMainInputChannelSet();
    if (out != in)
        return false;
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void Processor::applyMidi (const juce::MidiMessage& msg)
{
    if (msg.isNoteOn())
    {
        if (msg.getVelocity() == 0)
            engine.noteOff (msg.getNoteNumber());
        else
            engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
    }
    else if (msg.isNoteOff())
        engine.noteOff (msg.getNoteNumber());
    else if (msg.isAllSoundOff())
        engine.allSoundOff();
    else if (msg.isAllNotesOff())
        engine.allNotesOff();
    else if (msg.isPitchWheel())
    {
        const float semi = (msg.getPitchWheelValue() - 8192) / 8192.f * 12.f;
        engine.pitchBend (semi);
    }
    else if (msg.isController() && msg.getControllerNumber() == 1)
        engine.modWheel (msg.getControllerValue() / 127.f);
}

void Processor::renderChunk (juce::AudioBuffer<float>& buffer, int start, int num)
{
    if (num <= 0)
        return;
    engine.setParams (readParams());
    const int nCh = juce::jmin (2, buffer.getNumChannels());
    float* ptrs[2] = { nullptr, nullptr };
    for (int c = 0; c < nCh; ++c)
        ptrs[c] = buffer.getWritePointer (c, start);
    engine.process (ptrs, nCh, num);
    const int lat = engine.latencySamples();
    if (lat != getLatencySamples())
        setLatencySamples (lat);
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, n);

    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            if (auto bpm = pos->getBpm())
                engine.setTempo (*bpm);

    int offset = 0;
    for (const auto meta : midi)
    {
        const int pos = juce::jlimit (0, n, meta.samplePosition);
        if (pos > offset)
            renderChunk (buffer, offset, pos - offset);
        applyMidi (meta.getMessage());
        offset = pos;
    }
    if (offset < n)
        renderChunk (buffer, offset, n - offset);
}

juce::AudioProcessorEditor* Processor::createEditor()
{
    return new Editor (*this);
}

int Processor::getNumPrograms()
{
    return presetCount();
}

void Processor::setCurrentProgram (int index)
{
    index = juce::jlimit (0, presetCount() - 1, index);
    if (applyingProgram)
        return;
    program = index;
    const Params& p = preset (index).params;
    juce::ScopedValueSetter<bool> guard (applyingProgram, true);
    for (int i = 0; i < kSpecCount; ++i)
    {
        if (auto* param = apvts.getParameter (kSpecs[i].id))
        {
            const float raw = p.*(kSpecs[i].field);
            param->setValueNotifyingHost (param->convertTo0to1 (raw));
        }
    }
    engine.setParams (readParams());
    engine.snap();
}

const juce::String Processor::getProgramName (int index)
{
    if (index < 0 || index >= presetCount())
        return {};
    return preset (index).name;
}

void Processor::rememberActiveSlot()
{
    auto tree = apvts.copyState();
    if (activeSlot == 0)
        slotA = tree;
    else
        slotB = tree;
}

void Processor::selectSlot (int slot)
{
    slot = slot == 0 ? 0 : 1;
    if (slot == activeSlot)
        return;
    rememberActiveSlot();
    activeSlot = slot;
    auto tree = (slot == 0 ? slotA : slotB).createCopy();
    if (tree.isValid())
    {
        apvts.replaceState (tree);
        engine.setParams (readParams());
        engine.snap();
    }
}

void Processor::copyToOtherSlot()
{
    auto tree = apvts.copyState();
    if (activeSlot == 0)
        slotB = tree;
    else
        slotA = tree;
}

void Processor::getStateInformation (juce::MemoryBlock& dest)
{
    rememberActiveSlot();
    juce::ValueTree root ("ModBankState");
    root.setProperty ("program", program, nullptr);
    root.setProperty ("ab", activeSlot, nullptr);

    auto current = apvts.copyState();
    current.setProperty ("role", "current", nullptr);
    root.addChild (current, -1, nullptr);

    auto a = slotA.createCopy();
    a.setProperty ("role", "A", nullptr);
    root.addChild (a, -1, nullptr);

    auto b = slotB.createCopy();
    b.setProperty ("role", "B", nullptr);
    root.addChild (b, -1, nullptr);

    if (auto xml = root.createXml())
        copyXmlToBinary (*xml, dest);
}

void Processor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return;
    auto root = juce::ValueTree::fromXml (*xml);
    if (! root.isValid())
        return;

    if (root.hasType ("ModBankState"))
    {
        program = juce::jlimit (0, presetCount() - 1, (int) root.getProperty ("program", 0));
        activeSlot = (int) root.getProperty ("ab", 0) == 1 ? 1 : 0;
        for (int i = 0; i < root.getNumChildren(); ++i)
        {
            auto child = root.getChild (i).createCopy();
            const auto role = child.getProperty ("role").toString();
            child.removeProperty ("role", nullptr);
            if (role == "A")
                slotA = child;
            else if (role == "B")
                slotB = child;
            else if (role == "current")
                apvts.replaceState (child);
        }
    }
    else if (root.hasType ("ModBank"))
    {
        apvts.replaceState (root);
    }

    engine.setParams (readParams());
    engine.snap();
}

} // namespace mb

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new mb::Processor();
}
