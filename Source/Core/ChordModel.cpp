#include "ChordModel.h"
#include <algorithm>

namespace accordo
{
static int mod12 (int v) noexcept { return ((v % 12) + 12) % 12; }

juce::String originLabel (SlotOrigin o)
{
    switch (o)
    {
        case SlotOrigin::Written:   return "WRITTEN";
        case SlotOrigin::Generated: return "REROLL";
        case SlotOrigin::Edited:    return "EDITED";
        case SlotOrigin::Detected:  return "AUDIO";
        case SlotOrigin::Imported:  return "MIDI";
        case SlotOrigin::Formula:   return "FORMULA";
        case SlotOrigin::User:      return "MY CHORDS";
        case SlotOrigin::Empty:
        default:                    return {};
    }
}

static juce::String notesToString (const std::vector<int>& notes)
{
    juce::StringArray parts;
    for (auto n : notes) parts.add (juce::String (n));
    return parts.joinIntoString (" ");
}

static std::vector<int> notesFromString (const juce::String& s)
{
    std::vector<int> notes;
    for (auto& t : juce::StringArray::fromTokens (s, " ,", ""))
        if (t.trim().isNotEmpty())
            notes.push_back (t.getIntValue());
    return sanitise (notes);
}

ChordModel::ChordModel()
{
    // Démarrage : première progression d'usine
    const auto& presets = getFactoryPresets();
    if (! presets.empty())
    {
        loadPreset (presets.front());
        undoStack.clear();
        redoStack.clear();
    }
}

// ==============================================================================
//  Lecture
// ==============================================================================
const Slot& ChordModel::getSlot (int index) const
{
    return slots[(size_t) juce::jlimit (0, kNumSlots - 1, index)];
}

int ChordModel::numFilledSlots() const
{
    return (int) std::count_if (slots.begin(), slots.end(), [] (const Slot& s) { return ! s.isEmpty(); });
}

int ChordModel::numWrittenSlots() const
{
    return (int) std::count_if (slots.begin(), slots.end(), [] (const Slot& s) { return s.origin == SlotOrigin::Written; });
}

std::vector<std::vector<int>> ChordModel::getChords (bool skipEmpty) const
{
    std::vector<std::vector<int>> out;
    for (auto& s : slots)
        if (! skipEmpty || ! s.isEmpty())
            out.push_back (s.notes);
    return out;
}

juce::String ChordModel::chordNameFor (int index) const
{
    const auto& s = getSlot (index);
    if (s.isEmpty()) return {};
    return nameChord (s.notes, usesFlats()).symbol;
}

juce::String ChordModel::romanFor (int index) const
{
    return romanNumeral (getSlot (index).notes, getKeyRoot(), getScale());
}

// ==============================================================================
//  Edition
// ==============================================================================
GeneratorSettings ChordModel::generatorSettings() const
{
    GeneratorSettings g;
    g.keyRoot = getKeyRoot();
    g.scale = getScale();
    g.colour = colour;
    g.outside = outside;
    g.style = style;
    return g;
}

std::vector<int> ChordModel::previousNotesFor (int index) const
{
    for (int i = index - 1; i >= 0; --i)
        if (! slots[(size_t) i].isEmpty()) return slots[(size_t) i].notes;
    for (int i = index + 1; i < kNumSlots; ++i)
        if (! slots[(size_t) i].isEmpty()) return slots[(size_t) i].notes;
    return {};
}

std::vector<std::vector<int>> ChordModel::othersThan (int index) const
{
    std::vector<std::vector<int>> out;
    for (int i = 0; i < kNumSlots; ++i)
        if (i != index && ! slots[(size_t) i].isEmpty())
            out.push_back (slots[(size_t) i].notes);
    return out;
}

void ChordModel::setColour (int c)            { colour = juce::jlimit (0, NumColours - 1, c); sendChangeMessage(); }
void ChordModel::setOutside (bool b)          { outside = b; sendChangeMessage(); }
void ChordModel::setStyle (VoicingStyle s)    { style = s; sendChangeMessage(); }
void ChordModel::setSetName (const juce::String& n) { setName = n; sendChangeMessage(); }

void ChordModel::loadPreset (const Preset& preset)
{
    pushUndo();

    std::vector<ChordSpec> specs;
    for (auto& sym : preset.chords)
    {
        ChordSpec spec;
        if (parseChordSymbol (sym, spec)) specs.push_back (spec);
    }
    const auto voiced = voiceProgression (specs, preset.style);

    keyRoot = preset.keyRoot;
    scale = preset.scale;
    style = preset.style;
    colour = preset.colour;
    setName = preset.name;
    genre = preset.genre;

    for (auto& s : slots) s = Slot();
    for (size_t i = 0; i < voiced.size() && i < (size_t) kNumSlots; ++i)
        slots[i] = { voiced[i], false, SlotOrigin::Written };

    // Les touches restantes reçoivent des accords générés dans la même tonalité
    for (int i = (int) voiced.size(); i < kNumSlots; ++i)
        slots[(size_t) i] = { generateChord (generatorSettings(), previousNotesFor (i), othersThan (i), rng),
                              false, SlotOrigin::Generated };
    commit();
}

void ChordModel::loadChords (const std::vector<std::vector<int>>& chords, SlotOrigin origin,
                             int newKeyRoot, int newScale, const juce::String& name, bool fillRemaining)
{
    pushUndo();
    keyRoot = mod12 (newKeyRoot);
    scale = juce::jlimit (0, (int) NumScales - 1, newScale);
    setName = name;
    genre = {};

    for (auto& s : slots) s = Slot();
    int i = 0;
    for (auto& c : chords)
    {
        if (i >= kNumSlots) break;
        auto clean = sanitise (c);
        if (clean.empty()) continue;
        slots[(size_t) i++] = { clean, false, origin };
    }
    if (fillRemaining)
        for (; i < kNumSlots; ++i)
            slots[(size_t) i] = { generateChord (generatorSettings(), previousNotesFor (i), othersThan (i), rng),
                                  false, SlotOrigin::Generated };
    commit();
}

void ChordModel::rerollAll()
{
    pushUndo();
    for (int i = 0; i < kNumSlots; ++i)
    {
        auto& s = slots[(size_t) i];
        if (s.locked) continue;
        s.notes = generateChord (generatorSettings(), previousNotesFor (i), othersThan (i), rng);
        s.origin = SlotOrigin::Generated;
    }
    commit();
}

void ChordModel::rerollSlot (int index)
{
    if (index < 0 || index >= kNumSlots) return;
    pushUndo();
    auto& s = slots[(size_t) index];
    const auto before = s.notes;
    for (int attempt = 0; attempt < 6; ++attempt)
    {
        s.notes = generateChord (generatorSettings(), previousNotesFor (index), othersThan (index), rng);
        if (s.notes != before) break;
    }
    s.origin = SlotOrigin::Generated;
    s.locked = false;
    commit();
}

void ChordModel::setSlotNotes (int index, const std::vector<int>& notes, bool recordUndo)
{
    if (index < 0 || index >= kNumSlots) return;
    if (recordUndo) pushUndo();
    auto& s = slots[(size_t) index];
    s.notes = sanitise (notes);
    if (s.notes.empty())
    {
        s.origin = SlotOrigin::Empty;
        s.locked = false;
    }
    else
    {
        s.origin = SlotOrigin::Edited;
        s.locked = true;   // un accord retouché est protégé du Reroll
    }
    commit();
}

void ChordModel::toggleLock (int index)
{
    if (index < 0 || index >= kNumSlots) return;
    auto& s = slots[(size_t) index];
    if (s.isEmpty()) return;
    s.locked = ! s.locked;
    commit();
}

void ChordModel::swapSlots (int a, int b)
{
    if (a == b || a < 0 || b < 0 || a >= kNumSlots || b >= kNumSlots) return;
    pushUndo();
    std::swap (slots[(size_t) a], slots[(size_t) b]);
    commit();
}

void ChordModel::clearSlot (int index)
{
    if (index < 0 || index >= kNumSlots) return;
    pushUndo();
    slots[(size_t) index] = Slot();
    commit();
}

void ChordModel::setKey (int newRoot, int newScale)
{
    newRoot = mod12 (newRoot);
    newScale = juce::jlimit (0, (int) NumScales - 1, newScale);
    if (newRoot == getKeyRoot() && newScale == getScale()) return;

    pushUndo();
    // Transposition par le plus petit intervalle (-6 … +5)
    int delta = mod12 (newRoot - getKeyRoot());
    if (delta > 5) delta -= 12;
    if (delta != 0)
        for (auto& s : slots)
            if (! s.isEmpty())
                s.notes = transposeNotes (s.notes, delta);

    keyRoot = newRoot;
    scale = newScale;
    commit();
}

// ==============================================================================
//  Historique
// ==============================================================================
ChordModel::Snapshot ChordModel::capture() const
{
    return { slots, getKeyRoot(), getScale(), colour, outside, style, setName, genre };
}

void ChordModel::restore (const Snapshot& s)
{
    slots = s.slots;
    keyRoot = s.keyRoot;
    scale = s.scale;
    colour = s.colour;
    outside = s.outside;
    style = s.style;
    setName = s.setName;
    genre = s.genre;
}

void ChordModel::pushUndo()
{
    undoStack.push_back (capture());
    if (undoStack.size() > 64) undoStack.erase (undoStack.begin());
    redoStack.clear();
}

void ChordModel::beginEdit() { pushUndo(); }

void ChordModel::undo()
{
    if (undoStack.empty()) return;
    redoStack.push_back (capture());
    restore (undoStack.back());
    undoStack.pop_back();
    commit();
}

void ChordModel::redo()
{
    if (redoStack.empty()) return;
    undoStack.push_back (capture());
    restore (redoStack.back());
    redoStack.pop_back();
    commit();
}

void ChordModel::commit()
{
    {
        const juce::SpinLock::ScopedLockType lock (audioLock);
        for (size_t i = 0; i < (size_t) kNumSlots; ++i)
        {
            auto& a = audioSlots[i];
            a.count = 0;
            for (auto n : slots[i].notes)
                if (a.count < kMaxChordNotes) a.notes[a.count++] = n;
        }
    }
    sendChangeMessage();
}

int ChordModel::copySlotNotes (int index, int* dest) const noexcept
{
    if (index < 0 || index >= kNumSlots) return 0;
    const juce::SpinLock::ScopedLockType lock (audioLock);
    const auto& a = audioSlots[(size_t) index];
    for (int i = 0; i < a.count; ++i) dest[i] = a.notes[i];
    return a.count;
}

// ==============================================================================
//  Persistance
// ==============================================================================
juce::ValueTree ChordModel::toValueTree() const
{
    juce::ValueTree t ("ChordModel");
    t.setProperty ("keyRoot", getKeyRoot(), nullptr);
    t.setProperty ("scale", getScale(), nullptr);
    t.setProperty ("colour", colour, nullptr);
    t.setProperty ("outside", outside, nullptr);
    t.setProperty ("style", (int) style, nullptr);
    t.setProperty ("name", setName, nullptr);
    t.setProperty ("genre", genre, nullptr);
    for (auto& s : slots)
    {
        juce::ValueTree c ("Slot");
        c.setProperty ("notes", notesToString (s.notes), nullptr);
        c.setProperty ("locked", s.locked, nullptr);
        c.setProperty ("origin", (int) s.origin, nullptr);
        t.appendChild (c, nullptr);
    }
    return t;
}

void ChordModel::fromValueTree (const juce::ValueTree& t)
{
    if (! t.hasType ("ChordModel")) return;
    keyRoot = mod12 ((int) t.getProperty ("keyRoot", 9));
    scale = juce::jlimit (0, (int) NumScales - 1, (int) t.getProperty ("scale", (int) Minor));
    colour = juce::jlimit (0, NumColours - 1, (int) t.getProperty ("colour", 1));
    outside = (bool) t.getProperty ("outside", false);
    style = (VoicingStyle) juce::jlimit (0, (int) VoicingStyle::NumStyles - 1, (int) t.getProperty ("style", 0));
    setName = t.getProperty ("name", "Untitled").toString();
    genre = t.getProperty ("genre", "").toString();
    for (int i = 0; i < kNumSlots; ++i)
    {
        Slot s;
        if (i < t.getNumChildren())
        {
            auto c = t.getChild (i);
            s.notes = notesFromString (c.getProperty ("notes").toString());
            s.locked = (bool) c.getProperty ("locked", false);
            s.origin = s.notes.empty() ? SlotOrigin::Empty
                                       : (SlotOrigin) juce::jlimit (0, 7, (int) c.getProperty ("origin", 1));
        }
        slots[(size_t) i] = s;
    }
    undoStack.clear();
    redoStack.clear();
    commit();
}

juce::var ChordModel::toJSON() const
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty ("format", "accordo-set");
    obj->setProperty ("version", 1);
    obj->setProperty ("name", setName);
    obj->setProperty ("genre", genre);
    obj->setProperty ("keyRoot", getKeyRoot());
    obj->setProperty ("scale", getScaleInfo (getScale()).name);
    obj->setProperty ("style", (int) style);
    obj->setProperty ("colour", colour);
    juce::Array<juce::var> list;
    for (auto& s : slots)
    {
        auto* so = new juce::DynamicObject();
        juce::Array<juce::var> notes;
        for (auto n : s.notes) notes.add (n);
        so->setProperty ("notes", notes);
        so->setProperty ("locked", s.locked);
        so->setProperty ("name", nameChord (s.notes, usesFlats()).symbol);
        list.add (juce::var (so));
    }
    obj->setProperty ("chords", list);
    return juce::var (obj);
}

bool ChordModel::fromJSON (const juce::var& json)
{
    if (! json.isObject() || json.getProperty ("format", "").toString() != "accordo-set") return false;
    pushUndo();

    int sc = Minor;
    const auto scaleName = json.getProperty ("scale", "Minor").toString();
    const auto names = getScaleNames();
    if (names.contains (scaleName)) sc = names.indexOf (scaleName);

    keyRoot = mod12 ((int) json.getProperty ("keyRoot", 0));
    scale = sc;
    setName = json.getProperty ("name", "Untitled").toString();
    genre = json.getProperty ("genre", "").toString();
    style = (VoicingStyle) juce::jlimit (0, (int) VoicingStyle::NumStyles - 1, (int) json.getProperty ("style", 0));
    colour = juce::jlimit (0, NumColours - 1, (int) json.getProperty ("colour", 1));

    for (auto& s : slots) s = Slot();
    if (auto* arr = json.getProperty ("chords", {}).getArray())
    {
        for (int i = 0; i < arr->size() && i < kNumSlots; ++i)
        {
            const auto& c = arr->getReference (i);
            std::vector<int> notes;
            if (auto* na = c.getProperty ("notes", {}).getArray())
                for (auto& n : *na) notes.push_back ((int) n);
            Slot s;
            s.notes = sanitise (notes);
            s.locked = (bool) c.getProperty ("locked", false);
            s.origin = s.notes.empty() ? SlotOrigin::Empty : SlotOrigin::User;
            slots[(size_t) i] = s;
        }
    }
    commit();
    return true;
}

} // namespace accordo
