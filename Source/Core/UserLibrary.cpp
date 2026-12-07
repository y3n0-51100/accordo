#include "UserLibrary.h"
#include "MidiFileIO.h"
#include <algorithm>

namespace accordo
{
juce::File UserLibrary::getFolder()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("Accordo").getChildFile ("My Chords");
    dir.createDirectory();
    return dir;
}

std::vector<UserSetInfo> UserLibrary::list()
{
    std::vector<UserSetInfo> out;
    for (auto& f : getFolder().findChildFiles (juce::File::findFiles, false, "*.accordo"))
    {
        const auto json = juce::JSON::parse (f.loadFileAsString());
        if (! json.isObject()) continue;
        UserSetInfo info;
        info.file = f;
        info.name = json.getProperty ("name", f.getFileNameWithoutExtension()).toString();
        const auto scaleName = json.getProperty ("scale", "Minor").toString();
        const int sc = juce::jmax (0, getScaleNames().indexOf (scaleName));
        info.key = keyName ((int) json.getProperty ("keyRoot", 0), sc);
        if (auto* arr = json.getProperty ("chords", {}).getArray())
            for (auto& c : *arr)
                if (auto* n = c.getProperty ("notes", {}).getArray(); n != nullptr && ! n->isEmpty())
                    ++info.numChords;
        info.modified = f.getLastModificationTime();
        out.push_back (info);
    }
    std::sort (out.begin(), out.end(), [] (const UserSetInfo& a, const UserSetInfo& b) { return a.modified > b.modified; });
    return out;
}

juce::File UserLibrary::save (const ChordModel& model, const juce::String& name)
{
    auto json = model.toJSON();
    if (auto* obj = json.getDynamicObject())
        obj->setProperty ("name", name);
    auto file = getFolder().getNonexistentChildFile (midiio::safeFileName (name), ".accordo", false);
    if (file.replaceWithText (juce::JSON::toString (json, false)))
        return file;
    return {};
}

bool UserLibrary::load (ChordModel& model, const juce::File& file)
{
    return model.fromJSON (juce::JSON::parse (file.loadFileAsString()));
}

bool UserLibrary::rename (const juce::File& file, const juce::String& newName)
{
    auto json = juce::JSON::parse (file.loadFileAsString());
    auto* obj = json.getDynamicObject();
    if (obj == nullptr) return false;
    obj->setProperty ("name", newName);
    auto target = getFolder().getNonexistentChildFile (midiio::safeFileName (newName), ".accordo", false);
    if (! target.replaceWithText (juce::JSON::toString (json, false))) return false;
    if (target != file) file.deleteFile();
    return true;
}

bool UserLibrary::remove (const juce::File& file)
{
    return file.moveToTrash() || file.deleteFile();
}

} // namespace accordo
