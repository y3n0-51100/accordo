#pragma once
// ==============================================================================
//  MyChordsPanel — sets sauvegardés + import de clips MIDI
// ==============================================================================
#include "EditorHub.h"
#include "Core/UserLibrary.h"

namespace accordo::ui
{
class MyChordsPanel : public juce::Component, private juce::ListBoxModel
{
public:
    explicit MyChordsPanel (EditorHub& hub);
    void paint (juce::Graphics&) override;
    void resized() override;
    void reload();
    void visibilityChanged() override { if (isVisible()) reload(); }

private:
    int getNumRows() override { return (int) sets.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    void selectedRowsChanged (int) override;
    void loadSelected();

    EditorHub& hub;
    juce::TextEditor nameField;
    AccordoButton save { "Save", icons::save(), AccordoButton::Style::Filled, colours::pink };
    juce::ListBox list { "sets", this };
    AccordoButton load { "Load", {}, AccordoButton::Style::Ghost };
    AccordoButton rename { "Rename", icons::pencil(), AccordoButton::Style::Ghost };
    AccordoButton remove { {}, icons::trash(), AccordoButton::Style::Ghost };
    AccordoButton folder { {}, icons::folder(), AccordoButton::Style::Ghost };
    AccordoButton importMidi { "Import MIDI clip", icons::plus(), AccordoButton::Style::Ghost };
    std::vector<UserSetInfo> sets;
    std::unique_ptr<juce::FileChooser> chooser;
};
} // namespace accordo::ui
