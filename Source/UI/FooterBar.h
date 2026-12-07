#pragma once
// ==============================================================================
//  FooterBar — zone de jeu, réglages MIDI, prise (take) et export de la progression
// ==============================================================================
#include "EditorHub.h"
#include "KeyboardStrip.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace accordo::ui
{
class FooterBar : public juce::Component
{
public:
    explicit FooterBar (EditorHub& hub);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refreshTake();
    KeyboardStrip keyboard;

private:
    void showSettings();

    EditorHub& hub;
    juce::ComboBox zoneBox, mappingBox, lengthBox;
    AccordoButton settings { {}, icons::gear(), AccordoButton::Style::Ghost };
    AccordoButton rec { "Rec", icons::record(), AccordoButton::Style::Chip, colours::red };
    AccordoButton quantise { "Quantize", {}, AccordoButton::Style::Chip, colours::mint };
    AccordoButton clearTake { {}, icons::trash(), AccordoButton::Style::Ghost };
    MidiDragHandle takeHandle { "Drag take", colours::red };
    MidiDragHandle progressionHandle { "Drag progression", colours::violet };
    juce::String takeInfo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> zoneAttachment, mappingAttachment;
};
} // namespace accordo::ui
