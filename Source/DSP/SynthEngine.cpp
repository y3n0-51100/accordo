#include "SynthEngine.h"
#include <cmath>

namespace accordo
{
namespace
{
constexpr double kTwoPi = juce::MathConstants<double>::twoPi;

struct AccordoSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

// Correction anti-aliasing PolyBLEP pour la dent de scie
inline double polyBlep (double t, double dt) noexcept
{
    if (t < dt)       { t /= dt;               return t + t - t * t - 1.0; }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt;    return t * t + t + t + 1.0; }
    return 0.0;
}

// Filtre passe-bas d'état variable (topologie TPT)
struct SvfLowpass
{
    double ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    double process (double x, double g, double k) noexcept
    {
        const double a1 = 1.0 / (1.0 + g * (g + k));
        const double a2 = g * a1;
        const double a3 = g * a2;
        const double v3 = x - ic2;
        const double v1 = a1 * ic1 + a2 * v3;
        const double v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0 * v1 - ic1;
        ic2 = 2.0 * v2 - ic2;
        return v2;
    }
};

// ------------------------------------------------------------------------------
//  Voix
// ------------------------------------------------------------------------------
class AccordoVoice : public juce::SynthesiserVoice
{
public:
    explicit AccordoVoice (std::atomic<int>& soundRef) : soundSelector (soundRef) {}

    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<AccordoSound*> (s) != nullptr; }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int) override
    {
        mode = soundSelector.load();
        note = midiNote;
        vel = juce::jlimit (0.05f, 1.0f, velocity);
        sr = getSampleRate();
        freq = 440.0 * std::pow (2.0, (midiNote - 69) / 12.0);
        time = 0.0;
        releasing = false;
        releaseTime = 0.0;
        releaseGain = 1.0;
        pan = 0.5f + 0.25f * std::sin ((float) midiNote * 1.7f);
        rng.setSeed ((juce::int64) midiNote * 7919 + (juce::int64) juce::Time::getMillisecondCounter());

        switch (mode)
        {
            case SynthEngine::Pad:    startPad(); break;
            case SynthEngine::EPiano: startEP(); break;
            default:                  startPiano(); break;
        }
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            releasing = true;
            releaseTime = 0.0;
            if (mode == SynthEngine::Pad) adsr.noteOff();
        }
        else
        {
            adsr.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (! isVoiceActive()) return;

        auto* left = out.getWritePointer (0);
        auto* right = out.getNumChannels() > 1 ? out.getWritePointer (1) : nullptr;
        const float gl = std::sqrt (1.0f - pan), gr = std::sqrt (pan);

        for (int i = 0; i < num; ++i)
        {
            double s = 0.0;
            switch (mode)
            {
                case SynthEngine::Pad:    s = renderPad(); break;
                case SynthEngine::EPiano: s = renderEP(); break;
                default:                  s = renderPiano(); break;
            }
            time += 1.0 / sr;

            left[start + i] += (float) s * gl;
            if (right != nullptr) right[start + i] += (float) s * gr;

            if (finished)
            {
                finished = false;
                clearCurrentNote();
                break;
            }
        }

        if (mode == SynthEngine::Piano) renormalisePartials();
    }

private:
    // ---------------------------------------------------------------- Pad
    void startPad()
    {
        for (int k = 0; k < 3; ++k) sawPhase[k] = rng.nextDouble();
        subPhase = 0.0;
        f1.reset(); f2.reset();
        adsr.setSampleRate (sr);
        adsr.setParameters ({ 0.45f, 1.2f, 0.75f, 1.6f });
        adsr.noteOn();
    }

    double renderPad()
    {
        static const double detune[3] = { -0.08, 0.0, 0.08 };   // demi-tons
        double osc = 0.0;
        for (int k = 0; k < 3; ++k)
        {
            const double inc = freq * std::pow (2.0, detune[k] / 12.0) / sr;
            sawPhase[k] += inc;
            if (sawPhase[k] >= 1.0) sawPhase[k] -= 1.0;
            osc += (2.0 * sawPhase[k] - 1.0) - polyBlep (sawPhase[k], inc);
        }
        osc /= 3.0;
        subPhase += 0.5 * freq / sr;
        if (subPhase >= 1.0) subPhase -= 1.0;
        osc += 0.35 * std::sin (kTwoPi * subPhase);

        // Coupure : vélocité + enveloppe d'ouverture lente
        const double envOpen = 1.0 - std::exp (-time / 0.6);
        double cutoff = (500.0 + 1700.0 * vel) * (0.55 + 0.45 * envOpen) + freq * 0.8;
        cutoff = juce::jlimit (60.0, sr * 0.45, cutoff);
        const double g = std::tan (juce::MathConstants<double>::pi * cutoff / sr);
        const double k = 1.6;
        double y = f2.process (f1.process (osc, g, k), g, k);

        const float env = adsr.getNextSample();
        if (! adsr.isActive()) finished = true;
        return y * env * (0.18 + 0.1 * vel);
    }

    // ---------------------------------------------------------------- E.Piano (FM)
    void startEP()
    {
        carPhase = modPhase = tinePhase = 0.0;
        epTau = juce::jlimit (0.5, 3.2, 1.9 * std::pow (2.0, -(note - 60) / 24.0));
    }

    double renderEP()
    {
        carPhase += freq / sr;           if (carPhase >= 1.0) carPhase -= 1.0;
        modPhase += freq / sr;           if (modPhase >= 1.0) modPhase -= 1.0;
        tinePhase += freq * 14.0 / sr;   if (tinePhase >= 1.0) tinePhase -= 1.0;

        const double index = vel * 2.4 * std::exp (-time / 0.4) + 0.3;
        const double body = std::sin (kTwoPi * carPhase + index * std::sin (kTwoPi * modPhase));
        const double tine = 0.18 * vel * std::sin (kTwoPi * tinePhase) * std::exp (-time / 0.018);
        const double attack = juce::jmin (1.0, time / 0.0015);
        double amp = attack * (0.8 * std::exp (-time / epTau) + 0.2 * std::exp (-time / (epTau * 4.0)));

        if (releasing)
        {
            releaseTime += 1.0 / sr;
            amp *= std::exp (-releaseTime / 0.12);
            if (releaseTime > 0.8) finished = true;
        }
        if (amp < 1.0e-4 && time > 0.1) finished = true;
        return (body + tine) * amp * (0.16 + 0.16 * vel);
    }

    // ---------------------------------------------------------------- Piano (additif)
    static constexpr int kMaxPartials = 14;

    void startPiano()
    {
        const double nyquist = sr * 0.45;
        const double B = 8.0e-5 * std::pow (1.035, std::abs (note - 62));
        const double T0 = juce::jlimit (0.9, 14.0, 9.0 * std::pow (2.0, -(note - 48) / 16.0));
        const double brightness = 0.55 + 0.4 * vel;

        numPartials = 0;
        for (int h = 1; h <= kMaxPartials; ++h)
        {
            const double fh = h * freq * std::sqrt (1.0 + B * h * h);
            if (fh > nyquist) break;
            auto& p = partials[numPartials++];
            const double strike = std::abs (std::sin (juce::MathConstants<double>::pi * h / 7.5));
            p.amp = std::pow ((double) h, -1.05) * std::pow (brightness, h - 1) * (0.35 + 0.65 * strike);
            for (int s = 0; s < 2; ++s)
            {
                const double detuneCents = (s == 0 ? -0.35 : 0.35) * (1.0 + 0.1 * h);
                const double w = kTwoPi * fh * std::pow (2.0, detuneCents / 1200.0) / sr;
                p.cw[s] = std::cos (w); p.sw[s] = std::sin (w);
                const double phase = rng.nextDouble() * 0.2;
                p.c[s] = std::cos (phase); p.s[s] = std::sin (phase);
            }
            const double tau1 = 0.32 * T0 / (1.0 + 0.55 * (h - 1));
            const double tau2 = T0 / (1.0 + 0.3 * (h - 1));
            p.d1 = std::exp (-1.0 / (tau1 * sr));
            p.d2 = std::exp (-1.0 / (tau2 * sr));
            p.e1 = 0.62; p.e2 = 0.38;
        }
        hammerEnv = vel * vel * 0.22;
        hammerDecay = std::exp (-1.0 / (0.004 * sr));
        hpState = 0.0; lastNoise = 0.0;
        damper = 1.0;
        damperDecay = std::exp (-1.0 / ((note > 88 ? 0.7 : 0.09) * sr));
    }

    double renderPiano()
    {
        double sum = 0.0;
        for (int i = 0; i < numPartials; ++i)
        {
            auto& p = partials[i];
            double strings = 0.0;
            for (int s = 0; s < 2; ++s)
            {
                const double c = p.c[s] * p.cw[s] - p.s[s] * p.sw[s];
                const double sn = p.s[s] * p.cw[s] + p.c[s] * p.sw[s];
                p.c[s] = c; p.s[s] = sn;
                strings += sn;
            }
            p.e1 *= p.d1; p.e2 *= p.d2;
            sum += strings * 0.5 * p.amp * (p.e1 + p.e2);
        }

        // Bruit de marteau (passe-haut simple)
        const double noise = rng.nextDouble() * 2.0 - 1.0;
        hpState = 0.6 * (hpState + noise - lastNoise);
        lastNoise = noise;
        sum += hpState * hammerEnv;
        hammerEnv *= hammerDecay;

        if (releasing)
        {
            damper *= damperDecay;
            if (damper < 1.0e-4) finished = true;
        }
        if (time > 0.5 && numPartials > 0 && (partials[0].e1 + partials[0].e2) < 2.0e-4) finished = true;
        return sum * damper * (0.2 + 0.22 * vel);
    }

    void renormalisePartials()
    {
        for (int i = 0; i < numPartials; ++i)
            for (int s = 0; s < 2; ++s)
            {
                auto& p = partials[i];
                const double m = std::sqrt (p.c[s] * p.c[s] + p.s[s] * p.s[s]);
                if (m > 0.0) { p.c[s] /= m; p.s[s] /= m; }
            }
    }

    struct Partial
    {
        double amp = 0, c[2] {}, s[2] {}, cw[2] {}, sw[2] {}, e1 = 0, e2 = 0, d1 = 0, d2 = 0;
    };

    std::atomic<int>& soundSelector;
    int mode = SynthEngine::Piano;
    int note = 60;
    float vel = 0.8f, pan = 0.5f;
    double sr = 44100.0, freq = 440.0, time = 0.0;
    bool releasing = false, finished = false;
    double releaseTime = 0.0, releaseGain = 1.0;
    juce::Random rng;

    // Pad
    double sawPhase[3] {}, subPhase = 0.0;
    SvfLowpass f1, f2;
    juce::ADSR adsr;
    // EP
    double carPhase = 0, modPhase = 0, tinePhase = 0, epTau = 1.5;
    // Piano
    Partial partials[kMaxPartials];
    int numPartials = 0;
    double hammerEnv = 0, hammerDecay = 0, hpState = 0, lastNoise = 0, damper = 1, damperDecay = 0.999;
};
} // namespace

// ==============================================================================
SynthEngine::SynthEngine()
{
    for (int i = 0; i < 24; ++i)
        synth.addVoice (new AccordoVoice (currentSound));
    synth.addSound (new AccordoSound());
    synth.setNoteStealingEnabled (true);
}

void SynthEngine::prepare (double newSampleRate, int maxBlockSize)
{
    sampleRate = newSampleRate;
    synth.setCurrentPlaybackSampleRate (newSampleRate);

    juce::dsp::ProcessSpec spec { newSampleRate, (juce::uint32) juce::jmax (1, maxBlockSize), 2 };
    chorus.prepare (spec);
    chorus.setRate (0.55f);
    chorus.setDepth (0.22f);
    chorus.setCentreDelay (9.0f);
    chorus.setFeedback (0.0f);
    chorus.setMix (0.0f);

    reverb.setSampleRate (newSampleRate);
    gain.reset (newSampleRate, 0.05);
}

void SynthEngine::reset()
{
    synth.allNotesOff (0, false);
    chorus.reset();
    reverb.reset();
}

void SynthEngine::setSound (int s)          { currentSound = juce::jlimit (0, (int) NumSounds - 1, s); }
void SynthEngine::setReverb (float amount)  { reverbAmount = juce::jlimit (0.0f, 1.0f, amount); }
void SynthEngine::setGainDecibels (float db) { gain.setTargetValue (juce::Decibels::decibelsToGain (db, -60.0f)); }

void SynthEngine::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi)
{
    const int sound = currentSound.load();
    if (sound != lastSound)
    {
        synth.allNotesOff (0, false);   // évite les voix figées au changement de son
        lastSound = sound;
    }
    if (sound == Off) return;

    const int n = buffer.getNumSamples();
    synth.renderNextBlock (buffer, midi, 0, n);

    // Chorus selon le son
    chorus.setMix (sound == Pad ? 0.45f : (sound == EPiano ? 0.3f : 0.0f));
    if (buffer.getNumChannels() >= 2)
    {
        juce::dsp::AudioBlock<float> block (buffer);
        chorus.process (juce::dsp::ProcessContextReplacing<float> (block));

        juce::Reverb::Parameters p;
        p.roomSize = sound == Pad ? 0.85f : 0.72f;
        p.damping = 0.45f;
        p.width = 1.0f;
        p.wetLevel = reverbAmount * 0.45f;
        p.dryLevel = 1.0f - reverbAmount * 0.35f;
        reverb.setParameters (p);
        reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), n);
    }

    for (int i = 0; i < n; ++i)
    {
        const float g = gain.getNextValue();
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto* d = buffer.getWritePointer (ch);
            d[i] = std::tanh (d[i] * g);   // saturation douce de sécurité
        }
    }
}

} // namespace accordo
