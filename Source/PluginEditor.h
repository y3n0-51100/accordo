#pragma once
// ==============================================================================
//  AccordoAudioProcessorEditor — fenêtre du plugin
// ==============================================================================
#include "PluginProcessor.h"
#include "UI/HeaderBar.h"
#include "UI/Toolbar.h"
#include "UI/PadGrid.h"
#include "UI/NoteEditor.h"
#include "UI/FooterBar.h"
#include "UI/BrowserPanel.h"
#include "UI/FormulaPanel.h"
#include "UI/MyChordsPanel.h"
#include "UI/AudioPanel.h"

class AccordoAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    public juce::DragAndDropContainer,
                                    public juce::FileDragAndDropTarget,
                                    public accordo::ui::EditorHub,
                                    private juce::ChangeListener,
                                    private juce::Timer,
                                    private juce::AudioProcessorValueTreeState::Listener,
                                    private juce::AsyncUpdater
{
public:
    explicit AccordoAudioProcessorEditor (AccordoAudioProcessor&);
    ~AccordoAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    // Fichiers déposés sur le plugin
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override;
    void fileDragExit (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray& files, int, int) override;

    // Un pad glissé hors du plugin devient un fichier MIDI
    bool shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails&,
                                               juce::StringArray& files, bool& canMoveFiles) override;

    // EditorHub
    AccordoAudioProcessor& getProcessor() override { return proc; }
    void setTab (int tab) override;
    int  getTab() const override { return proc.uiTab; }
    void selectSlot (int slot) override;
    int  getSelectedSlot() const override { return proc.selectedSlot; }
    void showToast (const juce::String& message, juce::Colour accent) override;
    void openFile (const juce::File& file) override;
    double getChordLengthBeats() const override;

    // Accès pour l'outil de captures d'écran
    accordo::ui::AudioPanel& getAudioPanel() { return *audioPanel; }

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    void parameterChanged (const juce::String&, float) override;
    void handleAsyncUpdate() override;
    void refreshAll();

    AccordoAudioProcessor& proc;
    accordo::ui::AccordoLookAndFeel lnf;

    std::unique_ptr<accordo::ui::HeaderBar> header;
    std::unique_ptr<accordo::ui::Toolbar> toolbar;
    std::unique_ptr<accordo::ui::PadGrid> pads;
    std::unique_ptr<accordo::ui::NoteEditor> noteEditor;
    std::unique_ptr<accordo::ui::FooterBar> footer;
    std::unique_ptr<accordo::ui::BrowserPanel> browserPanel;
    std::unique_ptr<accordo::ui::FormulaPanel> formulaPanel;
    std::unique_ptr<accordo::ui::MyChordsPanel> myChordsPanel;
    std::unique_ptr<accordo::ui::AudioPanel> audioPanel;
    juce::TooltipWindow tooltips { this, 700 };

    juce::String toastText;
    juce::Colour toastColour;
    juce::uint32 toastStart = 0;
    int takeVersionSeen = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AccordoAudioProcessorEditor)
};
