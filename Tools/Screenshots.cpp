// ==============================================================================
//  Génère les captures d'écran du guide (rendu hors écran de l'éditeur, 2x)
//  Usage : AccordoShots <dossier_sortie>
// ==============================================================================
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Core/MidiFileIO.h"
#include "Core/UserLibrary.h"
#include <iostream>

using namespace accordo;

static juce::File outDir;

static void pump (int ms)
{
    juce::MessageManager::getInstance()->runDispatchLoopUntil (ms);
}

static void runAudio (AccordoAudioProcessor& p, int blocks = 4)
{
    juce::AudioBuffer<float> buf (2, 512);
    for (int i = 0; i < blocks; ++i)
    {
        juce::MidiBuffer midi;
        p.processBlock (buf, midi);
    }
}

static void shot (juce::Component& c, const juce::String& name)
{
    pump (120);
    auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f);
    auto f = outDir.getChildFile (name + ".png");
    f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat png;
    png.writeImageToStream (img, os);
    std::cout << "  " << f.getFileName() << "\n";
}

static const Preset& presetNamed (const juce::String& n)
{
    for (auto& p : getFactoryPresets()) if (p.name == n) return p;
    return getFactoryPresets().front();
}

static void hold (AccordoAudioProcessor& p, int slot, bool on)
{
    p.sendVirtualNote (p.slotToNote (slot), 100, on);
    runAudio (p);
}

static void addTone (juce::AudioBuffer<float>& b, double sr, int note, double t0, double t1, float amp)
{
    const double f = 440.0 * std::pow (2.0, (note - 69) / 12.0);
    const int s0 = (int) (t0 * sr), s1 = std::min (b.getNumSamples(), (int) (t1 * sr));
    for (int i = s0; i < s1; ++i)
    {
        const double t = (i - s0) / sr;
        const double env = std::min (1.0, t / 0.05) * std::min (1.0, (t1 - t0 - t) / 0.05);
        double v = 0.0;
        for (int h = 1; h <= 16; ++h) v += std::sin (juce::MathConstants<double>::twoPi * f * h * t * (1.0 + 0.0004 * h)) / h;
        for (int ch = 0; ch < b.getNumChannels(); ++ch) b.getWritePointer (ch)[i] += (float) (v * env * amp);
    }
}

static juce::File makeLoop (const juce::String& name, const std::vector<const char*>& chords, double chordSecs, bool melody)
{
    const double sr = 44100.0;
    juce::AudioBuffer<float> buf (2, melody ? (int) (sr * 8.5) : (int) (sr * chordSecs * (double) chords.size() * 2));
    buf.clear();
    if (melody)
    {
        const int line[] = { 69, 72, 74, 76, 74, 72, 71, 69, 67, 69, 72, 76, 77, 76, 74, 72 };
        for (int i = 0; i < 16; ++i) addTone (buf, sr, line[i], i * 0.5, i * 0.5 + 0.45, 0.25f);
    }
    else
    {
        std::vector<ChordSpec> specs;
        for (auto* c : chords) { ChordSpec s; parseChordSymbol (c, s); specs.push_back (s); }
        const auto voiced = voiceProgression (specs, VoicingStyle::Close);
        for (int rep = 0; rep < 2; ++rep)
            for (size_t i = 0; i < voiced.size(); ++i)
                for (auto n : voiced[i])
                    addTone (buf, sr, n, (rep * (double) voiced.size() + (double) i) * chordSecs,
                             (rep * (double) voiced.size() + (double) i + 1) * chordSecs, n < 52 ? 0.12f : 0.07f);
    }
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (name + ".wav");
    f.deleteFile();
    juce::WavAudioFormat fmt;
    std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (new juce::FileOutputStream (f), sr, 2, 24, {}, 0));
    w->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
    return f;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    outDir = juce::File (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();

    AccordoAudioProcessor proc;
    proc.prepareToPlay (48000.0, 512);
    std::unique_ptr<AccordoAudioProcessorEditor> ed (dynamic_cast<AccordoAudioProcessorEditor*> (proc.createEditor()));
    ed->setVisible (true);
    pump (200);

    // Positions des zones (pour les schémas annotés du guide)
    {
        juce::String json = "{\n";
        for (int i = 0; i < ed->getNumChildComponents(); ++i)
        {
            auto* c = ed->getChildComponent (i);
            if (! c->isVisible()) continue;
            auto b = c->getBounds();
            json << "  \"" << typeid (*c).name() << "\": [" << b.getX() << ", " << b.getY() << ", " << b.getWidth() << ", " << b.getHeight() << "],\n";
        }
        json = json.trimCharactersAtEnd (",\n") + "\n}\n";
        outDir.getChildFile ("layout.json").replaceWithText (json);
    }

    // 1. Progressions
    ed->setTab (ui::TabProgressions);
    proc.model.loadPreset (presetNamed ("Cloud Nine"));
    ed->selectSlot (2);
    hold (proc, 1, true);
    shot (*ed, "01_progressions");
    hold (proc, 1, false);

    // 2. Reroll + verrous
    proc.model.loadPreset (presetNamed ("Underground Soul"));
    proc.model.toggleLock (0);
    proc.model.toggleLock (1);
    proc.model.toggleLock (3);
    proc.model.setOutside (true);
    proc.model.rerollAll();
    ed->selectSlot (6);
    shot (*ed, "02_reroll_locks");
    proc.model.setOutside (false);

    // 3. Pedal
    proc.model.loadPreset (presetNamed ("Skyline Rise"));
    proc.params.getParameter (ParamIDs::pedal)->setValueNotifyingHost (1.0f);
    ed->selectSlot (1);
    hold (proc, 1, true);
    shot (*ed, "03_pedal_on");
    hold (proc, 1, false);
    proc.params.getParameter (ParamIDs::pedal)->setValueNotifyingHost (0.0f);
    hold (proc, 1, true);
    shot (*ed, "03_pedal_off");
    hold (proc, 1, false);

    // 4. Formula : Do majeur, 4 notes en tierces, drop 2 + basse
    proc.model.setKey (0, Major);
    auto setParam = [&proc] (const char* id, float plain)
    {
        auto* p = proc.params.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (plain));
    };
    setParam (ParamIDs::fNotes, 4.0f);
    setParam (ParamIDs::fVoicing, 1.0f);
    setParam (ParamIDs::fBass, 1.0f);
    ed->setTab (ui::TabFormula);
    ed->selectSlot (4);
    hold (proc, 4, true);
    shot (*ed, "04_formula");
    hold (proc, 4, false);

    // 5. My Chords
    ed->setTab (ui::TabProgressions);
    for (auto* n : { "Velvet Club", "Palm Drive", "Rainy Window" })
    {
        proc.model.loadPreset (presetNamed (n));
        UserLibrary::save (proc.model, juce::String ("Cours 3 - ") + n);
    }
    proc.model.loadPreset (presetNamed ("Palm Drive"));
    proc.model.setSlotNotes (5, invertUp (proc.model.getSlot (5).notes));
    proc.model.setSlotNotes (7, transposeNotes (proc.model.getSlot (7).notes, 2));
    ed->setTab (ui::TabMyChords);
    ed->selectSlot (5);
    shot (*ed, "05_my_chords");

    // 6. Note editor (accord retouché)
    ed->setTab (ui::TabProgressions);
    ed->selectSlot (5);
    shot (*ed, "06_note_editor");

    // 7. Audio → MIDI
    const auto loop = makeLoop ("Deep Pad Loop 122bpm", { "Am9", "Fmaj7", "C", "G/B" }, 1.97, false);
    ed->setTab (ui::TabAudio);
    shot (*ed, "07_audio_empty");
    auto r = std::make_shared<DetectionResult> (AudioChordDetector::analyseFile (loop, false));
    proc.detectionBpm = 122.0;
    ed->getAudioPanel().setResult (r, true);
    ed->selectSlot (0);
    pump (3000);
    shot (*ed, "08_audio_result");
    std::cout << "  audio : " << (r->ok ? "ok" : r->error) << " -> ";
    for (auto& c : r->chords) std::cout << c.name << " ";
    std::cout << "\n";

    const auto mel = makeLoop ("Lead Melody", {}, 1.0, true);
    auto rm = std::make_shared<DetectionResult> (AudioChordDetector::analyseFile (mel, false));
    ed->getAudioPanel().setResult (rm, false);
    pump (3000);
    shot (*ed, "09_audio_melody");

    // 8. Import MIDI
    {
        std::vector<std::vector<int>> chords;
        for (auto* s : { "Dm9", "G13", "Cmaj9", "A7b9", "Dm9", "G7", "Em7", "A7" })
        {
            ChordSpec spec; parseChordSymbol (s, spec);
            chords.push_back (voiceChord (spec, VoicingStyle::Deep, chords.empty() ? std::vector<int> {} : chords.back()));
        }
        auto mid = midiio::writeChordSequence (chords, 4.0, 90.0, -1, "Neo Soul Clip");
        ed->setTab (ui::TabProgressions);
        ed->openFile (mid);
        ed->selectSlot (1);
        pump (3000);
        shot (*ed, "10_midi_import");
    }

    // 9. Etat de démarrage avec prise enregistrée
    proc.model.loadPreset (presetNamed ("Skyline Rise"));
    for (int i = 0; i < 4; ++i) { hold (proc, i, true); pump (60); hold (proc, i, false); }
    pump (200);
    ed->selectSlot (0);
    shot (*ed, "11_take");

    ed.reset();
    std::cout << "OK\n";
    return 0;
}
