#pragma once
// ==============================================================================
//  ChordModel — les 12 accords joués par les touches + tonalité + historique
//  Modifié depuis le thread message ; lu par le thread audio via copySlotNotes().
// ==============================================================================
#include "ChordGenerator.h"
#include "ProgressionLibrary.h"
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>
#include <atomic>

namespace accordo
{
enum class SlotOrigin : int { Empty = 0, Written, Generated, Edited, Detected, Imported, Formula, User };
juce::String originLabel (SlotOrigin origin);

struct Slot
{
    std::vector<int> notes;
    bool locked = false;
    SlotOrigin origin = SlotOrigin::Empty;
    bool isEmpty() const noexcept { return notes.empty(); }
};

class ChordModel : public juce::ChangeBroadcaster
{
public:
    ChordModel();

    // --------------------------------------------------------------- lecture
    const Slot& getSlot (int index) const;
    int  getKeyRoot() const noexcept     { return keyRoot.load(); }
    int  getScale() const noexcept       { return scale.load(); }
    bool usesFlats() const noexcept      { return keyUsesFlats (getKeyRoot(), getScale()); }
    juce::String getSetName() const      { return setName; }
    juce::String getGenre() const        { return genre; }
    VoicingStyle getStyle() const        { return style; }
    int  getColour() const               { return colour; }
    bool getOutside() const              { return outside; }
    int  numFilledSlots() const;
    int  numWrittenSlots() const;
    std::vector<std::vector<int>> getChords (bool skipEmpty) const;
    juce::String chordNameFor (int index) const;
    juce::String romanFor (int index) const;

    // --------------------------------------------------------------- édition
    void setColour (int newColour);
    void setOutside (bool shouldUseOutside);
    void setStyle (VoicingStyle newStyle);
    void setSetName (const juce::String& newName);

    void loadPreset (const Preset& preset);
    void loadChords (const std::vector<std::vector<int>>& chords, SlotOrigin origin,
                     int newKeyRoot, int newScale, const juce::String& name, bool fillRemaining);
    void rerollAll();
    void rerollSlot (int index);
    void setSlotNotes (int index, const std::vector<int>& notes, bool recordUndo = true);
    void toggleLock (int index);
    void swapSlots (int a, int b);
    void clearSlot (int index);
    void setKey (int newRoot, int newScale);    // transpose les accords si la tonique change

    void beginEdit();                            // enregistre un point d'annulation
    void undo();
    void redo();
    bool canUndo() const noexcept { return ! undoStack.empty(); }
    bool canRedo() const noexcept { return ! redoStack.empty(); }

    // --------------------------------------------------------------- persistance
    juce::ValueTree toValueTree() const;
    void fromValueTree (const juce::ValueTree& tree);
    juce::var toJSON() const;
    bool fromJSON (const juce::var& json);

    // --------------------------------------------------------------- thread audio
    int copySlotNotes (int index, int* dest) const noexcept;

private:
    struct Snapshot
    {
        std::array<Slot, kNumSlots> slots;
        int keyRoot, scale, colour;
        bool outside;
        VoicingStyle style;
        juce::String setName, genre;
    };

    Snapshot capture() const;
    void restore (const Snapshot& s);
    void pushUndo();
    void commit();
    GeneratorSettings generatorSettings() const;
    std::vector<int> previousNotesFor (int index) const;
    std::vector<std::vector<int>> othersThan (int index) const;

    std::array<Slot, kNumSlots> slots;
    std::atomic<int> keyRoot { 9 }, scale { Minor };
    int colour = ColourSevenths;
    bool outside = false;
    VoicingStyle style = VoicingStyle::Close;
    juce::String setName { "Untitled" }, genre;

    struct AudioSlot { int notes[kMaxChordNotes] {}; int count = 0; };
    std::array<AudioSlot, kNumSlots> audioSlots;
    mutable juce::SpinLock audioLock;

    std::vector<Snapshot> undoStack, redoStack;
    juce::Random rng;
};

} // namespace accordo
