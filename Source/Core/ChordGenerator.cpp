#include "ChordGenerator.h"
#include <algorithm>
#include <set>

namespace accordo
{
static int mod12 (int v) noexcept { return ((v % 12) + 12) % 12; }

juce::StringArray getColourNames() { return { "Triads", "7ths", "9ths", "Mix" }; }

// Poids de base des degrés (tonalité majeure / mineure)
static const double kMajorWeights[7] = { 1.0, 0.8, 0.5, 1.0, 1.0, 1.0, 0.12 };
static const double kMinorWeights[7] = { 1.0, 0.15, 0.9, 0.9, 0.6, 1.0, 1.0 };

// Enchaînements fonctionnels en majeur : kTransitions[de][vers]
static const double kTransitions[7][7] = {
    /* I   */ { 0.10, 0.80, 0.50, 1.00, 1.00, 1.00, 0.10 },
    /* ii  */ { 0.40, 0.05, 0.30, 0.60, 1.00, 0.40, 0.30 },
    /* iii */ { 0.30, 0.40, 0.05, 1.00, 0.40, 1.00, 0.10 },
    /* IV  */ { 1.00, 0.60, 0.40, 0.05, 1.00, 0.80, 0.20 },
    /* V   */ { 1.00, 0.30, 0.40, 0.70, 0.05, 1.00, 0.10 },
    /* vi  */ { 0.60, 0.80, 0.50, 1.00, 0.80, 0.05, 0.10 },
    /* vii */ { 1.00, 0.20, 0.60, 0.30, 0.30, 0.60, 0.05 },
};

static juce::String suffixForIntervals (const std::vector<int>& intervals)
{
    std::set<int> s;
    for (auto i : intervals) s.insert (mod12 (i));
    for (auto& q : getQualities())
    {
        std::set<int> qs;
        for (auto i : q.intervals) qs.insert (mod12 (i));
        if (qs == s) return q.suffix;
    }
    return {};
}

static ChordSpec specFromIntervals (int root, std::vector<int> intervals)
{
    ChordSpec spec;
    spec.root = mod12 (root);
    spec.intervals = std::move (intervals);
    spec.suffix = suffixForIntervals (spec.intervals);
    return spec;
}

ChordSpec diatonicSpec (int degree, int keyRoot, int scale, int numNotes)
{
    int iv[8] {};
    const int n = buildDiatonicIntervals (degree, scale, numNotes, 2, iv);
    const int root = keyRoot + getScaleInfo (scale).steps[(size_t) (((degree % 7) + 7) % 7)];
    return specFromIntervals (root, std::vector<int> (iv, iv + n));
}

static bool isDiminishedTriad (int degree, int scale)
{
    int iv[8] {};
    buildDiatonicIntervals (degree, scale, 3, 2, iv);
    return iv[2] == 6;
}

// Choix de la couleur d'un accord diatonique
static ChordSpec colourise (int degree, const GeneratorSettings& s, juce::Random& rng)
{
    int colour = s.colour;
    if (colour == ColourMix)
    {
        const float r = rng.nextFloat();
        colour = r < 0.3f ? ColourTriads : (r < 0.62f ? ColourSevenths : (r < 0.86f ? ColourNinths : -1));
    }

    const int root = s.keyRoot + getScaleInfo (s.scale).steps[(size_t) degree];

    if (colour == -1)
    {
        // Variantes sus / add9 (mode Mix)
        int iv[8] {};
        buildDiatonicIntervals (degree, s.scale, 5, 2, iv);   // 1 3 5 7 9
        const int ninth = iv[4];
        int sus[8] {};
        buildDiatonicIntervals (degree, s.scale, 7, 1, sus);  // gamme depuis le degré
        const int second = sus[1], fourth = sus[3];
        const float r = rng.nextFloat();
        if (r < 0.33f && second == 2 && iv[2] == 7)  return specFromIntervals (root, { 0, 2, 7 });
        if (r < 0.66f && fourth == 5 && iv[2] == 7)  return specFromIntervals (root, { 0, 5, 7 });
        if (ninth == 14 && iv[2] == 7)               return specFromIntervals (root, { 0, iv[1], 7, 14 });
        colour = ColourSevenths;
    }

    if (colour == ColourNinths)
    {
        int iv[8] {};
        buildDiatonicIntervals (degree, s.scale, 5, 2, iv);
        if (iv[4] == 14)
            return specFromIntervals (root, std::vector<int> (iv, iv + 5));
        colour = ColourSevenths;   // 9e mineure évitée (iii, vii en majeur…)
    }

    // Dans le style "Triads", on garde parfois une 7e pour la couleur ; en 7ths, parfois une triade
    int notes = (colour == ColourTriads) ? 3 : 4;
    if (colour == ColourSevenths && rng.nextFloat() < 0.18f) notes = 3;

    int iv[8] {};
    const int n = buildDiatonicIntervals (degree, s.scale, notes, 2, iv);
    return specFromIntervals (root, std::vector<int> (iv, iv + n));
}

// Accords d'emprunt
static ChordSpec outsideChord (const GeneratorSettings& s, juce::Random& rng)
{
    struct Borrowed { int offset; std::vector<int> triad; std::vector<int> rich; };
    static const std::vector<Borrowed> forMajor {
        { 10, { 0, 4, 7 }, { 0, 4, 7, 14 } },        // bVII
        {  8, { 0, 4, 7 }, { 0, 4, 7, 11 } },        // bVI
        {  5, { 0, 3, 7 }, { 0, 3, 7, 10 } },        // iv
        {  3, { 0, 4, 7 }, { 0, 4, 7, 11 } },        // bIII
        {  2, { 0, 4, 7 }, { 0, 4, 7, 10 } },        // II (V/V)
        {  4, { 0, 4, 7 }, { 0, 4, 7, 10 } },        // III (V/vi)
    };
    static const std::vector<Borrowed> forMinor {
        {  7, { 0, 4, 7 }, { 0, 4, 7, 10 } },        // V
        {  5, { 0, 4, 7 }, { 0, 4, 7, 10 } },        // IV (dorien)
        {  1, { 0, 4, 7 }, { 0, 4, 7, 11 } },        // bII (napolitain)
        {  0, { 0, 4, 7 }, { 0, 4, 7, 11 } },        // I (tierce picarde)
    };
    const auto& list = getScaleInfo (s.scale).minorish ? forMinor : forMajor;
    const auto& b = list[(size_t) rng.nextInt ((int) list.size())];
    const bool rich = s.colour != ColourTriads && rng.nextFloat() < 0.6f;
    return specFromIntervals (s.keyRoot + b.offset, rich ? b.rich : b.triad);
}

static bool sameChord (const ChordSpec& a, const ChordSpec& b)
{
    return mod12 (a.root) == mod12 (b.root) && a.suffix == b.suffix && a.bass == b.bass;
}

ChordSpec generateSpec (const GeneratorSettings& s, const ChordSpec* previous,
                        const std::vector<ChordSpec>& existing, juce::Random& rng)
{
    const bool minorish = getScaleInfo (s.scale).minorish;

    for (int attempt = 0; attempt < 12; ++attempt)
    {
        if (s.outside && rng.nextFloat() < 0.2f)
        {
            auto spec = outsideChord (s, rng);
            if (previous == nullptr || ! sameChord (spec, *previous))
                return spec;
            continue;
        }

        // Degré précédent (si diatonique) pour pondérer les enchaînements
        int prevDegree = -1;
        if (previous != nullptr)
            prevDegree = scaleDegreeOf (previous->root, s.keyRoot, s.scale);

        double weights[7] {};
        double total = 0.0;
        for (int d = 0; d < 7; ++d)
        {
            double w = minorish ? kMinorWeights[d] : kMajorWeights[d];
            if (isDiminishedTriad (d, s.scale)) w = std::min (w, 0.12);

            if (prevDegree >= 0)
            {
                // En mineur, on réutilise le tableau majeur via le relatif (i = vi)
                const int a = minorish ? (prevDegree + 5) % 7 : prevDegree;
                const int b = minorish ? (d + 5) % 7 : d;
                w *= kTransitions[a][b];
            }

            const int rootPc = mod12 (s.keyRoot + getScaleInfo (s.scale).steps[(size_t) d]);
            for (auto& e : existing)
                if (mod12 (e.root) == rootPc) w *= 0.4;

            weights[d] = w;
            total += w;
        }

        double pick = rng.nextDouble() * total;
        int degree = 0;
        for (int d = 0; d < 7; ++d)
        {
            pick -= weights[d];
            if (pick <= 0.0) { degree = d; break; }
        }

        auto spec = colourise (degree, s, rng);

        // Accord déjà présent sur une autre touche : on le propose renversé (ex. C/E)
        bool duplicate = false;
        for (auto& e : existing) duplicate |= sameChord (spec, e);
        if (duplicate && spec.intervals.size() >= 3 && rng.nextFloat() < 0.6f)
            spec.bass = mod12 (spec.root + spec.intervals[(size_t) (rng.nextBool() ? 1 : 2)]);

        if (previous == nullptr || ! sameChord (spec, *previous))
            return spec;
    }
    return diatonicSpec (0, s.keyRoot, s.scale, 3);
}

std::vector<int> generateChord (const GeneratorSettings& s, const std::vector<int>& previousNotes,
                                const std::vector<std::vector<int>>& existingNotes, juce::Random& rng)
{
    ChordSpec prevSpec;
    const bool hasPrev = ! previousNotes.empty() && specFromNotes (previousNotes, prevSpec);

    std::vector<ChordSpec> existing;
    for (auto& e : existingNotes)
    {
        ChordSpec es;
        if (! e.empty() && specFromNotes (e, es)) existing.push_back (es);
    }

    const auto spec = generateSpec (s, hasPrev ? &prevSpec : nullptr, existing, rng);
    return voiceChord (spec, s.style, previousNotes);
}

} // namespace accordo
