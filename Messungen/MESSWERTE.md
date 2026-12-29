# Messergebnisse Iridium Desktop

Aufgenommen mit 48 kHz und 24 Bit, ausgewertet über die einzelnen Obertöne.

| Bereich | Formel | Sicherheit |
|---|---|---|
| Interne Samplerate | 44,1 kHz | gemessen |
| Cutoff | 8,1758 Hz × 2^(11,25·x), Obergrenze etwa 17,95 kHz | gemessen |
| Filter 12 dB, ohne Resonanz | eine Stufe, Dämpfung k = 2 | gemessen |
| Filter 24 dB | zwei Stufen, die zweite fest mit k = 1,99 | gemessen |
| Resonanz, Reglerweg | y = 1 − (1 − s)², Modulation wird auf y addiert | gemessen |
| Resonanz, Dämpfung k über y | bis 0,35: 1,99 · 0,5: 1,88 · 0,63: 1,45 · 0,75: 0,62 · 0,88: 0,077 · 0,94: 0,0125 · 1: etwa 0,001 | gemessen |
| Hochpass, Bandpass 24 dB | gleiche zwei Stufen wie der Tiefpass, Bandpass ohne Pegelausgleich (Spitze 1/k) | gemessen |
| sat, dirty mit Resonanz | Verzerrung liegt vor dem Filter | gemessen |
| Stimmen | 1 bis 12 Stimmen addieren sich linear, kein Begrenzer | gemessen |
| Velocity | Amplitude = (v/127)² | gemessen |
| sat | y = 1,591x / √(1 + (0,957x)²), x = 1 ist ein Sägezahn mit vollem Pegel | gemessen |
| dirty | y = 21,08x, begrenzt auf ±1,953 | gemessen |
| Link, alle Zwei-Filter-Modi | beide Filter parallel, ungewichtet summiert, Filter 2 behält Type 2 | gemessen |
| Twin Peaks | x2 = x1 − 0,14 | gemessen |
| Escaping | x2 = 1,25 · x1 | gemessen |
| Opposition | x2 = 1 − x1 | gemessen |
| Endless | x2 = 1,5 − x1 über 0,5, sonst 0,5 + x1 | gemessen |
| Boost, Linked | Annahme: x2 = x1 bzw. x2 + x1 − 1 | geschätzt |
| Hüllkurve | nähert sich mit 2^(−10·t/T) dem Ziel | gemessen |
| Lautstärke | Quadrat der Hüllkurve, auch bei Velocity | gemessen |
| Sägezahn-Warp | saw(φ) + a · saw(φ + ½), a = 0,98 · (1 − 2w) | gemessen |
| Sync | Verhältnis 1 + 7x | gemessen |
| Resonator, Ausklingen | 5 + 1,86z + 0,298z² + 0,030z³ dB/s bei Q = 0,68, z = Teilton − 1 | gemessen |
| Resonator, Q | Faktor e^(d·(11,2 + 10,7d)), d = 0,68 − Q | gemessen von 0,42 bis 0,68 |
| Resonator, Spread über 50 % | Teilton n bei 1 + (n − 1)·bⁿ, b = 1 + w³/2, w = 2·Spread − 1 | gemessen, untere Hälfte gespiegelt angenommen |
| Resonator, Timbre (Peak Mode) | Spitzen alle 2/Timbre Teiltöne, dazwischen bis 20 dB leiser | gemessen, einige dB Streuung |

![Filter und Hüllkurve](../Bilder/vergleich-filter.png)
![Wellenformen](../Bilder/vergleich-wellenformen.png)

Beide Bilder zeigen den Iridium breit und hell, Osmia dünn.

## Ablauf

Jede MIDI-Datei läuft mit 120 BPM und hat zehn Abschnitte zu je 20 Takten. Programmwechsel rufen die Favoriten in Set 6 auf: Messung 1 die Plätze 1 bis 10, Messung 2 bis 5 die Plätze 11 bis 20. Das jeweils erste Preset vorher von Hand laden.

Für Messung 1 die Link-Modi (Abschnitte 4 bis 7) aus „Mess 3-7 Resonanz Link“ ableiten und einzeln speichern. Bass Boost und Compression am Gerät sowie Low Cut am Interface ausschalten.

Die Preset-Dateien folgen der Formatbeschreibung des Projekts [ConvertWithMoss](https://github.com/git-moss/ConvertWithMoss).

### Messung 3

| Abschnitt | Frage |
|---|---|
| 1 Pegel Stimmen | Wie wächst der Pegel von 1 bis 12 Stimmen, bremst das Gerät? Danach Velocity 1 bis 127 |
| 2 bis 5 Resonanz 25, 50, 90, 100 % | Fester Resonanzwert, Cutoff in Halbtonschritten von 1,6 kHz bis 600 Hz |
| 6 und 7 Hochpass, Bandpass 24 dB | Kurvenform und Pegel bei Resonanz 50 % |
| 8 und 9 sat, dirty mit Resonanz | Sitzt die Verzerrung vor oder im Filter? |
| 10 Reso Spread | Nachholung aus Messung 2 |

**Ergebnis:** Osmia 0.7.1 folgt der Aufnahme bei Resonanz, sat, Hoch- und Bandpass bis auf einen festen Pegelversatz von etwa 0,3 dB meist auf 0,1 bis 0,5 dB. Größere Abweichungen: Bandpass unter 30 Hz Cutoff (bis 6 dB), dirty bei Vollpegel in einzelnen Teiltönen (bis 4 dB), Resonator bei weitem Spread (3 dB zu leise). Nachrechnen: `Skripte/mess3.cpp` und `Skripte/cmp3.py`.

### Messung 4: Kernel

Alle Kernels sind Sinus, K1 moduliert K2 oder wird direkt ausgegeben. Das Modulationsrad fährt über das mittlere Makro.

| Abschnitt | Frage |
|---|---|
| 1 bis 3 FM Linear, Quad, dB | Wie stark moduliert K1 je nach Level und Level Scale? |
| 4 Feedback | Stärke der Selbstmodulation |
| 5 Ratio | Welcher Reglerwert ergibt welches Tonhöhenverhältnis? |
| 6 und 7 Attack, Decay | Zeiten und Form der Kernel-Hüllkurve |
| 8 bis 10 True FM, Ring, AM | Wirkung der übrigen Modulationsarten |

**Ergebnis**

| Größe | Gesetz |
|---|---|
| Phase FM | Hub = 4π · Pegel des Modulators |
| Level Scale | Linear: x · Quad: x⁴ · dB: 72 dB Umfang, also 10^(−3,6·(1 − x)) |
| Feedback | Hub 4π · Wert, gemittelt über die letzten zwei Abtastwerte |
| Ratio | Parameter 0,01 je ganze Zahl (0,02 = 3:1); Makro auf Pitch mit 100 % = 48 Halbtöne |
| True FM | Frequenzhub 88,2 kHz · Pegel |
| Ring | Träger · Modulator |
| AM | Träger · (1 + Modulator) |
| Attack | 10 s · x², gekrümmt mit Ziel 1,05 |
| Decay | 9,55 s · x², linear; ganz aufgedreht hält der Pegel |

Osmia 0.8 trifft FM, Ring und AM auf 0,1 dB. Starkes Feedback und True FM werden rauschartig, dort ist nur der Charakter vergleichbar. Nicht gemessen: Kernel-Wellen außer Sinus, WT Pos, Low und High Bias, Release, Position der Velocity. Nachrechnen: `Skripte/mess4.cpp` und `Skripte/cmp4.py`.

### Messung 5: Filtermodelle und Digital Former

Je Abschnitt 36 kurze Töne: sechs Stellungen des Modulationsrads mal sechs Velocity-Werte.

| Abschnitt | Rad | Velocity |
|---|---|---|
| 1 bis 4: Largo, Nave, PPG, Quantum (LP 24 dB) | Cutoff offen bis 55 Hz | Resonanz 0 bis 100 % |
| 5 bis 9: Former-Typen 1 bis 5 (Drive, Gain, Comb +, Comb −, Bit Crusher, Reihenfolge noch unbekannt) | Amount | Color |
| 10: Ring Mod | Amount | Color |

**Ergebnis.** y ist der Weg des Resonanzreglers nach Modulation (siehe oben), u der Pegel bezogen auf einen Sägezahn bei vollem Pegel.

| Filtermodell | Aufbau (LP 24 dB) | Dämpfung k der Resonanzstufe |
|---|---|---|
| Quantum | wie Svf | y 0,50: 0,34 · 0,65: 0,24 · 0,80: 0,10 · 0,90: 0,016 |
| Largo | 45 Halbtöne höher als angezeigt, Stufe 1 um den Faktor 1 + ω/2 höher (ω = 2πf/44100) | 2 · (1 − y)²; ganz oben schwingt es unter etwa 9 kHz von selbst |
| Nave | Stufe 1 um −1,85 + 0,00108 · f Halbtöne verschoben | y 0,50: 0,15 · 0,65: 0,05 · 0,80: 0,014 · 0,90: 0,007 |
| PPG | wie Nave | y 0,50: 0,17 · 0,65: 0,054 · 0,80: 0,011 |

| Digital Former | Gesetz |
|---|---|
| Typnummern | 1 Drive, 2 Gain, 3 Comb +, 4 Comb −, 5 Bit Crusher, 6 Ring Mod |
| Gain | −40 dB + 120 dB · Amount, ganz links stumm, begrenzt bei u = 1,85; Color ohne Wirkung |
| Comb | f = 8,1758 Hz · 2^(127/12 · Amount), höchstens 100 ms; Rückkopplung = Color; y = x ± Color · y(t − 1/f) |
| Bit Crusher | Stufenhöhe 1,655 · Amount² in u, Rundung mit halber Stufe Versatz; Abtastrate 44,1 kHz · (1 − Color)⁴, mindestens 44,1 Hz |
| Ring Mod | Sinus mit 8,1758 Hz · 2^(11,25 · Amount); Color blendet vom Original zum Ringsignal |
| Drive | Color wählt PNP, Tube, PickUp, Diode, Crunch, Cuff; Kurven als Stützstellen in `driveCurve` |

Osmia 0.9 trifft die Filtermodelle, Ring Mod und die Kammfilter meist auf 0,2 dB, solange die Resonanz nicht ganz aufgedreht ist. PNP, Tube und Diode liegen meist unter 1 dB. PickUp, Crunch und Cuff sind bei hohem Amount nur ähnlich. Ungenau: volle Resonanz (bis 5 dB, Largo oberhalb 9 kHz mehr), Cutoff unter 100 Hz, Comb + ganz oben mit voller Rückkopplung. Nicht gemessen: Modelle mit 12 dB, Hoch- und Bandpass, die Filtertypen im Digital Former. Nachrechnen: `Skripte/mess5.cpp` und `Skripte/cmp5.py`.

### Messung 6 und 7: Timbre-Seite und Effekte (vorbereitet, noch nicht aufgenommen)

Messung 6 ruft Set 6, Platz 1 bis 10 auf, Messung 7 die Plätze 11 bis 20. Gesteuert wird mit Modulationsrad, Velocity und Aftertouch. In 6-01 bis 6-09 liegen je drei Varianten auf den drei Oszillatoren, Rad und Velocity wählen aus, Aftertouch fährt den Regler. Alle Schritte stehen in `Skripte/mess67.json` (Abschnitt, Sekunde, Dauer, Note, Rad, Velocity, Aftertouch).

| Messung 6 | Messung 7 |
|---|---|
| 1 Timbre Mode Sin Mod, Saw-Square, Sin-Saw | 1 EQ A |
| 2 Modulo, Skew 0 und 0,5 | 2 EQ B |
| 3 Skew 0,75 und 1, F0 Boost 0 | 3 Delay, Zeiten |
| 4 F0 Boost 0,5 und 1, HiCut 0 | 4 Delay, Feedback und Filter |
| 5 HiCut 0,3 · 0,6 · 1 | 5 Reverb, Time und Color |
| 6 Spread untere Hälfte, Stiffness, Exciter | 6 Phaser A |
| 7 Q Curve 0 · 0,66 · 1 | 7 Phaser B |
| 8 Wavetable Brilliance | 8 Flanger |
| 9 Wavetable FX Drive, Reduce, Truncate | 9 Chorus |
| 10 Drive-Effekt | 10 Kompressor, Tremolo |

## Nicht gemessen: Timbre-Seite der Oszillatoren (0.10)

Alle Messungen liefen mit den Grundstellungen des Geräts (Brilliance 0, Keytrack 100 %, Skew 0,25, Q Curve 0,32, HiCut 0,10, F0 Boost 0,15, Timbre Mode Peak Mod). Dort bleibt Osmia bei den gemessenen Kurven. Was diese Regler abseits der Grundstellung tun, folgt der Beschreibung im Handbuch, die Stärke ist geschätzt.
