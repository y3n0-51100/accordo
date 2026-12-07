#include "Theory.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace accordo
{
// ==============================================================================
//  Gammes
// ==============================================================================
static const std::array<ScaleInfo, NumScales> kScales {{
    { "Major",             { 0, 2, 4, 5, 7, 9, 11 },  0, false },
    { "Minor",             { 0, 2, 3, 5, 7, 8, 10 },  9, true  },
    { "Dorian",            { 0, 2, 3, 5, 7, 9, 10 },  2, true  },
    { "Phrygian",          { 0, 1, 3, 5, 7, 8, 10 },  4, true  },
    { "Lydian",            { 0, 2, 4, 6, 7, 9, 11 },  5, false },
    { "Mixolydian",        { 0, 2, 4, 5, 7, 9, 10 },  7, false },
    { "Locrian",           { 0, 1, 3, 5, 6, 8, 10 }, 11, true  },
    { "Harmonic Minor",    { 0, 2, 3, 5, 7, 8, 11 },  9, true  },
    { "Melodic Minor",     { 0, 2, 3, 5, 7, 9, 11 },  9, true  },
    { "Phrygian Dominant", { 0, 1, 4, 5, 7, 8, 10 },  4, false },
    { "Harmonic Major",    { 0, 2, 4, 5, 7, 8, 11 },  0, false },
    { "Hungarian Minor",   { 0, 2, 3, 6, 7, 8, 11 },  9, true  },
}};

const ScaleInfo& getScaleInfo (int scale) noexcept
{
    return kScales[(size_t) juce::jlimit (0, (int) NumScales - 1, scale)];
}

juce::StringArray getScaleNames()
{
    juce::StringArray names;
    for (auto& s : kScales)
        names.add (s.name);
    return names;
}

static int mod12 (int v) noexcept { return ((v % 12) + 12) % 12; }

bool keyUsesFlats (int keyRoot, int scale) noexcept
{
    // Armure de la tonalité majeure parente : F, Bb, Eb, Ab, Db, Gb → bémols
    const int parent = mod12 (keyRoot - getScaleInfo (scale).parentMajorOffset);
    return parent == 5 || parent == 10 || parent == 3 || parent == 8 || parent == 1 || parent == 6;
}

juce::String pitchClassName (int pc, bool flats)
{
    static const char* sharpNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* flatNames[]  = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
    return flats ? flatNames[mod12 (pc)] : sharpNames[mod12 (pc)];
}

juce::String noteName (int midiNote, bool flats)
{
    // Convention Ableton Live / Yamaha : 60 = C3
    return pitchClassName (midiNote, flats) + juce::String (midiNote / 12 - 2);
}

juce::String keyRootName (int root, int scale)
{
    // Nom usuel de la tonique selon le mode (Db majeur mais C# mineur…)
    static const char* majorNames[] = { "C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    static const char* minorNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "Bb", "B" };
    return getScaleInfo (scale).minorish ? minorNames[mod12 (root)] : majorNames[mod12 (root)];
}

juce::String keyName (int root, int scale)
{
    return keyRootName (root, scale) + " " + getScaleInfo (scale).name;
}

int scaleDegreeOf (int pitchClass, int keyRoot, int scale) noexcept
{
    const auto& s = getScaleInfo (scale);
    const int rel = mod12 (pitchClass - keyRoot);
    for (int i = 0; i < 7; ++i)
        if (s.steps[(size_t) i] == rel)
            return i;
    return -1;
}

int snapToScale (int midiNote, int keyRoot, int scale) noexcept
{
    for (int n = midiNote; n > midiNote - 12; --n)
        if (scaleDegreeOf (mod12 (n), keyRoot, scale) >= 0)
            return n;
    return midiNote;
}

// ==============================================================================
//  Qualités d'accords
// ==============================================================================
const std::vector<ChordQuality>& getQualities()
{
    static const std::vector<ChordQuality> q {
        { "",        { 0, 4, 7 }, 0 },
        { "m",       { 0, 3, 7 }, 0 },
        { "5",       { 0, 7 }, 0 },
        { "dim",     { 0, 3, 6 }, 1 },
        { "aug",     { 0, 4, 8 }, 2 },
        { "sus2",    { 0, 2, 7 }, 1 },
        { "sus4",    { 0, 5, 7 }, 1 },
        { "6",       { 0, 4, 7, 9 }, 2 },
        { "m6",      { 0, 3, 7, 9 }, 2 },
        { "7",       { 0, 4, 7, 10 }, 1 },
        { "maj7",    { 0, 4, 7, 11 }, 1 },
        { "m7",      { 0, 3, 7, 10 }, 1 },
        { "mMaj7",   { 0, 3, 7, 11 }, 3 },
        { "m7b5",    { 0, 3, 6, 10 }, 2 },
        { "dim7",    { 0, 3, 6, 9 }, 2 },
        { "7sus4",   { 0, 5, 7, 10 }, 2 },
        { "add9",    { 0, 4, 7, 14 }, 2 },
        { "madd9",   { 0, 3, 7, 14 }, 2 },
        { "add11",   { 0, 4, 7, 17 }, 3 },
        { "madd11",  { 0, 3, 7, 17 }, 3 },
        { "6/9",     { 0, 4, 7, 9, 14 }, 3 },
        { "m6/9",    { 0, 3, 7, 9, 14 }, 3 },
        { "9",       { 0, 4, 7, 10, 14 }, 2 },
        { "maj9",    { 0, 4, 7, 11, 14 }, 2 },
        { "m9",      { 0, 3, 7, 10, 14 }, 2 },
        { "9sus4",   { 0, 5, 7, 10, 14 }, 3 },
        { "7b9",     { 0, 4, 7, 10, 13 }, 3 },
        { "7#9",     { 0, 4, 7, 10, 15 }, 3 },
        { "m7add11", { 0, 3, 7, 10, 17 }, 3 },
        { "maj7#11", { 0, 4, 7, 11, 18 }, 4 },
        { "m11",     { 0, 3, 7, 10, 14, 17 }, 3 },
        { "11",      { 0, 4, 7, 10, 14, 17 }, 4 },
        { "13",      { 0, 4, 7, 10, 14, 21 }, 3 },
        { "maj13",   { 0, 4, 7, 11, 14, 21 }, 4 },
        { "m13",     { 0, 3, 7, 10, 14, 21 }, 4 },
    };
    return q;
}

bool ChordSpec::isMinorish() const
{
    bool hasMinorThird = false, hasMajorThird = false;
    for (auto i : intervals)
    {
        hasMinorThird |= (mod12 (i) == 3);
        hasMajorThird |= (mod12 (i) == 4);
    }
    return hasMinorThird && ! hasMajorThird;
}

static int pitchClassFromLetter (juce::juce_wchar c)
{
    switch (juce::CharacterFunctions::toUpperCase (c))
    {
        case 'C': return 0;  case 'D': return 2;  case 'E': return 4;
        case 'F': return 5;  case 'G': return 7;  case 'A': return 9;
        case 'B': return 11; default: return -1;
    }
}

// Lit une note "C", "C#", "Db" au début de s ; renvoie le nombre de caractères lus
static int readNote (const juce::String& s, int& pc)
{
    if (s.isEmpty()) return 0;
    pc = pitchClassFromLetter (s[0]);
    if (pc < 0) return 0;
    int used = 1;
    if (s.length() > 1 && (s[1] == '#' || s[1] == 'b'))
    {
        pc = mod12 (pc + (s[1] == '#' ? 1 : -1));
        used = 2;
    }
    return used;
}

bool parseChordSymbol (const juce::String& symbolIn, ChordSpec& out)
{
    auto symbol = symbolIn.trim();
    int root = 0;
    const int used = readNote (symbol, root);
    if (used == 0) return false;

    auto rest = symbol.substring (used);
    int bass = -1;
    const int slash = rest.lastIndexOfChar ('/');
    if (slash >= 0)
    {
        const auto after = rest.substring (slash + 1);
        int b = 0;
        // "6/9" n'est pas une basse : on vérifie qu'une note suit
        if (readNote (after, b) == after.length() && after.isNotEmpty())
        {
            bass = b;
            rest = rest.substring (0, slash);
        }
    }

    // Alias usuels
    if (rest == "M7" || rest == "Maj7")   rest = "maj7";
    if (rest == "min")                    rest = "m";
    if (rest == "min7" || rest == "-7")   rest = "m7";
    if (rest == "ø" || rest == "ø7")      rest = "m7b5";
    if (rest == "°")                      rest = "dim";
    if (rest == "+")                      rest = "aug";
    if (rest == "sus")                    rest = "sus4";
    if (rest == "2")                      rest = "sus2";

    for (auto& q : getQualities())
    {
        if (rest == q.suffix)
        {
            out.root = root;
            out.intervals = q.intervals;
            out.bass = (bass == root ? -1 : bass);
            out.suffix = q.suffix;
            return true;
        }
    }
    return false;
}

juce::String chordSymbol (const ChordSpec& spec, bool flats)
{
    auto s = pitchClassName (spec.root, flats) + spec.suffix;
    if (spec.bass >= 0 && spec.bass != spec.root)
        s << "/" << pitchClassName (spec.bass, flats);
    return s;
}

// ==============================================================================
//  Nommage d'un ensemble de notes
// ==============================================================================
static std::set<int> pcSetOf (const std::vector<int>& intervals)
{
    std::set<int> s;
    for (auto i : intervals) s.insert (mod12 (i));
    return s;
}

ChordName nameChord (const std::vector<int>& notesIn, bool flats)
{
    ChordName result;
    if (notesIn.empty()) return result;

    auto notes = notesIn;
    std::sort (notes.begin(), notes.end());
    const int bassPc = mod12 (notes.front());

    std::set<int> pcs;
    for (auto n : notes) pcs.insert (mod12 (n));

    if (pcs.size() == 1)
    {
        result.symbol = pitchClassName (bassPc, flats);
        result.root = bassPc; result.bassPc = bassPc; result.valid = true; result.exact = true;
        result.suffix = "(note)";
        result.symbol << " (note)";
        return result;
    }

    struct Candidate { int score; int root; const ChordQuality* q; bool slashOnly; };
    Candidate best { -1000, -1, nullptr, false };

    // Combien de fois la note de basse apparaît-elle ? (pour tester "basse étrangère")
    int bassCount = 0;
    for (auto n : notes) if (mod12 (n) == bassPc) ++bassCount;

    auto tryMatch = [&] (const std::set<int>& set, bool excludingBass)
    {
        for (int root : set)
        {
            std::set<int> rel;
            for (int pc : set) rel.insert (mod12 (pc - root));

            for (auto& q : getQualities())
            {
                const auto qs = pcSetOf (q.intervals);
                bool exact = (rel == qs);
                bool omit5 = false;
                if (! exact && qs.count (7) && qs.size() >= 4)
                {
                    auto q5 = qs; q5.erase (7);
                    if (rel == q5) { exact = true; omit5 = true; }
                }
                if (! exact) continue;

                int score = 100 - q.complexity * 3;
                if (omit5) score -= 2;
                if (excludingBass) score -= 9;
                else if (root != bassPc) score -= 6;
                // Les accords "5" (quinte seule) ne priment pas
                if (juce::String (q.suffix) == "5") score -= 1;

                if (score > best.score)
                    best = { score, root, &q, excludingBass };
            }
        }
    };

    tryMatch (pcs, false);
    if (bassCount == 1 && pcs.size() >= 3)
    {
        auto withoutBass = pcs; withoutBass.erase (bassPc);
        tryMatch (withoutBass, true);
    }

    if (best.q != nullptr)
    {
        result.root = best.root;
        result.bassPc = bassPc;
        result.suffix = best.q->suffix;
        result.symbol = pitchClassName (best.root, flats) + best.q->suffix;
        if (bassPc != best.root)
            result.symbol << "/" << pitchClassName (bassPc, flats);
        result.valid = true;
        result.exact = true;
        return result;
    }

    // Aucun modèle exact : liste des notes (agrégat)
    juce::StringArray parts;
    for (int pc : pcs) parts.add (pitchClassName (pc, flats));
    result.symbol = parts.joinIntoString (juce::String::fromUTF8 ("\xc2\xb7"));
    result.root = bassPc; result.bassPc = bassPc; result.valid = true; result.exact = false;
    return result;
}

bool specFromNotes (const std::vector<int>& notes, ChordSpec& out)
{
    const auto name = nameChord (notes, false);
    if (! name.valid || ! name.exact || name.suffix == "(note)")
    {
        if (notes.empty()) return false;
        // Repli : fondamentale = basse, intervalles bruts
        auto sorted = notes; std::sort (sorted.begin(), sorted.end());
        out.root = mod12 (sorted.front());
        out.intervals.clear();
        std::set<int> rel;
        for (auto n : sorted) rel.insert (mod12 (n - sorted.front()));
        out.intervals.assign (rel.begin(), rel.end());
        out.bass = -1;
        out.suffix = {};
        return true;
    }
    for (auto& q : getQualities())
    {
        if (name.suffix == q.suffix)
        {
            out.root = name.root;
            out.intervals = q.intervals;
            out.bass = (name.bassPc != name.root ? name.bassPc : -1);
            out.suffix = q.suffix;
            return true;
        }
    }
    return false;
}

// ==============================================================================
//  Chiffrage romain
// ==============================================================================
juce::String romanNumeral (const std::vector<int>& notes, int keyRoot, int scale)
{
    if (notes.size() < 2) return {};
    const auto name = nameChord (notes, false);
    if (! name.valid || ! name.exact || name.suffix == "(note)") return {};

    static const char* upper[] = { "I", "II", "III", "IV", "V", "VI", "VII" };
    static const char* chromatic[] = { "I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII" };

    const auto suffix = name.suffix;
    const bool isDim   = suffix.startsWith ("dim") || suffix == "m7b5";
    const bool isMinor = (suffix.startsWith ("m") && ! suffix.startsWith ("maj")) || isDim;
    const bool isAug   = suffix == "aug";

    juce::String numeral;
    const int degree = scaleDegreeOf (name.root, keyRoot, scale);
    if (degree >= 0) numeral = upper[degree];
    else             numeral = chromatic[mod12 (name.root - keyRoot)];

    if (isMinor) numeral = numeral.toLowerCase().replace ("#iv", "#iv").replace ("b", "b");

    juce::String tail;
    if (suffix == "dim")        tail = juce::String::fromUTF8 ("\xc2\xb0");
    else if (suffix == "dim7")  tail = juce::String::fromUTF8 ("\xc2\xb0" "7");
    else if (suffix == "m7b5")  tail = juce::String::fromUTF8 ("\xc3\xb8" "7");
    else if (isAug)             tail = "+";
    else if (suffix == "m")     tail = {};
    else if (suffix.startsWith ("m") && ! suffix.startsWith ("maj")) tail = suffix.substring (1);
    else                        tail = suffix;

    return numeral + tail;
}

// ==============================================================================
//  Accords diatoniques (sans allocation)
// ==============================================================================
int buildDiatonicIntervals (int degree, int scale, int numNotes, int stackStep, int* out) noexcept
{
    const auto& s = getScaleInfo (scale).steps;
    numNotes = juce::jlimit (1, 7, numNotes);
    stackStep = juce::jlimit (1, 6, stackStep);
    degree = ((degree % 7) + 7) % 7;
    const int rootSemis = s[(size_t) degree];

    for (int k = 0; k < numNotes; ++k)
    {
        const int idx = degree + k * stackStep;
        const int octave = idx / 7;
        out[k] = s[(size_t) (idx % 7)] + 12 * octave - rootSemis;
    }
    return numNotes;
}

// ==============================================================================
//  Estimation de tonalité (profils de Krumhansl-Kessler)
// ==============================================================================
KeyEstimate estimateKey (const std::array<double, 12>& h)
{
    static const double majorProfile[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
    static const double minorProfile[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };

    auto correlate = [&h] (const double* profile, int root)
    {
        double meanH = 0, meanP = 0;
        for (int i = 0; i < 12; ++i) { meanH += h[(size_t) i]; meanP += profile[i]; }
        meanH /= 12.0; meanP /= 12.0;
        double num = 0, dh = 0, dp = 0;
        for (int i = 0; i < 12; ++i)
        {
            const double a = h[(size_t) mod12 (i + root)] - meanH;
            const double b = profile[i] - meanP;
            num += a * b; dh += a * a; dp += b * b;
        }
        return (dh > 0 && dp > 0) ? num / std::sqrt (dh * dp) : 0.0;
    };

    KeyEstimate best { 0, Major, -2.0 };
    for (int r = 0; r < 12; ++r)
    {
        const double cMaj = correlate (majorProfile, r);
        const double cMin = correlate (minorProfile, r);
        if (cMaj > best.score) best = { r, Major, cMaj };
        if (cMin > best.score) best = { r, Minor, cMin };
    }
    return best;
}

KeyEstimate estimateKeyFromNotes (const std::vector<std::vector<int>>& chords)
{
    std::array<double, 12> h {};
    for (auto& c : chords)
    {
        if (c.empty()) continue;
        const int low = *std::min_element (c.begin(), c.end());
        for (auto n : c)
            h[(size_t) mod12 (n)] += (n == low ? 2.0 : 1.0);   // la basse pèse plus
    }
    return estimateKey (h);
}

} // namespace accordo
