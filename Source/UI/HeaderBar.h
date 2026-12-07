#pragma once
// ==============================================================================
//  HeaderBar — logo, onglets, son intégré (Off/Pad/E.Piano/Piano), volume, reverb
// ==============================================================================
#include "EditorHub.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace accordo::ui
{
class HeaderBar : public juce::Component
{
public:
    explicit HeaderBar (EditorHub& hub);
    void paint (juce::Graphics&) override;
    void resized() override;
    void updateTabs();

private:
    EditorHub& hub;
    juce::OwnedArray<AccordoButton> tabs;
    juce::ComboBox soundBox;
    MiniKnob volume { "Volume" }, reverb { "Reverb" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> soundAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volumeAttachment, reverbAttachment;
};
} // namespace accordo::ui
