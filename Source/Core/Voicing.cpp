#include "Voicing.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace accordo
{
static int mod12 (int v) noexcept { return ((v % 12) + 12) % 12; }

juce::StringArray getVoicingStyleNames()
{
    return { "Close", "Triad + Octave", "Wide", "Deep", "Stab", "Open" };
}

juce::StringArray getFormulaVoicingNames() { return { "Close", "Drop 2", "Drop 3", "Open", "Wide" }; }
juce::StringArray getFormulaStackNames()   { return { "Thirds", "Fourths", "Fifths", "Seconds" }; }

int stackStepForIndex (int stackIndex) noexcept
{
    switch (stackIndex)
    {
        case 1:  return 3;
        case 2:  return 4;
        case 3:  return 1;
        default: return 2;
    }
}

std::vector<int> sanitise (std::vector<int> notes)
{
    for (auto& n : notes) n = juce::jlimit (0, 127, n);
    std::sort (notes.begin(), notes.end());
    notes.erase (std::unique (notes.begin(), notes.end()), notes.end());
    if ((int) notes.size() > kMaxChordNotes)
        notes.resize ((size_t) kMaxChordNotes);
    return notes;
}

// ------------------------------------------------------------------------------
//  Paramètres de chaque style
// ------------------------------------------------------------------------------
struct StyleParams
{
    int lowMin, lowMax;   // plage de la note la plus grave de la partie haute
    double centre;        // centre de gravité visé
    bool withBass;
    bool bassFifth;       // quinte au-dessus de la basse
    bool dropRoot;        // retire la fondamentale de la partie haute
    bool topDouble;       // double la note grave de la partie haute à l'octave
    bool drop2;
    int bassMin;
};

static StyleParams paramsFor (VoicingStyle style)
{
    switch (style)
    {
        case VoicingStyle::TriadOctave: return { 57, 68, 66.0, true,  false, false, true,  false, 40 };
        case VoicingStyle::Wide:        return { 59, 70, 68.0, true,  true,  true,  false, false, 38 };
        case VoicingStyle::Deep:        return { 53, 64, 62.0, true,  false, true,  false, false, 40 };
        case VoicingStyle::Stab:        return { 55, 66, 64.0, false, false, false, false, false, 40 };
        case VoicingStyle::Open:        return { 55, 66, 66.0, true,  true,  false, false, true,  38 };
        case VoicingStyle::Close:
        case VoicingStyle::NumStyles:
        default:                        return { 55, 66, 64.0, true,  false, false, false, false, 40 };
    }
}

static double voiceLeadingCost (const std::vector<int>& a, const std::vector<int>& b)
{
    if (a.empty() || b.empty()) return 0.0;
    double cost = 0.0;
    for (auto x : a)
    {
        int best = 999;
        for (auto y : b) best = std::min (best, std::abs (x - y));
        cost += best;
    }
    for (auto y : b)
    {
        int best = 999;
        for (auto x : a) best = std::min (best, std::abs (x - y));
        cost += best;
    }
    return cost * 0.5;
}

static double meanOf (const std::vector<int>& v)
{
    if (v.empty()) return 0.0;
    double s = 0; for (auto x : v) s += x;
    return s / (double) v.size();
}

std::vector<int> voiceChord (const ChordSpec& spec, VoicingStyle style, const std::vector<int>& previous)
{
    const auto p = paramsFor (style);

    // Classes de hauteur relatives à la fondamentale
    std::vector<int> rel;
    {
        std::set<int> s;
        for (auto i : spec.intervals) s.insert (mod12 (i));
        rel.assign (s.begin(), s.end());
    }
    const bool hasFifth = std::find (rel.begin(), rel.end(), 7) != rel.end();

    // Sélection des notes de la partie haute
    std::vector<int> upperRel = rel;
    auto removeRel = [&upperRel] (int r)
    {
        upperRel.erase (std::remove (upperRel.begin(), upperRel.end(), r), upperRel.end());
    };

    // Avec une basse renversée (accord "/X"), la fondamentale doit rester dans la partie haute
    if (p.dropRoot && upperRel.size() >= 4 && spec.bass < 0) removeRel (0);
    if (style == VoicingStyle::Wide && hasFifth && upperRel.size() >= 4) removeRel (7);
    if (upperRel.size() >= 5 && hasFifth) removeRel (7);
    if (upperRel.size() > 5) upperRel.resize (5);

    // Partie haute précédente (au-dessus de la zone de basse) pour la conduite des voix
    std::vector<int> prevUpper;
    for (auto n : previous) if (n >= 52) prevUpper.push_back (n);

    std::vector<int> bestUpper;
    double bestCost = 1e9;

    const int count = (int) upperRel.size();
    for (int rot = 0; rot < count; ++rot)
    {
        std::vector<int> order;
        for (int k = 0; k < count; ++k)
            order.push_back (mod12 (spec.root + upperRel[(size_t) ((rot + k) % count)]));

        for (int start = p.lowMin; start <= p.lowMax; ++start)
        {
            if (mod12 (start) != order[0]) continue;

            std::vector<int> v { start };
            for (int k = 1; k < count; ++k)
            {
                int n = v.back() + 1;
                while (mod12 (n) != order[(size_t) k]) ++n;
                v.push_back (n);
            }

            if (p.drop2 && v.size() >= 4)
            {
                v[v.size() - 2] -= 12;
                std::sort (v.begin(), v.end());
                if (v.front() < 50) continue;
            }

            double cost = std::abs (meanOf (v) - p.centre) * (prevUpper.empty() ? 1.0 : 0.35);
            if (! prevUpper.empty()) cost += voiceLeadingCost (v, prevUpper);
            else if (rot != 0)        cost += 0.6;   // légère préférence pour l'état fondamental
            if (v.back() > 84)        cost += (v.back() - 84) * 2.0;
            // Sans basse, la note grave doit laisser l'accord lisible (Gm7 et non Bb6)
            if (! p.withBass && nameChord (v, false).root != mod12 (spec.root)) cost += 8.0;

            if (cost < bestCost) { bestCost = cost; bestUpper = v; }
        }
    }

    std::vector<int> result = bestUpper;

    if (p.topDouble && ! bestUpper.empty())
    {
        const int top = bestUpper.front() + 12;
        if (top > bestUpper.back() && top <= 86) result.push_back (top);
    }

    if (p.withBass)
    {
        const int bassPc = spec.bass >= 0 ? spec.bass : spec.root;
        const int bass = p.bassMin + mod12 (bassPc - p.bassMin);
        result.push_back (bass);
        if (p.bassFifth && hasFifth && spec.bass < 0)
        {
            const int fifth = bass + 7;
            if (result.empty() || fifth < *std::min_element (bestUpper.begin(), bestUpper.end()))
                result.push_back (fifth);
        }
    }

    return sanitise (result);
}

std::vector<std::vector<int>> voiceProgression (const std::vector<ChordSpec>& specs, VoicingStyle style)
{
    std::vector<std::vector<int>> out;
    std::vector<int> prev;
    for (auto& s : specs)
    {
        auto v = voiceChord (s, style, prev);
        out.push_back (v);
        prev = v;
    }
    return out;
}

// ------------------------------------------------------------------------------
//  Opérations de l'éditeur de notes
//  Une basse "séparée" (écart >= 10 demi-tons avec la note suivante) est conservée.
// ------------------------------------------------------------------------------
static bool hasSeparateBass (const std::vector<int>& n)
{
    return n.size() >= 3 && (n[1] - n[0]) >= 10;
}

std::vector<int> invertUp (std::vector<int> notes)
{
    notes = sanitise (notes);
    if (notes.size() < 2) return notes;
    const size_t first = hasSeparateBass (notes) ? 1 : 0;
    int low = notes[first];
    const int high = notes.back();
    while (low <= high) low += 12;
    if (low > 120) return notes;
    notes[first] = low;
    return sanitise (notes);
}

std::vector<int> invertDown (std::vector<int> notes)
{
    notes = sanitise (notes);
    if (notes.size() < 2) return notes;
    const bool sep = hasSeparateBass (notes);
    const int floor = sep ? notes[1] : notes.front();
    int high = notes.back();
    while (high >= floor) high -= 12;
    if (sep && high <= notes.front()) return notes;
    if (high < 12) return notes;
    notes.back() = high;
    return sanitise (notes);
}

std::vector<int> transposeNotes (std::vector<int> notes, int semitones)
{
    for (auto& n : notes) n += semitones;
    for (auto n : notes) if (n < 0 || n > 127) return sanitise (transposeNotes (notes, -semitones));
    return sanitise (notes);
}

std::vector<int> closeVoicing (std::vector<int> notes)
{
    notes = sanitise (notes);
    if (notes.size() < 3) return notes;
    const bool sep = hasSeparateBass (notes);
    const size_t first = sep ? 1 : 0;

    std::vector<int> out;
    if (sep) out.push_back (notes[0]);
    std::vector<int> pcs;
    for (size_t i = first; i < notes.size(); ++i)
    {
        const int pc = mod12 (notes[i]);
        if (std::find (pcs.begin(), pcs.end(), pc) == pcs.end()) pcs.push_back (pc);
    }
    int cur = notes[first];
    out.push_back (cur);
    for (size_t k = 1; k < pcs.size(); ++k)
    {
        int n = cur + 1;
        while (mod12 (n) != pcs[k]) ++n;
        out.push_back (n);
        cur = n;
    }
    return sanitise (out);
}

std::vector<int> openVoicing (std::vector<int> notes)
{
    notes = closeVoicing (notes);
    const bool sep = hasSeparateBass (notes);
    const size_t first = sep ? 1 : 0;
    if (notes.size() - first < 3) return notes;
    auto candidate = notes;
    candidate[candidate.size() - 2] -= 12;
    candidate = sanitise (candidate);
    if (sep && candidate.size() > 1 && candidate[0] != notes[0]) return notes;  // passerait sous la basse
    return candidate;
}

std::vector<int> spreadVoicing (std::vector<int> notes)
{
    notes = closeVoicing (notes);
    const bool sep = hasSeparateBass (notes);
    const size_t first = sep ? 1 : 0;
    for (size_t i = first + 1; i < notes.size(); i += 2)
        notes[i] += 12;
    for (auto n : notes) if (n > 120) return closeVoicing (notes);
    return sanitise (notes);
}

// ------------------------------------------------------------------------------
//  Mode Formula (thread audio : aucun appel d'allocation)
// ------------------------------------------------------------------------------
static void insertionSort (int* a, int n) noexcept
{
    for (int i = 1; i < n; ++i)
    {
        const int v = a[i];
        int j = i - 1;
        while (j >= 0 && a[j] > v) { a[j + 1] = a[j]; --j; }
        a[j + 1] = v;
    }
}

int formulaChordForNote (int midiNote, int keyRoot, int scale,
                         int numNotes, int stackIndex, int voicing, int inversion,
                         bool addBass, int octaveShift, int* out) noexcept
{
    const int root = snapToScale (midiNote, keyRoot, scale);
    const int degree = scaleDegreeOf (mod12 (root), keyRoot, scale);
    if (degree < 0) return 0;

    int iv[8] {};
    const int n = buildDiatonicIntervals (degree, scale, numNotes, stackStepForIndex (stackIndex), iv);

    int notes[kMaxChordNotes] {};
    for (int k = 0; k < n; ++k) notes[k] = root + iv[k];

    // Renversements
    const int inv = n > 1 ? (inversion % n) : 0;
    for (int i = 0; i < inv; ++i)
    {
        notes[0] += 12;
        insertionSort (notes, n);
    }

    // Voicing
    switch (voicing)
    {
        case FVDrop2: if (n >= 3) { notes[n - 2] -= 12; insertionSort (notes, n); } break;
        case FVDrop3: if (n >= 4) { notes[n - 3] -= 12; insertionSort (notes, n); } break;
        case FVOpen:  for (int i = 1; i < n; i += 2) notes[i] += 12; insertionSort (notes, n); break;
        case FVWide:  if (n >= 2) { notes[0] -= 12; if (n >= 3) notes[n - 1] += 12; insertionSort (notes, n); } break;
        default: break;
    }

    int count = n;
    if (addBass && count < kMaxChordNotes)
    {
        int bass = root - 12;
        while (bass >= notes[0]) bass -= 12;
        notes[count++] = bass;
        insertionSort (notes, count);
    }

    // Octave + bornes + doublons
    int written = 0;
    for (int k = 0; k < count; ++k)
    {
        const int v = notes[k] + 12 * octaveShift;
        if (v < 0 || v > 127) continue;
        if (written > 0 && out[written - 1] == v) continue;
        out[written++] = v;
    }
    return written;
}

} // namespace accordo
