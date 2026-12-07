#pragma once
// ==============================================================================
//  Theme — couleurs, polices (Inter embarquée) et icônes vectorielles
// ==============================================================================
#include <juce_gui_basics/juce_gui_basics.h>
#include "Core/ChordModel.h"

namespace accordo::ui
{
namespace colours
{
    inline const juce::Colour bg        { 0xff0c0e13 };
    inline const juce::Colour panel     { 0xff131720 };
    inline const juce::Colour panelHi   { 0xff191e29 };
    inline const juce::Colour raised    { 0xff212735 };
    inline const juce::Colour raisedHi  { 0xff2a3142 };
    inline const juce::Colour stroke    { 0xff262c3a };
    inline const juce::Colour text      { 0xffedeff5 };
    inline const juce::Colour textDim   { 0xff8c95a9 };
    inline const juce::Colour textFaint { 0xff5a6276 };
    inline const juce::Colour violet    { 0xff8d6bff };
    inline const juce::Colour mint      { 0xff2fe0b0 };
    inline const juce::Colour amber     { 0xffffb547 };
    inline const juce::Colour pink      { 0xffff6fae };
    inline const juce::Colour cyan      { 0xff4cc9ff };
    inline const juce::Colour red       { 0xffff5d73 };
}

juce::Colour originColour (SlotOrigin origin);

enum class Weight { Regular, Medium, SemiBold, Bold };

struct Fonts
{
    static juce::Typeface::Ptr typeface (Weight w);
    static juce::Font get (float height, Weight w = Weight::Regular);
};

float textWidth (const juce::Font& font, const juce::String& text);

namespace icons
{
    juce::Path lock (bool closed);
    juce::Path dice();
    juce::Path undo();
    juce::Path redo();
    juce::Path grip();
    juce::Path play();
    juce::Path pedal();
    juce::Path save();
    juce::Path trash();
    juce::Path folder();
    juce::Path wave();
    juce::Path keys();
    juce::Path formula();
    juce::Path library();
    juce::Path record();
    juce::Path pencil();
    juce::Path gear();
    juce::Path plus();
    juce::Path chevronDown();
}

// Dessine une icône définie dans une grille 24×24
void drawIcon (juce::Graphics& g, const juce::Path& icon, juce::Rectangle<float> area,
               juce::Colour colour, float strokeWidth = 1.8f, bool fill = false);

// Logo Accordo (pile de trois barres arrondies)
void drawLogoMark (juce::Graphics& g, juce::Rectangle<float> area);

} // namespace accordo::ui
