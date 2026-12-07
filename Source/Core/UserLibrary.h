#pragma once
// ==============================================================================
//  UserLibrary — "My Chords" : sets sauvegardés dans ~/Documents/Accordo/My Chords
//  Format JSON lisible (.accordo) : facile à partager entre élèves.
// ==============================================================================
#include "ChordModel.h"

namespace accordo
{
struct UserSetInfo
{
    juce::File file;
    juce::String name;
    juce::String key;
    int numChords = 0;
    juce::Time modified;
};

class UserLibrary
{
public:
    static juce::File getFolder();
    static std::vector<UserSetInfo> list();
    static juce::File save (const ChordModel& model, const juce::String& name);
    static bool load (ChordModel& model, const juce::File& file);
    static bool rename (const juce::File& file, const juce::String& newName);
    static bool remove (const juce::File& file);
};

} // namespace accordo
