#pragma once
// ==============================================================================
//  AudioChordDetector — détection d'accords dans un fichier audio (100 % local)
//  Chromagramme (FFT) → suppression d'harmoniques → HMM/Viterbi → raffinement
//  (7e, 9e, sus, renversements) → voicings MIDI.
// ==============================================================================
#include "Voicing.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <functional>

namespace accordo
{
struct DetectedChord
{
    double start = 0.0, end = 0.0;    // secondes
    ChordSpec spec;
    juce::String name;
    std::vector<int> notes;
    float confidence = 0.0f;
};

struct DetectionResult
{
    bool ok = false;
    bool looksLikeMelody = false;
    juce::String error;
    juce::String fileName;
    double duration = 0.0;
    int keyRoot = 0;
    int scale = Major;
    float polyphony = 0.0f;
    std::vector<DetectedChord> chords;   // ligne temporelle

    // Accords distincts dans l'ordre d'apparition (max 12) pour les touches
    std::vector<std::vector<int>> distinctChords() const;
};

class AudioChordDetector
{
public:
    static constexpr double kMaxSeconds = 300.0;   // 5 minutes
    using Progress = std::function<bool (float)>;  // renvoie false pour annuler

    static DetectionResult analyseFile (const juce::File& file, bool force, Progress progress = {});
    static DetectionResult analyseBuffer (const juce::AudioBuffer<float>& mono, double sampleRate,
                                          bool force, Progress progress = {});

    static juce::String supportedWildcard();
    static bool isSupportedAudioFile (const juce::File& f);
};

} // namespace accordo
