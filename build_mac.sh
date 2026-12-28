#!/bin/bash
# Baut Osmia als VST3 + AU + Standalone und installiert die Plugins fuer den aktuellen Benutzer.
set -e
cd "$(dirname "$0")"
if ! xcode-select -p >/dev/null 2>&1; then
  echo "Apples Kommandozeilen-Werkzeuge fehlen. Es oeffnet sich gleich ein Fenster: bitte installieren und danach dieses Skript erneut starten."
  xcode-select --install || true
  exit 1
fi
CMAKE=$(command -v cmake || true)
if [ -z "$CMAKE" ]; then
  echo "Lade CMake (nur in diesen Ordner) ..."
  python3 -m venv .venv
  .venv/bin/pip install --quiet --upgrade pip
  .venv/bin/pip install --quiet "cmake<4"
  CMAKE="$PWD/.venv/bin/cmake"
fi
echo "Baue Osmia. Beim ersten Mal wird JUCE geladen, das dauert ein paar Minuten ..."
"$CMAKE" -S . -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release
"$CMAKE" --build build -j"$(sysctl -n hw.ncpu)"
echo
echo "Fertig. Installiert:"
ls -d ~/Library/Audio/Plug-Ins/VST3/Osmia.vst3 ~/Library/Audio/Plug-Ins/Components/Osmia.component
echo "Zum Ausprobieren ohne DAW: open \"$PWD/build/Osmia_artefacts/Release/Standalone/Osmia.app\""
