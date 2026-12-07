#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace accordo;

static bool isWhiteKey (int note) noexcept
{
    switch (((note % 12) + 12) % 12)
    {
        case 0: case 2: case 4: case 5: case 7: case 9: case 11: return true;
        default: return false;
    }
}

// ==============================================================================
//  Paramètres
// ==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout AccordoAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto id = [] (const char* s) { return ParameterID { s, 1 }; };

    l.add (std::make_unique<AudioParameterChoice> (id (ParamIDs::sound), "Sound", SynthEngine::getSoundNames(), SynthEngine::Piano));
    l.add (std::make_unique<AudioParameterFloat> (id (ParamIDs::volume), "Volume", NormalisableRange<float> (-36.0f, 6.0f, 0.1f), -4.0f,
                                                  AudioParameterFloatAttributes().withLabel ("dB")));
    l.add (std::make_unique<AudioParameterFloat> (id (ParamIDs::reverb), "Reverb", NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.3f));
    l.add (std::make_unique<AudioParameterBool>  (id (ParamIDs::pedal), "Pedal", false));
    l.add (std::make_unique<AudioParameterChoice> (id (ParamIDs::pedalOctave), "Pedal Octave", StringArray { "C0", "C1", "C2" }, 1));
    l.add (std::make_unique<AudioParameterChoice> (id (ParamIDs::pedalSource), "Pedal Note", StringArray { "Key root", "Chord bass" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (id (ParamIDs::zone), "Trigger Zone", StringArray { "C1", "C2", "C3", "C4" }, 2));
    l.add (std::make_unique<AudioParameterChoice> (id (ParamIDs::mapping), "Key Mapping", StringArray { "White keys", "All keys" }, 0));
    l.add (std::make_unique<AudioParameterBool>  (id (ParamIDs::thru), "Thru", true));
    l.add (std::make_unique<AudioParameterChoice> (id (ParamIDs::velMode), "Velocity", StringArray { "As played", "Fixed" }, 0));
    l.add (std::make_unique<AudioParameterInt>   (id (ParamIDs::velFixed), "Fixed Velocity", 1, 127, 100));
    l.add (std::make_unique<AudioParameterInt>   (id (ParamIDs::octave), "Chord Octave", -2, 2, 0));
    l.add (std::make_unique<AudioParameterChoice> (id (ParamIDs::mode), "Mode", StringArray { "Keys", "Formula" }, 0));
    l.add (std::make_unique<AudioParameterInt>   (id (ParamIDs::fNotes), "Formula Notes", 2, 7, 3));
    l.add (std::make_unique<AudioParameterChoice> (id (ParamIDs::fStack), "Formula Stack", getFormulaStackNames(), 0));
    l.add (std::make_unique<AudioParameterChoice> (id (ParamIDs::fVoicing), "Formula Voicing", getFormulaVoicingNames(), 0));
    l.add (std::make_unique<AudioParameterInt>   (id (ParamIDs::fInversion), "Formula Inversion", 0, 6, 0));
    l.add (std::make_unique<AudioParameterBool>  (id (ParamIDs::fBass), "Formula Bass", false));
    l.add (std::make_unique<AudioParameterInt>   (id (ParamIDs::fOctave), "Formula Octave", -2, 2, 0));
    return l;
}

AccordoAudioProcessor::AccordoAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "PARAMS", createLayout())
{
    pSound    = params.getRawParameterValue (ParamIDs::sound);
    pVolume   = params.getRawParameterValue (ParamIDs::volume);
    pReverb   = params.getRawParameterValue (ParamIDs::reverb);
    pPedal    = params.getRawParameterValue (ParamIDs::pedal);
    pPedalOct = params.getRawParameterValue (ParamIDs::pedalOctave);
    pPedalSrc = params.getRawParameterValue (ParamIDs::pedalSource);
    pZone     = params.getRawParameterValue (ParamIDs::zone);
    pMapping  = params.getRawParameterValue (ParamIDs::mapping);
    pThru     = params.getRawParameterValue (ParamIDs::thru);
    pVelMode  = params.getRawParameterValue (ParamIDs::velMode);
    pVelFixed = params.getRawParameterValue (ParamIDs::velFixed);
    pOctave   = params.getRawParameterValue (ParamIDs::octave);
    pMode     = params.getRawParameterValue (ParamIDs::mode);
    pFNotes   = params.getRawParameterValue (ParamIDs::fNotes);
    pFStack   = params.getRawParameterValue (ParamIDs::fStack);
    pFVoicing = params.getRawParameterValue (ParamIDs::fVoicing);
    pFInv     = params.getRawParameterValue (ParamIDs::fInversion);
    pFBass    = params.getRawParameterValue (ParamIDs::fBass);
    pFOctave  = params.getRawParameterValue (ParamIDs::fOctave);
}

bool AccordoAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void AccordoAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    synth.prepare (sampleRate, samplesPerBlock);
}

// ==============================================================================
//  Correspondance touches ↔ accords
// ==============================================================================
int AccordoAudioProcessor::zoneStartNote() const noexcept { return 36 + 12 * (int) pZone->load(); }
bool AccordoAudioProcessor::usesAllKeys() const noexcept  { return pMapping->load() > 0.5f; }
bool AccordoAudioProcessor::isFormulaMode() const noexcept { return pMode->load() > 0.5f; }

int AccordoAudioProcessor::noteToSlot (int note) const noexcept
{
    const int start = zoneStartNote();
    if (note < start) return -1;
    if (usesAllKeys())
    {
        const int idx = note - start;
        return idx < kNumSlots ? idx : -1;
    }
    if (! isWhiteKey (note)) return -1;
    int idx = 0;
    for (int n = start; n < note; ++n)
        if (isWhiteKey (n)) ++idx;
    return idx < kNumSlots ? idx : -1;
}

int AccordoAudioProcessor::slotToNote (int slot) const noexcept
{
    const int start = zoneStartNote();
    if (usesAllKeys()) return start + slot;
    int n = start, idx = 0;
    while (true)
    {
        if (isWhiteKey (n))
        {
            if (idx == slot) return n;
            ++idx;
        }
        ++n;
    }
}

std::vector<int> AccordoAudioProcessor::chordForSlotPreview (int slot) const
{
    if (isFormulaMode())
    {
        int buf[kMaxChordNotes] {};
        const int n = formulaChordForNote (slotToNote (slot), model.getKeyRoot(), model.getScale(),
                                           (int) pFNotes->load(), (int) pFStack->load(), (int) pFVoicing->load(),
                                           (int) pFInv->load(), pFBass->load() > 0.5f, (int) pFOctave->load(), buf);
        return std::vector<int> (buf, buf + n);
    }
    return model.getSlot (slot).notes;
}

int AccordoAudioProcessor::pedalNoteForExport() const
{
    if (pPedal->load() < 0.5f) return -1;
    return 24 + 12 * (int) pPedalOct->load() + model.getKeyRoot();
}

// ==============================================================================
//  UI → audio
// ==============================================================================
void AccordoAudioProcessor::sendVirtualNote (int note, int velocity, bool isOn, bool raw)
{
    const juce::SpinLock::ScopedLockType lock (virtualWriteLock);
    const auto scope = virtualFifo.write (1);
    if (scope.blockSize1 > 0)      virtualBuffer[(size_t) scope.startIndex1] = { note, velocity, isOn, raw };
    else if (scope.blockSize2 > 0) virtualBuffer[(size_t) scope.startIndex2] = { note, velocity, isOn, raw };
}

// ==============================================================================
//  Prise (take)
// ==============================================================================
void AccordoAudioProcessor::TakeRecorder::clear()
{
    notes.clear();
    openStart.fill (-1.0);
    origin = -1;
    lastEventSeconds = 0.0;
    ++version;
}

int AccordoAudioProcessor::TakeRecorder::numOpen() const noexcept
{
    int n = 0;
    for (auto s : openStart) if (s >= 0.0) ++n;
    return n;
}

double AccordoAudioProcessor::TakeRecorder::getLengthSeconds() const noexcept
{
    double len = lastEventSeconds;
    for (auto& n : notes) len = juce::jmax (len, n.endSeconds);
    return len;
}

std::vector<accordo::midiio::TakeNote> AccordoAudioProcessor::TakeRecorder::getNotes() const
{
    auto out = notes;
    for (int n = 0; n < 128; ++n)
        if (openStart[(size_t) n] >= 0.0)
            out.push_back ({ openStart[(size_t) n], juce::jmax (openStart[(size_t) n] + 0.25, lastEventSeconds), n, openVelocity[(size_t) n] });
    std::sort (out.begin(), out.end(), [] (const auto& a, const auto& b) { return a.startSeconds < b.startSeconds; });
    return out;
}

void AccordoAudioProcessor::TakeRecorder::timerCallback()
{
    TakeEvent events[512];
    const int n = owner.popTakeEvents (events, 512);
    if (n == 0) return;
    if (origin < 0)
    {
        openStart.fill (-1.0);
        origin = events[0].time;
    }
    const double sr = juce::jmax (1.0, owner.getCurrentSampleRate());
    for (int i = 0; i < n; ++i)
    {
        const auto& e = events[i];
        const double t = (double) (e.time - origin) / sr;
        lastEventSeconds = juce::jmax (lastEventSeconds, t);
        auto& start = openStart[e.note];
        if (e.on)
        {
            if (start >= 0.0) notes.push_back ({ start, t, e.note, openVelocity[e.note] });
            start = t;
            openVelocity[e.note] = e.velocity;
        }
        else if (start >= 0.0)
        {
            notes.push_back ({ start, t, e.note, openVelocity[e.note] });
            start = -1.0;
        }
    }
    ++version;
}

void AccordoAudioProcessor::setBit (std::array<std::atomic<juce::uint64>, 2>& bits, int note, bool on) noexcept
{
    if (note < 0 || note > 127) return;
    auto& word = bits[(size_t) (note >> 6)];
    const juce::uint64 mask = (juce::uint64) 1 << (note & 63);
    if (on) word.fetch_or (mask);
    else    word.fetch_and (~mask);
}

bool AccordoAudioProcessor::isInputNoteOn (int note) const noexcept
{
    if (note < 0 || note > 127) return false;
    return (inputBits[(size_t) (note >> 6)].load() >> (note & 63)) & 1;
}

bool AccordoAudioProcessor::isOutputNoteOn (int note) const noexcept
{
    if (note < 0 || note > 127) return false;
    return (outputBits[(size_t) (note >> 6)].load() >> (note & 63)) & 1;
}

int AccordoAudioProcessor::popTakeEvents (TakeEvent* dest, int maxEvents)
{
    const auto scope = takeFifo.read (juce::jmin (maxEvents, takeFifo.getNumReady()));
    int n = 0;
    for (int i = 0; i < scope.blockSize1; ++i) dest[n++] = takeBuffer[(size_t) (scope.startIndex1 + i)];
    for (int i = 0; i < scope.blockSize2; ++i) dest[n++] = takeBuffer[(size_t) (scope.startIndex2 + i)];
    return n;
}

void AccordoAudioProcessor::pushTake (int note, int velocity, bool on, int pos)
{
    if (! takeArmed.load()) return;
    const auto scope = takeFifo.write (1);
    TakeEvent e { samplePosition + pos, (juce::uint8) note, (juce::uint8) velocity, on };
    if (scope.blockSize1 > 0)      takeBuffer[(size_t) scope.startIndex1] = e;
    else if (scope.blockSize2 > 0) takeBuffer[(size_t) scope.startIndex2] = e;
}

// ==============================================================================
//  Moteur MIDI
// ==============================================================================
void AccordoAudioProcessor::pressOut (int ch, int note, int vel, int pos, juce::MidiBuffer& out, bool retrigger)
{
    if (note < 0 || note > 127) return;
    if (outRef[(size_t) note]++ > 0)
    {
        if (! retrigger) return;   // note déjà tenue (ex. Pedal = basse de l'accord)
        out.addEvent (juce::MidiMessage::noteOff (ch, note), pos);   // ré-attaque
        pushTake (note, 0, false, pos);
    }
    out.addEvent (juce::MidiMessage::noteOn (ch, note, (juce::uint8) juce::jlimit (1, 127, vel)), pos);
    setBit (outputBits, note, true);
    pushTake (note, vel, true, pos);
}

void AccordoAudioProcessor::releaseOut (int ch, int note, int pos, juce::MidiBuffer& out)
{
    if (note < 0 || note > 127 || outRef[(size_t) note] == 0) return;
    if (--outRef[(size_t) note] == 0)
    {
        out.addEvent (juce::MidiMessage::noteOff (ch, note), pos);
        setBit (outputBits, note, false);
        pushTake (note, 0, false, pos);
    }
}

void AccordoAudioProcessor::handleNoteOn (int ch, int note, int velocity, int pos, juce::MidiBuffer& out)
{
    if (note < 0 || note > 127) return;
    if (active[(size_t) note].active) handleNoteOff (ch, note, pos, out);
    setBit (inputBits, note, true);

    int buf[kMaxChordNotes] {};
    int count = 0;
    int slot = -1;
    bool isChord = false;

    if (isFormulaMode())
    {
        count = formulaChordForNote (note, model.getKeyRoot(), model.getScale(),
                                     (int) pFNotes->load(), (int) pFStack->load(), (int) pFVoicing->load(),
                                     (int) pFInv->load(), pFBass->load() > 0.5f, (int) pFOctave->load(), buf);
        isChord = count > 0;
        slot = noteToSlot (note);
    }
    else
    {
        slot = noteToSlot (note);
        if (slot >= 0)
        {
            count = model.copySlotNotes (slot, buf);
            const int shift = 12 * (int) pOctave->load();
            for (int i = 0; i < count; ++i) buf[i] += shift;
            isChord = count > 0;
        }
    }

    if (! isChord)
    {
        // Touche hors zone : transmise telle quelle si "Thru" est actif
        if (slot >= 0 || pThru->load() < 0.5f) return;
        buf[0] = note;
        count = 1;
    }

    const int vel = pVelMode->load() > 0.5f ? (int) pVelFixed->load() : velocity;
    for (int i = 0; i < count; ++i) pressOut (ch, buf[i], vel, pos, out);

    auto& a = active[(size_t) note];
    for (int i = 0; i < count; ++i) a.notes[i] = buf[i];
    a.count = count;
    a.slot = isChord ? slot : -1;
    a.channel = ch;
    a.isChord = isChord;
    a.active = true;
    if (isChord && slot >= 0) activeSlotMask.fetch_or (1u << slot);

    if (isChord)
    {
        ++activeChordInputs;
        if (pPedal->load() > 0.5f)
        {
            int lowest = buf[0];
            for (int i = 1; i < count; ++i) lowest = juce::jmin (lowest, buf[i]);
            const int base = 24 + 12 * (int) pPedalOct->load();
            const int desired = pPedalSrc->load() > 0.5f ? base + lowest % 12 : base + model.getKeyRoot();
            if (desired != pedalNote)
            {
                if (pedalNote >= 0) releaseOut (pedalChannel, pedalNote, pos, out);
                pressOut (ch, desired, vel, pos, out, false);
                pedalNote = desired;
                pedalChannel = ch;
            }
        }
    }
}

void AccordoAudioProcessor::handleNoteOff (int, int note, int pos, juce::MidiBuffer& out)
{
    if (note < 0 || note > 127) return;
    setBit (inputBits, note, false);
    auto& a = active[(size_t) note];
    if (! a.active) return;

    for (int i = 0; i < a.count; ++i) releaseOut (a.channel, a.notes[i], pos, out);
    if (a.slot >= 0)
    {
        bool stillHeld = false;
        for (int n = 0; n < 128; ++n)
            if (n != note && active[(size_t) n].active && active[(size_t) n].slot == a.slot) stillHeld = true;
        if (! stillHeld) activeSlotMask.fetch_and (~(1u << a.slot));
    }
    if (a.isChord && --activeChordInputs <= 0)
    {
        activeChordInputs = 0;
        if (pedalNote >= 0)
        {
            releaseOut (pedalChannel, pedalNote, pos, out);
            pedalNote = -1;
        }
    }
    a = ActiveChord();
}

void AccordoAudioProcessor::releaseAll (int pos, juce::MidiBuffer& out)
{
    for (int n = 0; n < 128; ++n)
        if (active[(size_t) n].active) handleNoteOff (1, n, pos, out);
    if (pedalNote >= 0) { releaseOut (pedalChannel, pedalNote, pos, out); pedalNote = -1; }
    activeChordInputs = 0;
    activeSlotMask = 0;
}

void AccordoAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                hostBpm = *bpm;

    juce::MidiBuffer out;

    // Notes venant de l'interface (clic sur une touche/un pad)
    {
        const auto scope = virtualFifo.read (virtualFifo.getNumReady());
        auto handle = [&] (const VirtualNote& v)
        {
            if (v.raw)
            {
                if (v.on) pressOut (1, v.note, v.velocity, 0, out);
                else      releaseOut (1, v.note, 0, out);
            }
            else if (v.on) handleNoteOn (1, v.note, v.velocity, 0, out);
            else           handleNoteOff (1, v.note, 0, out);
        };
        for (int i = 0; i < scope.blockSize1; ++i) handle (virtualBuffer[(size_t) (scope.startIndex1 + i)]);
        for (int i = 0; i < scope.blockSize2; ++i) handle (virtualBuffer[(size_t) (scope.startIndex2 + i)]);
    }

    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();
        const int pos = metadata.samplePosition;
        if (msg.isNoteOn())
            handleNoteOn (msg.getChannel(), msg.getNoteNumber(), msg.getVelocity(), pos, out);
        else if (msg.isNoteOff())
            handleNoteOff (msg.getChannel(), msg.getNoteNumber(), pos, out);
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            releaseAll (pos, out);
            out.addEvent (msg, pos);
        }
        else
            out.addEvent (msg, pos);   // CC, pitch bend, sustain… transmis
    }

    // Pedal coupé pendant qu'une note tient
    if (pPedal->load() < 0.5f && pedalNote >= 0)
    {
        releaseOut (pedalChannel, pedalNote, 0, out);
        pedalNote = -1;
    }

    synth.setSound ((int) pSound->load());
    synth.setGainDecibels (pVolume->load());
    synth.setReverb (pReverb->load());
    synth.render (buffer, out);

    midi.swapWith (out);
    samplePosition += buffer.getNumSamples();
}

// ==============================================================================
//  Etat (sauvegardé dans le projet Ableton)
// ==============================================================================
void AccordoAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree root ("AccordoState");
    root.setProperty ("version", 1, nullptr);
    root.setProperty ("uiTab", uiTab, nullptr);
    root.setProperty ("selectedSlot", selectedSlot, nullptr);
    root.setProperty ("chordLength", chordLengthIndex, nullptr);
    root.setProperty ("takeQuantise", takeQuantise, nullptr);
    root.appendChild (params.copyState(), nullptr);
    root.appendChild (model.toValueTree(), nullptr);
    if (auto xml = root.createXml())
        copyXmlToBinary (*xml, destData);
}

void AccordoAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    auto root = juce::ValueTree::fromXml (*xml);
    if (! root.hasType ("AccordoState")) return;

    uiTab = (int) root.getProperty ("uiTab", 0);
    selectedSlot = (int) root.getProperty ("selectedSlot", 0);
    chordLengthIndex = (int) root.getProperty ("chordLength", 2);
    takeQuantise = (bool) root.getProperty ("takeQuantise", true);

    auto p = root.getChildWithName (params.state.getType());
    if (p.isValid()) params.replaceState (p);
    auto m = root.getChildWithName ("ChordModel");
    if (m.isValid())
    {
        if (juce::MessageManager::existsAndIsCurrentThread())
            model.fromValueTree (m);
        else
            juce::MessageManager::callAsync ([weak = juce::WeakReference<AccordoAudioProcessor> (this), m]
            {
                if (auto* self = weak.get()) self->model.fromValueTree (m);
            });
    }
}

juce::AudioProcessorEditor* AccordoAudioProcessor::createEditor()
{
    return new AccordoAudioProcessorEditor (*this);
}

#if ! ACCORDO_TOOL_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AccordoAudioProcessor();
}
#endif
