#pragma once
// ==============================================================================
//  PadGrid — les 12 touches-accords (jouer, verrouiller, reroll, réordonner,
//  glisser un accord seul vers le DAW)
// ==============================================================================
#include "EditorHub.h"

namespace accordo::ui
{
class ChordPad : public juce::Component, public juce::DragAndDropTarget
{
public:
    ChordPad (EditorHub& hub, int index);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override { dropHover = true; repaint(); }
    void itemDragExit (const SourceDetails&) override  { dropHover = false; repaint(); }
    void itemDropped (const SourceDetails&) override;

    void setPlaying (bool shouldShowPlaying);

private:
    juce::Rectangle<float> lockArea() const;
    juce::Rectangle<float> diceArea() const;
    std::vector<int> currentNotes() const;
    void stopSound();

    EditorHub& hub;
    const int index;
    bool playingLook = false, soundOn = false, dragStarted = false, dropHover = false;
    int hoverZone = 0;   // 0 corps, 1 cadenas, 2 dé
};

class PadGrid : public juce::Component
{
public:
    explicit PadGrid (EditorHub& hub);
    void resized() override;
    void refresh();
    void setActiveMask (juce::uint32 mask);

private:
    juce::OwnedArray<ChordPad> pads;
};
} // namespace accordo::ui
