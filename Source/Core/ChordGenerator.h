#pragma once
// ==============================================================================
//  ChordGenerator — "Reroll" : nouveaux accords qui restent dans la tonalité
// ==============================================================================
#include "Voicing.h"

namespace accordo
{
enum ChordColour : int { ColourTriads = 0, ColourSevenths, ColourNinths, ColourMix, NumColours };
juce::StringArray getColourNames();

struct GeneratorSettings
{
    int keyRoot = 0;
    int scale = Major;
    int colour = ColourSevenths;
    bool outside = false;          // accords d'emprunt (bVII, bVI, iv, V/V…)
    VoicingStyle style = VoicingStyle::Close;
};

ChordSpec generateSpec (const GeneratorSettings& settings,
                        const ChordSpec* previous,
                        const std::vector<ChordSpec>& existing,
                        juce::Random& rng);

std::vector<int> generateChord (const GeneratorSettings& settings,
                                const std::vector<int>& previousNotes,
                                const std::vector<std::vector<int>>& existingNotes,
                                juce::Random& rng);

// Accord diatonique d'un degré (utilisé par l'éditeur et les tests)
ChordSpec diatonicSpec (int degree, int keyRoot, int scale, int numNotes);

} // namespace accordo
