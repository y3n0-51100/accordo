#include "NoteEditor.h"
#include "PluginProcessor.h"
#include <algorithm>

namespace accordo::ui
{
static bool isBlack (int note)
{
    switch (((note % 12) + 12) % 12) { case 1: case 3: case 6: case 8: case 10: return true; default: return false; }
}

NoteEditor::NoteEditor (EditorHub& h) : hub (h)
{
    struct Action { const char* label; const char* tip; std::function<std::vector<int> (std::vector<int>)> op; };
    const std::vector<Action> list {
        { "Inv -",  "Previous inversion",                [] (std::vector<int> n) { return invertDown (n); } },
        { "Inv +",  "Next inversion",                    [] (std::vector<int> n) { return invertUp (n); } },
        { "Oct -",  "Down one octave",                   [] (std::vector<int> n) { return transposeNotes (n, -12); } },
        { "Oct +",  "Up one octave",                     [] (std::vector<int> n) { return transposeNotes (n, 12); } },
        { "-1",     "Down one semitone",                 [] (std::vector<int> n) { return transposeNotes (n, -1); } },
        { "+1",     "Up one semitone",                   [] (std::vector<int> n) { return transposeNotes (n, 1); } },
        { "Close",  "Close voicing (notes packed together)", [] (std::vector<int> n) { return closeVoicing (n); } },
        { "Open",   "Open voicing (drop 2)",             [] (std::vector<int> n) { return openVoicing (n); } },
        { "Spread", "Wide voicing",                      [] (std::vector<int> n) { return spreadVoicing (n); } },
        { "Clear",  "Remove all notes",                  [] (std::vector<int>) { return std::vector<int> {}; } },
    };
    for (auto& a : list)
    {
        auto* b = actions.add (new AccordoButton (a.label, {}, AccordoButton::Style::Chip, colours::pink));
        b->setTooltip (a.tip);
        auto op = a.op;
        b->onClick = [this, op] { apply (op); };
        addAndMakeVisible (b);
    }

    play.setTooltip ("Hold to hear the selected chord");
    play.onStateChange = [this]
    {
        auto& proc = hub.getProcessor();
        if (play.isDown() && playingRaw.empty())
        {
            playingRaw = notes();
            for (auto n : playingRaw) proc.sendVirtualNote (n, 100, true, true);
        }
        else if (! play.isDown() && ! playingRaw.empty())
        {
            for (auto n : playingRaw) proc.sendVirtualNote (n, 0, false, true);
            playingRaw.clear();
        }
    };
    addAndMakeVisible (play);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

std::vector<int> NoteEditor::notes() const
{
    return hub.getProcessor().chordForSlotPreview (hub.getSelectedSlot());
}

bool NoteEditor::editable() const { return hub.getTab() != TabFormula; }

void NoteEditor::apply (std::function<std::vector<int> (std::vector<int>)> op)
{
    if (! editable()) return;
    auto& model = hub.getProcessor().model;
    const int slot = hub.getSelectedSlot();
    const auto before = model.getSlot (slot).notes;
    const auto after = op (before);
    if (after != before) model.setSlotNotes (slot, after);
}

void NoteEditor::refresh()
{
    const bool can = editable() && ! notes().empty();
    for (auto* a : actions) a->setEnabled (can);
    repaint();
}

void NoteEditor::resized()
{
    auto r = getLocalBounds().reduced (14, 10);
    headerArea = r.removeFromTop (34);
    r.removeFromTop (10);
    keyboardArea = r;

    auto h = headerArea;
    play.setBounds (h.removeFromRight (78).withSizeKeepingCentre (78, 28));
    h.removeFromRight (10);
    for (int i = actions.size(); --i >= 0;)
    {
        auto* a = actions[i];
        const int w = a->getIdealWidth() - 6;
        a->setBounds (h.removeFromRight (w).withSizeKeepingCentre (w, 26));
        h.removeFromRight (i == 6 || i == 2 || i == 4 || i == 9 ? 10 : 4);
    }
}

juce::Rectangle<float> NoteEditor::keyRect (int note) const
{
    const auto area = keyboardArea.toFloat();
    int whites = 0;
    for (int n = lowNote; n <= highNote; ++n) if (! isBlack (n)) ++whites;
    const float ww = area.getWidth() / (float) whites;

    int idx = 0;
    for (int n = lowNote; n < note; ++n) if (! isBlack (n)) ++idx;

    if (! isBlack (note))
        return { area.getX() + idx * ww, area.getY(), ww, area.getHeight() };
    const float bw = ww * 0.62f;
    return { area.getX() + idx * ww - bw * 0.5f, area.getY(), bw, area.getHeight() * 0.6f };
}

int NoteEditor::noteAt (juce::Point<float> p) const
{
    if (! keyboardArea.toFloat().contains (p)) return -1;
    for (int n = lowNote; n <= highNote; ++n)
        if (isBlack (n) && keyRect (n).contains (p)) return n;
    for (int n = lowNote; n <= highNote; ++n)
        if (! isBlack (n) && keyRect (n).contains (p)) return n;
    return -1;
}

void NoteEditor::paint (juce::Graphics& g)
{
    auto& proc = hub.getProcessor();
    drawPanel (g, getLocalBounds().toFloat(), 12.0f);

    const int slot = hub.getSelectedSlot();
    const auto chord = notes();
    const bool formula = hub.getTab() == TabFormula;
    const auto accent = formula ? colours::amber : originColour (proc.model.getSlot (slot).origin);
    const bool flats = proc.model.usesFlats();

    // En-tête
    auto h = headerArea;
    g.setFont (Fonts::get (11.0f, Weight::Bold));
    g.setColour (colours::textFaint);
    const auto padLabel = "PAD " + juce::String (slot + 1) + "  " + noteName (proc.slotToNote (slot));
    g.drawText (padLabel, h.removeFromLeft (88), juce::Justification::centredLeft);

    const auto name = chord.empty() ? juce::String ("Empty") : nameChord (chord, flats).symbol;
    g.setFont (Fonts::get (20.0f, Weight::SemiBold));
    g.setColour (chord.empty() ? colours::textFaint : colours::text);
    const float nw = textWidth (g.getCurrentFont(), name);
    g.drawText (name, h.removeFromLeft ((int) nw + 12), juce::Justification::centredLeft);

    const auto roman = romanNumeral (chord, proc.model.getKeyRoot(), proc.model.getScale());
    g.setFont (Fonts::get (13.0f, Weight::Medium));
    g.setColour (accent);
    g.drawText (roman, h.removeFromLeft (70), juce::Justification::centredLeft);

    // Clavier
    const auto area = keyboardArea.toFloat();
    g.setColour (colours::bg);
    g.fillRoundedRectangle (area.expanded (2.0f), 6.0f);

    auto inChord = [&chord] (int n) { return std::find (chord.begin(), chord.end(), n) != chord.end(); };

    for (int n = lowNote; n <= highNote; ++n)
    {
        if (isBlack (n)) continue;
        auto k = keyRect (n).reduced (1.0f, 0.0f);
        g.setColour (juce::Colour (0xffd9dce5));
        g.fillRoundedRectangle (k, 3.0f);
        if (inChord (n))
        {
            g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.55f), k.getX(), k.getY(),
                                                     accent, k.getX(), k.getBottom(), false));
            g.fillRoundedRectangle (k, 3.0f);
            g.setColour (juce::Colours::white);
            g.setFont (Fonts::get (10.0f, Weight::Bold));
            g.drawText (noteName (n, flats), k.removeFromBottom (18.0f), juce::Justification::centred);
        }
        else if (n % 12 == 0)
        {
            g.setColour (juce::Colour (0xff6d7488));
            g.setFont (Fonts::get (9.5f, Weight::SemiBold));
            g.drawText (noteName (n), k.removeFromBottom (16.0f), juce::Justification::centred);
        }
    }
    for (int n = lowNote; n <= highNote; ++n)
    {
        if (! isBlack (n)) continue;
        auto k = keyRect (n);
        g.setColour (inChord (n) ? accent : juce::Colour (0xff171a22));
        g.fillRoundedRectangle (k, 2.5f);
        if (inChord (n))
        {
            g.setColour (juce::Colours::white);
            g.setFont (Fonts::get (8.5f, Weight::Bold));
            g.drawText (noteName (n, flats).dropLastCharacters (1), k.removeFromBottom (14.0f), juce::Justification::centred);
        }
    }

    if (formula)
    {
        auto banner = keyboardArea.toFloat().withHeight (24.0f).translated (0.0f, -2.0f).reduced (keyboardArea.getWidth() * 0.22f, 0.0f);
        g.setColour (colours::panelHi.withAlpha (0.92f));
        g.fillRoundedRectangle (banner, 6.0f);
        g.setColour (colours::amber);
        g.setFont (Fonts::get (11.5f, Weight::Medium));
        g.drawText ("Formula chords follow the settings on the left. Use \"Send to keys\" to edit them.",
                    banner, juce::Justification::centred);
    }
}

void NoteEditor::audition (int note, bool on)
{
    auto& proc = hub.getProcessor();
    if (on)
    {
        if (auditionNote >= 0) proc.sendVirtualNote (auditionNote, 0, false, true);
        auditionNote = note;
        proc.sendVirtualNote (note, 96, true, true);
    }
    else if (auditionNote >= 0)
    {
        proc.sendVirtualNote (auditionNote, 0, false, true);
        auditionNote = -1;
    }
}

void NoteEditor::mouseDown (const juce::MouseEvent& e)
{
    const int n = noteAt (e.position);
    if (n < 0) return;
    audition (n, true);
    if (! editable()) return;

    auto& model = hub.getProcessor().model;
    const int slot = hub.getSelectedSlot();
    auto current = model.getSlot (slot).notes;
    wasExisting = std::find (current.begin(), current.end(), n) != current.end();
    dragNote = n;
    dragMoved = false;

    if (wasExisting)
        model.beginEdit();
    else
    {
        current.push_back (n);
        model.setSlotNotes (slot, current);
        dragMoved = true;   // une note ajoutée n'est pas retirée au relâchement
    }
}

void NoteEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (! editable() || dragNote < 0) return;
    const int n = noteAt (e.position);
    if (n < 0 || n == dragNote) return;

    auto& model = hub.getProcessor().model;
    const int slot = hub.getSelectedSlot();
    auto current = model.getSlot (slot).notes;
    if (std::find (current.begin(), current.end(), n) != current.end()) return;
    std::replace (current.begin(), current.end(), dragNote, n);
    model.setSlotNotes (slot, current, false);
    dragNote = n;
    dragMoved = true;
    audition (n, true);
}

void NoteEditor::mouseUp (const juce::MouseEvent&)
{
    audition (-1, false);
    if (editable() && dragNote >= 0 && wasExisting && ! dragMoved)
    {
        auto& model = hub.getProcessor().model;
        const int slot = hub.getSelectedSlot();
        auto current = model.getSlot (slot).notes;
        current.erase (std::remove (current.begin(), current.end(), dragNote), current.end());
        model.setSlotNotes (slot, current, false);
    }
    dragNote = -1;
}
} // namespace accordo::ui
