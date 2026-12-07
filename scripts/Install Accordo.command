#!/bin/bash
# ==============================================================================
#  Installe Accordo (VST3 + AU) pour l'utilisateur courant.
#  Double-clic sur ce fichier (la première fois : clic droit > Ouvrir).
# ==============================================================================
cd "$(dirname "$0")"

echo ""
echo "  ACCORDO — installation"
echo "  ----------------------"

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3_DIR" "$AU_DIR"

if [[ -d "Accordo.vst3" ]]; then
    rm -rf "$VST3_DIR/Accordo.vst3"
    cp -R "Accordo.vst3" "$VST3_DIR/"
    xattr -dr com.apple.quarantine "$VST3_DIR/Accordo.vst3" 2>/dev/null
    codesign --force --deep --sign - "$VST3_DIR/Accordo.vst3" 2>/dev/null
    echo "  VST3 installé  -> $VST3_DIR"
fi

if [[ -d "Accordo.component" ]]; then
    rm -rf "$AU_DIR/Accordo.component"
    cp -R "Accordo.component" "$AU_DIR/"
    xattr -dr com.apple.quarantine "$AU_DIR/Accordo.component" 2>/dev/null
    codesign --force --deep --sign - "$AU_DIR/Accordo.component" 2>/dev/null
    killall -9 AudioComponentRegistrar 2>/dev/null
    echo "  AU installé    -> $AU_DIR"
fi

if [[ -d "Accordo.app" ]]; then
    xattr -dr com.apple.quarantine "Accordo.app" 2>/dev/null
fi

echo ""
echo "  Terminé. Ouvre Ableton Live > Réglages > Plug-Ins > Rescan."
echo "  (Active 'Use VST3 Plug-In System Folders' si ce n'est pas déjà fait.)"
echo ""
read -n 1 -s -r -p "  Appuie sur une touche pour fermer."
echo ""
