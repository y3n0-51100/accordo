#pragma once
// ==============================================================================
//  SynthEngine — sons intégrés pour écouter les accords sans autre instrument
//  Pad (soustractif), E.Piano (FM), Piano (additif). "Off" = source MIDI pure.
// ==============================================================================
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>

namespace accordo
{
class SynthEngine
{
public:
    enum Sound : int { Off = 0, Pad, EPiano, Piano, NumSounds };
    static juce::StringArray getSoundNames() { return { "Off", "Pad", "E.Piano", "Piano" }; }

    SynthEngine();

    void prepare (double sampleRate, int maxBlockSize);
    void reset();
    void setSound (int newSound);
    void setReverb (float amount01);
    void setGainDecibels (float db);
    void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi);

private:
    juce::Synthesiser synth;
    std::atomic<int> currentSound { Piano };
    int lastSound = -1;
    juce::dsp::Chorus<float> chorus;
    juce::Reverb reverb;
    juce::SmoothedValue<float> gain { 0.5f };
    float reverbAmount = 0.3f;
    double sampleRate = 44100.0;
};

} // namespace accordo
