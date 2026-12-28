# Osmia 0.6

Software-Synthesizer als VST3, AU und eigenständige App. Aufbau und Verhalten orientieren sich am Waldorf Iridium. Die Kennlinien stammen aus eigenen Messungen am Gerät, Code, Wavetables, Presets und Gestaltung sind selbst gemacht.

![Oberfläche](Bilder/wavetable.png)

## Auf dem Mac bauen

Voraussetzung: macOS 11 oder neuer. Terminal öffnen, diese Zeile einfügen, Enter:

```
git clone https://github.com/SQNZ-Music/Iridium.git ~/Iridium && bash ~/Iridium/build_mac.sh
```

Fehlen Apples Kommandozeilen-Werkzeuge, erscheint ein Installationsfenster. Danach die Zeile noch einmal ausführen. Das Skript lädt JUCE und bei Bedarf CMake, baut alles und installiert VST3 und AU für den aktuellen Benutzer. Anschließend die DAW neu starten.

Auf eine neue Version aktualisieren:

```
cd ~/Iridium && git pull && bash build_mac.sh
```

## Was drin ist

- 3 Oszillatoren mit Wavetable, Waveform, Particle, Resonator oder Kernel
- Dual Filter mit 18 Typen und 8 Link-Modi, Digital Former, Ringmodulation
- 6 Hüllkurven, 6 LFOs, Matrix mit 40 Slots
- Chorus, Delay, Hall
- 16 Stimmen, 11 Presets, eigene Samples für Particle

Noch offen: Filtermodelle, voller Kernel-Aufbau mit 6 Kernels, Komplex-Modulator, weitere Effekte, Arpeggiator, Sequencer, Layer.

## Ordner

- `Source/`: Klangerzeugung (`Engine.h`, ohne JUCE), Plugin, Oberfläche, Presets
- `Tests/`: Testprogramm, nur mit `-DOSMIA_TESTS=ON`
- `Messungen/`: MIDI-Dateien, Mess-Presets für den Iridium, Skripte und die [Messergebnisse](Messungen/MESSWERTE.md)

## Hinweise

Dieses Projekt steht in keiner Verbindung zur Waldorf Music GmbH. „Waldorf“ und „Iridium“ sind Marken ihrer Inhaber und dienen hier nur der Beschreibung.

JUCE 8 wird beim Bauen geladen und steht unter AGPLv3 oder der JUCE-Lizenz. Vor einer Weitergabe fertiger Plugins bitte deren Bedingungen prüfen.
