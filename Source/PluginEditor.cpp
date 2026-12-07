#include "PluginEditor.h"
#include "Core/MidiFileIO.h"
#include "Core/UserLibrary.h"

using namespace accordo;
using namespace accordo::ui;

static const char* kWatchedParams[] = { ParamIDs::fNotes, ParamIDs::fStack, ParamIDs::fVoicing, ParamIDs::fInversion,
                                        ParamIDs::fBass, ParamIDs::fOctave, ParamIDs::zone, ParamIDs::mapping,
                                        ParamIDs::octave, ParamIDs::mode, ParamIDs::pedal };

AccordoAudioProcessorEditor::AccordoAudioProcessorEditor (AccordoAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    header        = std::make_unique<HeaderBar> (*this);
    toolbar       = std::make_unique<Toolbar> (*this);
    pads          = std::make_unique<PadGrid> (*this);
    noteEditor    = std::make_unique<NoteEditor> (*this);
    footer        = std::make_unique<FooterBar> (*this);
    browserPanel  = std::make_unique<BrowserPanel> (*this);
    formulaPanel  = std::make_unique<FormulaPanel> (*this);
    myChordsPanel = std::make_unique<MyChordsPanel> (*this);
    audioPanel    = std::make_unique<AudioPanel> (*this);

    for (juce::Component* c : std::initializer_list<juce::Component*> { header.get(), toolbar.get(), pads.get(), noteEditor.get(),
                                                                         footer.get() })
        addAndMakeVisible (c);
    for (juce::Component* c : std::initializer_list<juce::Component*> { browserPanel.get(), formulaPanel.get(), myChordsPanel.get(),
                                                                         audioPanel.get() })
        addChildComponent (c);

    proc.model.addChangeListener (this);
    for (auto* id : kWatchedParams) proc.params.addParameterListener (id, this);

    setWantsKeyboardFocus (true);
    setSize (1120, 720);
    setTab (proc.uiTab);
    startTimerHz (30);
}

AccordoAudioProcessorEditor::~AccordoAudioProcessorEditor()
{
    for (auto* id : kWatchedParams) proc.params.removeParameterListener (id, this);
    proc.model.removeChangeListener (this);
    setLookAndFeel (nullptr);
}

// ==============================================================================
void AccordoAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (colours::bg);
}

void AccordoAudioProcessorEditor::paintOverChildren (juce::Graphics& g)
{
    if (toastText.isEmpty()) return;
    const auto elapsed = juce::Time::getMillisecondCounter() - toastStart;
    const float alpha = elapsed < 2200 ? 1.0f : juce::jmax (0.0f, 1.0f - (float) (elapsed - 2200) / 500.0f);
    if (alpha <= 0.0f) return;

    const auto font = Fonts::get (13.0f, Weight::SemiBold);
    const float w = textWidth (font, toastText) + 44.0f;
    auto r = juce::Rectangle<float> (w, 36.0f).withCentre ({ (float) pads->getBounds().getCentreX(), (float) footer->getY() - 30.0f });
    g.setColour (colours::panelHi.withAlpha (0.97f * alpha));
    g.fillRoundedRectangle (r, 18.0f);
    g.setColour (toastColour.withAlpha (alpha));
    g.drawRoundedRectangle (r.reduced (0.5f), 18.0f, 1.2f);
    g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre ({ r.getX() + 18.0f, r.getCentreY() }));
    g.setColour (colours::text.withAlpha (alpha));
    g.setFont (font);
    g.drawText (toastText, r.withTrimmedLeft (30.0f).withTrimmedRight (12.0f), juce::Justification::centredLeft);
}

void AccordoAudioProcessorEditor::resized()
{
    auto r = getLocalBounds();
    header->setBounds (r.removeFromTop (60));
    footer->setBounds (r.removeFromBottom (122));
    r.reduce (16, 12);

    const auto side = r.removeFromLeft (284);
    for (juce::Component* c : std::initializer_list<juce::Component*> { browserPanel.get(), formulaPanel.get(), myChordsPanel.get(),
                                                                         audioPanel.get() })
        c->setBounds (side);
    r.removeFromLeft (16);

    toolbar->setBounds (r.removeFromTop (46));
    r.removeFromTop (12);
    pads->setBounds (r.removeFromTop (218));
    r.removeFromTop (12);
    noteEditor->setBounds (r);
}

bool AccordoAudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    if (key.getModifiers().isCommandDown() && key.getKeyCode() == 'Z')
    {
        if (key.getModifiers().isShiftDown()) proc.model.redo();
        else                                  proc.model.undo();
        return true;
    }
    return false;
}

// ==============================================================================
//  EditorHub
// ==============================================================================
void AccordoAudioProcessorEditor::setTab (int tab)
{
    tab = juce::jlimit (0, (int) NumTabs - 1, tab);
    proc.uiTab = tab;
    if (auto* mode = proc.params.getParameter (ParamIDs::mode))
        mode->setValueNotifyingHost (tab == TabFormula ? 1.0f : 0.0f);

    browserPanel->setVisible (tab == TabProgressions);
    formulaPanel->setVisible (tab == TabFormula);
    myChordsPanel->setVisible (tab == TabMyChords);
    audioPanel->setVisible (tab == TabAudio);
    refreshAll();
}

void AccordoAudioProcessorEditor::selectSlot (int slot)
{
    proc.selectedSlot = juce::jlimit (0, kNumSlots - 1, slot);
    pads->refresh();
    noteEditor->refresh();
}

void AccordoAudioProcessorEditor::showToast (const juce::String& message, juce::Colour accent)
{
    toastText = message;
    toastColour = accent;
    toastStart = juce::Time::getMillisecondCounter();
    repaint();
}

double AccordoAudioProcessorEditor::getChordLengthBeats() const
{
    static const double lengths[] = { 1.0, 2.0, 4.0, 8.0 };
    return lengths[juce::jlimit (0, 3, proc.chordLengthIndex)];
}

void AccordoAudioProcessorEditor::openFile (const juce::File& file)
{
    const auto ext = file.getFileExtension().toLowerCase();
    if (AudioChordDetector::isSupportedAudioFile (file))
    {
        setTab (TabAudio);
        audioPanel->analyse (file, false);
    }
    else if (ext == ".mid" || ext == ".midi")
    {
        const auto r = midiio::importChords (file);
        if (! r.ok) { showToast (r.error, colours::red); return; }
        proc.model.loadChords (r.chords, SlotOrigin::Imported, r.keyRoot, r.scale, file.getFileNameWithoutExtension(), true);
        selectSlot (0);
        if (getTab() == TabFormula || getTab() == TabAudio) setTab (TabProgressions);
        showToast (r.totalFound > kNumSlots ? "Loaded the first 12 of " + juce::String (r.totalFound) + " chords"
                                            : "Loaded " + juce::String ((int) r.chords.size()) + " chords from the MIDI clip",
                   colours::cyan);
    }
    else if (ext == ".accordo")
    {
        if (UserLibrary::load (proc.model, file)) showToast ("Loaded " + file.getFileNameWithoutExtension(), colours::pink);
        else                                      showToast ("This file is not an Accordo set", colours::red);
    }
}

// ==============================================================================
//  Glisser-déposer
// ==============================================================================
bool AccordoAudioProcessorEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
    {
        const juce::File file (f);
        const auto ext = file.getFileExtension().toLowerCase();
        if (AudioChordDetector::isSupportedAudioFile (file) || ext == ".mid" || ext == ".midi" || ext == ".accordo")
            return true;
    }
    return false;
}

void AccordoAudioProcessorEditor::fileDragEnter (const juce::StringArray& files, int, int)
{
    if (! files.isEmpty() && AudioChordDetector::isSupportedAudioFile (juce::File (files[0])))
    {
        setTab (TabAudio);
        audioPanel->setDragHover (true);
    }
}

void AccordoAudioProcessorEditor::fileDragExit (const juce::StringArray&)
{
    audioPanel->setDragHover (false);
}

void AccordoAudioProcessorEditor::filesDropped (const juce::StringArray& files, int, int)
{
    audioPanel->setDragHover (false);
    if (! files.isEmpty()) openFile (juce::File (files[0]));
}

bool AccordoAudioProcessorEditor::shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails& d,
                                                                         juce::StringArray& files, bool& canMoveFiles)
{
    const auto desc = d.description.toString();
    if (! desc.startsWith ("pad:")) return false;
    const int slot = desc.fromFirstOccurrenceOf ("pad:", false, false).getIntValue();
    const auto chord = proc.chordForSlotPreview (slot);
    if (chord.empty()) return false;
    const auto name = "Accordo - " + nameChord (chord, proc.model.usesFlats()).symbol.replace ("/", " over ");
    const auto file = midiio::writeChordSequence ({ chord }, getChordLengthBeats(), proc.getHostBpm(), proc.pedalNoteForExport(), name);
    if (! file.existsAsFile()) return false;
    files.add (file.getFullPathName());
    canMoveFiles = false;
    return true;
}

// ==============================================================================
//  Rafraîchissements
// ==============================================================================
void AccordoAudioProcessorEditor::refreshAll()
{
    header->updateTabs();
    toolbar->refresh();
    pads->refresh();
    noteEditor->refresh();
    browserPanel->refresh();
    footer->keyboard.repaint();
    formulaPanel->repaint();
    repaint();
}

void AccordoAudioProcessorEditor::changeListenerCallback (juce::ChangeBroadcaster*) { refreshAll(); }

void AccordoAudioProcessorEditor::parameterChanged (const juce::String&, float) { triggerAsyncUpdate(); }

void AccordoAudioProcessorEditor::handleAsyncUpdate()
{
    pads->refresh();
    noteEditor->refresh();
    footer->keyboard.repaint();
    formulaPanel->repaint();
}

void AccordoAudioProcessorEditor::timerCallback()
{
    footer->keyboard.updateLiveNotes();
    pads->setActiveMask (proc.getActiveSlotMask());

    if (proc.take.getVersion() != takeVersionSeen)
    {
        takeVersionSeen = proc.take.getVersion();
        footer->refreshTake();
    }
    if (toastText.isNotEmpty())
    {
        if (juce::Time::getMillisecondCounter() - toastStart > 2800) toastText.clear();
        repaint (pads->getBounds().getCentreX() - 320, footer->getY() - 56, 640, 52);
    }
}
