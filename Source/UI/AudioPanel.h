#pragma once
// ==============================================================================
//  AudioPanel — déposer une boucle audio → accords détectés → MIDI
// ==============================================================================
#include "EditorHub.h"
#include "Core/AudioChordDetector.h"

namespace accordo::ui
{
class AudioPanel : public juce::Component,
                   private juce::ListBoxModel,
                   private juce::Timer
{
public:
    explicit AudioPanel (EditorHub& hub);
    ~AudioPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;

    void analyse (const juce::File& file, bool force);
    void setResult (std::shared_ptr<DetectionResult> result, bool loadIntoKeys);
    void setDragHover (bool h) { dragHover = h; repaint(); }

private:
    int getNumRows() override;
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
    void timerCallback() override;
    juce::Rectangle<int> dropZone() const;
    void browse();

    EditorHub& hub;
    juce::ThreadPool pool { 1 };
    std::atomic<float> progress { 0.0f };
    std::atomic<bool> busy { false };
    juce::File currentFile;
    std::shared_ptr<DetectionResult> result;
    bool dragHover = false;

    juce::ListBox list { "chords", this };
    juce::Slider bpm;
    AccordoButton browseButton { "Browse", icons::folder(), AccordoButton::Style::Ghost };
    AccordoButton sendToKeys { "Send to keys", icons::keys(), AccordoButton::Style::Ghost };
    AccordoButton forceButton { "Analyse anyway", {}, AccordoButton::Style::Chip, colours::amber };
    MidiDragHandle dragTimed { "Drag MIDI (loop timing)", colours::cyan };
    std::unique_ptr<juce::FileChooser> chooser;
};
} // namespace accordo::ui
