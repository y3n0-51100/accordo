#include "FormulaPanel.h"
#include "PluginProcessor.h"

namespace accordo::ui
{
FormulaPanel::FormulaPanel (EditorHub& h) : hub (h)
{
    auto& p = hub.getProcessor();
    stack.combo.addItemList (getFormulaStackNames(), 1);
    voicing.combo.addItemList (getFormulaVoicingNames(), 1);
    addAndMakeVisible (stack);
    addAndMakeVisible (voicing);
    stackAtt = std::make_unique<APVTS::ComboBoxAttachment> (p.params, ParamIDs::fStack, stack.combo);
    voicingAtt = std::make_unique<APVTS::ComboBoxAttachment> (p.params, ParamIDs::fVoicing, voicing.combo);

    for (auto* s : { &notes, &inversion, &octave })
    {
        s->setSliderStyle (juce::Slider::LinearHorizontal);
        s->setTextBoxStyle (juce::Slider::TextBoxRight, false, 36, 22);
        s->setColour (juce::Slider::trackColourId, colours::amber);
        addAndMakeVisible (*s);
    }
    notesAtt = std::make_unique<APVTS::SliderAttachment> (p.params, ParamIDs::fNotes, notes);
    invAtt = std::make_unique<APVTS::SliderAttachment> (p.params, ParamIDs::fInversion, inversion);
    octAtt = std::make_unique<APVTS::SliderAttachment> (p.params, ParamIDs::fOctave, octave);

    bass.setClickingTogglesState (true);
    addAndMakeVisible (bass);
    bassAtt = std::make_unique<APVTS::ButtonAttachment> (p.params, ParamIDs::fBass, bass);

    for (auto* s : { &notes, &inversion, &octave }) s->onValueChange = [this] { repaint(); };
    stack.combo.onChange = [this] { repaint(); };

    sendToKeys.setTooltip ("Copy the 12 formula chords to the keys so you can edit, reroll and save them");
    sendToKeys.onClick = [this]
    {
        auto& proc = hub.getProcessor();
        std::vector<std::vector<int>> chords;
        for (int i = 0; i < kNumSlots; ++i) chords.push_back (proc.chordForSlotPreview (i));
        const auto name = "Formula " + keyName (proc.model.getKeyRoot(), proc.model.getScale());
        proc.model.loadChords (chords, SlotOrigin::Formula, proc.model.getKeyRoot(), proc.model.getScale(), name, false);
        hub.setTab (TabProgressions);
        hub.showToast ("Formula chords sent to the keys", colours::amber);
    };
    addAndMakeVisible (sendToKeys);
}

juce::String FormulaPanel::formulaText() const
{
    auto& p = hub.getProcessor();
    const int n = (int) p.params.getRawParameterValue (ParamIDs::fNotes)->load();
    const int step = stackStepForIndex ((int) p.params.getRawParameterValue (ParamIDs::fStack)->load());
    juce::StringArray degrees;
    for (int k = 0; k < n; ++k) degrees.add (juce::String (1 + k * step));
    return degrees.joinIntoString ("  ");
}

void FormulaPanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat(), 12.0f);
    auto r = getLocalBounds().reduced (16, 14);
    drawSectionTitle (g, r.removeFromTop (18), "Formula", colours::amber);
    r.removeFromTop (4);
    g.setFont (Fonts::get (12.0f));
    g.setColour (colours::textDim);
    g.drawFittedText ("Pick a key in the toolbar, then a formula. Every key you play carries the chord built on its scale degree.",
                      r.removeFromTop (48), juce::Justification::topLeft, 3);

    // Formule en degrés
    auto box = r.removeFromTop (58).toFloat();
    g.setColour (colours::amber.withAlpha (0.1f));
    g.fillRoundedRectangle (box, 10.0f);
    g.setColour (colours::amber.withAlpha (0.5f));
    g.drawRoundedRectangle (box.reduced (0.5f), 10.0f, 1.0f);
    g.setFont (Fonts::get (11.0f, Weight::SemiBold));
    g.setColour (colours::amber);
    g.drawText ("DEGREES", box.reduced (12.0f, 8.0f), juce::Justification::topLeft);
    g.setFont (Fonts::get (21.0f, Weight::Bold));
    g.setColour (colours::text);
    g.drawText (formulaText(), box.reduced (12.0f, 6.0f), juce::Justification::bottomLeft);

    g.setFont (Fonts::get (10.5f, Weight::SemiBold));
    g.setColour (colours::textFaint);
    g.drawText ("NOTES", notes.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    g.drawText ("INVERSION", inversion.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    g.drawText ("OCTAVE", octave.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
}

void FormulaPanel::resized()
{
    auto r = getLocalBounds().reduced (16, 14);
    r.removeFromTop (18 + 4 + 48 + 58 + 14);
    stack.setBounds (r.removeFromTop (46));
    r.removeFromTop (22);
    notes.setBounds (r.removeFromTop (24));
    r.removeFromTop (8);
    voicing.setBounds (r.removeFromTop (46));
    r.removeFromTop (22);
    inversion.setBounds (r.removeFromTop (24));
    r.removeFromTop (22);
    octave.setBounds (r.removeFromTop (24));
    r.removeFromTop (12);
    bass.setBounds (r.removeFromTop (30).removeFromLeft (bass.getIdealWidth()));
    sendToKeys.setBounds (r.removeFromBottom (38));
}
} // namespace accordo::ui
