#pragma once

#include "PluginProcessor.h"
#include "WindowPlacement.h"

#include <memory>
#include <vector>

namespace mb
{

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override;
    void visibilityChanged() override;

private:
    void timerCallback() override;
    void stepProgram (int direction);
    void jumpCategory (const juce::String& category);
    void scheduleWindowRecovery();
    void cancelWindowRecovery();
    void recoverWindow();

    struct PanelControl;
    struct MetalButton;
    struct TipLayer;
    struct Bound;

    Processor& proc;
    std::vector<Bound> controls;
    MetalButton* prevBtn = nullptr;
    MetalButton* nextBtn = nullptr;
    MetalButton* slotA = nullptr;
    MetalButton* slotB = nullptr;
    MetalButton* copyBtn = nullptr;
    juce::ComboBox category;
    std::unique_ptr<TipLayer> tips;
    juce::ComponentBoundsConstrainer constrainer;
    float scale = 1.f;
    int shownProgram = -1;
    bool updatingCategory = false;
    int windowRecoveryGeneration = 0;
    bool windowRecoveryArmed = false;
    bool windowRecoveryYield = false;
    WindowRecoveryMemory windowRecoveryMemory;

    static constexpr int designW = 1280;
    static constexpr int designH = 640;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};

} // namespace mb
