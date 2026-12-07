#pragma once
// ==============================================================================
//  ProgressionLibrary — progressions d'usine écrites pour Accordo
// ==============================================================================
#include "Voicing.h"

namespace accordo
{
struct Preset
{
    juce::String name;
    juce::String genre;
    int keyRoot = 0;
    int scale = Major;
    juce::StringArray chords;      // symboles dans la tonalité d'origine
    VoicingStyle style = VoicingStyle::Close;
    int colour = 1;                // complexité utilisée pour compléter les touches restantes
};

const std::vector<Preset>& getFactoryPresets();
juce::StringArray getGenres();

} // namespace accordo
