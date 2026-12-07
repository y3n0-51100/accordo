#!/bin/bash
# ==============================================================================
#  ACCORDO — compilation macOS (VST3 + AU + application autonome)
#  Binaire universel : Apple Silicon (arm64) + Intel (x86_64), macOS 11+
#
#  Prérequis (une seule fois) :
#    xcode-select --install          # outils de compilation Apple
#    brew install cmake              # ou https://cmake.org/download/
#
#  Utilisation :
#    cd Accordo && ./scripts/build_mac.sh            # compile + installe
#    ./scripts/build_mac.sh --no-install             # compile seulement
# ==============================================================================
set -euo pipefail

cd "$(dirname "$0")/.."
ROOT="$(pwd)"
BUILD="$ROOT/build-mac"
DIST="$ROOT/dist"
INSTALL=1
[[ "${1:-}" == "--no-install" ]] && INSTALL=0

echo "==> Vérification des outils"
if ! xcode-select -p >/dev/null 2>&1; then
    echo "Les outils de compilation Apple manquent. Lance : xcode-select --install"
    exit 1
fi
if ! command -v cmake >/dev/null 2>&1; then
    echo "CMake manque. Installe-le avec : brew install cmake  (ou depuis cmake.org)"
    exit 1
fi

if [[ ! -f "$ROOT/JUCE/CMakeLists.txt" ]]; then
    echo "==> Téléchargement de JUCE 8.0.4"
    rm -rf "$ROOT/JUCE"
    git clone --depth 1 --branch 8.0.4 https://github.com/juce-framework/JUCE.git "$ROOT/JUCE"
fi

echo "==> Configuration (universel arm64 + x86_64)"
cmake -S "$ROOT" -B "$BUILD" -G "Unix Makefiles" \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
      -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0

echo "==> Compilation (quelques minutes)"
cmake --build "$BUILD" --config Release -j"$(sysctl -n hw.ncpu)"

ART="$BUILD/Accordo_artefacts/Release"
VST3="$ART/VST3/Accordo.vst3"
AU="$ART/AU/Accordo.component"
APP="$ART/Standalone/Accordo.app"

echo "==> Signature ad hoc (obligatoire sur Apple Silicon)"
for b in "$VST3" "$AU" "$APP"; do
    codesign --force --deep --sign - "$b"
done

echo "==> Archive de distribution"
rm -rf "$DIST/Accordo"
mkdir -p "$DIST/Accordo"
cp -R "$VST3" "$AU" "$APP" "$DIST/Accordo/"
cp "$ROOT/scripts/Install Accordo.command" "$DIST/Accordo/"
chmod +x "$DIST/Accordo/Install Accordo.command"
( cd "$DIST" && rm -f Accordo-macOS.zip && ditto -c -k --keepParent Accordo Accordo-macOS.zip )
echo "    $DIST/Accordo-macOS.zip"

if [[ $INSTALL -eq 1 ]]; then
    echo "==> Installation dans ~/Library/Audio/Plug-Ins"
    mkdir -p ~/Library/Audio/Plug-Ins/VST3 ~/Library/Audio/Plug-Ins/Components
    rm -rf ~/Library/Audio/Plug-Ins/VST3/Accordo.vst3 ~/Library/Audio/Plug-Ins/Components/Accordo.component
    cp -R "$VST3" ~/Library/Audio/Plug-Ins/VST3/
    cp -R "$AU" ~/Library/Audio/Plug-Ins/Components/
    xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Accordo.vst3 2>/dev/null || true
    xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Accordo.component 2>/dev/null || true
    killall -9 AudioComponentRegistrar 2>/dev/null || true
    echo "    Installé. Dans Ableton Live : Réglages > Plug-Ins > Rescan."
fi

echo "==> Terminé"
