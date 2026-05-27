#!/usr/bin/env bash
# ==============================================================================
#  Bowls — Script de compilation et packaging macOS
#  Usage : chmod +x build_and_package.sh && ./build_and_package.sh
# ==============================================================================

set -e  # arrêt immédiat si une commande échoue

VERSION="1.0.0"
PRODUCT="Bowls"
IDENTIFIER_VST3="com.lir6.bowls.vst3"
IDENTIFIER_AU="com.lir6.bowls.au"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"
ARTEFACTS="$BUILD_DIR/Bowls_artefacts/Release"
TMP_DIR="/tmp/BowlsBuild"
PKG_OUT="$SCRIPT_DIR/${PRODUCT}_${VERSION}_Installer.pkg"

# ── Couleurs terminal ──────────────────────────────────────────────────────────
GREEN='\033[0;32m'; YELLOW='\033[1;33m'; RED='\033[0;31m'; NC='\033[0m'
info()  { echo -e "${GREEN}▶ $1${NC}"; }
warn()  { echo -e "${YELLOW}⚠ $1${NC}"; }
error() { echo -e "${RED}✖ $1${NC}"; exit 1; }

echo ""
echo -e "${GREEN}╔══════════════════════════════════════╗"
echo -e "║   BOWLS — Build & Package  v${VERSION}   ║"
echo -e "║   by Lir-6                            ║"
echo -e "╚══════════════════════════════════════╝${NC}"
echo ""

# ── 1. Vérification des prérequis ─────────────────────────────────────────────
info "Vérification des prérequis..."

if ! command -v xcodebuild &>/dev/null; then
    error "Xcode Command Line Tools introuvable.\n  → Installe avec : xcode-select --install"
fi

if ! command -v cmake &>/dev/null; then
    error "CMake introuvable.\n  → Installe avec : brew install cmake"
fi

if ! command -v git &>/dev/null; then
    error "Git introuvable.\n  → Installe avec : brew install git"
fi

MACOS_VER=$(sw_vers -productVersion)
info "macOS $MACOS_VER — OK"
info "CMake $(cmake --version | head -1) — OK"
info "$(xcodebuild -version | head -1) — OK"

# ── 2. Cloner JUCE si absent ───────────────────────────────────────────────────
if [ ! -d "$SCRIPT_DIR/JUCE" ]; then
    info "Clonage de JUCE (environ 2 minutes)..."
    git clone --depth=1 https://github.com/juce-framework/JUCE.git "$SCRIPT_DIR/JUCE"
else
    info "JUCE déjà présent — OK"
fi

# ── 3. Compilation Release ─────────────────────────────────────────────────────
info "Configuration CMake..."
cmake -B "$BUILD_DIR" \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
      -S "$SCRIPT_DIR" \
      -Wno-dev \
      2>&1 | grep -v "^--"

info "Compilation ($(sysctl -n hw.ncpu) cœurs)..."
cmake --build "$BUILD_DIR" \
      --config Release \
      --target Bowls_VST3 Bowls_AU \
      -- -j"$(sysctl -n hw.ncpu)" 2>&1 | tail -5

# ── 4. Vérification des artefacts ─────────────────────────────────────────────
VST3_PATH="$ARTEFACTS/VST3/Bowls.vst3"
AU_PATH="$ARTEFACTS/AU/Bowls.component"

[ -d "$VST3_PATH" ] || error "VST3 introuvable : $VST3_PATH"
[ -d "$AU_PATH"   ] || error "AU introuvable : $AU_PATH"
info "Artefacts trouvés — OK"

# ── 5. Préparation des payloads ────────────────────────────────────────────────
info "Préparation des payloads..."
rm -rf "$TMP_DIR"

# VST3 → ~/Library/Audio/Plug-Ins/VST3/
VST3_PAYLOAD="$TMP_DIR/vst3/Library/Audio/Plug-Ins/VST3"
mkdir -p "$VST3_PAYLOAD"
cp -r "$VST3_PATH" "$VST3_PAYLOAD/"

# AU → ~/Library/Audio/Plug-Ins/Components/
AU_PAYLOAD="$TMP_DIR/au/Library/Audio/Plug-Ins/Components"
mkdir -p "$AU_PAYLOAD"
cp -r "$AU_PATH" "$AU_PAYLOAD/"

# ── 6. Création des paquets composants ────────────────────────────────────────
info "Création des paquets composants..."

pkgbuild \
    --root "$TMP_DIR/vst3" \
    --identifier "$IDENTIFIER_VST3" \
    --version "$VERSION" \
    --install-location "/" \
    "$TMP_DIR/Bowls_VST3.pkg"

pkgbuild \
    --root "$TMP_DIR/au" \
    --identifier "$IDENTIFIER_AU" \
    --version "$VERSION" \
    --install-location "/" \
    "$TMP_DIR/Bowls_AU.pkg"

# ── 7. Assemblage du PKG final ────────────────────────────────────────────────
info "Assemblage du PKG final..."

productbuild \
    --distribution "$SCRIPT_DIR/installer/distribution.xml" \
    --package-path "$TMP_DIR" \
    --resources "$SCRIPT_DIR/installer/resources" \
    "$PKG_OUT"

# ── 8. Nettoyage ──────────────────────────────────────────────────────────────
rm -rf "$TMP_DIR"

# ── Résultat ──────────────────────────────────────────────────────────────────
PKG_SIZE=$(du -sh "$PKG_OUT" | cut -f1)
echo ""
echo -e "${GREEN}╔══════════════════════════════════════╗"
echo -e "║   ✓  PKG créé avec succès !           ║"
echo -e "╚══════════════════════════════════════╝${NC}"
echo ""
echo -e "  Fichier : ${GREEN}${PKG_OUT}${NC}"
echo -e "  Taille  : $PKG_SIZE"
echo ""
echo -e "  Double-clique sur le .pkg pour installer."
echo -e "  Les plugins seront copiés dans :"
echo -e "  ${YELLOW}~/Library/Audio/Plug-Ins/VST3/Bowls.vst3${NC}"
echo -e "  ${YELLOW}~/Library/Audio/Plug-Ins/Components/Bowls.component${NC}"
echo ""
warn "Après installation : relance ta DAW et fais un rescan des plugins."
echo ""
