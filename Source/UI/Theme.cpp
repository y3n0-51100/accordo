#include "Theme.h"
#include "AccordoAssets.h"

namespace accordo::ui
{
juce::Colour originColour (SlotOrigin o)
{
    switch (o)
    {
        case SlotOrigin::Written:   return colours::violet;
        case SlotOrigin::Generated: return colours::mint;
        case SlotOrigin::Edited:    return colours::pink;
        case SlotOrigin::Detected:  return colours::cyan;
        case SlotOrigin::Imported:  return colours::cyan;
        case SlotOrigin::Formula:   return colours::amber;
        case SlotOrigin::User:      return colours::violet.interpolatedWith (colours::pink, 0.5f);
        case SlotOrigin::Empty:
        default:                    return colours::textFaint;
    }
}

juce::Typeface::Ptr Fonts::typeface (Weight w)
{
    static juce::Typeface::Ptr regular  = juce::Typeface::createSystemTypefaceFor (AccordoAssets::InterRegular_otf,  AccordoAssets::InterRegular_otfSize);
    static juce::Typeface::Ptr medium   = juce::Typeface::createSystemTypefaceFor (AccordoAssets::InterMedium_otf,   AccordoAssets::InterMedium_otfSize);
    static juce::Typeface::Ptr semibold = juce::Typeface::createSystemTypefaceFor (AccordoAssets::InterSemiBold_otf, AccordoAssets::InterSemiBold_otfSize);
    static juce::Typeface::Ptr bold     = juce::Typeface::createSystemTypefaceFor (AccordoAssets::InterBold_otf,     AccordoAssets::InterBold_otfSize);
    switch (w)
    {
        case Weight::Medium:   return medium;
        case Weight::SemiBold: return semibold;
        case Weight::Bold:     return bold;
        case Weight::Regular:
        default:               return regular;
    }
}

juce::Font Fonts::get (float height, Weight w)
{
    return juce::Font (juce::FontOptions (typeface (w)).withHeight (height));
}

float textWidth (const juce::Font& font, const juce::String& text)
{
    return juce::GlyphArrangement::getStringWidth (font, text);
}

// ------------------------------------------------------------------------------
//  Icônes (grille 24×24, tracés au trait)
// ------------------------------------------------------------------------------
namespace icons
{
juce::Path lock (bool closed)
{
    juce::Path p;
    p.addRoundedRectangle (5.0f, 11.0f, 14.0f, 10.0f, 2.0f);
    if (closed)
    {
        p.startNewSubPath (8.0f, 11.0f);
        p.lineTo (8.0f, 8.0f);
        p.addCentredArc (12.0f, 8.0f, 4.0f, 4.0f, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, false);
        p.lineTo (16.0f, 11.0f);
    }
    else
    {
        p.startNewSubPath (8.0f, 11.0f);
        p.lineTo (8.0f, 7.0f);
        p.addCentredArc (12.0f, 7.0f, 4.0f, 4.0f, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, false);
        p.lineTo (16.0f, 8.5f);
    }
    return p;
}

juce::Path dice()
{
    juce::Path p;
    p.addRoundedRectangle (4.0f, 4.0f, 16.0f, 16.0f, 3.5f);
    for (auto pt : { juce::Point<float> { 8.5f, 8.5f }, { 15.5f, 15.5f }, { 12.0f, 12.0f }, { 15.5f, 8.5f }, { 8.5f, 15.5f } })
        p.addEllipse (pt.x - 1.1f, pt.y - 1.1f, 2.2f, 2.2f);
    return p;
}

juce::Path undo()
{
    juce::Path p;
    p.startNewSubPath (9.0f, 6.0f);
    p.lineTo (5.0f, 10.0f);
    p.lineTo (9.0f, 14.0f);
    p.startNewSubPath (5.0f, 10.0f);
    p.lineTo (14.0f, 10.0f);
    p.cubicTo (17.5f, 10.0f, 19.5f, 12.5f, 19.5f, 15.0f);
    p.cubicTo (19.5f, 17.5f, 17.5f, 19.0f, 14.0f, 19.0f);
    p.lineTo (11.0f, 19.0f);
    return p;
}

juce::Path redo()
{
    auto p = undo();
    p.applyTransform (juce::AffineTransform::scale (-1.0f, 1.0f).translated (24.0f, 0.0f));
    return p;
}

juce::Path grip()
{
    juce::Path p;
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 2; ++c)
            p.addEllipse (8.5f + c * 6.0f - 1.3f, 6.0f + r * 6.0f - 1.3f, 2.6f, 2.6f);
    return p;
}

juce::Path play()
{
    juce::Path p;
    p.addTriangle (8.0f, 5.5f, 8.0f, 18.5f, 19.0f, 12.0f);
    return p;
}

juce::Path pedal()
{
    juce::Path p;
    p.startNewSubPath (4.0f, 19.0f);
    p.lineTo (20.0f, 19.0f);
    p.startNewSubPath (7.0f, 15.0f);
    p.lineTo (17.0f, 15.0f);
    p.startNewSubPath (9.0f, 11.0f);
    p.lineTo (15.0f, 11.0f);
    p.startNewSubPath (12.0f, 4.0f);
    p.lineTo (12.0f, 19.0f);
    return p;
}

juce::Path save()
{
    juce::Path p;
    p.addRoundedRectangle (4.5f, 4.5f, 15.0f, 15.0f, 2.5f);
    p.startNewSubPath (8.0f, 4.5f);
    p.lineTo (8.0f, 9.0f);
    p.lineTo (15.0f, 9.0f);
    p.lineTo (15.0f, 4.5f);
    p.addRoundedRectangle (8.0f, 13.0f, 8.0f, 6.5f, 1.0f);
    return p;
}

juce::Path trash()
{
    juce::Path p;
    p.startNewSubPath (4.5f, 7.0f);
    p.lineTo (19.5f, 7.0f);
    p.startNewSubPath (9.5f, 7.0f);
    p.lineTo (10.0f, 4.5f);
    p.lineTo (14.0f, 4.5f);
    p.lineTo (14.5f, 7.0f);
    p.startNewSubPath (6.5f, 7.0f);
    p.lineTo (7.5f, 19.5f);
    p.lineTo (16.5f, 19.5f);
    p.lineTo (17.5f, 7.0f);
    return p;
}

juce::Path folder()
{
    juce::Path p;
    p.startNewSubPath (3.5f, 18.5f);
    p.lineTo (3.5f, 6.0f);
    p.lineTo (9.5f, 6.0f);
    p.lineTo (11.5f, 8.5f);
    p.lineTo (20.5f, 8.5f);
    p.lineTo (20.5f, 18.5f);
    p.closeSubPath();
    return p;
}

juce::Path wave()
{
    juce::Path p;
    const float heights[] = { 4.0f, 9.0f, 14.0f, 7.0f, 12.0f, 5.0f, 9.0f };
    for (int i = 0; i < 7; ++i)
    {
        const float x = 4.0f + i * 2.67f;
        p.startNewSubPath (x, 12.0f - heights[i] * 0.5f);
        p.lineTo (x, 12.0f + heights[i] * 0.5f);
    }
    return p;
}

juce::Path keys()
{
    juce::Path p;
    p.addRoundedRectangle (3.5f, 5.0f, 17.0f, 14.0f, 2.0f);
    for (float x : { 7.75f, 12.0f, 16.25f })
    {
        p.startNewSubPath (x, 5.0f);
        p.lineTo (x, 19.0f);
    }
    return p;
}

juce::Path formula()
{
    juce::Path p;
    p.startNewSubPath (6.0f, 18.0f);
    p.lineTo (18.0f, 18.0f);
    p.startNewSubPath (8.0f, 13.0f);
    p.lineTo (16.0f, 13.0f);
    p.startNewSubPath (10.0f, 8.0f);
    p.lineTo (14.0f, 8.0f);
    p.addEllipse (11.0f, 3.0f, 2.0f, 2.0f);
    return p;
}

juce::Path library()
{
    juce::Path p;
    p.addRoundedRectangle (4.0f, 5.0f, 4.0f, 14.0f, 1.0f);
    p.addRoundedRectangle (10.0f, 5.0f, 4.0f, 14.0f, 1.0f);
    p.startNewSubPath (16.0f, 6.0f);
    p.lineTo (20.0f, 5.0f);
    p.lineTo (21.0f, 18.0f);
    p.lineTo (17.0f, 19.0f);
    p.closeSubPath();
    return p;
}

juce::Path record()
{
    juce::Path p;
    p.addEllipse (6.0f, 6.0f, 12.0f, 12.0f);
    return p;
}

juce::Path pencil()
{
    juce::Path p;
    p.startNewSubPath (5.0f, 19.0f);
    p.lineTo (6.0f, 15.0f);
    p.lineTo (16.0f, 5.0f);
    p.lineTo (19.0f, 8.0f);
    p.lineTo (9.0f, 18.0f);
    p.closeSubPath();
    return p;
}

juce::Path gear()
{
    juce::Path p;
    p.addEllipse (9.0f, 9.0f, 6.0f, 6.0f);
    for (int i = 0; i < 8; ++i)
    {
        const float a = (float) i * juce::MathConstants<float>::twoPi / 8.0f;
        p.startNewSubPath (12.0f + std::cos (a) * 5.5f, 12.0f + std::sin (a) * 5.5f);
        p.lineTo (12.0f + std::cos (a) * 8.5f, 12.0f + std::sin (a) * 8.5f);
    }
    return p;
}

juce::Path plus()
{
    juce::Path p;
    p.startNewSubPath (12.0f, 5.0f); p.lineTo (12.0f, 19.0f);
    p.startNewSubPath (5.0f, 12.0f); p.lineTo (19.0f, 12.0f);
    return p;
}

juce::Path chevronDown()
{
    juce::Path p;
    p.startNewSubPath (7.0f, 10.0f);
    p.lineTo (12.0f, 15.0f);
    p.lineTo (17.0f, 10.0f);
    return p;
}
} // namespace icons

void drawIcon (juce::Graphics& g, const juce::Path& icon, juce::Rectangle<float> area,
               juce::Colour colour, float strokeWidth, bool fill)
{
    const float size = juce::jmin (area.getWidth(), area.getHeight());
    const auto box = area.withSizeKeepingCentre (size, size);
    const auto t = juce::AffineTransform::scale (size / 24.0f).translated (box.getX(), box.getY());
    auto p = icon;
    p.applyTransform (t);
    g.setColour (colour);
    if (fill) g.fillPath (p);
    else      g.strokePath (p, juce::PathStrokeType (strokeWidth * size / 24.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void drawLogoMark (juce::Graphics& g, juce::Rectangle<float> area)
{
    const float h = area.getHeight();
    const float barH = h * 0.22f;
    const float gap = (h - 3.0f * barH) * 0.5f;
    const float widths[] = { 0.62f, 0.86f, 1.0f };
    const juce::Colour cols[] = { colours::mint, colours::violet.brighter (0.2f), colours::violet };
    for (int i = 0; i < 3; ++i)
    {
        const float w = area.getWidth() * widths[i];
        juce::Rectangle<float> r (area.getX(), area.getY() + i * (barH + gap), w, barH);
        g.setColour (cols[i]);
        g.fillRoundedRectangle (r, barH * 0.5f);
    }
}

} // namespace accordo::ui
