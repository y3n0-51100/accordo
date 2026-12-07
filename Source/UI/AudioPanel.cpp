#include "AudioPanel.h"
#include "PluginProcessor.h"
#include "Core/MidiFileIO.h"

namespace accordo::ui
{
AudioPanel::AudioPanel (EditorHub& h) : hub (h)
{
    list.setRowHeight (30);
    list.setOutlineThickness (0);
    addAndMakeVisible (list);

    bpm.setSliderStyle (juce::Slider::LinearHorizontal);
    bpm.setRange (60.0, 200.0, 0.1);
    bpm.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 22);
    bpm.setColour (juce::Slider::trackColourId, colours::cyan);
    bpm.setTooltip ("Tempo of the loop: used to place the chords in the MIDI clip");
    bpm.setValue (hub.getProcessor().detectionBpm > 0.0 ? hub.getProcessor().detectionBpm : hub.getProcessor().getHostBpm(),
                  juce::dontSendNotification);
    bpm.onValueChange = [this] { hub.getProcessor().detectionBpm = bpm.getValue(); };
    addAndMakeVisible (bpm);

    browseButton.onClick = [this] { browse(); };
    addAndMakeVisible (browseButton);

    sendToKeys.setTooltip ("Load the detected chords (in order of appearance) into the keys");
    sendToKeys.onClick = [this] { if (result != nullptr) setResult (result, true); };
    addChildComponent (sendToKeys);

    forceButton.onClick = [this] { if (currentFile.existsAsFile()) analyse (currentFile, true); };
    addChildComponent (forceButton);

    dragTimed.createFile = [this]() -> juce::File
    {
        if (result == nullptr || ! result->ok) return {};
        const double beatsPerSecond = bpm.getValue() / 60.0;
        std::vector<midiio::TimedChord> timed;
        for (auto& c : result->chords)
            timed.push_back ({ c.start * beatsPerSecond, (c.end - c.start) * beatsPerSecond, c.notes });
        auto& p = hub.getProcessor();
        return midiio::writeTimedChords (timed, bpm.getValue(), p.pedalNoteForExport(),
                                         "Accordo - " + currentFile.getFileNameWithoutExtension() + " chords");
    };
    addChildComponent (dragTimed);

    if (auto last = hub.getProcessor().lastDetection)
        setResult (last, false);
    startTimerHz (20);
}

AudioPanel::~AudioPanel()
{
    pool.removeAllJobs (true, 4000);
}

void AudioPanel::browse()
{
    chooser = std::make_unique<juce::FileChooser> ("Choose a chord loop", juce::File(), AudioChordDetector::supportedWildcard());
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              if (fc.getResult().existsAsFile()) analyse (fc.getResult(), false);
                          });
}

void AudioPanel::analyse (const juce::File& file, bool force)
{
    if (busy.load()) return;
    currentFile = file;
    busy = true;
    progress = 0.0f;
    result.reset();
    forceButton.setVisible (false);
    resized();
    repaint();

    pool.addJob ([this, file, force, safe = juce::Component::SafePointer<AudioPanel> (this)]
    {
        auto r = std::make_shared<DetectionResult> (AudioChordDetector::analyseFile (file, force, [this, safe] (float p)
        {
            if (safe == nullptr) return false;
            progress = p;
            return true;
        }));
        juce::MessageManager::callAsync ([safe, r]
        {
            if (safe == nullptr) return;
            safe->busy = false;
            safe->setResult (r, r->ok);
        });
    });
}

void AudioPanel::setResult (std::shared_ptr<DetectionResult> r, bool loadIntoKeys)
{
    result = r;
    hub.getProcessor().lastDetection = r;
    if (hub.getProcessor().detectionBpm > 0.0)
        bpm.setValue (hub.getProcessor().detectionBpm, juce::dontSendNotification);
    forceButton.setVisible (r != nullptr && r->looksLikeMelody && ! r->ok);

    if (r != nullptr && r->ok && loadIntoKeys)
    {
        const auto distinct = r->distinctChords();
        hub.getProcessor().model.loadChords (distinct, SlotOrigin::Detected, r->keyRoot, r->scale,
                                             juce::File (r->fileName).getFileNameWithoutExtension(), true);
        hub.selectSlot (0);
        hub.showToast (juce::String ((int) r->chords.size()) + " chords detected, "
                       + juce::String ((int) distinct.size()) + " different chords on the keys", colours::cyan);
    }
    list.updateContent();
    resized();
    repaint();
}

int AudioPanel::getNumRows() { return result != nullptr && result->ok ? (int) result->chords.size() : 0; }

void AudioPanel::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool)
{
    if (result == nullptr || row < 0 || row >= (int) result->chords.size()) return;
    const auto& c = result->chords[(size_t) row];
    auto r = juce::Rectangle<float> (0, 0, (float) width, (float) height).reduced (0.0f, 2.0f);

    auto fmt = [] (double s) { return juce::String ((int) s / 60) + ":" + juce::String (std::fmod (s, 60.0), 1).paddedLeft ('0', 4); };
    g.setFont (Fonts::get (11.5f, Weight::Medium));
    g.setColour (colours::textFaint);
    g.drawText (fmt (c.start), r.removeFromLeft (52.0f), juce::Justification::centredLeft);

    // Barre proportionnelle à la durée
    const double maxDur = 8.0;
    auto bar = r.removeFromRight (70.0f).withSizeKeepingCentre (70.0f, 6.0f);
    g.setColour (colours::raised);
    g.fillRoundedRectangle (bar, 3.0f);
    g.setColour (colours::cyan.withAlpha (0.4f + 0.6f * c.confidence));
    g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * (float) juce::jlimit (0.06, 1.0, (c.end - c.start) / maxDur)), 3.0f);

    g.setFont (Fonts::get (13.5f, Weight::SemiBold));
    g.setColour (colours::text);
    g.drawText (c.name, r, juce::Justification::centredLeft);
}

juce::Rectangle<int> AudioPanel::dropZone() const
{
    auto r = getLocalBounds().reduced (12, 14);
    r.removeFromTop (26);
    return r.removeFromTop (result != nullptr && result->ok ? 92 : 168);
}

void AudioPanel::mouseUp (const juce::MouseEvent& e)
{
    if (dropZone().contains (e.getPosition()) && ! busy.load()) browse();
}

void AudioPanel::timerCallback()
{
    if (busy.load()) repaint();
}

void AudioPanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat(), 12.0f);
    auto r = getLocalBounds().reduced (16, 14);
    drawSectionTitle (g, r.removeFromTop (18), "Audio to MIDI", colours::cyan);

    // Zone de dépôt
    const auto zone = dropZone().toFloat();
    g.setColour (dragHover ? colours::cyan.withAlpha (0.16f) : colours::bg.withAlpha (0.5f));
    g.fillRoundedRectangle (zone, 10.0f);
    juce::Path border, dashed;
    border.addRoundedRectangle (zone.reduced (0.5f), 10.0f);
    const float dash[] = { 6.0f, 4.0f };
    juce::PathStrokeType (1.3f).createDashedStroke (dashed, border, dash, 2);
    g.setColour (dragHover ? colours::cyan : colours::cyan.withAlpha (0.45f));
    g.fillPath (dashed);

    const bool compact = result != nullptr && result->ok;
    auto inner = zone.reduced (12.0f, 10.0f);
    if (! compact)
    {
        drawIcon (g, icons::wave(), inner.removeFromTop (44.0f).withSizeKeepingCentre (40.0f, 40.0f), colours::cyan, 2.2f);
        g.setFont (Fonts::get (14.0f, Weight::SemiBold));
        g.setColour (colours::text);
        g.drawText ("Drop a chord loop here", inner.removeFromTop (22.0f), juce::Justification::centred);
        g.setFont (Fonts::get (11.5f));
        g.setColour (colours::textDim);
        g.drawText ("WAV, AIFF, MP3, M4A, FLAC  ·  up to 5 min", inner.removeFromTop (18.0f), juce::Justification::centred);
        g.setColour (colours::textFaint);
        g.drawText ("Analysed on your computer. Nothing is uploaded.", inner.removeFromTop (18.0f), juce::Justification::centred);
    }
    else
    {
        drawIcon (g, icons::wave(), inner.removeFromLeft (30.0f), colours::cyan, 2.0f);
        inner.removeFromLeft (8.0f);
        g.setFont (Fonts::get (13.0f, Weight::SemiBold));
        g.setColour (colours::text);
        g.drawText (result->fileName, inner.removeFromTop (inner.getHeight() * 0.5f), juce::Justification::bottomLeft, true);
        g.setFont (Fonts::get (11.5f));
        g.setColour (colours::textDim);
        g.drawText (keyName (result->keyRoot, result->scale) + "  ·  " + juce::String (result->duration, 1) + " s  ·  drop another",
                    inner, juce::Justification::topLeft, true);
    }

    // Etat
    auto status = r.withTop ((int) zone.getBottom() + 10).withHeight (40);
    if (busy.load())
    {
        auto bar = status.toFloat().withHeight (6.0f).translated (0.0f, 22.0f);
        g.setColour (colours::raised);
        g.fillRoundedRectangle (bar, 3.0f);
        g.setColour (colours::cyan);
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * progress.load()), 3.0f);
        g.setFont (Fonts::get (12.5f, Weight::Medium));
        g.setColour (colours::text);
        g.drawText ("Listening for chords…  " + juce::String (juce::roundToInt (progress.load() * 100.0f)) + " %",
                    status.removeFromTop (18), juce::Justification::centredLeft);
    }
    else if (result != nullptr && ! result->ok)
    {
        auto box = status.withHeight (result->looksLikeMelody ? 92 : 56).toFloat();
        const auto col = result->looksLikeMelody ? colours::amber : colours::red;
        g.setColour (col.withAlpha (0.12f));
        g.fillRoundedRectangle (box, 8.0f);
        g.setColour (col);
        g.setFont (Fonts::get (12.5f, Weight::Medium));
        g.drawFittedText (result->error, box.reduced (12.0f, 8.0f).toNearestInt().withTrimmedBottom (result->looksLikeMelody ? 36 : 0),
                          juce::Justification::topLeft, 3);
    }
    else if (result != nullptr && result->ok)
    {
        g.setFont (Fonts::get (11.0f, Weight::Bold));
        g.setColour (colours::textDim);
        g.drawText (juce::String ((int) result->chords.size()) + " CHORDS DETECTED", status.removeFromTop (18), juce::Justification::centredLeft);
        g.setFont (Fonts::get (10.5f, Weight::SemiBold));
        g.setColour (colours::textFaint);
        g.drawText ("LOOP TEMPO (BPM)", bpm.getBounds().translated (0, -15).withHeight (14), juce::Justification::centredLeft);
    }
}

void AudioPanel::resized()
{
    auto r = getLocalBounds().reduced (12, 14);
    const auto zone = dropZone();
    browseButton.setBounds (zone.getRight() - 92, zone.getY() + 8, 84, 28);
    browseButton.setVisible (result == nullptr || ! result->ok);

    const bool ok = result != nullptr && result->ok;
    list.setVisible (ok);
    sendToKeys.setVisible (ok);
    dragTimed.setVisible (ok);
    bpm.setVisible (ok);

    auto rest = r.withTop (zone.getBottom() + 10);
    if (forceButton.isVisible())
        forceButton.setBounds (rest.getX() + 12, rest.getY() + 56, forceButton.getIdealWidth(), 28);

    if (ok)
    {
        rest.removeFromTop (22);
        auto bottom = rest.removeFromBottom (36);
        dragTimed.setBounds (bottom);
        rest.removeFromBottom (8);
        sendToKeys.setBounds (rest.removeFromBottom (32));
        rest.removeFromBottom (24);
        bpm.setBounds (rest.removeFromBottom (24));
        rest.removeFromBottom (26);
        list.setBounds (rest);
    }
}
} // namespace accordo::ui
