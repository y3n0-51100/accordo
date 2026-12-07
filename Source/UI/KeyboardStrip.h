#pragma once
// ==============================================================================
//  KeyboardStrip — clavier de 7 octaves : zone de déclenchement, notes jouées
//  (entrée en blanc, sortie en couleur), jouable à la souris.
// ==============================================================================
#include "EditorHub.h"

namespace accordo::ui
{
class KeyboardStrip : public juce::Component
{
public:
    explicit KeyboardStrip (EditorHub& hub);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void updateLiveNotes();

    static constexpr int lowNote = 24, highNote = 107;   // C0 → B6

private:
    juce::Rectangle<float> keyRect (int note) const;
    int noteAt (juce::Point<float>) const;

    EditorHub& hub;
    int heldNote = -1;
    std::array<bool, 128> lastIn {}, lastOut {};
};
} // namespace accordo::ui
