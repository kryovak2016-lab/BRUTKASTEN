# HANDOFF – BRUTKASTEN

**Stand (18.12.2026, mittags):** Repo-Basis aus PONYHOF (Prozessor, Editor-Rahmen, STUDIO, Hilfe, Ko-fi, Welcome),
Engine aus OBERBÜRGERMEISTER (Stimmen, Arp, Clock, Ausgang) mit neuem Klangkern nach dem PolyBrute 12.

**Entscheidungen (Tom, 18.12.2026):** Morphing voll wie das Original (A/B je Klangregler, MORPH, Morphée XYZ),
12/24 Stimmen umschaltbar, Arpeggiator + LOW SPLIT statt Sequencer, Look: Noir-Edition (komplett schwarz, Leuchtfarbe Cyan).

**Engine (`dsp/`, fertig, Tests grün):** `Params.*` (PolyBrute-Panel; B-Seite als eigene Parameter `b_<id>` ab `P_B0`,
Matrix 12 Slots als Parameter), `Engine.*`: 2 VCOs (Tri>Saw, Square, PW, Metalizer, Sync, Sub, FM 2>1), Noise mit Color,
Mixer mit Routing Steiner/Ladder, Filter-FM, Steiner-Parker (LP>HP>BP, Brute Factor) + Ladder (Disto), Serie/Parallel,
3 Hüllkurven (Mod mit Delay), 3 LFOs, Matrix, Morph pro Chunk (`morphChunk`), Distortion (7 Typen), Mod-FX/Delay/Reverb
(ObFx), Stereo-Spread, −3-dBFS-Schutz. `Presets.cpp`: Init + 3 SIGNATURE mit A/B (Mod Wheel → Morph).
Tests: `cmake -S tests -B build-tests && cmake --build build-tests && build-tests/engine_tests`.
CPU (Cloud-Kern): 24 Stimmen HIGH ~70 %, ECO ~41 % eines Kerns.

**Offen / nächste Schritte:**
- GUI steht (18.12.2026 nachmittags): Panel nach Vorschau-Anordnung (von Tom ok), Regler 1:1 PolyBrute (hoher schwarzer
  Konus, weiße Linie über Kopf und Seite, Strahlen-Skala; Cutoffs und MORPH petrol) in `src/BrkParts.cpp` (pbk::),
  zwei Skins (NOIR / champagne+Walnuss, Taste SKIN, global in skin.txt), EDIT A/B + COPY A>B, Morphée/Ribbon/Matrix-Liste,
  FX mit Auswahltaste + TYPE/PARAM 1/PARAM 2, STUDIO neu belegt. Bilder: docs/panel.png, panel-light.png, studio.png.
  Bild: `cmake -B build -DBRK_SNAPSHOT=ON && cmake --build build --target BrkShot`, dann
  `NOCLICK=1 CHECK=1 xvfb-run -a build/BrkShot_artefacts/Release/BrkShot out.png 1.0 1` (STUDIO=1 für STUDIO).
- Offen GUI: STUDIO-Hüllkurvengrafiken zeigen immer die A-Seite; Feinschliff nach Toms Feedback.
- Prozessor: Seq-Aufrufe von PONYHOF (seqToggleStep usw.) anpassen; Morphée-CCs 114/115/89 und Ribbon CC 9 auf die
  Parameter legen; A/B-Bearbeitung im Panel.
- C0PYC4T-Aufnahme (Jonathan C, DEEP SCAN) abwarten und Klang danach abstimmen.
- Manual auf der Homepage (content.py) und Karte zum Release; ManualText/TipsText vorerst von Hand. Icon BRTKSTN #2f8f9d
  (in common/tools/icon/colours.txt noch eintragen).

## Stand 18.12.2026 (abends)
- Panel nach Toms Foto des blauen PolyBrute (nur diese Version, keine Skins): jeder Block 1:1, eine Reihe wie das Original, Räder, Octave, Morphée, Ribbon, Name, Studio/Phone in einer Leiste vorne (2262 x 750, ca. 3:1 wie SÜDPOL; Platzierung in Fotopixeln, `L::regionOf` verschiebt die Teile), Zeichnung in `src/PbArt.*` (facettierte Knöpfe, Pads, Tasten, Räder, Nussbaum).
- Neue Parameter: Filter-Level, LFO-Modi, LFO3 Retrig/Single/xLFO1, Delay-/Reverb-Typ, FX Insert/Bypass, Wheel-/Morphee-Modus, Octave, Arp Gate; Matrix 12 Quellen x 32 Ziele (32 Slots).
- Ohne Funktion (nur Optik wie das Original): Sequencer, MOTION REC, Metro, Swing, Rec; Timbrality kennt Single/Split (kein Layer).
- Offen: Toms Abnahme der Optik (PR #1 auf `hold`), Klang nach Jonathans DEEP-SCAN-Aufnahme, Homepage-Karte/Manual/Icon-Farbe beim Release.
