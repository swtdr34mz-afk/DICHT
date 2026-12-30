# DICHT – Handoff

**Stand 22.12.2026:** Erste Version gebaut (Branch `v1`, PR mit `test` + `hold`). Klang, Look und Spuren sind abgenommen; es fehlt der Hoertest der echten Version.

## Idee
Drum Machine, mit der man allein einen kompletten Techno-Track baut: dunkel, hart, massiv, Underground/Minimal. Kein Acid, kein Trance, kein Mainstream. Eigene Idee ohne Hardware-Vorbild.

## Messwerte aus 4 Referenzen (liegen nicht im Repo)
- 127 BPM, Kick auf jedem Viertel
- Kick: f(t) = 40 + 233 * exp(-t/27 ms) Hz, Schweller 87 ms, tanh-Drive ca. 3.9. Koerper steht ca. 100 ms voll, dann schneller Abfall. Mono.
- Pegel je Band relativ zum Gesamtpegel (4 Beispiele): 20-60 Hz ca. -3, 60-120 -6.5, 120-300 -9, 300-1k -14 bis -18, 1-4k -17 bis -35, 4-8k -31 bis -55, 8-16k -38 bis -62 dB
- Drone um 250-300 Hz mit langsamem Filterlauf bis ca. 2-3 kHz, pumpt gegen die Kick (lauteste Stelle: 16tel direkt vor der Kick)
- Seitensignal unter 120 Hz ca. -17 bis -20 dB unter der Mitte

## Klangprototyp
`docs/klang/prototype.py` (numpy/scipy) erzeugt eine 38-s-Probe ohne Samples. Aufruf: `python3 prototype.py B`.

## Kick-Richtung (22.12.2026)
Wunsch: tiefer und fetter als die Referenzen, "als haette sie ein Riese eingespielt". Drei Varianten in `docs/klang/prototype.py` (Aufruf mit A, B oder C):
Endton 36 / 33 / 30.9 Hz, 20-45 Hz +5.7 / +7.4 / +8.0 dB gegenueber der ersten Kick (gleicher Spitzenpegel). Schichten: Koerper, Sub-Nachschub, Aufprall, Raum. **Gewaehlt: B (33 Hz).** Im Plugin ein Regler GIANT: DRY - A - B - C.

## Vorschlag
- 8 Spuren: KICK, RUMBLE, DRONE, HAT, METAL, PERC, STAB, NOISE. RUMBLE wird aus der Kick erzeugt.
- Ansichten: SEQ | SOUND | MIX (SEQ enthaelt PATTERN und SONG)
- MASS (Master-Druck), PUMP (gemeinsames Ducking), Gehoerschutz fest drin, Hoehen gedeckelt

## GUI (22.12.2026)
Vorgabe: eigener Entwurf des Auftraggebers, 1:1 uebernehmen (Schwarz, Weiss, duenne Linien, Schrift Share Tech Mono). Oben links DICHT statt DRUMMACHINE. Zusaetzlich Automationszeile und Songstreifen, in allen Ansichten sichtbar.
- `docs/gui/`: PATTERN, SONG, SOUND, MIX, gezeichnet mit `preview.js` (Canvas, 1672 x 1221); Positionen aus der Vorlage gemessen.
- Spuren laut Vorlage: KICK, SNARE, CLAP, HATS, OPEN HH, RIDE, PERC, FM (PERC 2 wurde zu FM). Die Spurenliste unter "Vorschlag" ist damit ueberholt.
- Idee, noch nicht bestaetigt: RUMBLE sitzt in der Kick; PERC hat waehlbare Engines (WOOD, METAL, STAB, NOISE). Klick auf einen Spurnamen oeffnet SOUND.
- Vorlage hatte 17 Spalten (13 doppelt), gebaut werden 16.

### Ueberarbeitung (gleicher Tag, Abnahme steht aus)
Fenster 1672 x 1240, Raender links/rechts exakt 42, Raster in Vierergruppen.
- Obere fuenf Regler in jeder Ansicht gleich: SWING, FILL, PUNCH, PUMP, MASS. Tempo nur noch im Display.
- SOUND als vierter Ansichtsschalter. Untere Reihe gehoert immer zur gewaehlten Spur, mit Engine-Wahl (im MIX: Raum und Summe).
- Strich vor dem Spurnamen: Klick = Mute. Drei Step-Helligkeiten (Anschlag), Position, Wahrscheinlichkeit, Ratchet.
- Neu: Kit + SAVE in der Titelzeile, Seiten bis 64 Steps, REC, TAP, UNDO/REDO, EXPORT TRACK / STEMS / MIDI, CPU, ? und Ko-fi in der Fussleiste.

## FM-Spur (22.12.2026)
Wunsch: wie die FM-Spur in DRUMFRUIT INSECT, aber moderner, tief, sofort gut, viele Sweetspots. Prototyp `docs/klang/fm_prototype.py`.
- SPOT blendet stufenlos durch 12 abgestimmte Klaenge (Tabelle SP): VOID DEEP WOOD PIPE TANK KNOCK TUNNEL BELL RUST CHAIN GROWL ABYSS.
- TUNE rastet auf C-Moll-Pentatonik (passend zur Kick auf C1). Index begrenzt, hoechstes Seitenband ca. 3.6 kHz. Tiefpass 2.7-4.2 kHz, Hochpass 52 Hz.
- 1000 Zufallsstellungen: staerkster Ton in der Tonart 100 % (altes Prinzip 25 %), Hoehenanteil ueber 4 kHz bei 95 % der Klaenge unter -32 dB.
- Pegelausgleich im Prototyp gemessen; im Plugin als feste Tabelle einmessen, nicht nachregeln. DRIFT ist im Prototyp noch nicht enthalten.

## Aufbau
- `dsp/Params.*` Parameter, Texte, Pattern/Song, Kits. `dsp/Engine.*` Klang + Sequencer, ohne JUCE.
- `src/PluginProcessor.*` Host, Undo, State, Export. `src/PluginEditor.*` ein Bild (1672 x 1240): `scene()` zeichnet und merkt sich zugleich die Klickflaechen.
- Hausregel NICHTS KNACKT (gemeldet 22.12.: das Pumpen sprang in 1 Sample herunter und knackte auf ausklingenden Toenen). `tests/engine_tests.cpp` prueft Anschlag, Pumpen, Neuanschlag, Regler, Mute; Gegenprobe mit hartem Pumpen schlaegt an.
- Zweites Knacken (gemeldet 22.12., FM-Hoerprobe ab Sekunde 4 = WOOD): die FM-Modulation war im ersten Moment voll offen und nach 20 ms weg, ein Tick bei 1-5 kHz. Der erste Test hoerte nur ueber 6 kHz hin. Jetzt oeffnet sie ueber 14 ms und faellt nie schneller als 40 ms; WOOD, KNOCK, RUST, CHAIN neu abgestimmt (die Tabelle in `docs/klang/fm_prototype.py` ist damit ueberholt). Eigener Tick-Test.
- PLAY/STOP: die Leertaste erreicht oft auch die DAW (gemeldet 22.12.: DICHT stoppte, lief aber weiter). Regeln stehen in `PluginProcessor.h` bei `setPlay`; vier nachgestellte Faelle in DichtShot.
- PLAY nach STOP beginnt wieder bei der 1 (Song und Pattern); nur eine im Stand gewaehlte Stelle zaehlt, einmal. Fuehrt die DAW, gilt deren Position.
- Wechsel waehrend es laeuft: das neue Pattern uebernimmt an derselben Stelle (`Engine::jump`, gleiche Stelle im 8-Takt-Block), es faengt nicht bei der 1 an.
- Klick auf einen Songteil spielt ihn: mit PLAY SONG weiter im Song ab dort, ohne laeuft sein Pattern im Kreis.
- Notennamen fuer die Pianorolle: `getNameForMidiNoteNumber` (JUCE gibt sie im VST3 weiter; ob sie erscheinen, entscheidet die DAW).
- KEY (ab 1.3): Grundton von FM und PERC. TUNE der Kick bewegt nur die Kick (Wunsch 23.12.). Alte Projekte ohne KEY uebernehmen den Kick-Ton.
- `tools/knob_audit.cpp`: dreht jeden Klangregler jeder Spur und Engine links/Mitte/rechts und misst, ob man es hoert (laeuft in der CI, `knob_audit 1.5`). Regel: Mitte = Klang der Werkskits, rechte Haelfte muss deutlich wirken (`up()` in Engine.cpp).
- `tools/snapshot.cpp` (DichtShot): alle Ansichten als Bild, Ueberlappungen, Klickraender, jeder Step und Regler, State, Undo, Export.

## Offen
- 1.0 veroeffentlicht am 22.12.2026, Hauptzweig ist `main` (`konzept` ist leergezogen und wird nicht mehr gebraucht). Homepage-Karte, Handbuch (`manuals/dicht/`) im Homepage-Repo.
- RANDOM (SOUND) laesst sich nicht rueckgaengig machen: Undo kennt nur Pattern und Song
- Section Zoom fehlt noch (Fenster ist frei skalierbar)
- Idee: Pattern-Wechsel wahlweise erst auf der naechsten Eins
- Nicht geprueft: echte DAWs auf dem Mac

## Verbindung mit D4WN (22.12.2026)
- `common/SwtdLink.h` (Quelle: swtd-common): DICHT schreibt alle Patterns und den Song in seinen State (`writeLink`), D4WN legt den Song in BEAT aus und fuehrt. Property `dawMode`: 0 DAWLESS, 1 DAW, 2 D4WN fuehrt (`linked`).
- D4WN spielt Noten auf MIDI-Kanal = Pattern + 1. `Engine::hostHit` ergaenzt Automation, Ratchet und Swing des Steps; Chance wuerfelt D4WN. Test in DichtShot: gegen einen Zwilling, der selbst spielt, 0.00 dB Unterschied.
- Aenderungen aus BEAT kommen als SysEx (`drainHost`), nicht in UNDO.
