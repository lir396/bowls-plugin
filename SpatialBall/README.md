# SpatialBall — Plugin de spatialisation 3D

Un plugin audio VST3/AU qui place une source sonore dans un espace 3D via une interface sphère interactive.

---

## Interface

| Geste | Action |
|---|---|
| **Cliquer + glisser** sur la sphère | Déplace la source gauche/droite et haut/bas |
| **Molette de la souris** | Ajuste la distance (proche/loin) |
| **Clic droit + glisser** vertical | Ajuste la distance |
| **Double-clic** | Remet la source au centre |

---

## Traitement audio

- **Azimut (X)** : panning equal-power gauche/droite
- **Élévation (Y)** : légère modulation de volume (+15% en haut, -15% en bas)
- **Distance (Z)** :
  - Atténuation de volume (loin = plus silencieux)
  - Filtre passe-bas (loin = son étouffé, 800 Hz → 20 kHz)

---

## Compilation sur macOS

### 1. Prérequis

```bash
# Installer Xcode Command Line Tools
xcode-select --install

# Installer CMake (via Homebrew)
brew install cmake
```

### 2. Cloner JUCE dans le dossier du projet

```bash
cd SpatialBall
git clone https://github.com/juce-framework/JUCE.git
```

### 3. Compiler

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### 4. Installer le plugin

Le plugin sera automatiquement copié dans :

- **VST3** → `~/Library/Audio/Plug-Ins/VST3/SpatialBall.vst3`
- **AU**   → `~/Library/Audio/Plug-Ins/Components/SpatialBall.component`
- **Standalone** → `build/SpatialBall_artefacts/Release/Standalone/SpatialBall.app`

### 5. Valider dans la DAW

Après compilation, lance ta DAW et fais un **re-scan des plugins**. SpatialBall apparaîtra dans la catégorie **Spatial** / **Stereo**.

---

## Structure du projet

```
SpatialBall/
├── CMakeLists.txt          ← build system
├── JUCE/                   ← à cloner (voir étape 2)
├── Source/
│   ├── PluginProcessor.h   ← traitement audio
│   ├── PluginProcessor.cpp
│   ├── PluginEditor.h      ← interface graphique
│   └── PluginEditor.cpp
└── README.md
```

---

## Compatibilité

| Format | DAW | Statut |
|---|---|---|
| VST3 | Ableton, Reaper, Cubase, Studio One... | ✅ |
| AU | Logic Pro, GarageBand, MainStage | ✅ |
| Standalone | macOS | ✅ |

---

## Notes de développement

- **Pas d'allocation dans le thread audio** : le buffer mono est pré-alloué dans `prepareToPlay`
- **Gains lissés** (50 ms) pour éviter les clics lors des mouvements rapides
- **Thread-safe** : la GUI lit les paramètres via l'APVTS à 30 fps
- **Automatable** : les 3 paramètres (`posX`, `posY`, `posZ`) sont automatable depuis n'importe quelle DAW
