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
- GUI: Noir-Vorschau an Tom (wartet auf OK), dann `src/PluginEditor.cpp` (build/paint) und `src/StudioView.cpp` neu
  belegen – beide sind noch PONYHOF und kompilieren nicht gegen die neuen Parameter.
- Prozessor: Seq-Aufrufe von PONYHOF (seqToggleStep usw.) anpassen; Morphée-CCs 114/115/89 und Ribbon CC 9 auf die
  Parameter legen; A/B-Bearbeitung im Panel.
- C0PYC4T-Aufnahme (Jonathan C, DEEP SCAN) abwarten und Klang danach abstimmen.
- Manual, Homepage-Karte, TipsText, Icon (BRTKSTN).
