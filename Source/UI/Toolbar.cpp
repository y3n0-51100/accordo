#include "Toolbar.h"
#include "PluginProcessor.h"

namespace accordo::ui
{
Toolbar::Toolbar (EditorHub& h) : hub (h)
{
    auto& proc = hub.getProcessor();
    auto& model = proc.model;

    for (int i = 0; i < 12; ++i) rootBox.addItem (keyRootName (i, model.getScale()), i + 1);
    scaleBox.addItemList (getScaleNames(), 1);
    colourBox.addItemList (getColourNames(), 1);
    rootBox.setTooltip ("Key root. Changing it transposes every chord.");
    scaleBox.setTooltip ("Scale used by Reroll, Formula and the roman numerals.");
    colourBox.setTooltip ("Chord colour used by Reroll: triads, 7ths, 9ths or a mix.");

    auto applyKey = [this]
    {
        if (updating) return;
        hub.getProcessor().model.setKey (rootBox.getSelectedId() - 1, scaleBox.getSelectedId() - 1);
    };
    rootBox.onChange = applyKey;
    scaleBox.onChange = applyKey;
    colourBox.onChange = [this] { if (! updating) hub.getProcessor().model.setColour (colourBox.getSelectedId() - 1); };

    reroll.setTooltip ("New chords that fit the key. Locked chords are kept.");
    reroll.onClick = [this] { hub.getProcessor().model.rerollAll(); };

    borrowed.setClickingTogglesState (true);
    borrowed.setTooltip ("Allow borrowed chords (bVII, bVI, iv, V/V…) when rerolling.");
    borrowed.onClick = [this] { hub.getProcessor().model.setOutside (borrowed.getToggleState()); };

    pedal.setClickingTogglesState (true);
    pedal.setTooltip ("Pedal Mode: holds a sustained root note under your chords.");
    pedalAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.params, ParamIDs::pedal, pedal);
    pedalOctaveBox.addItemList ({ "C0", "C1", "C2" }, 1);
    pedalOctaveBox.setTooltip ("Pedal note octave");
    pedalOctAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.params, ParamIDs::pedalOctave, pedalOctaveBox);

    undo.setTooltip ("Undo (Cmd/Ctrl+Z)");
    redo.setTooltip ("Redo (Shift+Cmd/Ctrl+Z)");
    undo.onClick = [this] { hub.getProcessor().model.undo(); };
    redo.onClick = [this] { hub.getProcessor().model.redo(); };

    for (juce::Component* c : std::initializer_list<juce::Component*> { &rootBox, &scaleBox, &reroll, &colourBox, &borrowed,
                                                                         &pedal, &pedalOctaveBox, &undo, &redo })
        addAndMakeVisible (c);
    refresh();
}

void Toolbar::refresh()
{
    const juce::ScopedValueSetter<bool> svs (updating, true);
    auto& model = hub.getProcessor().model;
    for (int i = 0; i < 12; ++i) rootBox.changeItemText (i + 1, keyRootName (i, model.getScale()));
    rootBox.setSelectedId (model.getKeyRoot() + 1, juce::dontSendNotification);
    scaleBox.setSelectedId (model.getScale() + 1, juce::dontSendNotification);
    colourBox.setSelectedId (model.getColour() + 1, juce::dontSendNotification);
    borrowed.setToggleState (model.getOutside(), juce::dontSendNotification);
    undo.setEnabled (model.canUndo());
    redo.setEnabled (model.canRedo());

    const bool keysMode = hub.getTab() != TabFormula;
    reroll.setEnabled (keysMode);
    colourBox.setEnabled (keysMode);
    borrowed.setEnabled (keysMode);
    repaint();
}

void Toolbar::paint (juce::Graphics& g)
{
    g.setFont (Fonts::get (10.5f, Weight::SemiBold));
    g.setColour (colours::textFaint);
    g.drawText ("KEY", rootBox.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    g.drawText ("COLOR", colourBox.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
}

void Toolbar::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (14);
    const int h = r.getHeight();

    rootBox.setBounds (r.removeFromLeft (64).withHeight (h));
    r.removeFromLeft (6);
    scaleBox.setBounds (r.removeFromLeft (150).withHeight (h));
    r.removeFromLeft (18);
    reroll.setBounds (r.removeFromLeft (112).withHeight (h));
    r.removeFromLeft (10);
    colourBox.setBounds (r.removeFromLeft (86).withHeight (h));
    r.removeFromLeft (8);
    borrowed.setBounds (r.removeFromLeft (borrowed.getIdealWidth()).withHeight (h));

    redo.setBounds (r.removeFromRight (h).withHeight (h));
    r.removeFromRight (6);
    undo.setBounds (r.removeFromRight (h).withHeight (h));
    r.removeFromRight (18);
    pedalOctaveBox.setBounds (r.removeFromRight (64).withHeight (h));
    r.removeFromRight (6);
    pedal.setBounds (r.removeFromRight (pedal.getIdealWidth()).withHeight (h));
}
} // namespace accordo::ui
