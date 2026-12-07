#include "HeaderBar.h"
#include "PluginProcessor.h"

namespace accordo::ui
{
HeaderBar::HeaderBar (EditorHub& h) : hub (h)
{
    const juce::StringArray names { "Progressions", "Formula", "My Chords", "Audio to MIDI" };
    const juce::Path tabIcons[] { icons::library(), icons::formula(), icons::save(), icons::wave() };
    const juce::Colour accents[] { colours::violet, colours::amber, colours::pink, colours::cyan };

    for (int i = 0; i < NumTabs; ++i)
    {
        auto* b = tabs.add (new AccordoButton (names[i], tabIcons[i], AccordoButton::Style::Tab, accents[i]));
        b->setClickingTogglesState (false);
        b->onClick = [this, i] { hub.setTab (i); };
        addAndMakeVisible (b);
    }

    auto& proc = hub.getProcessor();
    soundBox.addItemList (SynthEngine::getSoundNames(), 1);
    soundBox.setTooltip ("Built-in sound. Off = Accordo only sends MIDI to another instrument.");
    addAndMakeVisible (soundBox);
    soundAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.params, ParamIDs::sound, soundBox);

    volume.slider.setTextValueSuffix (" dB");
    volume.slider.setNumDecimalPlacesToDisplay (1);
    addAndMakeVisible (volume);
    addAndMakeVisible (reverb);
    volumeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.params, ParamIDs::volume, volume.slider);
    reverbAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.params, ParamIDs::reverb, reverb.slider);
    reverb.slider.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; };
    reverb.slider.updateText();

    updateTabs();
}

void HeaderBar::updateTabs()
{
    for (int i = 0; i < tabs.size(); ++i)
        tabs[i]->setToggleState (hub.getTab() == i, juce::dontSendNotification);
}

void HeaderBar::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    g.setColour (colours::panel);
    g.fillRect (r);
    g.setColour (colours::stroke);
    g.fillRect (r.removeFromBottom (1));

    auto logo = getLocalBounds().reduced (18, 0).removeFromLeft (200);
    drawLogoMark (g, logo.removeFromLeft (26).withSizeKeepingCentre (26, 20).toFloat());
    logo.removeFromLeft (10);
    g.setColour (colours::text);
    auto font = Fonts::get (19.0f, Weight::Bold);
    font.setExtraKerningFactor (0.12f);
    g.setFont (font);
    g.drawText ("ACCORDO", logo.removeFromLeft (112), juce::Justification::centredLeft);
    g.setFont (Fonts::get (10.5f, Weight::SemiBold));
    g.setColour (colours::textFaint);
    g.drawText ("v1.0", logo, juce::Justification::centredLeft);

    g.setFont (Fonts::get (10.5f, Weight::SemiBold));
    g.setColour (colours::textFaint);
    g.drawText ("SOUND", soundBox.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
}

void HeaderBar::resized()
{
    auto r = getLocalBounds().reduced (16, 0);
    r.removeFromLeft (210);

    auto right = r.removeFromRight (380);
    reverb.setBounds (right.removeFromRight (96).withSizeKeepingCentre (96, 34));
    right.removeFromRight (8);
    volume.setBounds (right.removeFromRight (104).withSizeKeepingCentre (104, 34));
    right.removeFromRight (16);
    soundBox.setBounds (right.removeFromRight (120).withSizeKeepingCentre (120, 30).translated (0, 7));

    int total = 0;
    for (auto* t : tabs) total += t->getIdealWidth() + 6;
    auto tabArea = r.withSizeKeepingCentre (total, 38);
    for (auto* t : tabs)
    {
        t->setBounds (tabArea.removeFromLeft (t->getIdealWidth()));
        tabArea.removeFromLeft (6);
    }
}
} // namespace accordo::ui
