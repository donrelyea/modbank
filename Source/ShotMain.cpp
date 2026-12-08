#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <iostream>

int main (int argc, char** argv)
{
    if (argc < 2)
    {
        std::cerr << "usage: ModBankShot output.png [preset index]\n";
        return 1;
    }

    juce::ScopedJuceInitialiser_GUI gui;
    mb::Processor processor;
    int preset = 0;
    if (argc >= 3)
        preset = juce::String (argv[2]).getIntValue();
    processor.setCurrentProgram (juce::jlimit (0, processor.getNumPrograms() - 1, preset));

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    editor->setSize (editor->getWidth() * 2, editor->getHeight() * 2);

    juce::Image image (juce::Image::ARGB, editor->getWidth(), editor->getHeight(), true);
    juce::Graphics graphics (image);
    editor->paintEntireComponent (graphics, true);

    juce::File out (argv[1]);
    out.deleteFile();
    juce::FileOutputStream stream (out);
    if (! stream.openedOk())
    {
        std::cerr << "could not write " << argv[1] << "\n";
        return 1;
    }
    juce::PNGImageFormat png;
    if (! png.writeImageToStream (image, stream))
    {
        std::cerr << "png encode failed\n";
        return 1;
    }
    std::cout << "wrote " << out.getFullPathName() << "\n";
    return 0;
}
