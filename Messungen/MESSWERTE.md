# Messergebnisse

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

Beide Bilder zeigen das Gerät breit und hell, Osmia dünn.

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

### Messung 6 und 7: Timbre-Seite und Effekte (beide ausgewertet)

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

**Ergebnis Messung 6** (n = Teilton, z = n − 1, T = Timbre)

| Größe | Gesetz |
|---|---|
| Peak Mod | 1 / √(1 + 80 · sin²(π z T / 2)), ein Kammfilter mit Rückkopplung 0,8 |
| Sin Mod | cos²(π z T / 2) |
| Saw-Square | gerade Teiltöne · (1 − T) |
| Sin-Saw | max(0, 1 − z · (1 − T)²) |
| Modulo | jeder (1 + ⌊6T⌋)-te Teilton; diese vier Modi liegen 1,8 dB unter Peak Mod |
| Spectrum Skew s | (1 + s²) / (1 + 2s² z) |
| F0 Boost | addiert 8 · Wert auf den ersten Teilton |
| HiCut x | Tiefpass 6 dB, 2^(14,05 − 0,42x − 9,2x²) Hz, ganz aufgedreht stumm |
| Q | 5,2 dB/s · e^(d·(11,75 + 10,2d − d²)), d = 0,68 − Q |
| Q Curve c | Abklingen · e^(h · z / (1 + 0,0325z)), h = 1,04 (1 − c)(1 − 1,863c + 1,053c²) |
| Zahl der Teiltöne | 32 |
| Spread, untere Hälfte | wie oben, gespiegelt (Annahme bestätigt) |
| Stiffness, w = 2·Spread − 1 | rechts n·(1 + c), links n·(1 − c + 0,024·abs(w)) ab n = 2, c = 1,885·10⁻⁴ · w² · (n² − 1) |
| Exciter E | Impuls · (1 − E) + 0,1 s Rauschen · E |
| Wavetable Spectrum | 5 Oktaven · (2x − 1)³ |
| Wavetable Brilliance b | halbe Fensterbreite 1 / (s + b · (1 − s)) Perioden bei Verschiebung s > 1 |
| Wavetable FX Drive | PNP-Kurve bei 1,2-fachem Pegel eines Sägezahns |
| Reduce, Truncate | Wertstufen, Reduce rundet, Truncate schneidet zur Null hin ab; Stützstellen in `quantStep` |
| Drive-Effekt | Kurven wie im Digital Former bei 3 dB weniger Pegel; Gain ±20 dB |
| PNP | bis 20 % Amount sauber und bis 1,5 dB leiser, darüber Parabel bis zur Grenze 0,655 |

Osmia 0.16 folgt der Aufnahme bei Timbre-Modi, Skew, F0 Boost, HiCut, Q Curve und Brilliance im Mittel auf 0,1 bis 0,7 dB je Teilton. Beim Exciter stimmen Pegel und Dauer, das Rauschen selbst ist ein anderes. Der Drive-Effekt weicht bei vollem Amount in den leisen geraden Teiltönen stark ab, der Pegel stimmt auf wenige Zehntel. Spectrum unter der Mitte ist nicht gemessen. Nachrechnen: `Skripte/mess6.cpp` und `Skripte/cmp6.py`.

**Ergebnis Messung 7** (x = Reglerstellung am Gerät, 0 bis 1)

| Größe | Gesetz |
|---|---|
| EQ | Kuhschwänze und Glocken als übliche Biquads, Gain ±20 dB linear, passt auf 0,05 dB. Low 50 · 10^x Hz, Mid 1 und 2 200 · 35^x Hz, High etwa 1200 · 15^x Hz. Q 0,10 / 0,63 / 1,75 / 6,0 bei x = 0,2 / 0,5 / 0,7 / 0,9 |
| EQ Dry/Wet | staucht die Gains in dB, mischt nicht |
| Dry/Wet bei Phaser, Flanger, Delay | gleiche Leistung: cos und sin von x · 90° |
| Delay-Zeit | 28,8 ms bei x = 0,12, vermutlich 2 s · x² |
| Delay Feedback | x² |
| Delay LowCut, HighCut | je 6 dB, vor der Rückkopplung; 0,3 ergibt etwa 630 Hz, 0,5 etwa 2,7 kHz |
| Reverb Time, Nachhall | 0,57 / 1,06 / 2,06 / 3,9 / 8,8 s bei x = 0 / 0,25 / 0,50 / 0,71 / 0,87 |
| Reverb Color | Mitte: in allen Lagen gleich lang. Links bei 2 s: 14 kHz nur 0,7 s. Rechts: 250 Hz nur 0,7 s |
| Phaser 1 (Dual) | je zwei Stufen ein Allpass 2. Ordnung mit fester Bandbreite 1447 Hz, Polfrequenz 470 Hz bei Center 0,5. Depth zieht nur nach oben, 10,8 Oktaven bei voller Tiefe |
| Phaser 2 (Spread) | Allpässe 1. Ordnung, tiefster Punkt 56 Hz bei Center 0,25, 5,4 Oktaven bei voller Tiefe; Stufen 0,25 Oktaven auseinander, links und rechts gegenläufig |
| Phaser Speed, Feedback | 5 Hz · x², Feedback 2x − 1 |
| Flanger | 2,27 ms bei Delay 0,3; bei voller Tiefe Dreieck von 0 bis 13 ms |
| Chorus | Hub ±21 ms · Depth³, Delay 18 ms bei 0,3, Speed 20 Hz · x² |
| Tremolo | Verstärkung (1 − Depth · LFO)², Speed 40 Hz · x² |

Osmia 0.17 folgt der Aufnahme beim EQ, bei den Nachhallzeiten, beim Echoverlauf und bei den Kerben des Phasers eng. Beim Kompressor kam die Fernsteuerung des Threshold nicht an, er ist nicht gemessen. Von Delay-Zeit und den Delay-Filtern gibt es je nur einen Messpunkt. Beim Flanger ist der Weg von Depth zwischen 0 und 1 offen. Nachrechnen: `Skripte/mess7.cpp`.

### Messung 8 und Klangvergleich

Messung 8, Set 6, Platz 1 bis 8: Kompressor mit drei Einstellungen und Referenz, Tiefe des Flangers, Delay-Zeiten und Filter, Gain und Predelay des Halls. Vergleich, Platz 11 bis 20: zehn Klänge aus Bausteinen, die Osmia ohne fremde Wavetables und Samples nachbauen kann, alle mit derselben Phrase. Schritte in `Skripte/mess8.json`.

**Ergebnis Messung 8** (x = Reglerstellung am Gerät, 0 bis 1)

| Größe | Gesetz |
|---|---|
| Kompressor Threshold | (x − 1) · 45 dB, harter Knick; 0 dB liegt 9 dB über einem vollen Sinus |
| Ratio | 0,35 ergibt 5,1 : 1, 0,7 etwa 30 : 1, 1 begrenzt hart |
| Input Gain | 0,75 ergibt +15 dB, also vermutlich ±30 dB |
| Auto Gain | gleicht den Threshold voll aus (bei Ratio 1 gemessen) |
| Release | Zeitkonstante etwa 0,23 / 0,41 / 0,58 s bei 0,2 / 0,4 / 0,6 |
| Attack | 0 sofort, 0,5 etwa 50 ms |
| Flanger Depth | zieht von der Mittenzeit nur nach oben: 31,6 ms · x⁴ |
| Flanger Center | etwa 25 ms · x² |
| Delay-Zeit | 2 s · x² |
| Delay LowCut | 25 kHz · x³ |
| Reverb Gain | x²; ganz aufgedreht verschwindet das Original |
| Reverb Predelay | 0,5 s · x |

**Ergebnis Klangvergleich**

| Fund | Osmia seit 0.18 |
|---|---|
| LFO Speed | 100 Hz · x⁴, 0,35 ergibt 1,49 Hz |
| Filter Keytrack | Reglerweg ±200 % |
| Largo | der Versatz von 45 Halbtönen aus Messung 5 trat dort bei ganz offenem Regler mit Modulation auf, bei normaler Stellung fehlt er. Osmia rechnet ohne ihn, der Zusammenhang ist ungeklärt |
| Reverb | bei Time ab 0,5 rund 6 dB leiser als bei kurzer Zeit |
| Rauschen | Pink war 6 dB zu laut, Weiß 1,5 dB zu leise |

Pegel im gehaltenen Akkord, Osmia minus Gerät mit einem gemeinsamen Versatz für alle Klänge: Saw Bass +0,4 · Filter Lead +0,0 · PWM Pad −0,8 · Super Saw −0,4 · Reso Pluck −0,2 · Stiff Bell −2,5 · Sync Lead +0,1 · Noise Sweep −4,3 · Drive Keys −0,8 · Flanged Strings −0,9 dB. Schwebungen, Pulsbreite und Flanger laufen frei, deshalb weichen dort einzelne Oktaven bei jedem Anschlag anders ab. Abweichungen, die bleiben: Rauschen im Akkord ist in Osmia leiser, und am Gerät klingt nach dem Loslassen etwa 35 dB unter dem Ton ein leiser Rest langsamer aus. Nachrechnen: `Skripte/mess8.cpp` und `Skripte/vergleich.cpp`.

## Noch geschätzt

Attack und Decay des Exciters, Resonator mit Sample als Anreger, Wavetable-Modi außer Normal, Noisy, Drive-Kurven außer PNP im Effekt, Look Ahead des Kompressors, die Modulation des Halls.
