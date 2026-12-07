#pragma once
// ==============================================================================
//  Toolbar — tonalité, Reroll, couleur des accords, emprunts, Pedal, annuler
// ==============================================================================
#include "EditorHub.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace accordo::ui
{
class Toolbar : public juce::Component
{
public:
    explicit Toolbar (EditorHub& hub);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();

private:
    EditorHub& hub;
    juce::ComboBox rootBox, scaleBox, colourBox, pedalOctaveBox;
    AccordoButton reroll { "Reroll", icons::dice(), AccordoButton::Style::Filled, colours::violet };
    AccordoButton borrowed { "Borrowed", {}, AccordoButton::Style::Chip, colours::mint };
    AccordoButton pedal { "Pedal", icons::pedal(), AccordoButton::Style::Chip, colours::amber };
    AccordoButton undo { {}, icons::undo(), AccordoButton::Style::Ghost };
    AccordoButton redo { {}, icons::redo(), AccordoButton::Style::Ghost };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> pedalAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> pedalOctAttachment;
    bool updating = false;
};
} // namespace accordo::ui
