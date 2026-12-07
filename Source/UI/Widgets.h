#pragma once
// ==============================================================================
//  Widgets — LookAndFeel Accordo + composants réutilisables
// ==============================================================================
#include "Theme.h"
#include <functional>

namespace accordo::ui
{
// ------------------------------------------------------------------ LookAndFeel
class AccordoLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AccordoLookAndFeel();

    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                            bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcutKeyText, const juce::Drawable* icon,
                            const juce::Colour* textColour) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool isMouseOverButton, bool isButtonDown) override;
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPosProportional,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float minSliderPos, float maxSliderPos, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int width, int height, bool isScrollbarVertical,
                        int thumbStartPosition, int thumbSize, bool isMouseOver, bool isMouseDown) override;
    void fillTextEditorBackground (juce::Graphics&, int width, int height, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int width, int height, juce::TextEditor&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
};

// ------------------------------------------------------------------ boutons
class AccordoButton : public juce::Button
{
public:
    enum class Style { Ghost, Filled, Chip, Tab };

    AccordoButton (const juce::String& text, juce::Path icon = {}, Style style = Style::Ghost,
                   juce::Colour accent = colours::violet);

    void setIcon (juce::Path newIcon)            { icon = std::move (newIcon); repaint(); }
    void setAccent (juce::Colour c)              { accent = c; repaint(); }
    void setFillIcon (bool shouldFill)           { fillIcon = shouldFill; repaint(); }
    int  getIdealWidth() const;

    void paintButton (juce::Graphics&, bool isHighlighted, bool isDown) override;

private:
    juce::Path icon;
    Style style;
    juce::Colour accent;
    bool fillIcon = false;
};

// ------------------------------------------------------------------ potentiomètre compact
class MiniKnob : public juce::Component
{
public:
    MiniKnob (const juce::String& label);
    juce::Slider slider;
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    juce::String label;
};

// ------------------------------------------------------------------ sélecteur avec étiquette
class LabelledCombo : public juce::Component
{
public:
    explicit LabelledCombo (const juce::String& label);
    juce::ComboBox combo;
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    juce::String label;
};

// ------------------------------------------------------------------ poignée "glisser le MIDI"
class MidiDragHandle : public juce::Component, public juce::SettableTooltipClient
{
public:
    MidiDragHandle (const juce::String& text, juce::Colour accent = colours::violet);

    std::function<juce::File()> createFile;   // fabrique le .mid au moment du glisser
    void setText (const juce::String& t) { text = t; repaint(); }
    void setEnabledLook (bool e)          { enabledLook = e; repaint(); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { repaint(); }

private:
    juce::String text;
    juce::Colour accent;
    bool dragging = false, enabledLook = true;
};

// ------------------------------------------------------------------ utilitaires de dessin
void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, float radius = 10.0f,
                juce::Colour fill = colours::panel, juce::Colour border = colours::stroke);
void drawSectionTitle (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& text,
                       juce::Colour colour = colours::textDim);

} // namespace accordo::ui
