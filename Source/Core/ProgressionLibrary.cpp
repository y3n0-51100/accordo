#include "ProgressionLibrary.h"

namespace accordo
{
// Tonalités (classes de hauteur)
enum : int { C = 0, Cs = 1, Db = 1, D = 2, Eb = 3, E = 4, F = 5, Fs = 6, G = 7, Ab = 8, A = 9, Bb = 10, B = 11 };

static Preset make (const char* name, const char* genre, int root, int scale,
                    const char* chords, VoicingStyle style, int colour)
{
    Preset p;
    p.name = name;
    p.genre = genre;
    p.keyRoot = root;
    p.scale = scale;
    p.chords = juce::StringArray::fromTokens (chords, "|", "");
    p.chords.trim();
    p.chords.removeEmptyStrings();
    p.style = style;
    p.colour = colour;
    return p;
}

const std::vector<Preset>& getFactoryPresets()
{
    using VS = VoicingStyle;
    static const std::vector<Preset> presets {
        // ---------------------------------------------------------------- Progressive House
        make ("Skyline Rise",      "Progressive House", A,  Minor, "Am | F | C | G",                         VS::TriadOctave, 0),
        make ("Golden Hour",       "Progressive House", Fs, Minor, "F#m | D | A | E",                        VS::TriadOctave, 0),
        make ("Afterglow",         "Progressive House", C,  Minor, "Cm | Ab | Eb | Bb",                      VS::TriadOctave, 0),
        make ("Lift Off",          "Progressive House", G,  Major, "Em | C | G | D/F#",                      VS::TriadOctave, 0),
        make ("Arena Lights",      "Progressive House", D,  Minor, "Dm | Bb | F | C | Gm | Bb | F | A",      VS::TriadOctave, 0),

        // ---------------------------------------------------------------- Summer House
        make ("Palm Drive",        "Summer House", G,  Major, "Gmaj7 | Bm7 | Em7 | Cmaj7",                   VS::Close, 1),
        make ("Sunset Terrace",    "Summer House", A,  Major, "Amaj7 | F#m7 | Dmaj7 | E",                    VS::Close, 1),
        make ("Coastline",         "Summer House", F,  Major, "Fmaj7 | Am7 | Dm7 | Bbmaj7 | C",              VS::Close, 1),
        make ("Lemonade",          "Summer House", D,  Major, "Dmaj9 | Bm9 | Gmaj7 | A6",                    VS::Close, 2),

        // ---------------------------------------------------------------- Future House
        make ("Night Shift",       "Future House", G,  Minor, "Gm9 | Ebmaj7 | Bb | F",                       VS::Stab, 1),
        make ("Neon Pulse",        "Future House", E,  Minor, "Em7 | Cmaj7 | G | D",                         VS::Stab, 1),
        make ("Concrete",          "Future House", Cs, Minor, "C#m9 | Amaj9 | E | B",                        VS::Stab, 2),
        make ("Velvet Club",       "Future House", F,  Minor, "Fm9 | Dbmaj7 | Ab | Eb",                      VS::Stab, 2),

        // ---------------------------------------------------------------- Future Bass
        make ("Cloud Nine",        "Future Bass", D,  Major, "Gmaj9 | A6 | F#m7 | Bm9",                      VS::Wide, 2),
        make ("Pastel Sky",        "Future Bass", Eb, Major, "Abmaj9 | Bb6 | Gm7 | Cm9",                     VS::Wide, 2),
        make ("Heartbeat Glow",    "Future Bass", F,  Major, "Bbmaj9 | C | Am7 | Dm9",                       VS::Wide, 2),
        make ("Kaleido",           "Future Bass", A,  Major, "Dmaj9 | E6 | C#m7 | F#m9 | Bm9 | E | C#m7 | F#m9", VS::Wide, 2),

        // ---------------------------------------------------------------- Deep House
        make ("Underground Soul",  "Deep House", A,  Minor, "Am9 | Dm9 | Fmaj7 | Em7",                       VS::Deep, 2),
        make ("Late Night Lounge", "Deep House", C,  Minor, "Cm9 | Abmaj7 | Fm9 | G7sus4",                   VS::Deep, 2),
        make ("Warm Vinyl",        "Deep House", F,  Major, "Gm9 | C9 | Fmaj9 | Dm9",                        VS::Deep, 2),
        make ("Soft Focus",        "Deep House", E,  Minor, "Em9 | Cmaj9 | Am9 | B7sus4",                    VS::Deep, 2),

        // ---------------------------------------------------------------- Tech House
        make ("Warehouse Stab",    "Tech House", G,  Minor, "Gm7 | Ebmaj7 | Cm7 | F",                        VS::Stab, 1),
        make ("Groove Machine",    "Tech House", D,  Minor, "Dm9 | Am7 | Bbmaj7 | C",                        VS::Stab, 2),
        make ("Minimal Shadow",    "Tech House", A,  Minor, "Am7 | Em7 | Fmaj7 | Dm7",                       VS::Stab, 1),

        // ---------------------------------------------------------------- Melodic Techno
        make ("Northern Lights",   "Melodic Techno", F,  Minor,    "Fm9 | Dbmaj7 | Bbm | C",                 VS::Open, 1),
        make ("Cathedral",         "Melodic Techno", D,  Minor,    "Dm | Bb | Gm | A",                       VS::Open, 0),
        make ("Ritual",            "Melodic Techno", E,  Phrygian, "Em | Fmaj7 | G | Dm",                    VS::Open, 1),
        make ("Monolith",          "Melodic Techno", C,  Minor,    "Cm | Abmaj7 | Fm7 | G",                  VS::Open, 1),

        // ---------------------------------------------------------------- Trance
        make ("Euphoria",          "Trance", A,  Minor, "Am | F | C | G | Dm | F | C | E",                   VS::TriadOctave, 0),
        make ("Horizon Line",      "Trance", B,  Minor, "Bm | G | D | A",                                    VS::TriadOctave, 0),
        make ("Starlight Anthem",  "Trance", G,  Minor, "Gm | Eb | Bb | F | Cm | Eb | Bb | D",               VS::TriadOctave, 0),

        // ---------------------------------------------------------------- Afro House
        make ("Savanna",           "Afro House", D,  Minor,  "Dm9 | Gm9 | Bbmaj7 | A7sus4",                  VS::Deep, 2),
        make ("Sacred Drums",      "Afro House", Fs, Minor,  "F#m7 | Bm7 | Dmaj7 | C#m7",                    VS::Deep, 1),
        make ("Desert Wind",       "Afro House", A,  Dorian, "Am9 | D9 | Fmaj7 | Em7",                       VS::Deep, 2),

        // ---------------------------------------------------------------- Lo-Fi
        make ("Rainy Window",      "Lo-Fi", C,  Major, "Dm9 | G13 | Cmaj9 | A7b9",                           VS::Deep, 2),
        make ("Study Session",     "Lo-Fi", Eb, Major, "Abmaj7 | Gm7 | Fm9 | Bb13",                          VS::Deep, 2),
        make ("Tape Hiss",         "Lo-Fi", A,  Minor, "Fmaj9 | E7#9 | Am9 | D9",                            VS::Deep, 2),
        make ("Bedroom Beats",     "Lo-Fi", D,  Major, "Gmaj7 | F#m7 | Em9 | A13",                           VS::Deep, 2),

        // ---------------------------------------------------------------- Pop
        make ("Radio Heart",       "Pop", C,  Major, "C | G | Am | F",                                       VS::Close, 0),
        make ("Big Chorus",        "Pop", G,  Major, "Em | C | G | D",                                       VS::Close, 0),
        make ("Ballad Keys",       "Pop", Eb, Major, "Eb | Bb/D | Cm | Ab",                                  VS::Close, 0),
        make ("Summer Single",     "Pop", E,  Major, "E | B | C#m | A | E/G# | B | A | B",                   VS::Close, 0),

        // ---------------------------------------------------------------- R&B / Neo-Soul
        make ("Velvet Groove",     "R&B / Neo-Soul", Db, Major, "Gbmaj9 | Fm7 | Ebm9 | Ab13",                VS::Deep, 3),
        make ("Midnight Call",     "R&B / Neo-Soul", B,  Minor, "Bm9 | Em9 | Gmaj7 | F#7#9",                 VS::Deep, 3),
        make ("Silk Road",         "R&B / Neo-Soul", F,  Minor, "Fm9 | Bbm9 | Dbmaj9 | C7b9",                VS::Deep, 3),

        // ---------------------------------------------------------------- Liquid DnB
        make ("Blue Hour",         "Liquid DnB", G,  Major, "Cmaj9 | Bm7 | Em9 | D6",                        VS::Wide, 2),
        make ("Rolling Tides",     "Liquid DnB", D,  Minor, "Bbmaj9 | Am7 | Dm9 | Gm9",                      VS::Wide, 2),
        make ("Weightless",        "Liquid DnB", E,  Major, "Amaj9 | G#m7 | C#m9 | F#m9 | Bsus4 | B",        VS::Wide, 2),

        // ---------------------------------------------------------------- Cinematic
        make ("Epic Dawn",         "Cinematic", D,  Minor, "Dm | Bb | F | C | Gm | A",                       VS::Open, 0),
        make ("Lost Kingdom",      "Cinematic", C,  Minor, "Cm | Ab | Eb | Bb | Fm | G",                     VS::Open, 0),
        make ("Wonder",            "Cinematic", C,  Lydian, "C | D/C | Em/B | Am | F | G",                   VS::Open, 0),

        // ---------------------------------------------------------------- Synthwave
        make ("Neon Highway",      "Synthwave", A,  Minor, "Am | F | G | Em",                                VS::TriadOctave, 0),
        make ("Retro Drive",       "Synthwave", Fs, Minor, "F#m | D | E | C#m",                              VS::TriadOctave, 0),
        make ("Midnight Arcade",   "Synthwave", E,  Minor, "Em | C | D | Bm",                                VS::TriadOctave, 0),
    };
    return presets;
}

juce::StringArray getGenres()
{
    juce::StringArray genres;
    for (auto& p : getFactoryPresets())
        genres.addIfNotAlreadyThere (p.genre);
    return genres;
}

} // namespace accordo
