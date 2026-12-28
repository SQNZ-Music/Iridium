# Osmia 0.9

Software-Synthesizer als VST3, AU und eigenständige App. Aufbau und Verhalten orientieren sich am Waldorf Iridium. Die Kennlinien stammen aus eigenen Messungen am Gerät, Code, Wavetables, Presets und Gestaltung sind selbst gemacht.

![Oberfläche](Bilder/wavetable.png)

## Auf dem Mac bauen

Voraussetzung: macOS 11 oder neuer und Apples Kommandozeilen-Werkzeuge (`xcode-select --install`). Terminal öffnen und einfügen:

```
cd ~ && git clone --recursive https://github.com/SQNZ-Music/Iridium.git && cd Iridium && make plugin-mac && bash installer/macos.sh "$(cat VERSION)" bin ~/Desktop/Osmia-macOS.pkg
```

Danach liegt `Osmia-macOS.pkg` auf dem Schreibtisch. Er installiert VST3, Audio Unit und die App, für Intel und Apple Silicon.

Neue Version holen:

```
cd ~/Iridium && git pull && git submodule update --init && make plugin-mac && bash installer/macos.sh "$(cat VERSION)" bin ~/Desktop/Osmia-macOS.pkg
```

## Was drin ist

- 3 Oszillatoren mit Wavetable, Waveform, Particle, Resonator oder Kernel
- Dual Filter mit 18 Typen, 5 Modellen (Svf, Largo, Nave, PPG, Quantum) und 8 Link-Modi, Digital Former, Ringmodulation
- 6 Hüllkurven, 6 LFOs, Matrix mit 40 Slots
- Chorus, Delay, Hall
- 16 Stimmen, 164 Klänge in 11 Gruppen, eigene Klänge speichern (Mac: `~/Library/Audio/Presets/Osmia`), eigene Samples für Particle

Kernel-Oszillator mit sechs frei verschaltbaren Kernels, eigenen Hüllkurven, 5 Modulationsarten, 12 Vorlagen und fünf Makros.

Noch offen: weitere Oszillator-Parameter (Wavetable: Brilliance, Keytrack, Phase, Modi; Waveform: Semitone 1 bis 4, Phase; Resonator: Timbre-Modi; Particle: normale Sample-Wiedergabe), Komplex-Modulator, weitere Effekte, Arpeggiator, Sequencer, Layer.

## Ordner

- `Source/`: Klangerzeugung (`Engine.h`, ohne JUCE), Plugin, Oberfläche, Presets
- `installer/`: Mac-Installer
- `Tests/`: Testprogramm, nur mit `-DOSMIA_TESTS=ON`
- `Messungen/`: MIDI-Dateien, Mess-Presets für den Iridium, Skripte und die [Messergebnisse](Messungen/MESSWERTE.md)

## Hinweise

Dieses Projekt steht in keiner Verbindung zur Waldorf Music GmbH. „Waldorf“ und „Iridium“ sind Marken ihrer Inhaber und dienen hier nur der Beschreibung.

JUCE 8 ist als Submodul eingebunden und steht unter AGPLv3 oder der JUCE-Lizenz. Vor einer Weitergabe fertiger Plugins bitte deren Bedingungen prüfen.
