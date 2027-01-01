# DICHT – Handoff

**Stand 1.1.2027:** 1.6 ist draußen. 1.7 (Kicks CONCRETE, RUST, HOLLOW neben GIANT) ist zum Release freigegeben. Hauptzweig `main`.

## Idee
Drum Machine, mit der man allein einen kompletten Techno-Track baut: dunkel, hart, massiv, Underground/Minimal. Kein Acid, kein Trance, kein Mainstream. Eigene Idee ohne Hardware-Vorbild. Look ist der eigene Entwurf des Auftraggebers, 1:1 (Schwarz, Weiß, dünne Linien, 1672 x 1240).

## Aufbau
- `dsp/Params.*` Parameter, Texte, Pattern/Song, Kits, Trig Conditions (`Trigs`). `dsp/Engine.*` Klang + Sequencer, ohne JUCE.
- `src/PluginProcessor.*` Host, Undo, State, Export. `src/PluginEditor.*` ein Bild: `scene()` zeichnet und merkt sich zugleich die Klickflächen.
- Tests: `tests/engine_tests.cpp`, `tools/snapshot.cpp` (DichtShot: Bilder, Klicks, State, Undo, Export), `tools/knob_audit.cpp 1.5` (jeder Regler muss hörbar wirken). Entstehung des Klangs: `docs/klang/`.

## Regeln
- NICHTS KNACKT, in keiner Einstellung. FM-Modulation öffnet über 14 ms und fällt nie schneller als 40 ms.
- Regler: Mitte = Klang der Werkskits, rechte Hälfte muss deutlich wirken (`up()` in Engine.cpp).
- KICK TUNE bewegt nur die Kick, KEY den Grundton von FM und PERC. Alte Projekte ohne KEY übernehmen den Kick-Ton.
- PLAY/STOP: die Leertaste erreicht oft auch die DAW; Regeln bei `setPlay` in PluginProcessor.h. PLAY nach STOP beginnt bei der 1. Pattern-Wechsel im Lauf behält die Stelle (`Engine::jump`).
- Klick auf einen Songteil spielt ihn: mit PLAY SONG im Song, ohne läuft sein Pattern im Kreis.
- Keine eigenen Samples in DICHT (Entscheidung offen gehalten, abgeraten).
- Kick-Engines: GIANT muss bitgenau bleiben (Referenzwerte im Test 9f). Tabellen `GX` in Engine.cpp, Mitte von FALL/SPEED/LENGTH je Kick in `kickBase`. Neue Klanganteile gehen hinter den EDGE-Begrenzer (`ex`), davor verschwinden sie. RUMBLE ist je Kick begrenzt (`RU`), sonst klingt sein Echo wie ein zweiter Anschlag (Test 9g).

## Trig Conditions (ab 1.6)
- `Step::cond`, Nummern stehen in Projekten und dürfen sich nie verschieben. 1..35 = 1:2 bis 8:8, danach 1ST, FILL, PRE, NEI und jeweils das Gegenteil.
- Runden zählen ab dem Start, im Song ab dem Anfang des Parts. 1ST: die ersten `len` Steps nach PLAY oder Pattern-Wechsel, im Song die erste Runde des Parts.
- PRE/NEI fragen den letzten Step mit Chance oder Bedingung und zählen selbst nicht.
- FILL-Taste (`fill_now`, nie als gehalten gespeichert): Pattern mit eigenen FILL-Steps spielt nur die, sonst wird ein Fill dazugewürfelt.
- Engine und MIDI-Export nutzen dasselbe `Trigs::run`.

## Verbindung mit D4WN
- `common/SwtdLink.h`: DICHT schreibt Patterns und Song in seinen State, D4WN führt. Noten auf MIDI-Kanal = Pattern + 1, `Engine::hostHit` ergänzt Automation, Ratchet, Swing und Bedingungen; die Chance würfelt D4WN. BEAT zeigt die Bedingungen nicht an.
- Änderungen aus BEAT kommen als SysEx (`drainHost`), nicht in UNDO.

## Offen
- Ideen: Section Zoom, Pattern-Wechsel erst auf der nächsten Eins, Patterns auf Tasten/MIDI-Noten, Patterns ziehen, einzelne Patterns speichern
- Nicht geprüft: echte DAWs auf dem Mac
