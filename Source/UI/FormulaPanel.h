#pragma once
// ==============================================================================
//  FormulaPanel — construire ses accords : tonalité + formule (empilement,
//  nombre de notes, voicing, renversement). Chaque touche porte son accord.
// ==============================================================================
#include "EditorHub.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace accordo::ui
{
class FormulaPanel : public juce::Component
{
public:
    explicit FormulaPanel (EditorHub& hub);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::String formulaText() const;

    EditorHub& hub;
    LabelledCombo stack { "Stack" }, voicing { "Voicing" };
    juce::Slider notes, inversion, octave;
    AccordoButton bass { "Add bass note", {}, AccordoButton::Style::Chip, colours::amber };
    AccordoButton sendToKeys { "Send to keys", icons::keys(), AccordoButton::Style::Filled, colours::amber };
    using APVTS = juce::AudioProcessorValueTreeState;
    std::unique_ptr<APVTS::ComboBoxAttachment> stackAtt, voicingAtt;
    std::unique_ptr<APVTS::SliderAttachment> notesAtt, invAtt, octAtt;
    std::unique_ptr<APVTS::ButtonAttachment> bassAtt;
};
} // namespace accordo::ui
