#include "MyChordsPanel.h"
#include "PluginProcessor.h"

namespace accordo::ui
{
MyChordsPanel::MyChordsPanel (EditorHub& h) : hub (h)
{
    nameField.setTextToShowWhenEmpty ("Name of this set", colours::textFaint);
    nameField.setFont (Fonts::get (13.0f));
    nameField.setIndents (10, 7);
    addAndMakeVisible (nameField);

    save.setTooltip ("Save the 12 chords, key and locks to My Chords");
    save.onClick = [this]
    {
        auto name = nameField.getText().trim();
        if (name.isEmpty()) name = hub.getProcessor().model.getSetName();
        const auto file = UserLibrary::save (hub.getProcessor().model, name);
        if (file.existsAsFile())
        {
            hub.getProcessor().model.setSetName (name);
            hub.showToast ("Saved to My Chords: " + name, colours::pink);
            reload();
            list.selectRow (0);
        }
        else hub.showToast ("Could not save this set", colours::red);
    };
    addAndMakeVisible (save);

    list.setRowHeight (46);
    list.setOutlineThickness (0);
    addAndMakeVisible (list);

    load.onClick = [this] { loadSelected(); };
    rename.onClick = [this]
    {
        const int row = list.getSelectedRow();
        const auto newName = nameField.getText().trim();
        if (row < 0 || newName.isEmpty()) { hub.showToast ("Select a set and type its new name above", colours::amber); return; }
        UserLibrary::rename (sets[(size_t) row].file, newName);
        reload();
    };
    remove.setTooltip ("Move the selected set to the trash");
    remove.onClick = [this]
    {
        const int row = list.getSelectedRow();
        if (row < 0) return;
        UserLibrary::remove (sets[(size_t) row].file);
        reload();
    };
    folder.setTooltip ("Show the My Chords folder (share .accordo files with your students)");
    folder.onClick = [] { UserLibrary::getFolder().revealToUser(); };

    importMidi.setTooltip ("Load the chords of a MIDI clip into the keys");
    importMidi.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Import a MIDI clip", juce::File(), "*.mid;*.midi");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  if (fc.getResult().existsAsFile()) hub.openFile (fc.getResult());
                              });
    };

    for (juce::Component* c : std::initializer_list<juce::Component*> { &load, &rename, &remove, &folder, &importMidi })
        addAndMakeVisible (c);
    reload();
}

void MyChordsPanel::reload()
{
    sets = UserLibrary::list();
    list.updateContent();
    list.repaint();
    if (nameField.getText().isEmpty()) nameField.setText (hub.getProcessor().model.getSetName(), false);
    repaint();
}

void MyChordsPanel::selectedRowsChanged (int row)
{
    if (row >= 0 && row < (int) sets.size()) nameField.setText (sets[(size_t) row].name, false);
}

void MyChordsPanel::loadSelected()
{
    const int row = list.getSelectedRow();
    if (row < 0 || row >= (int) sets.size()) return;
    if (UserLibrary::load (hub.getProcessor().model, sets[(size_t) row].file))
    {
        hub.selectSlot (0);
        hub.showToast ("Loaded: " + sets[(size_t) row].name, colours::pink);
    }
}

void MyChordsPanel::listBoxItemDoubleClicked (int, const juce::MouseEvent&) { loadSelected(); }

void MyChordsPanel::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (row < 0 || row >= (int) sets.size()) return;
    const auto& s = sets[(size_t) row];
    auto r = juce::Rectangle<float> (0, 0, (float) width, (float) height).reduced (0.0f, 2.0f);
    if (selected)
    {
        g.setColour (colours::pink.withAlpha (0.14f));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (colours::pink);
        g.fillRoundedRectangle (r.withWidth (3.0f).reduced (0.0f, 8.0f), 1.5f);
    }
    auto text = r.reduced (12.0f, 5.0f);
    g.setColour (colours::text);
    g.setFont (Fonts::get (13.5f, Weight::SemiBold));
    g.drawText (s.name, text.removeFromTop (text.getHeight() * 0.52f), juce::Justification::bottomLeft);
    g.setColour (colours::textDim);
    g.setFont (Fonts::get (11.5f));
    g.drawText (s.key + "  ·  " + juce::String (s.numChords) + " chords  ·  " + s.modified.formatted ("%d/%m/%Y"),
                text, juce::Justification::topLeft);
}

void MyChordsPanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat(), 12.0f);
    auto r = getLocalBounds().reduced (16, 14);
    drawSectionTitle (g, r.removeFromTop (18), "My Chords", colours::pink);

    if (sets.empty())
    {
        g.setFont (Fonts::get (12.5f));
        g.setColour (colours::textFaint);
        g.drawFittedText ("No saved sets yet.\nName your chords above and press Save.",
                          list.getBounds().reduced (8), juce::Justification::centred, 3);
    }

    g.setFont (Fonts::get (11.5f));
    g.setColour (colours::textFaint);
    g.drawFittedText ("Tip: drop a MIDI clip anywhere on Accordo to load its chords.",
                      importMidi.getBounds().translated (0, 34).withHeight (32), juce::Justification::topLeft, 2);
}

void MyChordsPanel::resized()
{
    auto r = getLocalBounds().reduced (12, 14);
    r.removeFromTop (26);
    auto top = r.removeFromTop (32);
    save.setBounds (top.removeFromRight (86));
    top.removeFromRight (6);
    nameField.setBounds (top);
    r.removeFromTop (10);

    r.removeFromBottom (30);
    importMidi.setBounds (r.removeFromBottom (32));
    r.removeFromBottom (10);
    auto actions = r.removeFromBottom (30);
    load.setBounds (actions.removeFromLeft (64));
    actions.removeFromLeft (6);
    rename.setBounds (actions.removeFromLeft (96));
    folder.setBounds (actions.removeFromRight (30));
    actions.removeFromRight (6);
    remove.setBounds (actions.removeFromRight (30));
    r.removeFromBottom (8);
    list.setBounds (r);
}
} // namespace accordo::ui
