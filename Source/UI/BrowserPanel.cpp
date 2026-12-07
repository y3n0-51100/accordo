#include "BrowserPanel.h"
#include "PluginProcessor.h"

namespace accordo::ui
{
BrowserPanel::BrowserPanel (EditorHub& h) : hub (h)
{
    genreBox.addItem ("All genres", 1);
    genreBox.addItemList (getGenres(), 2);
    genreBox.setSelectedId (1, juce::dontSendNotification);
    genreBox.onChange = [this] { filter(); };
    addAndMakeVisible (genreBox);

    search.setTextToShowWhenEmpty ("Search progressions", colours::textFaint);
    search.setFont (Fonts::get (13.0f));
    search.setIndents (10, 7);
    search.onTextChange = [this] { filter(); };
    addAndMakeVisible (search);

    list.setRowHeight (46);
    list.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    list.setOutlineThickness (0);
    addAndMakeVisible (list);
    filter();
}

void BrowserPanel::filter()
{
    visible.clear();
    const auto genre = genreBox.getSelectedId() > 1 ? genreBox.getText() : juce::String();
    const auto q = search.getText().trim().toLowerCase();
    const auto& presets = getFactoryPresets();
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        const auto& p = presets[(size_t) i];
        if (genre.isNotEmpty() && p.genre != genre) continue;
        if (q.isNotEmpty() && ! (p.name.toLowerCase().contains (q) || p.genre.toLowerCase().contains (q)
                                 || p.chords.joinIntoString (" ").toLowerCase().contains (q)))
            continue;
        visible.push_back (i);
    }
    list.updateContent();
    list.repaint();
    repaint();
}

void BrowserPanel::refresh() { list.repaint(); }

int BrowserPanel::getNumRows() { return (int) visible.size(); }

void BrowserPanel::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool)
{
    if (row < 0 || row >= (int) visible.size()) return;
    const auto& p = getFactoryPresets()[(size_t) visible[(size_t) row]];
    const bool loaded = hub.getProcessor().model.getSetName() == p.name;

    auto r = juce::Rectangle<float> (0, 0, (float) width, (float) height).reduced (0.0f, 2.0f);
    if (loaded)
    {
        g.setColour (colours::violet.withAlpha (0.16f));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (colours::violet);
        g.fillRoundedRectangle (r.withWidth (3.0f).reduced (0.0f, 8.0f), 1.5f);
    }

    auto text = r.reduced (12.0f, 5.0f);
    g.setColour (loaded ? colours::text : colours::text.withAlpha (0.92f));
    g.setFont (Fonts::get (13.5f, Weight::SemiBold));
    g.drawText (p.name, text.removeFromTop (text.getHeight() * 0.52f), juce::Justification::bottomLeft);
    g.setColour (colours::textDim);
    g.setFont (Fonts::get (11.5f, Weight::Regular));
    g.drawText (p.genre + "  ·  " + keyName (p.keyRoot, p.scale) + "  ·  " + juce::String (p.chords.size()) + " chords",
                text, juce::Justification::topLeft);
}

void BrowserPanel::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    if (row < 0 || row >= (int) visible.size()) return;
    hub.getProcessor().model.loadPreset (getFactoryPresets()[(size_t) visible[(size_t) row]]);
    hub.selectSlot (0);
    list.repaint();
}

void BrowserPanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat(), 12.0f);
    auto r = getLocalBounds().reduced (16, 14);
    drawSectionTitle (g, r.removeFromTop (18), "Progressions");
    g.setFont (Fonts::get (11.0f, Weight::Medium));
    g.setColour (colours::textFaint);
    g.drawText (juce::String ((int) visible.size()) + " / " + juce::String ((int) getFactoryPresets().size()),
                getLocalBounds().reduced (16, 14).removeFromTop (18), juce::Justification::centredRight);
}

void BrowserPanel::resized()
{
    auto r = getLocalBounds().reduced (12, 14);
    r.removeFromTop (26);
    genreBox.setBounds (r.removeFromTop (32));
    r.removeFromTop (8);
    search.setBounds (r.removeFromTop (32));
    r.removeFromTop (8);
    list.setBounds (r);
}
} // namespace accordo::ui
