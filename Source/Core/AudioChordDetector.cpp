#include "AudioChordDetector.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <set>

namespace accordo
{
static int mod12 (int v) noexcept { return ((v % 12) + 12) % 12; }

// Plage de notes analysées (MIDI)
static constexpr int kLowNote  = 28;   // ~41 Hz
static constexpr int kHighNote = 100;  // ~2.6 kHz
static constexpr int kNumNotes = kHighNote - kLowNote + 1;

juce::String AudioChordDetector::supportedWildcard()
{
    return "*.wav;*.wave;*.aif;*.aiff;*.mp3;*.m4a;*.flac";
}

bool AudioChordDetector::isSupportedAudioFile (const juce::File& f)
{
    const auto ext = f.getFileExtension().toLowerCase();
    return ext == ".wav" || ext == ".wave" || ext == ".aif" || ext == ".aiff"
        || ext == ".mp3" || ext == ".m4a" || ext == ".flac";
}

std::vector<std::vector<int>> DetectionResult::distinctChords() const
{
    std::vector<std::vector<int>> out;
    juce::StringArray seen;
    for (auto& c : chords)
    {
        if (c.notes.empty() || seen.contains (c.name)) continue;
        seen.add (c.name);
        out.push_back (c.notes);
        if ((int) out.size() >= kNumSlots) break;
    }
    return out;
}

// ------------------------------------------------------------------------------
//  Lecture fichier
// ------------------------------------------------------------------------------
DetectionResult AudioChordDetector::analyseFile (const juce::File& file, bool force, Progress progress)
{
    DetectionResult r;
    r.fileName = file.getFileName();

    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
    if (reader == nullptr)
    {
        r.error = "This file can't be read. Use WAV, AIFF, MP3, M4A or FLAC.";
        return r;
    }

    const double sr = reader->sampleRate;
    const double seconds = (double) reader->lengthInSamples / sr;
    if (seconds > kMaxSeconds + 0.5)
    {
        r.error = "File is longer than 5 minutes. Trim it and drop it again.";
        return r;
    }
    if (seconds < 0.5)
    {
        r.error = "File is too short to analyse.";
        return r;
    }

    const int numSamples = (int) reader->lengthInSamples;
    const int numCh = juce::jmax (1, (int) reader->numChannels);
    juce::AudioBuffer<float> buffer (numCh, numSamples);
    reader->read (&buffer, 0, numSamples, 0, true, true);

    juce::AudioBuffer<float> mono (1, numSamples);
    mono.clear();
    for (int ch = 0; ch < numCh; ++ch)
        mono.addFrom (0, 0, buffer, ch, 0, numSamples, 1.0f / (float) numCh);

    auto result = analyseBuffer (mono, sr, force, progress);
    result.fileName = file.getFileName();
    return result;
}

// ------------------------------------------------------------------------------
//  Raffinement d'un accord à partir d'un chroma moyen (max = 1)
// ------------------------------------------------------------------------------
static ChordSpec refineChord (int root, bool minor, const std::array<double, 12>& cIn, const std::array<double, 12>& bassChroma, double bassFloor)
{
    // Normalisation par la plus forte note hors fondamentale (la basse gonfle la fondamentale)
    std::array<double, 12> c = cIn;
    double top = 1.0e-9;
    for (int i = 1; i < 12; ++i) top = std::max (top, c[(size_t) mod12 (root + i)]);
    for (auto& v : c) v = std::min (1.0, v / top);
    auto at = [&] (int interval) { return c[(size_t) mod12 (root + interval)]; };

    std::vector<int> iv { 0 };
    const int third = minor ? 3 : 4;
    bool sus = false;

    if (at (third) < 0.3 && at (5) > 0.55)      { iv.push_back (5); sus = true; }
    else if (at (third) < 0.3 && at (2) > 0.55) { iv.push_back (2); sus = true; }
    else                                         iv.push_back (third);

    // Quinte (diminuée si la juste est absente)
    if (minor && at (7) < 0.3 && at (6) > 0.55) iv.push_back (6);
    else                                         iv.push_back (7);

    // Septième
    const double b7 = at (10), m7 = at (11);
    bool hasSeventh = false;
    if (std::max (b7, m7) > 0.55)
    {
        iv.push_back (b7 >= m7 ? 10 : 11);
        hasSeventh = true;
    }

    // Neuvième (si pas déjà sus2)
    if (! sus && at (2) > 0.55) iv.push_back (14);

    // Sixte (sans septième)
    if (! hasSeventh && at (9) > 0.6) iv.push_back (9);

    // Onzième sur les accords mineurs à septième
    if (minor && hasSeventh && ! sus && at (5) > 0.6) iv.push_back (17);

    std::sort (iv.begin(), iv.end());

    // On ne garde que des qualités connues : sinon on retire les extensions une à une
    auto findSuffix = [] (const std::vector<int>& intervals, juce::String& suffix)
    {
        std::set<int> s;
        for (auto i : intervals) s.insert (mod12 (i));
        for (auto& q : getQualities())
        {
            std::set<int> qs;
            for (auto i : q.intervals) qs.insert (mod12 (i));
            if (qs == s) { suffix = q.suffix; return true; }
        }
        return false;
    };

    ChordSpec spec;
    spec.root = mod12 (root);
    juce::String suffix;
    while (! findSuffix (iv, suffix) && iv.size() > 3)
        iv.pop_back();
    if (! findSuffix (iv, suffix))
    {
        iv = { 0, third, 7 };
        suffix = minor ? "m" : "";
    }
    spec.intervals = iv;
    spec.suffix = suffix;

    // Basse : renversement si une autre note domine nettement le registre grave
    int bassPc = 0;
    for (int i = 1; i < 12; ++i)
        if (bassChroma[(size_t) i] > bassChroma[(size_t) bassPc]) bassPc = i;

    if (bassPc != spec.root && bassChroma[(size_t) bassPc] > bassFloor)
    {
        bool chordTone = false;
        for (auto i : iv) chordTone |= (mod12 (spec.root + i) == bassPc);
        const double ratio = bassChroma[(size_t) bassPc] / juce::jmax (1.0e-9, bassChroma[(size_t) spec.root]);
        if ((chordTone && ratio > 1.3) || (! chordTone && ratio > 1.8))
            spec.bass = bassPc;
    }
    return spec;
}

// ------------------------------------------------------------------------------
//  Analyse principale
// ------------------------------------------------------------------------------
DetectionResult AudioChordDetector::analyseBuffer (const juce::AudioBuffer<float>& mono, double sampleRate,
                                                   bool force, Progress progress)
{
    DetectionResult r;
    r.duration = (double) mono.getNumSamples() / sampleRate;

    auto report = [&progress] (float p) { return progress ? progress (p) : true; };

    // ---------------------------------------------------------- 1. sous-échantillonnage (~11 kHz)
    const int factor = juce::jmax (1, (int) std::floor (sampleRate / 11025.0 + 0.5));
    const double fs = sampleRate / factor;
    std::vector<float> x;
    {
        const int taps = 8 * factor + 1;
        const int half = taps / 2;
        const double fc = 0.45 / factor;   // fréquence de coupure (cycles/échantillon)
        std::vector<float> h ((size_t) taps);
        for (int i = 0; i < taps; ++i)
        {
            const double n = i - half;
            const double sinc = (n == 0.0) ? 2.0 * fc : std::sin (2.0 * juce::MathConstants<double>::pi * fc * n) / (juce::MathConstants<double>::pi * n);
            const double w = 0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / (taps - 1));
            h[(size_t) i] = (float) (sinc * w);
        }
        const float* in = mono.getReadPointer (0);
        const int len = mono.getNumSamples();
        x.resize ((size_t) (len / factor));
        for (size_t m = 0; m < x.size(); ++m)
        {
            const int centre = (int) m * factor;
            double acc = 0.0;
            for (int k = 0; k < taps; ++k)
            {
                const int idx = centre + k - half;
                if (idx >= 0 && idx < len) acc += h[(size_t) k] * in[idx];
            }
            x[m] = (float) acc;
        }
    }
    if (! report (0.1f)) { r.error = "Cancelled"; return r; }

    // ---------------------------------------------------------- 2. STFT + énergie par note
    constexpr int fftOrder = 13;
    constexpr int N = 1 << fftOrder;   // 8192
    constexpr int hop = 512;
    const double hopSeconds = hop / fs;

    juce::dsp::FFT fft (fftOrder);
    std::vector<float> window ((size_t) N), frame ((size_t) N * 2);
    for (int i = 0; i < N; ++i)
        window[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / (N - 1)));

    // Table bin → (note, poids)
    struct BinMap { int bin; int note; float weight; };
    std::vector<BinMap> binMap;
    for (int k = 1; k < N / 2; ++k)
    {
        const double f = k * fs / N;
        if (f < 38.0 || f > 2800.0) continue;
        const double m = 69.0 + 12.0 * std::log2 (f / 440.0);
        // Chaque bin ne nourrit que la note la plus proche (limite les fuites entre demi-tons)
        const int n = (int) std::lround (m);
        const double d = std::abs (m - n);
        if (n >= kLowNote && n <= kHighNote)
            binMap.push_back ({ k, n, (float) std::pow (std::cos (d * juce::MathConstants<double>::pi), 2.0) });
    }

    const int numFrames = juce::jmax (1, ((int) x.size() - N) / hop + 1);
    std::vector<std::array<double, 12>> chroma ((size_t) numFrames), bassChroma ((size_t) numFrames);
    std::vector<double> frameEnergy ((size_t) numFrames, 0.0);
    std::vector<int> polyphony ((size_t) numFrames, 0);

    // Poids de suppression des harmoniques (2 à 6)
    static const int    harmOffset[] = { 12, 19, 24, 28, 31, 34, 36, 38, 40 };
    static const double harmAlpha[]  = { 0.45, 0.33, 0.24, 0.19, 0.16, 0.14, 0.12, 0.10, 0.09 };

    for (int f = 0; f < numFrames; ++f)
    {
        const int start = f * hop;
        double energy = 0.0;
        std::fill (frame.begin(), frame.end(), 0.0f);
        for (int i = 0; i < N; ++i)
        {
            const int idx = start + i;
            const float s = idx < (int) x.size() ? x[(size_t) idx] : 0.0f;
            frame[(size_t) i] = s * window[(size_t) i];
            energy += (double) s * s;
        }
        frameEnergy[(size_t) f] = std::sqrt (energy / N);
        fft.performFrequencyOnlyForwardTransform (frame.data(), true);

        std::array<double, kNumNotes> e {};
        for (auto& b : binMap)
            e[(size_t) (b.note - kLowNote)] += b.weight * frame[(size_t) b.bin];

        // Suppression des harmoniques (du grave vers l'aigu)
        for (int n = 0; n < kNumNotes; ++n)
            for (int h = 0; h < 9; ++h)
            {
                const int t = n + harmOffset[h];
                if (t < kNumNotes) e[(size_t) t] = std::max (0.0, e[(size_t) t] - harmAlpha[h] * e[(size_t) n]);
            }

        double emax = 1.0e-12;
        for (auto v : e) emax = std::max (emax, v);

        std::array<double, 12> c {}, b {}, lin {};
        for (int n = 0; n < kNumNotes; ++n)
            lin[(size_t) mod12 (n + kLowNote)] += e[(size_t) n];
        for (int n = 0; n < kNumNotes; ++n)
        {
            const double v = std::log1p (20.0 * e[(size_t) n] / emax);
            const int note = n + kLowNote;
            c[(size_t) mod12 (note)] += v;
            if (note <= 52) b[(size_t) mod12 (note)] += v * (note <= 47 ? 1.0 : 0.5);
        }
        chroma[(size_t) f] = c;
        bassChroma[(size_t) f] = b;

        double lmax = 1.0e-12;
        for (auto v : lin) lmax = std::max (lmax, v);
        int poly = 0;
        for (auto v : lin) if (v / lmax > 0.3) ++poly;
        polyphony[(size_t) f] = poly;

        if ((f & 63) == 0 && ! report (0.1f + 0.7f * (float) f / (float) numFrames)) { r.error = "Cancelled"; return r; }
    }

    // ---------------------------------------------------------- 3. silence
    const double maxEnergy = *std::max_element (frameEnergy.begin(), frameEnergy.end());
    if (maxEnergy < 1.0e-5) { r.error = "The file is silent."; return r; }
    const double silenceThreshold = maxEnergy * std::pow (10.0, -40.0 / 20.0);
    std::vector<bool> voiced ((size_t) numFrames);
    for (int f = 0; f < numFrames; ++f) voiced[(size_t) f] = frameEnergy[(size_t) f] > silenceThreshold;

    // ---------------------------------------------------------- 4. lissage (±3 trames)
    std::vector<std::array<double, 12>> smooth ((size_t) numFrames);
    for (int f = 0; f < numFrames; ++f)
    {
        std::array<double, 12> acc {};
        int cnt = 0;
        for (int d = -3; d <= 3; ++d)
        {
            const int g = f + d;
            if (g < 0 || g >= numFrames || ! voiced[(size_t) g]) continue;
            for (int i = 0; i < 12; ++i) acc[(size_t) i] += chroma[(size_t) g][(size_t) i];
            ++cnt;
        }
        smooth[(size_t) f] = acc;
    }

    // ---------------------------------------------------------- 5. mélodie ?
    {
        std::vector<int> polys;
        for (int f = 0; f < numFrames; ++f) if (voiced[(size_t) f]) polys.push_back (polyphony[(size_t) f]);
        if (polys.empty()) { r.error = "No audible content found."; return r; }
        std::sort (polys.begin(), polys.end());
        const double median = polys[polys.size() / 2];
        const double richFrames = (double) std::count_if (polys.begin(), polys.end(), [] (int p) { return p >= 3; }) / (double) polys.size();
        r.polyphony = (float) median;
        r.looksLikeMelody = (median <= 1.0) || (median <= 2.0 && richFrames < 0.25);
        if (r.looksLikeMelody && ! force)
        {
            r.error = "This sounds like a melody, not chords. Chord loops and pads work best.";
            return r;
        }
    }

    // ---------------------------------------------------------- 6. HMM / Viterbi (24 triades + N)
    constexpr int numStates = 25;   // 0-11 majeur, 12-23 mineur, 24 = pas d'accord
    std::array<std::array<double, 12>, 24> templates {};
    for (int root = 0; root < 12; ++root)
    {
        for (int q = 0; q < 2; ++q)
        {
            auto& t = templates[(size_t) (root + q * 12)];
            t[(size_t) root] = 1.0;
            t[(size_t) mod12 (root + (q == 0 ? 4 : 3))] = 0.9;
            t[(size_t) mod12 (root + 7)] = 0.8;
            double norm = 0; for (auto v : t) norm += v * v;
            norm = std::sqrt (norm);
            for (auto& v : t) v /= norm;
        }
    }

    const double stay = std::log (0.965);
    const double move = std::log ((1.0 - 0.965) / (numStates - 1));
    std::vector<std::array<double, numStates>> delta ((size_t) numFrames);
    std::vector<std::array<int, numStates>> back ((size_t) numFrames);
    std::vector<std::array<double, numStates>> emission ((size_t) numFrames);

    for (int f = 0; f < numFrames; ++f)
    {
        const auto& c = smooth[(size_t) f];
        double norm = 0; for (auto v : c) norm += v * v;
        norm = std::sqrt (norm);
        for (int s = 0; s < 24; ++s)
        {
            double sim = 0.0;
            if (norm > 1.0e-9)
                for (int i = 0; i < 12; ++i) sim += c[(size_t) i] / norm * templates[(size_t) s][(size_t) i];
            emission[(size_t) f][(size_t) s] = sim;
        }
        emission[(size_t) f][24] = voiced[(size_t) f] ? 0.25 : 1.2;
    }

    for (int s = 0; s < numStates; ++s) delta[0][(size_t) s] = 14.0 * emission[0][(size_t) s];
    for (int f = 1; f < numFrames; ++f)
    {
        for (int s = 0; s < numStates; ++s)
        {
            double best = -1.0e300; int arg = 0;
            for (int p = 0; p < numStates; ++p)
            {
                const double v = delta[(size_t) f - 1][(size_t) p] + (p == s ? stay : move);
                if (v > best) { best = v; arg = p; }
            }
            delta[(size_t) f][(size_t) s] = best + 14.0 * emission[(size_t) f][(size_t) s];
            back[(size_t) f][(size_t) s] = arg;
        }
    }
    std::vector<int> path ((size_t) numFrames);
    {
        int s = 0;
        for (int i = 1; i < numStates; ++i) if (delta.back()[(size_t) i] > delta.back()[(size_t) s]) s = i;
        for (int f = numFrames - 1; f >= 0; --f)
        {
            path[(size_t) f] = s;
            if (f > 0) s = back[(size_t) f][(size_t) s];
        }
    }
    if (! report (0.9f)) { r.error = "Cancelled"; return r; }

    // ---------------------------------------------------------- 7. segments
    struct Seg { int state; int f0, f1; };
    std::vector<Seg> segs;
    for (int f = 0; f < numFrames; ++f)
    {
        if (segs.empty() || segs.back().state != path[(size_t) f]) segs.push_back ({ path[(size_t) f], f, f + 1 });
        else segs.back().f1 = f + 1;
    }
    // Fusion des segments trop courts (< 0.35 s)
    const int minFrames = juce::jmax (1, (int) std::ceil (0.35 / hopSeconds));
    bool changed = true;
    while (changed && segs.size() > 1)
    {
        changed = false;
        for (size_t i = 0; i < segs.size(); ++i)
        {
            if (segs[i].f1 - segs[i].f0 >= minFrames) continue;
            if (i > 0) segs[i - 1].f1 = segs[i].f1;
            else       segs[i + 1].f0 = segs[i].f0;
            segs.erase (segs.begin() + (long) i);
            changed = true;
            break;
        }
        for (size_t i = 1; i < segs.size(); ++i)
            if (segs[i].state == segs[i - 1].state)
            {
                segs[i - 1].f1 = segs[i].f1;
                segs.erase (segs.begin() + (long) i);
                changed = true;
                break;
            }
    }

    // ---------------------------------------------------------- 8. raffinement + tonalité
    std::array<double, 12> keyHist {};
    std::vector<ChordSpec> specs;
    std::vector<Seg> kept;
    std::vector<float> confidences;

    for (auto& s : segs)
    {
        if (s.state == 24) continue;
        std::array<double, 12> avg {}, bavg {};
        double conf = 0.0; int cnt = 0;
        for (int f = s.f0; f < s.f1; ++f)
        {
            if (! voiced[(size_t) f]) continue;
            for (int i = 0; i < 12; ++i)
            {
                avg[(size_t) i] += chroma[(size_t) f][(size_t) i];
                bavg[(size_t) i] += bassChroma[(size_t) f][(size_t) i];
            }
            conf += emission[(size_t) f][(size_t) s.state];
            ++cnt;
        }
        if (cnt == 0) continue;
        const double mx = std::max (1.0e-9, *std::max_element (avg.begin(), avg.end()));
        for (auto& v : avg) v /= mx;
        for (auto& v : bavg) v /= cnt;   // moyenne par trame (échelle log : ~4.6 = note pleine)

        const int root = s.state % 12;
        const bool minor = s.state >= 12;
        auto spec = refineChord (root, minor, avg, bavg, 2.0);
        specs.push_back (spec);
        kept.push_back (s);
        confidences.push_back ((float) (conf / cnt));

        const double dur = (s.f1 - s.f0) * hopSeconds;
        for (int i = 0; i < 12; ++i) keyHist[(size_t) i] += avg[(size_t) i] * dur;
    }

    if (specs.empty()) { r.error = "No chords were found in this file."; return r; }

    const auto key = estimateKey (keyHist);
    r.keyRoot = key.root;
    r.scale = key.scale;

    const auto voiced2 = voiceProgression (specs, VoicingStyle::Close);
    const bool flats = keyUsesFlats (key.root, key.scale);
    for (size_t i = 0; i < specs.size(); ++i)
    {
        DetectedChord dc;
        dc.start = kept[i].f0 * hopSeconds;
        dc.end = std::min (r.duration, kept[i].f1 * hopSeconds + (N - hop) / fs * 0.5);
        dc.spec = specs[i];
        dc.notes = voiced2[i];
        dc.name = chordSymbol (specs[i], flats);
        dc.confidence = confidences[i];
        r.chords.push_back (dc);
    }
    // Les fins de segments recouvrent le début du suivant : on les recolle
    for (size_t i = 0; i + 1 < r.chords.size(); ++i)
        r.chords[i].end = r.chords[i + 1].start;

    r.ok = true;
    report (1.0f);
    return r;
}

} // namespace accordo
