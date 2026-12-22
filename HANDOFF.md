# DICHT – Handoff

**Stand 22.12.2026:** Konzept und Klangprototyp. Noch kein Plugin-Code. Konzept noch nicht abgenommen.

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

## GUI-Vorschau (22.12.2026)
`docs/gui/`: SEQ, SOUND, MIX in kaltem Roehrenlicht, dazu SEQ in Rot als Alternative. Gezeichnet mit `preview.js` (Canvas, 1600 x 940), Masse direkt fuer das Plugin nutzbar. Schrift: Barlow Semi Condensed.

## Offen
- Leuchtfarbe (Roehrenlicht oder Rot) und Aufteilung der Ansichten abnehmen lassen
- Default branch im Repo von `konzept` auf `main` stellen (nur in den GitHub-Einstellungen moeglich)

## Naechster Schritt
Ablaeufe (build, automerge, auto-release) auf main, dann Arbeits-Branch: Kick-Engine B in C++, restliche Spuren, Sequencer, GUI. Erste Testversion nur Windows.
