#pragma once
// ==============================================================================
//  AccordoAudioProcessor — moteur MIDI (touches → accords, Formula, Pedal),
//  sons intégrés, enregistrement de la prise, état sauvegardé dans le projet.
// ==============================================================================
#include <juce_audio_processors/juce_audio_processors.h>
#include "Core/ChordModel.h"
#include "Core/AudioChordDetector.h"
#include "Core/MidiFileIO.h"
#include "DSP/SynthEngine.h"
#include <array>
#include <atomic>
#include <memory>

namespace ParamIDs
{
    inline constexpr const char* sound       = "sound";
    inline constexpr const char* volume      = "volume";
    inline constexpr const char* reverb      = "reverb";
    inline constexpr const char* pedal       = "pedal";
    inline constexpr const char* pedalOctave = "pedalOctave";
    inline constexpr const char* pedalSource = "pedalSource";
    inline constexpr const char* zone        = "zone";
    inline constexpr const char* mapping     = "mapping";
    inline constexpr const char* thru        = "thru";
    inline constexpr const char* velMode     = "velMode";
    inline constexpr const char* velFixed    = "velFixed";
    inline constexpr const char* octave      = "octave";
    inline constexpr const char* mode        = "mode";
    inline constexpr const char* fNotes      = "fNotes";
    inline constexpr const char* fStack      = "fStack";
    inline constexpr const char* fVoicing    = "fVoicing";
    inline constexpr const char* fInversion  = "fInversion";
    inline constexpr const char* fBass       = "fBass";
    inline constexpr const char* fOctave     = "fOctave";
}

class AccordoAudioProcessor : public juce::AudioProcessor
{
public:
    AccordoAudioProcessor();
    ~AccordoAudioProcessor() override = default;

    // ---------------------------------------------------------------- AudioProcessor
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                     { return true; }
    const juce::String getName() const override         { return "Accordo"; }
    bool acceptsMidi() const override                   { return true; }
    bool producesMidi() const override                  { return true; }
    bool isMidiEffect() const override                  { return false; }
    double getTailLengthSeconds() const override        { return 2.0; }
    int getNumPrograms() override                       { return 1; }
    int getCurrentProgram() override                    { return 0; }
    void setCurrentProgram (int) override               {}
    const juce::String getProgramName (int) override    { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---------------------------------------------------------------- modèle & paramètres
    juce::AudioProcessorValueTreeState params;
    accordo::ChordModel model;

    // ---------------------------------------------------------------- correspondance touches
    int zoneStartNote() const noexcept;
    bool usesAllKeys() const noexcept;
    int noteToSlot (int note) const noexcept;
    int slotToNote (int slot) const noexcept;
    bool isFormulaMode() const noexcept;
    std::vector<int> chordForSlotPreview (int slot) const;   // ce que joue la touche (Keys ou Formula)
    int pedalNoteForExport() const;                          // -1 si Pedal désactivé

    // ---------------------------------------------------------------- UI → audio
    // raw = true : la note est jouée telle quelle (pas de conversion en accord)
    void sendVirtualNote (int note, int velocity, bool isOn, bool raw = false);

    // ---------------------------------------------------------------- audio → UI
    bool isInputNoteOn (int note) const noexcept;
    bool isOutputNoteOn (int note) const noexcept;
    juce::uint32 getActiveSlotMask() const noexcept { return activeSlotMask.load(); }
    double getHostBpm() const noexcept               { return hostBpm.load(); }
    double getCurrentSampleRate() const noexcept     { return currentSampleRate.load(); }

    struct TakeEvent { juce::int64 time = 0; juce::uint8 note = 0, velocity = 0; bool on = false; };
    int popTakeEvents (TakeEvent* dest, int maxEvents);
    std::atomic<bool> takeArmed { true };

    // Prise enregistrée (thread message) : alimentée en continu, même éditeur fermé
    class TakeRecorder : private juce::Timer
    {
    public:
        explicit TakeRecorder (AccordoAudioProcessor& p) : owner (p) { openStart.fill (-1.0); startTimerHz (25); }
        ~TakeRecorder() override { stopTimer(); }
        void clear();
        std::vector<accordo::midiio::TakeNote> getNotes() const;
        int getNumNotes() const noexcept     { return (int) notes.size() + numOpen(); }
        double getLengthSeconds() const noexcept;
        int getVersion() const noexcept      { return version; }
    private:
        void timerCallback() override;
        int numOpen() const noexcept;
        AccordoAudioProcessor& owner;
        std::vector<accordo::midiio::TakeNote> notes;
        std::array<double, 128> openStart {};
        std::array<int, 128> openVelocity {};
        juce::int64 origin = -1;
        double lastEventSeconds = 0.0;
        int version = 0;
    };
    TakeRecorder take { *this };

    // ---------------------------------------------------------------- état d'interface conservé
    int uiTab = 0;
    int selectedSlot = 0;
    int chordLengthIndex = 2;     // 1 temps, 2 temps, 1 mesure, 2 mesures
    bool takeQuantise = true;
    std::shared_ptr<accordo::DetectionResult> lastDetection;
    double detectionBpm = 0.0;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void handleNoteOn (int channel, int note, int velocity, int pos, juce::MidiBuffer& out);
    void handleNoteOff (int channel, int note, int pos, juce::MidiBuffer& out);
    void releaseAll (int pos, juce::MidiBuffer& out);
    void pressOut (int channel, int note, int velocity, int pos, juce::MidiBuffer& out, bool retrigger = true);
    void releaseOut (int channel, int note, int pos, juce::MidiBuffer& out);
    void pushTake (int note, int velocity, bool on, int pos);
    static void setBit (std::array<std::atomic<juce::uint64>, 2>& bits, int note, bool on) noexcept;

    accordo::SynthEngine synth;

    // Paramètres (accès temps réel)
    std::atomic<float>* pSound = nullptr;    std::atomic<float>* pVolume = nullptr;
    std::atomic<float>* pReverb = nullptr;   std::atomic<float>* pPedal = nullptr;
    std::atomic<float>* pPedalOct = nullptr; std::atomic<float>* pPedalSrc = nullptr;
    std::atomic<float>* pZone = nullptr;     std::atomic<float>* pMapping = nullptr;
    std::atomic<float>* pThru = nullptr;     std::atomic<float>* pVelMode = nullptr;
    std::atomic<float>* pVelFixed = nullptr; std::atomic<float>* pOctave = nullptr;
    std::atomic<float>* pMode = nullptr;     std::atomic<float>* pFNotes = nullptr;
    std::atomic<float>* pFStack = nullptr;   std::atomic<float>* pFVoicing = nullptr;
    std::atomic<float>* pFInv = nullptr;     std::atomic<float>* pFBass = nullptr;
    std::atomic<float>* pFOctave = nullptr;

    // État MIDI (thread audio uniquement)
    struct ActiveChord
    {
        int notes[accordo::kMaxChordNotes] {};
        int count = 0;
        int slot = -1;
        int channel = 1;
        bool isChord = false;
        bool active = false;
    };
    std::array<ActiveChord, 128> active {};
    std::array<int, 128> outRef {};
    int pedalNote = -1;
    int pedalChannel = 1;
    int activeChordInputs = 0;
    juce::int64 samplePosition = 0;

    // File d'attente UI → audio
    struct VirtualNote { int note, velocity; bool on, raw; };
    juce::AbstractFifo virtualFifo { 256 };
    std::array<VirtualNote, 256> virtualBuffer {};
    juce::SpinLock virtualWriteLock;

    // Retour audio → UI
    std::array<std::atomic<juce::uint64>, 2> inputBits {}, outputBits {};
    std::atomic<juce::uint32> activeSlotMask { 0 };
    std::atomic<double> hostBpm { 120.0 };
    std::atomic<double> currentSampleRate { 44100.0 };

    juce::AbstractFifo takeFifo { 4096 };
    std::array<TakeEvent, 4096> takeBuffer {};

    JUCE_DECLARE_WEAK_REFERENCEABLE (AccordoAudioProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AccordoAudioProcessor)
};
