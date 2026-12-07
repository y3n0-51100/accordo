#include "PadGrid.h"
#include "PluginProcessor.h"

namespace accordo::ui
{
ChordPad::ChordPad (EditorHub& h, int i) : hub (h), index (i)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

std::vector<int> ChordPad::currentNotes() const
{
    return hub.getProcessor().chordForSlotPreview (index);
}

juce::Rectangle<float> ChordPad::lockArea() const { return { 8.0f, 8.0f, 20.0f, 20.0f }; }
juce::Rectangle<float> ChordPad::diceArea() const { return { (float) getWidth() - 28.0f, 8.0f, 20.0f, 20.0f }; }

void ChordPad::setPlaying (bool p)
{
    if (p != playingLook) { playingLook = p; repaint(); }
}

void ChordPad::paint (juce::Graphics& g)
{
    auto& proc = hub.getProcessor();
    const bool formula = hub.getTab() == TabFormula;
    const auto& slot = proc.model.getSlot (index);
    const auto notes = currentNotes();
    const bool empty = notes.empty();
    const bool selected = hub.getSelectedSlot() == index;
    const auto origin = formula ? SlotOrigin::Formula : slot.origin;
    const auto accent = originColour (origin);

    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const float radius = 12.0f;

    // Fond
    juce::Colour fill = empty ? colours::panelHi : (isMouseOver() ? colours::raisedHi : colours::raised);
    if (playingLook && ! empty) fill = accent.withAlpha (0.28f).overlaidWith (colours::raised.withAlpha (0.55f));
    g.setColour (fill);
    g.fillRoundedRectangle (r, radius);

    if (! empty)
    {
        // Liseré de couleur (origine de l'accord) en haut
        g.setColour (accent.withAlpha (0.9f));
        g.fillRoundedRectangle (r.withHeight (3.0f).reduced (radius, 0.0f), 1.5f);
    }

    // Contour
    if (dropHover)                     { g.setColour (colours::text); g.drawRoundedRectangle (r, radius, 2.0f); }
    else if (selected)                 { g.setColour (accent); g.drawRoundedRectangle (r.reduced (0.5f), radius, 2.0f); }
    else if (playingLook && ! empty)   { g.setColour (accent.withAlpha (0.8f)); g.drawRoundedRectangle (r, radius, 1.5f); }
    else
    {
        g.setColour (colours::stroke);
        if (empty)
        {
            juce::Path border, dashed;
            border.addRoundedRectangle (r, radius);
            const float dash[] = { 5.0f, 4.0f };
            juce::PathStrokeType (1.0f).createDashedStroke (dashed, border, dash, 2);
            g.fillPath (dashed);
        }
        else g.drawRoundedRectangle (r, radius, 1.0f);
    }

    // Icônes cadenas / dé
    if (! formula)
    {
        if (! empty)
        {
            const bool locked = slot.locked;
            const auto lc = locked ? colours::amber : (hoverZone == 1 ? colours::text : colours::textFaint);
            drawIcon (g, icons::lock (locked), lockArea(), lc, 1.8f);
        }
        drawIcon (g, icons::dice(), diceArea(), hoverZone == 2 ? colours::mint : colours::textFaint, 1.6f);
    }

    // Nom de l'accord
    auto content = r.reduced (10.0f, 26.0f);
    if (empty)
    {
        drawIcon (g, icons::plus(), content.withSizeKeepingCentre (22.0f, 22.0f).translated (0, -6), colours::textFaint, 1.8f);
        g.setFont (Fonts::get (11.0f, Weight::Medium));
        g.setColour (colours::textFaint);
        g.drawText ("Empty", content.translated (0, 16), juce::Justification::centred);
    }
    else
    {
        const auto name = nameChord (notes, proc.model.usesFlats()).symbol;
        float size = 24.0f;
        auto font = Fonts::get (size, Weight::SemiBold);
        while (size > 12.0f && textWidth (font, name) > content.getWidth())
        {
            size -= 1.0f;
            font = Fonts::get (size, Weight::SemiBold);
        }
        g.setFont (font);
        g.setColour (colours::text);
        g.drawText (name, content.withTrimmedBottom (14.0f), juce::Justification::centred);

        const auto roman = romanNumeral (notes, proc.model.getKeyRoot(), proc.model.getScale());
        g.setFont (Fonts::get (12.5f, Weight::Medium));
        g.setColour (accent.withAlpha (0.95f).interpolatedWith (colours::textDim, 0.35f));
        g.drawText (roman, content.withTrimmedTop (content.getHeight() - 18.0f).translated (0, 4), juce::Justification::centred);
    }

    // Touche déclencheuse et origine
    auto bottom = r.reduced (10.0f, 7.0f).removeFromBottom (14.0f);
    g.setFont (Fonts::get (10.5f, Weight::SemiBold));
    g.setColour (colours::textFaint);
    g.drawText (noteName (proc.slotToNote (index)), bottom, juce::Justification::centredLeft);
    if (! empty)
    {
        g.setColour (accent.withAlpha (0.85f));
        g.setFont (Fonts::get (9.0f, Weight::Bold));
        g.drawText (originLabel (origin), bottom, juce::Justification::centredRight);
    }
}

void ChordPad::mouseMove (const juce::MouseEvent& e)
{
    const int zone = hub.getTab() == TabFormula ? 0
                   : lockArea().expanded (4).contains (e.position) ? 1
                   : diceArea().expanded (4).contains (e.position) ? 2 : 0;
    if (zone != hoverZone) { hoverZone = zone; repaint(); }
}

void ChordPad::mouseExit (const juce::MouseEvent&) { hoverZone = 0; repaint(); }

void ChordPad::stopSound()
{
    if (soundOn)
    {
        auto& proc = hub.getProcessor();
        proc.sendVirtualNote (proc.slotToNote (index), 0, false);
        soundOn = false;
    }
}

void ChordPad::mouseDown (const juce::MouseEvent& e)
{
    auto& proc = hub.getProcessor();
    const bool formula = hub.getTab() == TabFormula;
    dragStarted = false;

    if (! formula && lockArea().expanded (4).contains (e.position) && ! proc.model.getSlot (index).isEmpty())
    {
        proc.model.toggleLock (index);
        return;
    }
    if (! formula && diceArea().expanded (4).contains (e.position))
    {
        proc.model.rerollSlot (index);
        hub.selectSlot (index);
        // Écoute immédiate du nouvel accord
        const int note = proc.slotToNote (index);
        proc.sendVirtualNote (note, 100, true);
        juce::Timer::callAfterDelay (650, [safe = juce::Component::SafePointer<ChordPad> (this), note]
        {
            if (safe != nullptr) safe->hub.getProcessor().sendVirtualNote (note, 0, false);
        });
        return;
    }

    hub.selectSlot (index);
    if (! currentNotes().empty())
    {
        proc.sendVirtualNote (proc.slotToNote (index), 100, true);
        soundOn = true;
    }
}

void ChordPad::mouseDrag (const juce::MouseEvent& e)
{
    if (dragStarted || e.getDistanceFromDragStart() < 7 || currentNotes().empty()) return;
    dragStarted = true;
    stopSound();

    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor (this))
    {
        auto image = createComponentSnapshot (getLocalBounds(), true, 1.0f);
        container->startDragging ("pad:" + juce::String (index), this, juce::ScaledImage (image), true);
    }
}

void ChordPad::mouseUp (const juce::MouseEvent&)
{
    stopSound();
    dragStarted = false;
}

bool ChordPad::isInterestedInDragSource (const SourceDetails& d)
{
    return hub.getTab() != TabFormula && d.description.toString().startsWith ("pad:");
}

void ChordPad::itemDropped (const SourceDetails& d)
{
    dropHover = false;
    const int from = d.description.toString().fromFirstOccurrenceOf ("pad:", false, false).getIntValue();
    if (from != index)
    {
        hub.getProcessor().model.swapSlots (from, index);
        hub.selectSlot (index);
    }
    repaint();
}

// ==============================================================================
PadGrid::PadGrid (EditorHub& hub)
{
    for (int i = 0; i < kNumSlots; ++i)
        addAndMakeVisible (pads.add (new ChordPad (hub, i)));
}

void PadGrid::resized()
{
    const int cols = 6, rows = 2, gap = 10;
    const int w = (getWidth() - gap * (cols - 1)) / cols;
    const int h = (getHeight() - gap * (rows - 1)) / rows;
    for (int i = 0; i < pads.size(); ++i)
        pads[i]->setBounds ((i % cols) * (w + gap), (i / cols) * (h + gap), w, h);
}

void PadGrid::refresh()
{
    for (auto* p : pads) p->repaint();
}

void PadGrid::setActiveMask (juce::uint32 mask)
{
    for (int i = 0; i < pads.size(); ++i)
        pads[i]->setPlaying ((mask >> i) & 1u);
}
} // namespace accordo::ui
