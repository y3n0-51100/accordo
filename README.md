# ACCORDO — générateur de progressions d'accords (VST3 / AU, macOS)

Plugin instrument MIDI pour Ableton Live : 12 accords dans la même tonalité sous les doigts,
54 progressions écrites (15 genres), Reroll avec verrous, Pedal Mode, Formula, éditeur de notes,
My Chords, import MIDI, Audio to MIDI (analyse locale), export MIDI par glisser-déposer,
sons intégrés (Piano, E.Piano, Pad).

Guide complet : `docs/Accordo - Guide.pdf`

## Compiler sur Mac (binaire universel Apple Silicon + Intel)

```bash
xcode-select --install      # une seule fois
brew install cmake          # une seule fois
./scripts/build_mac.sh      # compile, signe (ad hoc), installe et crée dist/Accordo-macOS.zip
```

Le script installe `Accordo.vst3` dans `~/Library/Audio/Plug-Ins/VST3` et `Accordo.component`
dans `~/Library/Audio/Plug-Ins/Components`. Dans Live : Réglages › Plug-ins › Rescan.

## Compiler sans Mac de développement (GitHub Actions)

Pousser ce dossier dans un dépôt GitHub, onglet **Actions › Build macOS › Run workflow**,
puis télécharger l'artefact `Accordo-macOS` (VST3 + AU + app + script d'installation + guide).

## Structure

```
Source/Core      théorie, voicings, bibliothèque, Reroll, modèle, détection audio, MIDI, My Chords
Source/DSP       sons intégrés (additif, FM, soustractif)
Source/UI        interface (JUCE)
Tools            tests du moteur, hôte de test VST3, générateur de captures
scripts          build_mac.sh, Install Accordo.command
```

Tests (Linux ou Mac) : `cmake -B build -DACCORDO_BUILD_TOOLS=ON && cmake --build build`
puis `AccordoTests` (4 940 vérifications) et `AccordoHostTest <Accordo.vst3>` (18 vérifications).

## Licences

JUCE 8 : AGPLv3 ou licence commerciale JUCE (gratuite sous conditions de revenus).
Police Inter : SIL Open Font License.
