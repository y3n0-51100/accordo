#include "Widgets.h"

namespace accordo::ui
{
// ==============================================================================
//  LookAndFeel
// ==============================================================================
AccordoLookAndFeel::AccordoLookAndFeel()
{
    using namespace colours;
    setColour (juce::ResizableWindow::backgroundColourId, bg);
    setColour (juce::ComboBox::backgroundColourId, raised);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::outlineColourId, stroke);
    setColour (juce::ComboBox::arrowColourId, textDim);
    setColour (juce::PopupMenu::backgroundColourId, panelHi);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, violet.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, text);
    setColour (juce::Label::textColourId, text);
    setColour (juce::TextEditor::backgroundColourId, raised);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::outlineColourId, stroke);
    setColour (juce::TextEditor::focusedOutlineColourId, violet);
    setColour (juce::TextEditor::highlightColourId, violet.withAlpha (0.35f));
    setColour (juce::CaretComponent::caretColourId, violet);
    setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ScrollBar::thumbColourId, raisedHi);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TooltipWindow::backgroundColourId, panelHi);
    setColour (juce::TooltipWindow::textColourId, text);
    setColour (juce::TooltipWindow::outlineColourId, stroke);
    setColour (juce::AlertWindow::backgroundColourId, panelHi);
    setColour (juce::AlertWindow::textColourId, text);
    setColour (juce::AlertWindow::outlineColourId, stroke);
    setColour (juce::TextButton::buttonColourId, raised);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, text);
    setDefaultSansSerifTypeface (Fonts::typeface (Weight::Regular));
}

juce::Typeface::Ptr AccordoLookAndFeel::getTypefaceForFont (const juce::Font& f)
{
    return Fonts::typeface (f.isBold() ? Weight::SemiBold : Weight::Regular);
}

juce::Font AccordoLookAndFeel::getComboBoxFont (juce::ComboBox&)          { return Fonts::get (13.0f, Weight::Medium); }
juce::Font AccordoLookAndFeel::getPopupMenuFont()                          { return Fonts::get (13.5f, Weight::Regular); }
juce::Font AccordoLookAndFeel::getLabelFont (juce::Label& l)               { return Fonts::get (juce::jmin (14.0f, (float) l.getHeight() * 0.7f), Weight::Medium); }
juce::Font AccordoLookAndFeel::getTextButtonFont (juce::TextButton&, int h) { return Fonts::get (juce::jmin (14.0f, (float) h * 0.45f), Weight::SemiBold); }

void AccordoLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                       int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) width, (float) height).reduced (0.5f);
    const bool hover = box.isMouseOver (true);
    g.setColour (hover ? colours::raisedHi : colours::raised);
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (box.hasKeyboardFocus (false) ? colours::violet.withAlpha (0.6f) : colours::stroke);
    g.drawRoundedRectangle (r, 7.0f, 1.0f);
    drawIcon (g, icons::chevronDown(), { (float) width - 22.0f, 0.0f, 16.0f, (float) height }, colours::textDim, 2.0f);
}

void AccordoLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

void AccordoLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (colours::panelHi);
    g.setColour (colours::stroke);
    g.drawRect (0, 0, width, height, 1);
}

void AccordoLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator,
                                            bool isActive, bool isHighlighted, bool isTicked, bool hasSubMenu,
                                            const juce::String& text, const juce::String& shortcut,
                                            const juce::Drawable* icon, const juce::Colour* textColour)
{
    if (isSeparator)
    {
        g.setColour (colours::stroke);
        g.fillRect (area.reduced (8, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }
    auto r = area.reduced (4, 1);
    if (isHighlighted && isActive)
    {
        g.setColour (colours::violet.withAlpha (0.22f));
        g.fillRoundedRectangle (r.toFloat(), 5.0f);
    }
    g.setColour (isActive ? colours::text : colours::textFaint);
    g.setFont (getPopupMenuFont());
    auto textArea = r.reduced (10, 0);
    if (isTicked)
    {
        g.setColour (colours::violet);
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ (float) r.getX() + 10.0f, (float) r.getCentreY() }));
        g.setColour (colours::text);
    }
    textArea.removeFromLeft (10);
    g.drawFittedText (text, textArea, juce::Justification::centredLeft, 1);
    juce::ignoreUnused (hasSubMenu, shortcut, icon, textColour);
}

void AccordoLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                               bool hover, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (down ? colours::raisedHi.brighter (0.1f) : (hover ? colours::raisedHi : colours::raised));
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (colours::stroke);
    g.drawRoundedRectangle (r, 7.0f, 1.0f);
}

void AccordoLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                                           float start, float end, juce::Slider& s)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = start + pos * (end - start);
    const float trackW = 3.0f;

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius - trackW, radius - trackW, 0.0f, start, end, true);
    g.setColour (colours::raisedHi);
    g.strokePath (track, juce::PathStrokeType (trackW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, radius - trackW, radius - trackW, 0.0f, start, angle, true);
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId, true);
    g.setColour (accent == juce::Colour() ? colours::violet : accent);
    g.strokePath (value, juce::PathStrokeType (trackW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (colours::panelHi);
    g.fillEllipse (juce::Rectangle<float> (radius * 1.25f, radius * 1.25f).withCentre (centre));
    juce::Path tick;
    tick.startNewSubPath (centre.getPointOnCircumference (radius * 0.18f, angle));
    tick.lineTo (centre.getPointOnCircumference (radius * 0.55f, angle));
    g.setColour (colours::text);
    g.strokePath (tick, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void AccordoLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                           float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    const auto track = juce::Rectangle<float> ((float) x, (float) y + height * 0.5f - 2.5f, (float) width, 5.0f);
    g.setColour (colours::raisedHi);
    g.fillRoundedRectangle (track, 2.5f);
    const auto accent = s.findColour (juce::Slider::trackColourId, true);
    g.setColour (accent == juce::Colour() ? colours::violet : accent);
    g.fillRoundedRectangle (track.withRight (sliderPos), 2.5f);
    g.setColour (colours::text);
    g.fillEllipse (juce::Rectangle<float> (13.0f, 13.0f).withCentre ({ sliderPos, track.getCentreY() }));
}

void AccordoLookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int width, int height,
                                        bool vertical, int thumbStart, int thumbSize, bool hover, bool)
{
    juce::Rectangle<float> thumb = vertical
        ? juce::Rectangle<float> ((float) x + width * 0.5f - 2.0f, (float) thumbStart, 4.0f, (float) thumbSize)
        : juce::Rectangle<float> ((float) thumbStart, (float) y + height * 0.5f - 2.0f, (float) thumbSize, 4.0f);
    g.setColour (hover ? colours::textFaint : colours::raisedHi);
    g.fillRoundedRectangle (thumb, 2.0f);
}

void AccordoLookAndFeel::fillTextEditorBackground (juce::Graphics& g, int width, int height, juce::TextEditor&)
{
    g.setColour (colours::raised);
    g.fillRoundedRectangle (0.0f, 0.0f, (float) width, (float) height, 7.0f);
}

void AccordoLookAndFeel::drawTextEditorOutline (juce::Graphics& g, int width, int height, juce::TextEditor& te)
{
    g.setColour (te.hasKeyboardFocus (true) ? colours::violet.withAlpha (0.7f) : colours::stroke);
    g.drawRoundedRectangle (0.5f, 0.5f, (float) width - 1.0f, (float) height - 1.0f, 7.0f, 1.0f);
}

juce::Label* AccordoLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (Fonts::get (12.0f, Weight::Medium));
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    return l;
}

// ==============================================================================
//  AccordoButton
// ==============================================================================
AccordoButton::AccordoButton (const juce::String& text, juce::Path i, Style s, juce::Colour a)
    : juce::Button (text), icon (std::move (i)), style (s), accent (a)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

int AccordoButton::getIdealWidth() const
{
    const auto f = Fonts::get (13.0f, Weight::SemiBold);
    int w = (int) textWidth (f, getButtonText()) + 24;
    if (! icon.isEmpty()) w += getButtonText().isEmpty() ? 8 : 22;
    return w;
}

void AccordoButton::paintButton (juce::Graphics& g, bool hover, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();
    const bool enabled = isEnabled();
    const float radius = style == Style::Tab ? 8.0f : r.getHeight() * 0.5f;

    juce::Colour fill, border, fg;
    switch (style)
    {
        case Style::Filled:
            fill = down ? accent.darker (0.2f) : (hover ? accent.brighter (0.12f) : accent);
            border = fill;
            fg = juce::Colours::white;
            break;
        case Style::Chip:
            fill = on ? accent.withAlpha (0.18f) : (hover ? colours::raisedHi : colours::raised);
            border = on ? accent.withAlpha (0.8f) : colours::stroke;
            fg = on ? accent.brighter (0.35f) : colours::textDim;
            break;
        case Style::Tab:
            fill = on ? colours::raised : (hover ? colours::panelHi : juce::Colours::transparentBlack);
            border = on ? colours::stroke : juce::Colours::transparentBlack;
            fg = on ? colours::text : colours::textDim;
            break;
        case Style::Ghost:
        default:
            fill = down ? colours::raisedHi : (hover ? colours::raised : colours::panelHi);
            border = colours::stroke;
            fg = colours::text;
            break;
    }
    if (! enabled) { fill = fill.withMultipliedAlpha (0.5f); fg = colours::textFaint; }

    g.setColour (fill);
    g.fillRoundedRectangle (r, radius);
    g.setColour (border);
    g.drawRoundedRectangle (r, radius, 1.0f);

    if (style == Style::Tab && on)
    {
        g.setColour (accent);
        g.fillRoundedRectangle (r.withTop (r.getBottom() - 3.0f).reduced (r.getWidth() * 0.3f, 0.0f), 1.5f);
    }

    const auto text = getButtonText();
    const auto font = Fonts::get (style == Style::Tab ? 13.5f : 13.0f, Weight::SemiBold);
    const float iconSize = juce::jmin (18.0f, r.getHeight() - 10.0f);
    const float tw = text.isEmpty() ? 0.0f : textWidth (font, text);
    const float total = (icon.isEmpty() ? 0.0f : iconSize) + (text.isEmpty() || icon.isEmpty() ? 0.0f : 7.0f) + tw;
    float x = r.getCentreX() - total * 0.5f;

    if (! icon.isEmpty())
    {
        drawIcon (g, icon, { x, r.getCentreY() - iconSize * 0.5f, iconSize, iconSize },
                  (style == Style::Tab && on) ? accent.brighter (0.3f) : fg, 1.9f, fillIcon);
        x += iconSize + 7.0f;
    }
    if (! text.isEmpty())
    {
        g.setColour (fg);
        g.setFont (font);
        g.drawText (text, juce::Rectangle<float> (x, r.getY(), tw + 2.0f, r.getHeight()), juce::Justification::centredLeft, false);
    }
}

// ==============================================================================
//  MiniKnob
// ==============================================================================
MiniKnob::MiniKnob (const juce::String& l) : label (l)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setPopupDisplayEnabled (true, true, nullptr);
    addAndMakeVisible (slider);
}

void MiniKnob::resized()
{
    auto r = getLocalBounds();
    slider.setBounds (r.removeFromLeft (r.getHeight()));
}

void MiniKnob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    r.removeFromLeft (r.getHeight() + 6);
    g.setFont (Fonts::get (10.5f, Weight::SemiBold));
    g.setColour (colours::textFaint);
    g.drawText (label.toUpperCase(), r.removeFromTop (r.getHeight() / 2), juce::Justification::bottomLeft);
    g.setFont (Fonts::get (12.5f, Weight::Medium));
    g.setColour (colours::text);
    g.drawText (slider.getTextFromValue (slider.getValue()), r, juce::Justification::topLeft);
}

// ==============================================================================
//  LabelledCombo
// ==============================================================================
LabelledCombo::LabelledCombo (const juce::String& l) : label (l)
{
    addAndMakeVisible (combo);
}

void LabelledCombo::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (16);
    combo.setBounds (r);
}

void LabelledCombo::paint (juce::Graphics& g)
{
    g.setFont (Fonts::get (10.5f, Weight::SemiBold));
    g.setColour (colours::textFaint);
    g.drawText (label.toUpperCase(), getLocalBounds().removeFromTop (14), juce::Justification::centredLeft);
}

// ==============================================================================
//  MidiDragHandle
// ==============================================================================
MidiDragHandle::MidiDragHandle (const juce::String& t, juce::Colour a) : text (t), accent (a)
{
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    setTooltip ("Drag into your DAW to drop a MIDI clip");
}

void MidiDragHandle::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool hover = isMouseOver();
    g.setColour (enabledLook ? (hover || dragging ? accent.withAlpha (0.22f) : accent.withAlpha (0.12f)) : colours::raised);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (enabledLook ? accent.withAlpha (hover ? 0.9f : 0.55f) : colours::stroke);
    const float dash[] = { 4.0f, 3.0f };
    juce::Path border;
    border.addRoundedRectangle (r, 8.0f);
    juce::Path dashed;
    juce::PathStrokeType (1.2f).createDashedStroke (dashed, border, dash, 2);
    g.fillPath (dashed);

    auto inner = r.reduced (10.0f, 0.0f);
    drawIcon (g, icons::grip(), inner.removeFromLeft (16.0f), enabledLook ? accent.brighter (0.3f) : colours::textFaint, 1.0f, true);
    inner.removeFromLeft (6.0f);
    g.setColour (enabledLook ? colours::text : colours::textFaint);
    g.setFont (Fonts::get (12.5f, Weight::SemiBold));
    g.drawText (text, inner, juce::Justification::centredLeft, true);
}

void MidiDragHandle::mouseDown (const juce::MouseEvent&) { dragging = false; }

void MidiDragHandle::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 5 || ! createFile) return;
    dragging = true;
    repaint();
    const auto file = createFile();
    if (file.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this,
                                                                    [safe = juce::Component::SafePointer<MidiDragHandle> (this)]
                                                                    {
                                                                        if (safe != nullptr) { safe->dragging = false; safe->repaint(); }
                                                                    });
}

void MidiDragHandle::mouseUp (const juce::MouseEvent&) { dragging = false; repaint(); }

// ==============================================================================
void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, float radius, juce::Colour fill, juce::Colour border)
{
    g.setColour (fill);
    g.fillRoundedRectangle (r, radius);
    g.setColour (border);
    g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
}

void drawSectionTitle (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& text, juce::Colour colour)
{
    g.setFont (Fonts::get (11.0f, Weight::Bold));
    g.setColour (colour);
    g.drawText (text.toUpperCase(), area, juce::Justification::centredLeft);
}

} // namespace accordo::ui
