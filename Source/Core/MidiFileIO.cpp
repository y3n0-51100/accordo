#include "MidiFileIO.h"
#include "Voicing.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace accordo::midiio
{
static constexpr int kPPQ = 960;

juce::File exportFolder()
{
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Accordo MIDI");
    dir.createDirectory();
    return dir;
}

juce::String safeFileName (const juce::String& name)
{
    auto s = name.replaceCharacters ("/\\:*?\"<>|#", "----------").trim();
    if (s.isEmpty()) s = "Accordo";
    return s.substring (0, 80);
}

static juce::File writeSequence (juce::MidiMessageSequence& seq, double bpm, const juce::String& baseName)
{
    juce::MidiMessageSequence meta;
    auto tempo = juce::MidiMessage::tempoMetaEvent ((int) std::round (60000000.0 / juce::jlimit (20.0, 400.0, bpm)));
    tempo.setTimeStamp (0);
    meta.addEvent (tempo);
    auto ts = juce::MidiMessage::timeSignatureMetaEvent (4, 4);
    ts.setTimeStamp (0);
    meta.addEvent (ts);
    auto name = juce::MidiMessage::textMetaEvent (3, baseName);
    name.setTimeStamp (0);
    meta.addEvent (name);

    seq.addSequence (meta, 0.0);
    seq.sort();
    seq.updateMatchedPairs();

    juce::MidiFile file;
    file.setTicksPerQuarterNote (kPPQ);
    file.addTrack (seq);

    auto out = exportFolder().getChildFile (safeFileName (baseName) + ".mid");
    out.deleteFile();
    juce::FileOutputStream stream (out);
    if (! stream.openedOk()) return {};
    file.writeTo (stream, 1);
    stream.flush();
    return out;
}

juce::File writeTimedChords (const std::vector<TimedChord>& chords, double bpm, int pedalNote,
                             const juce::String& baseName, int velocity)
{
    juce::MidiMessageSequence seq;
    double endBeats = 0.0;
    for (auto& c : chords)
    {
        const double t0 = c.startBeats * kPPQ;
        const double t1 = (c.startBeats + c.lengthBeats) * kPPQ;
        for (auto n : c.notes)
        {
            seq.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) velocity), t0);
            seq.addEvent (juce::MidiMessage::noteOff (1, n), t1 - 1);
        }
        endBeats = std::max (endBeats, c.startBeats + c.lengthBeats);
    }
    if (pedalNote >= 0 && endBeats > 0.0)
    {
        seq.addEvent (juce::MidiMessage::noteOn (1, pedalNote, (juce::uint8) velocity), 0.0);
        seq.addEvent (juce::MidiMessage::noteOff (1, pedalNote), endBeats * kPPQ - 1);
    }
    return writeSequence (seq, bpm, baseName);
}

juce::File writeChordSequence (const std::vector<std::vector<int>>& chords, double beatsPerChord,
                               double bpm, int pedalNote, const juce::String& baseName)
{
    std::vector<TimedChord> timed;
    double t = 0.0;
    for (auto& c : chords)
    {
        if (c.empty()) continue;
        timed.push_back ({ t, beatsPerChord, c });
        t += beatsPerChord;
    }
    return writeTimedChords (timed, bpm, pedalNote, baseName);
}

juce::File writeTake (const std::vector<TakeNote>& notes, double bpm, bool quantise, const juce::String& baseName)
{
    juce::MidiMessageSequence seq;
    const double beatsPerSecond = bpm / 60.0;
    const double grid = 0.25;   // double-croche

    for (auto& n : notes)
    {
        double b0 = n.startSeconds * beatsPerSecond;
        double b1 = n.endSeconds * beatsPerSecond;
        if (quantise)
        {
            b0 = std::round (b0 / grid) * grid;
            b1 = std::max (b0 + grid, std::round (b1 / grid) * grid);
        }
        b1 = std::max (b1, b0 + 0.05);
        seq.addEvent (juce::MidiMessage::noteOn (1, n.note, (juce::uint8) juce::jlimit (1, 127, n.velocity)), b0 * kPPQ);
        seq.addEvent (juce::MidiMessage::noteOff (1, n.note), b1 * kPPQ - 1);
    }
    return writeSequence (seq, bpm, baseName);
}

// ------------------------------------------------------------------------------
//  Import : regroupe les notes simultanées en accords
// ------------------------------------------------------------------------------
ImportResult importChords (const juce::File& midiFile)
{
    ImportResult r;
    juce::FileInputStream in (midiFile);
    juce::MidiFile mf;
    if (! in.openedOk() || ! mf.readFrom (in))
    {
        r.error = "This MIDI file can't be read.";
        return r;
    }

    const int ppq = mf.getTimeFormat() > 0 ? mf.getTimeFormat() : 480;
    struct Note { double start, end; int pitch; };
    std::vector<Note> notes;

    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        juce::MidiMessageSequence seq (*mf.getTrack (t));
        seq.updateMatchedPairs();
        for (int i = 0; i < seq.getNumEvents(); ++i)
        {
            auto* e = seq.getEventPointer (i);
            if (! e->message.isNoteOn() || e->message.getChannel() == 10) continue;
            const double start = e->message.getTimeStamp();
            const double end = e->noteOffObject != nullptr ? e->noteOffObject->message.getTimeStamp() : start + ppq;
            notes.push_back ({ start, end, e->message.getNoteNumber() });
        }
    }
    if (notes.empty()) { r.error = "No notes found in this MIDI file."; return r; }

    std::sort (notes.begin(), notes.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });

    // Instants d'attaque regroupés (tolérance : quadruple-croche)
    const double tol = ppq / 16.0;
    std::vector<double> onsets;
    for (auto& n : notes)
        if (onsets.empty() || n.start - onsets.back() > tol) onsets.push_back (n.start);

    std::vector<std::vector<int>> raw;
    for (auto t : onsets)
    {
        const double probe = t + tol;
        std::vector<int> chord;
        for (auto& n : notes)
            if (n.start <= probe && n.end > probe + tol * 0.5) chord.push_back (n.pitch);
        chord = sanitise (chord);
        if (chord.size() < 2) continue;
        if (! raw.empty() && raw.back() == chord) continue;
        raw.push_back (chord);
    }
    if (raw.empty()) { r.error = "No chords found (the clip only contains single notes)."; return r; }

    r.totalFound = (int) raw.size();
    for (auto& c : raw)
    {
        if ((int) r.chords.size() >= kNumSlots) break;
        r.chords.push_back (c);
    }
    const auto key = estimateKeyFromNotes (r.chords);
    r.keyRoot = key.root;
    r.scale = key.scale;
    r.ok = true;
    return r;
}

} // namespace accordo::midiio
