# Osmia 0.21

Software-Synthesizer als VST3, AU und eigenständige App. Aufbau und Verhalten orientieren sich an moderner Wavetable-Hardware. Die Kennlinien stammen aus eigenen Messungen am Gerät, Code, Wavetables, Presets und Gestaltung sind selbst gemacht.

![Oberfläche](Bilder/wavetable.png)

## Auf dem Mac bauen

Voraussetzung: macOS 11 oder neuer und Apples Kommandozeilen-Werkzeuge (`xcode-select --install`). Terminal öffnen und einfügen:

```
cd ~ && git clone --recursive https://github.com/SQNZ-Music/Osmia.git && cd Osmia && make plugin-mac && bash installer/macos.sh "$(cat VERSION)" bin ~/Desktop/Osmia-macOS.pkg
```

Danach liegt `Osmia-macOS.pkg` auf dem Schreibtisch. Er installiert VST3, Audio Unit und die App, für Intel und Apple Silicon.

Neue Version holen:

```
cd ~/Osmia && git pull && git submodule update --init && make plugin-mac && bash installer/macos.sh "$(cat VERSION)" bin ~/Desktop/Osmia-macOS.pkg
```

## Für Windows bauen

Geht online bei GitHub, ein Windows-Rechner ist dafür nicht nötig: Reiter „Actions“, links „Windows“, rechts „Run workflow“. Nach dem Durchlauf liegt unten auf der Seite des Laufs `Osmia-Windows` als ZIP mit dem Installer `Osmia-Windows.exe`. Er installiert das VST3 für 64-Bit-Windows ab Version 10 nach `C:\Program Files\Common Files\VST3`.

## Was drin ist

- 3 Oszillatoren mit Wavetable, Waveform, Particle, Resonator oder Kernel
- Dual Filter mit 18 Typen, 5 Modellen (Svf, Largo, Nave, PPG, Quantum) und 8 Link-Modi, Digital Former, Ringmodulation
- 2 Layer mit vollständig eigenem Klang, übereinander oder als Split. Host-Automation steuert Layer 1
- 6 Hüllkurven, 6 LFOs, Matrix mit 40 Slots, Controller je Slot, Ziele auch in Hüllkurven, LFOs und Effekten
- Jeder LFO läuft auf Wunsch im Hörbereich, frei von 20 Hz bis 5 kHz oder im festen Verhältnis zur Taste. Tonhöhe, Cutoff, Lautstärke, Pan, Wavetable-Position und Warp rechnen dabei je Abtastwert: FM durch Null, Filter-FM, AM und Ringmodulation
- Rewind: Nach dem Loslassen läuft jede Note für sich rückwärts bis zu ihrem Anfang, mit Tempo, Höchstlänge und Mix zum normalen Ausklang (Seite Env, Hüllkurve Amp)
- 5 Effektplätze mit 7 Routings: Phaser, Flanger, Chorus, Drive, Delay, Reverb, EQ, Compressor, Tremolo
- Arpeggiator mit 16 Rhythmen und eigenem Muster, LFOs, Delay und Tremolo im Songtempo
- Step-Sequencer mit 64 Schritten, 16 Tonleitern, Aufnahme und acht Parameterspuren
- Komplex-Modulator mit zwei gezeichneten Kurven, auch als freie Hüllkurve
- Unisono mit bis zu 8 Stimmen je Note (Verstimmung, Breite, versetzter Einsatz, auch als Ziel und Quelle in der Matrix), Glide bei jeder Note oder nur bei Legato
- 16 Stimmen, 597 Klänge in 11 Gruppen und 16 Doppelklänge, eigene Klänge speichern (Mac: `~/Library/Audio/Presets/Osmia`, Windows: `%APPDATA%\Osmia\Presets`), eigene Samples und Wavetables je Oszillator

Kernel-Oszillator mit sechs frei verschaltbaren Kernels, eigenen Hüllkurven, 5 Modulationsarten, 12 Vorlagen und fünf Makros.

Timbre-Seite je Oszillator: Brilliance, Keytrack, Phase, FX-Typ, Travel- und Wiedergabe-Modi bei Wavetable, Timbre- und Spread-Modi, Skew, Q Curve, HiCut, F0 Boost, Attack und Acceleration beim Resonator, Sample-, Pitch- und Travel-Modi, Gate, Attack und Decay bei Particle. Waveform hat Semitone 1 bis 4 und Phase direkt auf der Klangseite.

Eigenes Material: Mit „Wavetable laden“ und „Samples laden“ oben rechts, oder Dateien ins Fenster ziehen. Wavetables mit 256 bis 2048 Werten je Welle werden erkannt (bis 128 Wellen), einzelne Wellen zum Sinus geblendet, andere Aufnahmen in 64 Wellen zerlegt. Bis zu 64 Samples je Oszillator verteilen sich nach Notennamen, Dateiangabe oder gemessener Tonhöhe auf die Tastatur (je höchstens 20 s, zusammen 240 s). Stereo-Samples bleiben stereo und zählen für den Speicher doppelt. Alles wird in Klang und Projekt mitgespeichert.

„Wavetable laden“ und dann „Text sprechen“ macht aus einem Wort oder kurzen Satz eine sprechende Wavetable, deutsch oder englisch. Die Stimme klingt bewusst nach früher Sprachsynthese und ist komplett eigener Code.

Hardware-Patches importieren: exportierte `.qpat`-Dateien ins Fenster ziehen oder auf der Klang-Seite „Patches importieren“ drücken, auch viele auf einmal. Osmia rechnet Oszillatoren, Kernels, Filter, Hüllkurven, LFOs, Matrix, Effekte, Arpeggiator, Sequencer und Layer in eigene Klänge um und legt sie unter „Eigene“ ab. Fehlen Samples, fragt es einmal nach dem Ordner und sucht sie dort nach Namen, auch in Unterordnern. Die Wavetables des Geräts stecken nicht in der Datei, dafür nimmt Osmia ähnliche eigene. Was ersetzt wurde oder fehlt, steht danach in `Import-Bericht.txt` im Klang-Ordner.

Noch offen: Pads und XY-Feld, gemeinsamer Vorrat von 16 Stimmen, MIDI-Ausgabe von Arpeggiator und Sequencer. Ein Live-Eingang ist nicht vorgesehen.

## Ordner

- `Source/`: Klangerzeugung (`Engine.h`, ohne JUCE), Plugin, Oberfläche, Presets
- `installer/`: Installer für Mac und Windows
- `Tests/`: Testprogramm, nur mit `-DOSMIA_TESTS=ON`
- `Messungen/`: MIDI-Dateien, Mess-Presets für das Gerät, Skripte und die [Messergebnisse](Messungen/MESSWERTE.md)

## Hinweise

Dieses Projekt steht in keiner Verbindung zur Waldorf Music GmbH. „Waldorf“ und „Iridium“ sind Marken ihrer Inhaber und dienen hier nur der Beschreibung.

Die Schrift „Osmia Sans“ in `Fonts/` ist die umbenannte Saira Semi Condensed (SIL Open Font License, siehe `Fonts/OFL.txt`).

JUCE 8 ist als Submodul eingebunden und steht unter AGPLv3 oder der JUCE-Lizenz. Vor einer Weitergabe fertiger Plugins bitte deren Bedingungen prüfen.
