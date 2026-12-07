#include "KeyboardStrip.h"
#include "PluginProcessor.h"

namespace accordo::ui
{
static bool isBlackKey (int note)
{
    switch (((note % 12) + 12) % 12) { case 1: case 3: case 6: case 8: case 10: return true; default: return false; }
}

KeyboardStrip::KeyboardStrip (EditorHub& h) : hub (h)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

juce::Rectangle<float> KeyboardStrip::keyRect (int note) const
{
    const auto area = getLocalBounds().toFloat();
    int whites = 0;
    for (int n = lowNote; n <= highNote; ++n) if (! isBlackKey (n)) ++whites;
    const float ww = area.getWidth() / (float) whites;
    int idx = 0;
    for (int n = lowNote; n < note; ++n) if (! isBlackKey (n)) ++idx;
    if (! isBlackKey (note)) return { idx * ww, 0.0f, ww, area.getHeight() };
    const float bw = ww * 0.62f;
    return { idx * ww - bw * 0.5f, 0.0f, bw, area.getHeight() * 0.6f };
}

int KeyboardStrip::noteAt (juce::Point<float> p) const
{
    for (int n = lowNote; n <= highNote; ++n) if (isBlackKey (n) && keyRect (n).contains (p)) return n;
    for (int n = lowNote; n <= highNote; ++n) if (! isBlackKey (n) && keyRect (n).contains (p)) return n;
    return -1;
}

void KeyboardStrip::paint (juce::Graphics& g)
{
    auto& proc = hub.getProcessor();
    const bool formula = proc.isFormulaMode();

    for (int pass = 0; pass < 2; ++pass)
    {
        for (int n = lowNote; n <= highNote; ++n)
        {
            const bool black = isBlackKey (n);
            if ((pass == 0) == black) continue;

            auto k = keyRect (n);
            if (! black) k = k.reduced (0.6f, 0.0f);
            const int slot = proc.noteToSlot (n);
            const bool inOn = proc.isInputNoteOn (n);
            const bool outOn = proc.isOutputNoteOn (n);

            juce::Colour base = black ? juce::Colour (0xff181b23) : juce::Colour (0xffd8dbe4);
            if (outOn) base = black ? colours::violet : colours::violet.brighter (0.45f);
            g.setColour (base);
            g.fillRoundedRectangle (k, black ? 2.0f : 2.5f);

            // Zone de déclenchement des accords
            if (slot >= 0)
            {
                const auto& s = proc.model.getSlot (slot);
                const auto col = formula ? colours::amber : (s.isEmpty() ? colours::textFaint : originColour (s.origin));
                auto band = black ? k.removeFromBottom (5.0f) : k.withTop (k.getBottom() - 6.0f);
                g.setColour (col);
                g.fillRoundedRectangle (band.reduced (1.0f, 0.0f), 1.5f);
                if (! black)
                {
                    g.setFont (Fonts::get (9.0f, Weight::Bold));
                    g.setColour (juce::Colour (0xff3a4050));
                    g.drawText (juce::String (slot + 1), keyRect (n).withTrimmedBottom (7.0f).removeFromBottom (13.0f),
                                juce::Justification::centred);
                }
            }

            if (inOn)
            {
                g.setColour (black ? colours::text : colours::bg.withAlpha (0.7f));
                g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ keyRect (n).getCentreX(), keyRect (n).getY() + (black ? 8.0f : 10.0f) }));
            }

            if (! black && n % 12 == 0 && slot < 0)
            {
                g.setFont (Fonts::get (9.0f, Weight::SemiBold));
                g.setColour (juce::Colour (0xff6d7488));
                g.drawText (noteName (n), keyRect (n).removeFromBottom (15.0f), juce::Justification::centred);
            }
        }
    }
}

void KeyboardStrip::updateLiveNotes()
{
    auto& proc = hub.getProcessor();
    bool changed = false;
    for (int n = lowNote; n <= highNote; ++n)
    {
        const bool in = proc.isInputNoteOn (n), out = proc.isOutputNoteOn (n);
        if (in != lastIn[(size_t) n] || out != lastOut[(size_t) n]) changed = true;
        lastIn[(size_t) n] = in;
        lastOut[(size_t) n] = out;
    }
    if (changed) repaint();
}

void KeyboardStrip::mouseDown (const juce::MouseEvent& e)
{
    heldNote = noteAt (e.position);
    if (heldNote >= 0)
    {
        const int vel = juce::jlimit (40, 127, (int) (60 + 67 * e.position.y / (float) getHeight()));
        hub.getProcessor().sendVirtualNote (heldNote, vel, true);
        const int slot = hub.getProcessor().noteToSlot (heldNote);
        if (slot >= 0) hub.selectSlot (slot);
    }
}

void KeyboardStrip::mouseDrag (const juce::MouseEvent& e)
{
    const int n = noteAt (e.position);
    if (n == heldNote) return;
    auto& proc = hub.getProcessor();
    if (heldNote >= 0) proc.sendVirtualNote (heldNote, 0, false);
    heldNote = n;
    if (heldNote >= 0) proc.sendVirtualNote (heldNote, 100, true);
}

void KeyboardStrip::mouseUp (const juce::MouseEvent&)
{
    if (heldNote >= 0) hub.getProcessor().sendVirtualNote (heldNote, 0, false);
    heldNote = -1;
}
} // namespace accordo::ui
