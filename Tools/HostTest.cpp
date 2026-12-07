// ==============================================================================
//  HostTest — charge le VST3 compilé comme le ferait un DAW et vérifie :
//  description (instrument + MIDI out), accords en sortie MIDI, audio des sons
//  intégrés, mode Formula, sauvegarde/rappel d'état, éditeur, robustesse.
//  Usage : AccordoHostTest <chemin/Accordo.vst3>
// ==============================================================================
#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>

static int failures = 0, checks = 0;
#define CHECK(cond, msg) do { ++checks; if (! (cond)) { ++failures; std::cout << "  FAIL: " << msg << "\n"; } else std::cout << "  ok  : " << msg << "\n"; } while (0)

struct Output { std::vector<int> ons, offs; float peak = 0.0f; };

static Output run (juce::AudioPluginInstance& p, juce::MidiBuffer in, int blocks = 8)
{
    Output o;
    juce::AudioBuffer<float> buf (juce::jmax (2, p.getTotalNumOutputChannels()), 512);
    for (int b = 0; b < blocks; ++b)
    {
        buf.clear();
        juce::MidiBuffer midi;
        if (b == 0) midi = in;
        p.processBlock (buf, midi);
        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            if (msg.isNoteOn())  o.ons.push_back (msg.getNoteNumber());
            if (msg.isNoteOff()) o.offs.push_back (msg.getNoteNumber());
        }
        o.peak = juce::jmax (o.peak, buf.getMagnitude (0, buf.getNumSamples()));
    }
    return o;
}

static juce::MidiBuffer note (int n, bool on)
{
    juce::MidiBuffer m;
    m.addEvent (on ? juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) : juce::MidiMessage::noteOff (1, n), 10);
    return m;
}

static void setParam (juce::AudioPluginInstance& p, const juce::String& name, float normalised)
{
    for (auto* prm : p.getParameters())
        if (prm->getName (64) == name) { prm->setValueNotifyingHost (normalised); return; }
    std::cout << "  (paramètre introuvable : " << name << ")\n";
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 2) { std::cout << "usage: AccordoHostTest Accordo.vst3\n"; return 2; }

    juce::AudioPluginFormatManager fm;
    fm.addDefaultFormats();
    juce::OwnedArray<juce::PluginDescription> descs;
    for (auto* f : fm.getFormats())
        if (f->getName() == "VST3") f->findAllTypesForFile (descs, juce::String (argv[1]));

    CHECK (descs.size() == 1, "le VST3 est reconnu");
    if (descs.isEmpty()) return 1;
    auto& d = *descs[0];
    std::cout << "  -> " << d.name << " | " << d.manufacturerName << " | " << d.category << " | instrument=" << d.isInstrument << "\n";
    CHECK (d.isInstrument, "déclaré comme instrument (chargé sur une piste MIDI dans Ableton)");
    CHECK (d.name == "Accordo", "nom du plugin");

    juce::String error;
    auto p = fm.createPluginInstance (d, 48000.0, 512, error);
    CHECK (p != nullptr, "instanciation " + error);
    if (p == nullptr) return 1;
    p->enableAllBuses();
    p->prepareToPlay (48000.0, 512);
    CHECK (p->acceptsMidi() && p->producesMidi(), "entrée et sortie MIDI");
    CHECK (p->getTotalNumOutputChannels() == 2, "sortie stéréo");

    // Touche C3 (60) = accord 1 du preset de démarrage
    auto o = run (*p, note (60, true));
    CHECK (o.ons.size() >= 3, "C3 joue un accord (" + juce::String ((int) o.ons.size()) + " notes en sortie)");
    CHECK (o.peak > 0.001f, "le son intégré produit de l'audio (crête " + juce::String (o.peak, 3) + ")");
    auto off = run (*p, note (60, false));
    CHECK (off.offs.size() == o.ons.size(), "relâchement : toutes les notes coupées");
    const auto firstChord = o.ons;

    // Sound Off : MIDI seul
    setParam (*p, "Sound", 0.0f);
    o = run (*p, note (62, true));
    CHECK (o.ons.size() >= 3 && o.peak < 1.0e-6f, "Sound Off : MIDI sans audio");
    run (*p, note (62, false));
    setParam (*p, "Sound", 1.0f);

    // Pedal : une note grave tenue en plus
    setParam (*p, "Pedal", 1.0f);
    run (*p, note (64, true));   // E3 = accord 3 (C) : la pédale A1 s'ajoute sous l'accord
    o = run (*p, note (60, false));
    auto o2 = run (*p, note (64, false));
    {
        juce::MidiBuffer on; on.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100), 0);
        auto o3 = run (*p, on);
        const bool hasPedal = std::find (o3.ons.begin(), o3.ons.end(), 45) != o3.ons.end();
        CHECK (hasPedal, "Pedal : la fondamentale A1 est tenue sous l'accord");
        auto o4 = run (*p, note (64, false));
        CHECK (std::find (o4.offs.begin(), o4.offs.end(), 45) != o4.offs.end() && o4.offs.size() == o3.ons.size(),
               "Pedal relâchée avec le dernier accord");
    }
    setParam (*p, "Pedal", 0.0f);

    // Formula : chaque touche porte son accord
    setParam (*p, "Mode", 1.0f);
    o = run (*p, note (69, true));
    CHECK (o.ons.size() == 3, "Formula : triade sur la touche A3");
    run (*p, note (69, false));
    setParam (*p, "Mode", 0.0f);

    // Thru : une touche hors zone passe telle quelle
    o = run (*p, note (40, true));
    CHECK (o.ons.size() == 1 && o.ons[0] == 40, "Thru : note hors zone transmise");
    run (*p, note (40, false));

    // Sauvegarde / rappel d'état (projet Ableton)
    juce::MemoryBlock state;
    p->getStateInformation (state);
    CHECK (state.getSize() > 200, "état sauvegardé (" + juce::String ((int) state.getSize()) + " octets)");
    auto p2 = fm.createPluginInstance (d, 48000.0, 512, error);
    p2->enableAllBuses();
    p2->prepareToPlay (48000.0, 512);
    p2->setStateInformation (state.getData(), (int) state.getSize());
    juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
    o = run (*p2, note (60, true));
    CHECK (o.ons == firstChord, "état rappelé : même accord sur C3");
    run (*p2, note (60, false));

    // Editeur
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditorIfNeeded());
        CHECK (ed != nullptr && ed->getWidth() == 1120 && ed->getHeight() == 720, "éditeur 1120 x 720");
        juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
        if (ed != nullptr) p->editorBeingDeleted (ed.get());
    }

    // Robustesse : notes aléatoires, puis All Notes Off → plus aucune note tenue
    juce::Random rng (7);
    std::map<int, int> held;
    for (int b = 0; b < 3000; ++b)
    {
        juce::MidiBuffer m;
        for (int k = 0; k < rng.nextInt (4); ++k)
        {
            const int n = 30 + rng.nextInt (70);
            m.addEvent (rng.nextBool() ? juce::MidiMessage::noteOn (1, n, (juce::uint8) (1 + rng.nextInt (126)))
                                       : juce::MidiMessage::noteOff (1, n), rng.nextInt (512));
        }
        if (b % 500 == 0) setParam (*p, "Mode", rng.nextBool() ? 1.0f : 0.0f);
        juce::AudioBuffer<float> buf (2, 512);
        p->processBlock (buf, m);
        for (const auto ev : m)
        {
            const auto msg = ev.getMessage();
            if (msg.isNoteOn())  held[msg.getNoteNumber()]++;
            if (msg.isNoteOff()) held[msg.getNoteNumber()]--;
        }
    }
    juce::MidiBuffer allOff;
    allOff.addEvent (juce::MidiMessage::allNotesOff (1), 0);
    juce::AudioBuffer<float> buf (2, 512);
    p->processBlock (buf, allOff);
    for (const auto ev : allOff)
        if (ev.getMessage().isNoteOff()) held[ev.getMessage().getNoteNumber()]--;
    int stuck = 0;
    for (auto& [n, c] : held) if (c > 0) ++stuck;
    CHECK (stuck == 0, "aucune note bloquée après 3000 blocs aléatoires");

    p->releaseResources();
    std::cout << "\n" << (checks - failures) << "/" << checks << " vérifications OK\n";
    return failures == 0 ? 0 : 1;
}
