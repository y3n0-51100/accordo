#pragma once
// ==============================================================================
//  MidiFileIO — export (glisser vers le DAW) et import (déposer un clip MIDI)
// ==============================================================================
#include "Theory.h"
#include <juce_audio_basics/juce_audio_basics.h>

namespace accordo::midiio
{
struct TimedChord
{
    double startBeats = 0.0;
    double lengthBeats = 4.0;
    std::vector<int> notes;
};

struct TakeNote
{
    double startSeconds = 0.0;
    double endSeconds = 0.0;
    int note = 60;
    int velocity = 100;
};

juce::File exportFolder();
juce::String safeFileName (const juce::String& name);

juce::File writeTimedChords (const std::vector<TimedChord>& chords, double bpm, int pedalNote,
                             const juce::String& baseName, int velocity = 100);
juce::File writeChordSequence (const std::vector<std::vector<int>>& chords, double beatsPerChord,
                               double bpm, int pedalNote, const juce::String& baseName);
juce::File writeTake (const std::vector<TakeNote>& notes, double bpm, bool quantise,
                      const juce::String& baseName);

struct ImportResult
{
    bool ok = false;
    juce::String error;
    std::vector<std::vector<int>> chords;
    int totalFound = 0;
    int keyRoot = 0;
    int scale = Major;
};

ImportResult importChords (const juce::File& midiFile);

} // namespace accordo::midiio
