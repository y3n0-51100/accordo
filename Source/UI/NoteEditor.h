#pragma once
// ==============================================================================
//  NoteEditor — édition note par note de l'accord sélectionné
//  Clic : ajouter / retirer une note · Glisser : déplacer une note
// ==============================================================================
#include "EditorHub.h"

namespace accordo::ui
{
class NoteEditor : public juce::Component
{
public:
    explicit NoteEditor (EditorHub& hub);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    static constexpr int lowNote = 36, highNote = 96;   // C1 → C6 (Ableton)

private:
    std::vector<int> notes() const;
    bool editable() const;
    void apply (std::function<std::vector<int> (std::vector<int>)> op);
    int noteAt (juce::Point<float> p) const;
    juce::Rectangle<float> keyRect (int note) const;
    void audition (int note, bool on);

    EditorHub& hub;
    juce::Rectangle<int> keyboardArea, headerArea;
    juce::OwnedArray<AccordoButton> actions;
    AccordoButton play { "Play", icons::play(), AccordoButton::Style::Ghost };
    int dragNote = -1, auditionNote = -1;
    bool dragMoved = false, wasExisting = false;
    std::vector<int> playingRaw;
};
} // namespace accordo::ui
