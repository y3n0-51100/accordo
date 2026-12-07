#pragma once
// ==============================================================================
//  BrowserPanel — bibliothèque de progressions d'usine (genre, recherche)
// ==============================================================================
#include "EditorHub.h"

namespace accordo::ui
{
class BrowserPanel : public juce::Component, private juce::ListBoxModel
{
public:
    explicit BrowserPanel (EditorHub& hub);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();

private:
    int getNumRows() override;
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void filter();

    EditorHub& hub;
    juce::ComboBox genreBox;
    juce::TextEditor search;
    juce::ListBox list { "presets", this };
    std::vector<int> visible;   // indices dans getFactoryPresets()
};
} // namespace accordo::ui
