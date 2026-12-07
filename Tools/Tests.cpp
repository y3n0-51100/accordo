// ==============================================================================
//  Tests du moteur Accordo (théorie, voicings, presets, reroll, audio→MIDI, MIDI)
// ==============================================================================
#include "Core/Theory.h"
#include "Core/Voicing.h"
#include "Core/ProgressionLibrary.h"
#include "Core/ChordGenerator.h"
#include "Core/ChordModel.h"
#include "Core/AudioChordDetector.h"
#include "Core/MidiFileIO.h"
#include <iostream>

using namespace accordo;

static int failures = 0, checks = 0;

#define CHECK(cond, msg) do { ++checks; if (! (cond)) { ++failures; std::cout << "  FAIL: " << msg << "\n"; } } while (0)

static std::vector<int> notesOf (const char* symbol, int baseOctave = 60)
{
    ChordSpec s;
    if (! parseChordSymbol (symbol, s)) return {};
    std::vector<int> n;
    if (s.bass >= 0) n.push_back (baseOctave - 12 + s.bass);
    for (auto i : s.intervals) n.push_back (baseOctave + s.root + i);
    return sanitise (n);
}

static void testNaming()
{
    std::cout << "[naming]\n";
    const char* symbols[] = { "C", "Am", "G7", "Fmaj7", "Dm7", "Bm7b5", "Esus4", "Dsus2", "Cadd9", "Am9",
                              "Gmaj9", "C6", "F#m7", "Bb9", "Ebmaj7", "Abmaj9", "C7b9", "E7#9", "Am11", "G13",
                              "Cdim", "Caug", "Cdim7", "G7sus4", "Am7add11" };
    for (auto* sym : symbols)
    {
        const auto n = notesOf (sym);
        const auto name = nameChord (n, juce::String (sym).contains ("b") && ! juce::String (sym).contains ("7b") );
        CHECK (name.valid, sym);
        // Comparaison sur la fondamentale + suffixe (enharmonie possible)
        ChordSpec expected; parseChordSymbol (sym, expected);
        CHECK (name.root == expected.root && name.suffix == expected.suffix,
               juce::String (sym) + " -> " + name.symbol);
    }
    // Renversements
    CHECK (nameChord ({ 47, 55, 62, 67 }, false).symbol == "G/B", "G/B : " + nameChord ({ 47, 55, 62, 67 }, false).symbol);
    CHECK (nameChord ({ 52, 60, 64, 67 }, false).symbol == "C/E", "C/E : " + nameChord ({ 52, 60, 64, 67 }, false).symbol);
    // Romain
    CHECK (romanNumeral (notesOf ("Am9"), 0, Major) == "vi9", "vi9 : " + romanNumeral (notesOf ("Am9"), 0, Major));
    CHECK (romanNumeral (notesOf ("G7"), 0, Major) == "V7", "V7");
    CHECK (romanNumeral (notesOf ("Bb"), 0, Major) == "bVII", "bVII : " + romanNumeral (notesOf ("Bb"), 0, Major));
    CHECK (romanNumeral (notesOf ("F"), 9, Minor) == "VI", "VI en la mineur : " + romanNumeral (notesOf ("F"), 9, Minor));
    CHECK (romanNumeral (notesOf ("Bm7b5"), 0, Major).startsWith ("vii"), "viiø7");
}

static void testPresets()
{
    std::cout << "[presets]\n";
    int total = 0;
    for (auto& p : getFactoryPresets())
    {
        for (auto& sym : p.chords)
        {
            ChordSpec s;
            CHECK (parseChordSymbol (sym, s), p.name + " : symbole invalide " + sym);
            ++total;
        }
        ChordModel m;
        m.loadPreset (p);
        CHECK (m.numFilledSlots() == kNumSlots, p.name + " : touches incomplètes");
        for (int i = 0; i < p.chords.size(); ++i)
        {
            const auto name = m.chordNameFor (i);
            ChordSpec expected; parseChordSymbol (p.chords[i], expected);
            ChordSpec got; specFromNotes (m.getSlot (i).notes, got);
            CHECK (got.root == expected.root, p.name + " slot " + juce::String (i) + " attendu " + p.chords[i] + " obtenu " + name);
            for (auto n : m.getSlot (i).notes) CHECK (n >= 30 && n <= 90, p.name + " note hors plage " + juce::String (n));
        }
    }
    std::cout << "  " << getFactoryPresets().size() << " presets, " << total << " accords, "
              << getGenres().size() << " genres\n";
}

static void testGenerator()
{
    std::cout << "[reroll]\n";
    juce::Random rng (42);
    for (int scale : { (int) Major, (int) Minor, (int) Dorian })
        for (int colour = 0; colour < NumColours; ++colour)
        {
            GeneratorSettings g; g.keyRoot = 2; g.scale = scale; g.colour = colour;
            std::vector<int> prev;
            for (int i = 0; i < 40; ++i)
            {
                auto c = generateChord (g, prev, {}, rng);
                CHECK (c.size() >= 3, "accord trop petit");
                const auto name = nameChord (c, false);
                CHECK (name.valid && name.exact, "accord généré sans nom : " + name.symbol);
                // Toutes les notes doivent être dans la gamme (pas d'emprunt demandé)
                for (auto n : c)
                    CHECK (scaleDegreeOf (n % 12, 2, scale) >= 0, "note hors gamme " + name.symbol);
                prev = c;
            }
        }

    ChordModel m;
    m.toggleLock (0);
    const auto locked = m.getSlot (0).notes;
    m.rerollAll();
    CHECK (m.getSlot (0).notes == locked, "le verrou n'a pas protégé l'accord");
    m.undo();
    CHECK (m.getSlot (0).locked, "undo");

    // Transposition de tonalité
    const auto before = m.getSlot (1).notes;
    m.setKey ((m.getKeyRoot() + 2) % 12, m.getScale());
    CHECK (m.getSlot (1).notes.front() == before.front() + 2 || m.getSlot (1).notes.front() == before.front() - 10, "transposition");
}

static void testFormula()
{
    std::cout << "[formula]\n";
    int out[kMaxChordNotes];
    // Do majeur, 3 notes en tierces, sur Ré → Rém
    int n = formulaChordForNote (62, 0, Major, 3, 0, FVClose, 0, false, 0, out);
    CHECK (n == 3 && out[0] == 62 && out[1] == 65 && out[2] == 69, "Dm formula");
    // 4 notes sur Sol → G7
    n = formulaChordForNote (67, 0, Major, 4, 0, FVClose, 0, false, 0, out);
    CHECK (nameChord (std::vector<int> (out, out + n), false).symbol == "G7", "G7 formula");
    // Note hors gamme (C#) → ramenée à C
    n = formulaChordForNote (61, 0, Major, 3, 0, FVClose, 0, false, 0, out);
    CHECK (out[0] == 60, "snap");
    // Drop 2 + basse
    n = formulaChordForNote (60, 0, Major, 4, 0, FVDrop2, 0, true, 0, out);
    CHECK (n == 5 && nameChord (std::vector<int> (out, out + n), false).symbol == "Cmaj7", "Cmaj7 drop2 + basse");
}

// Synthèse d'un accord "piano-like" : harmoniques décroissantes
static int toneHarmonics = 8;
static double toneSlope = 1.3;
static void addTone (juce::AudioBuffer<float>& b, double sr, int note, double t0, double t1, float amp)
{
    const double f = 440.0 * std::pow (2.0, (note - 69) / 12.0);
    const int s0 = (int) (t0 * sr), s1 = std::min (b.getNumSamples(), (int) (t1 * sr));
    auto* d = b.getWritePointer (0);
    for (int i = s0; i < s1; ++i)
    {
        const double t = (i - s0) / sr;
        const double env = std::min (1.0, t / 0.01) * std::exp (-t * 0.6);
        double v = 0.0;
        for (int h = 1; h <= toneHarmonics; ++h)
            if (f * h < sr * 0.45) v += std::sin (juce::MathConstants<double>::twoPi * f * h * t) / std::pow (h, toneSlope);
        d[i] += (float) (v * env * amp);
    }
}

static juce::AudioBuffer<float> lastBuffer;
static int lastCount = 0;

static void runDetection (const char* label, const std::vector<const char*>& progression, bool strict)
{
    std::cout << "  -- " << label << "\n";
    const double sr = 44100.0;
    const int count = (int) progression.size();
    const double len = 1.6;
    juce::AudioBuffer<float> buf (1, (int) (sr * len * count * 2));
    buf.clear();
    for (int rep = 0; rep < 2; ++rep)
        for (int i = 0; i < count; ++i)
        {
            ChordSpec s; parseChordSymbol (progression[i], s);
            const double t0 = (rep * count + i) * len, t1 = t0 + len;
            const int bassPc = s.bass >= 0 ? s.bass : s.root;
            addTone (buf, sr, 36 + bassPc, t0, t1, 0.25f);
            for (auto iv : s.intervals) addTone (buf, sr, 60 + s.root + iv - (s.root > 6 ? 12 : 0), t0, t1, 0.18f);
        }

    auto r = AudioChordDetector::analyseBuffer (buf, sr, false);
    CHECK (r.ok, "analyse : " + r.error);
    lastBuffer = buf;
    std::cout << "  tonalité : " << keyName (r.keyRoot, r.scale) << " | polyphonie " << r.polyphony << "\n  ";
    int correctRoots = 0, exact = 0, total = 0;
    for (auto& c : r.chords)
    {
        std::cout << c.name << " [" << juce::String (c.start, 1) << "] ";
        const int idx = (int) std::floor ((c.start + c.end) * 0.5 / len) % count;
        ChordSpec e; parseChordSymbol (progression[idx], e);
        ++total;
        if (c.spec.root == e.root) ++correctRoots;
        if (c.spec.root == e.root && c.spec.suffix == e.suffix && c.spec.bass == e.bass) ++exact;
    }
    std::cout << "\n  fondamentales justes " << correctRoots << "/" << total << ", exacts " << exact << "/" << total << "\n";
    CHECK (total >= count * 2 - 2 && total <= count * 2 + 2, juce::String (label) + " nombre de segments " + juce::String (total));
    CHECK (correctRoots >= total - 2, juce::String (label) + " fondamentales");
    if (strict) CHECK (exact >= total * 3 / 4, juce::String (label) + " qualités exactes");
    lastCount = (int) r.chords.size();
}

static void testDetector()
{
    std::cout << "[audio -> midi]\n";
    const double sr = 44100.0;
    toneHarmonics = 8; toneSlope = 1.3;
    runDetection ("piano-like", { "Am", "F", "C", "G", "Dm7", "Esus4", "Fmaj7", "G/B" }, true);
    auto buf = lastBuffer;
    const int nChords = lastCount;
    runDetection ("piano-like riche", { "Cmaj7", "Am9", "Dm7", "G7", "Em7", "Fadd9", "Dsus2", "C/E" }, true);
    toneHarmonics = 24; toneSlope = 1.0;
    runDetection ("pad dent de scie", { "Am", "F", "C", "G", "Dm7", "Esus4", "Fmaj7", "G/B" }, false);
    runDetection ("pad dent de scie riche", { "Cmaj7", "Am9", "Dm7", "G7", "Em7", "Fadd9", "Dsus2", "C/E" }, false);
    toneHarmonics = 8; toneSlope = 1.3;

    // Mélodie seule → doit être signalée
    juce::AudioBuffer<float> mel (1, (int) (sr * 8));
    mel.clear();
    const int line[] = { 69, 72, 74, 76, 74, 72, 71, 69, 67, 69, 72, 76, 77, 76, 74, 72 };
    for (int i = 0; i < 16; ++i) addTone (mel, sr, line[i], i * 0.5, i * 0.5 + 0.45, 0.3f);
    auto m = AudioChordDetector::analyseBuffer (mel, sr, false);
    std::cout << "  mélodie : polyphonie " << m.polyphony << " -> " << (m.looksLikeMelody ? "signalée" : "NON signalée") << "\n";
    CHECK (m.looksLikeMelody && ! m.ok, "la mélodie aurait dû être signalée");

    // Écriture WAV puis lecture fichier (chaîne complète)
    auto wav = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("accordo_test.wav");
    wav.deleteFile();
    {
        juce::WavAudioFormat fmt;
        std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (new juce::FileOutputStream (wav), sr, 1, 16, {}, 0));
        w->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
    }
    auto rf = AudioChordDetector::analyseFile (wav, false);
    CHECK (rf.ok && (int) rf.chords.size() == nChords, "analyse fichier WAV");
}

static void testMidi()
{
    std::cout << "[midi]\n";
    std::vector<std::vector<int>> chords { notesOf ("Am9"), notesOf ("Fmaj7"), notesOf ("C"), notesOf ("G/B") };
    auto f = midiio::writeChordSequence (chords, 4.0, 124.0, 33, "Test Export");
    CHECK (f.existsAsFile(), "export");
    auto r = midiio::importChords (f);
    CHECK (r.ok, "import : " + r.error);
    CHECK (r.chords.size() == 4, "import nombre " + juce::String ((int) r.chords.size()));
    if (r.chords.size() == 4)
        for (int i = 0; i < 4; ++i)
        {
            auto expected = chords[(size_t) i]; expected.push_back (33);
            CHECK (sanitise (expected) == r.chords[(size_t) i], "import accord " + juce::String (i));
        }
    std::vector<midiio::TakeNote> take { { 0.02, 0.9, 60, 100 }, { 0.51, 1.2, 64, 90 } };
    CHECK (midiio::writeTake (take, 120.0, true, "Take").existsAsFile(), "take");
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    testNaming();
    testFormula();
    testPresets();
    testGenerator();
    testMidi();
    testDetector();
    std::cout << "\n" << (checks - failures) << "/" << checks << " vérifications OK\n";
    return failures == 0 ? 0 : 1;
}
