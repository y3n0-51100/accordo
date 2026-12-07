#include "FooterBar.h"
#include "PluginProcessor.h"
#include "Core/MidiFileIO.h"

namespace accordo::ui
{
// ------------------------------------------------------------------------------
//  Panneau de réglages (bulle)
// ------------------------------------------------------------------------------
namespace
{
class SettingsPanel : public juce::Component
{
public:
    explicit SettingsPanel (AccordoAudioProcessor& p)
    {
        using APVTS = juce::AudioProcessorValueTreeState;
        thru.setClickingTogglesState (true);
        addAndMakeVisible (thru);
        thruAtt = std::make_unique<APVTS::ButtonAttachment> (p.params, ParamIDs::thru, thru);

        velMode.combo.addItemList ({ "As played", "Fixed" }, 1);
        addAndMakeVisible (velMode);
        velModeAtt = std::make_unique<APVTS::ComboBoxAttachment> (p.params, ParamIDs::velMode, velMode.combo);

        for (auto* s : { &velFixed, &octave })
        {
            s->setSliderStyle (juce::Slider::LinearHorizontal);
            s->setTextBoxStyle (juce::Slider::TextBoxRight, false, 44, 22);
            addAndMakeVisible (*s);
        }
        velAtt = std::make_unique<APVTS::SliderAttachment> (p.params, ParamIDs::velFixed, velFixed);
        octAtt = std::make_unique<APVTS::SliderAttachment> (p.params, ParamIDs::octave, octave);

        pedalSrc.combo.addItemList ({ "Key root", "Chord bass" }, 1);
        addAndMakeVisible (pedalSrc);
        pedalAtt = std::make_unique<APVTS::ComboBoxAttachment> (p.params, ParamIDs::pedalSource, pedalSrc.combo);
        setSize (300, 292);
    }

    void paint (juce::Graphics& g) override
    {
        g.setFont (Fonts::get (12.0f, Weight::Bold));
        g.setColour (colours::text);
        g.drawText ("MIDI SETTINGS", 16, 12, 200, 18, juce::Justification::centredLeft);
        g.setFont (Fonts::get (10.5f, Weight::SemiBold));
        g.setColour (colours::textFaint);
        g.drawText ("FIXED VELOCITY", velFixed.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
        g.drawText ("CHORD OCTAVE", octave.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (16);
        r.removeFromTop (26);
        thru.setBounds (r.removeFromTop (28).removeFromLeft (230));
        r.removeFromTop (10);
        velMode.setBounds (r.removeFromTop (46));
        r.removeFromTop (22);
        velFixed.setBounds (r.removeFromTop (24));
        r.removeFromTop (22);
        octave.setBounds (r.removeFromTop (24));
        r.removeFromTop (8);
        pedalSrc.setBounds (r.removeFromTop (46));
    }

private:
    AccordoButton thru { "Pass other keys through (Thru)", {}, AccordoButton::Style::Chip, colours::mint };
    LabelledCombo velMode { "Velocity" }, pedalSrc { "Pedal note" };
    juce::Slider velFixed, octave;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> thruAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> velModeAtt, pedalAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> velAtt, octAtt;
};
} // namespace

// ------------------------------------------------------------------------------
FooterBar::FooterBar (EditorHub& h) : keyboard (h), hub (h)
{
    auto& proc = hub.getProcessor();
    zoneBox.addItemList ({ "C1", "C2", "C3", "C4" }, 1);
    zoneBox.setTooltip ("First key of the 12 chord keys");
    mappingBox.addItemList ({ "White keys", "All keys" }, 1);
    mappingBox.setTooltip ("White keys: 12 white keys play the 12 chords. All keys: 12 consecutive keys.");
    zoneAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.params, ParamIDs::zone, zoneBox);
    mappingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.params, ParamIDs::mapping, mappingBox);
    zoneBox.onChange = mappingBox.onChange = [this] { keyboard.repaint(); if (auto* p = getParentComponent()) p->repaint(); };

    settings.setTooltip ("MIDI settings: thru, velocity, octave, pedal note");
    settings.onClick = [this] { showSettings(); };

    rec.setClickingTogglesState (true);
    rec.setFillIcon (true);
    rec.setToggleState (proc.takeArmed.load(), juce::dontSendNotification);
    rec.setTooltip ("Record everything you play into a take");
    rec.onClick = [this] { hub.getProcessor().takeArmed = rec.getToggleState(); };

    quantise.setClickingTogglesState (true);
    quantise.setToggleState (proc.takeQuantise, juce::dontSendNotification);
    quantise.setTooltip ("Snap the take to 1/16 notes when you drag it");
    quantise.onClick = [this] { hub.getProcessor().takeQuantise = quantise.getToggleState(); };

    clearTake.setTooltip ("Clear the take");
    clearTake.onClick = [this] { hub.getProcessor().take.clear(); refreshTake(); };

    takeHandle.createFile = [this]() -> juce::File
    {
        auto& p = hub.getProcessor();
        const auto notes = p.take.getNotes();
        if (notes.empty()) { hub.showToast ("Play something first: the take is empty", colours::amber); return {}; }
        return midiio::writeTake (notes, p.getHostBpm(), p.takeQuantise,
                                  "Accordo Take - " + p.model.getSetName());
    };

    lengthBox.addItemList ({ "1 beat", "2 beats", "1 bar", "2 bars" }, 1);
    lengthBox.setSelectedId (proc.chordLengthIndex + 1, juce::dontSendNotification);
    lengthBox.setTooltip ("Length of each chord in the exported progression");
    lengthBox.onChange = [this] { hub.getProcessor().chordLengthIndex = lengthBox.getSelectedId() - 1; };

    progressionHandle.createFile = [this]() -> juce::File
    {
        auto& p = hub.getProcessor();
        std::vector<std::vector<int>> chords;
        for (int i = 0; i < kNumSlots; ++i)
        {
            auto c = p.chordForSlotPreview (i);
            if (! c.empty()) chords.push_back (c);
        }
        if (chords.empty()) return {};
        const auto name = "Accordo - " + p.model.getSetName() + " (" + keyName (p.model.getKeyRoot(), p.model.getScale()) + ")";
        return midiio::writeChordSequence (chords, hub.getChordLengthBeats(), p.getHostBpm(), p.pedalNoteForExport(), name);
    };

    for (juce::Component* c : std::initializer_list<juce::Component*> { &zoneBox, &mappingBox, &settings, &rec, &quantise, &clearTake,
                                                                         &takeHandle, &lengthBox, &progressionHandle, &keyboard })
        addAndMakeVisible (c);
    refreshTake();
}

void FooterBar::showSettings()
{
    auto panel = std::make_unique<SettingsPanel> (hub.getProcessor());
    auto* top = getTopLevelComponent();
    juce::CallOutBox::launchAsynchronously (std::move (panel), top->getLocalArea (&settings, settings.getLocalBounds()), top);
}

void FooterBar::refreshTake()
{
    auto& t = hub.getProcessor().take;
    const int n = t.getNumNotes();
    const double secs = t.getLengthSeconds();
    takeInfo = n == 0 ? juce::String ("Take empty")
                      : juce::String (n) + " notes  " + juce::String ((int) secs / 60) + ":" + juce::String ((int) secs % 60).paddedLeft ('0', 2);
    takeHandle.setEnabledLook (n > 0);
    repaint();
}

void FooterBar::paint (juce::Graphics& g)
{
    g.setColour (colours::panel);
    g.fillAll();
    g.setColour (colours::stroke);
    g.fillRect (getLocalBounds().removeFromTop (1));

    g.setFont (Fonts::get (10.5f, Weight::SemiBold));
    g.setColour (colours::textFaint);
    g.drawText ("ZONE", zoneBox.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    g.drawText ("MAPPING", mappingBox.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    g.drawText ("TAKE", rec.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    g.drawText ("CHORD LENGTH", lengthBox.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);

    g.setFont (Fonts::get (12.0f, Weight::Medium));
    g.setColour (colours::textDim);
    auto info = quantise.getBounds().withX (quantise.getRight() + 10).withWidth (takeHandle.getX() - quantise.getRight() - 16);
    g.drawText (takeInfo, info, juce::Justification::centredLeft);
}

void FooterBar::resized()
{
    auto r = getLocalBounds().reduced (16, 8);
    keyboard.setBounds (r.removeFromBottom (58));
    r.removeFromBottom (8);
    r.removeFromTop (14);
    const int h = r.getHeight();

    zoneBox.setBounds (r.removeFromLeft (64).withHeight (h));
    r.removeFromLeft (6);
    mappingBox.setBounds (r.removeFromLeft (110).withHeight (h));
    r.removeFromLeft (6);
    settings.setBounds (r.removeFromLeft (h).withHeight (h));
    r.removeFromLeft (26);

    rec.setBounds (r.removeFromLeft (rec.getIdealWidth()).withHeight (h));
    r.removeFromLeft (6);
    quantise.setBounds (r.removeFromLeft (quantise.getIdealWidth()).withHeight (h));
    r.removeFromLeft (120);
    takeHandle.setBounds (r.removeFromLeft (118).withHeight (h));
    r.removeFromLeft (6);
    clearTake.setBounds (r.removeFromLeft (h).withHeight (h));

    progressionHandle.setBounds (r.removeFromRight (172).withHeight (h));
    r.removeFromRight (8);
    lengthBox.setBounds (r.removeFromRight (100).withHeight (h));
}
} // namespace accordo::ui
