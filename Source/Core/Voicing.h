#pragma once
// ==============================================================================
//  Voicing — placement des notes d'un accord (style, conduite des voix)
// ==============================================================================
#include "Theory.h"

namespace accordo
{
enum class VoicingStyle : int
{
    Close = 0,      // Pop / House : basse + accord serré
    TriadOctave,    // Progressive / Trance : triade + doublure à l'octave
    Wide,           // Future Bass / Liquid : accord large et aéré
    Deep,           // Deep House / Neo-Soul : voicings sans fondamentale en haut
    Stab,           // Tech House : stab serré sans basse
    Open,           // Cinématique / Techno mélodique : quintes ouvertes
    NumStyles
};

juce::StringArray getVoicingStyleNames();

// Voicing d'un accord en tenant compte de l'accord précédent (conduite des voix)
std::vector<int> voiceChord (const ChordSpec& spec, VoicingStyle style, const std::vector<int>& previous);
std::vector<std::vector<int>> voiceProgression (const std::vector<ChordSpec>& specs, VoicingStyle style);

// Opérations de l'éditeur de notes
std::vector<int> invertUp (std::vector<int> notes);
std::vector<int> invertDown (std::vector<int> notes);
std::vector<int> transposeNotes (std::vector<int> notes, int semitones);
std::vector<int> closeVoicing (std::vector<int> notes);
std::vector<int> openVoicing (std::vector<int> notes);
std::vector<int> spreadVoicing (std::vector<int> notes);
std::vector<int> sanitise (std::vector<int> notes);   // tri, doublons, bornes MIDI

// ------------------------------------------------------------------ mode Formula
enum FormulaVoicing : int { FVClose = 0, FVDrop2, FVDrop3, FVOpen, FVWide, NumFormulaVoicings };
juce::StringArray getFormulaVoicingNames();
juce::StringArray getFormulaStackNames();
int stackStepForIndex (int stackIndex) noexcept;   // 0 tierces, 1 quartes, 2 quintes, 3 secondes

// Accord du mode Formula pour une note jouée (sans allocation, thread audio)
// Retourne le nombre de notes écrites dans out (taille >= kMaxChordNotes).
int formulaChordForNote (int midiNote, int keyRoot, int scale,
                         int numNotes, int stackIndex, int voicing, int inversion,
                         bool addBass, int octaveShift, int* out) noexcept;

} // namespace accordo
