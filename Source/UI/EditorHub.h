#pragma once
// ==============================================================================
//  EditorHub — interface partagée entre l'éditeur et ses panneaux
// ==============================================================================
#include "Widgets.h"

class AccordoAudioProcessor;

namespace accordo::ui
{
enum Tab : int { TabProgressions = 0, TabFormula, TabMyChords, TabAudio, NumTabs };

class EditorHub
{
public:
    virtual ~EditorHub() = default;
    virtual AccordoAudioProcessor& getProcessor() = 0;
    virtual void setTab (int tab) = 0;
    virtual int  getTab() const = 0;
    virtual void selectSlot (int slot) = 0;
    virtual int  getSelectedSlot() const = 0;
    virtual void showToast (const juce::String& message, juce::Colour accent = colours::violet) = 0;
    virtual void openFile (const juce::File& file) = 0;     // audio, .mid ou .accordo
    virtual double getChordLengthBeats() const = 0;
};

} // namespace accordo::ui
