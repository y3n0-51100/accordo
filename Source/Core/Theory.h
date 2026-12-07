#pragma once
// ==============================================================================
//  Theory — gammes, qualités d'accords, nommage, chiffrage romain
// ==============================================================================
#include <juce_core/juce_core.h>
#include <array>
#include <vector>

namespace accordo
{
constexpr int kNumSlots      = 12;   // nombre de touches/accords
constexpr int kMaxChordNotes = 12;   // notes max par accord

// ------------------------------------------------------------------ gammes
enum ScaleType : int
{
    Major = 0, Minor, Dorian, Phrygian, Lydian, Mixolydian, Locrian,
    HarmonicMinor, MelodicMinor, PhrygianDominant, HarmonicMajor, HungarianMinor,
    NumScales
};

struct ScaleInfo
{
    const char* name;
    std::array<int, 7> steps;   // demi-tons depuis la tonique
    int parentMajorOffset;      // décalage vers la tonalité majeure "parente" (armure)
    bool minorish;              // tierce mineure sur la tonique
};

const ScaleInfo& getScaleInfo (int scale) noexcept;
juce::StringArray getScaleNames();

bool        keyUsesFlats (int keyRoot, int scale) noexcept;
juce::String pitchClassName (int pc, bool flats);
juce::String noteName (int midiNote, bool flats = false);       // convention Ableton : 60 = C3
juce::String keyRootName (int root, int scale);
juce::String keyName (int root, int scale);                     // "A Minor"

int  scaleDegreeOf (int pitchClass, int keyRoot, int scale) noexcept;   // -1 hors gamme
int  snapToScale (int midiNote, int keyRoot, int scale) noexcept;       // vers la note de gamme inférieure

// ------------------------------------------------------------------ accords
struct ChordQuality
{
    const char* suffix;
    std::vector<int> intervals;   // demi-tons depuis la fondamentale (9e = 14, etc.)
    int complexity;               // 0 = simple … 4 = très coloré
};

const std::vector<ChordQuality>& getQualities();

struct ChordSpec
{
    int root = 0;                 // classe de hauteur 0-11
    std::vector<int> intervals { 0, 4, 7 };
    int bass = -1;                // classe de hauteur de basse (accord renversé "/X") ou -1
    juce::String suffix;

    bool isMinorish() const;
};

bool parseChordSymbol (const juce::String& symbol, ChordSpec& out);
juce::String chordSymbol (const ChordSpec& spec, bool flats);

struct ChordName
{
    juce::String symbol;          // "Am9", "G/B"…
    int root = -1;
    int bassPc = -1;
    juce::String suffix;
    bool valid = false;
    bool exact = false;
};

ChordName nameChord (const std::vector<int>& midiNotes, bool flats);
bool specFromNotes (const std::vector<int>& midiNotes, ChordSpec& out);

juce::String romanNumeral (const std::vector<int>& midiNotes, int keyRoot, int scale);

// ------------------------------------------------------------------ accords diatoniques
// stackStep : 2 = tierces, 3 = quartes, 4 = quintes, 1 = secondes
// Sans allocation (utilisable dans le thread audio). Retourne le nombre d'intervalles.
int buildDiatonicIntervals (int degree, int scale, int numNotes, int stackStep, int* outIntervals) noexcept;

// ------------------------------------------------------------------ tonalité
struct KeyEstimate { int root = 0; int scale = Major; double score = 0.0; };
KeyEstimate estimateKey (const std::array<double, 12>& pitchClassHistogram);
KeyEstimate estimateKeyFromNotes (const std::vector<std::vector<int>>& chords);

} // namespace accordo
