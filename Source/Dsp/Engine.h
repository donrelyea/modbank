#pragma once

#include "Params.h"

namespace mb
{

class Engine
{
public:
    Engine();
    ~Engine();

    Engine (const Engine&) = delete;
    Engine& operator= (const Engine&) = delete;

    void prepare (double sampleRate);
    void reset();
    void setParams (const Params& params);
    void snap();
    void setTempo (double bpm);

    int latencySamples() const;

    void noteOn (int note, float velocity);
    void noteOff (int note);
    void allNotesOff();
    void allSoundOff();
    void pitchBend (float semitones);
    void modWheel (float amount01);

    // In-place. numChannels is 1 or 2.
    void process (float** channels, int numChannels, int numSamples);

    float meterInput() const;
    float meterOutput() const;
    float meterAdsr() const;
    float meterFollower() const;
    float meterAr() const;
    float meterLfo() const;
    float meterTrack() const;
    bool meterSync() const;
    bool meterGate() const;

private:
    struct Impl;
    Impl* impl;
};

} // namespace mb
