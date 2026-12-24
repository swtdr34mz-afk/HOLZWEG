# HANDOFF – HOLZWEG

## Stand (12.12.2026)
- Neuer Synth nach Vorbild des Moog Labyrinth (Grundlage: das Handbuch als PDF vom Nutzer, nicht im Repo).
- Engine `dsp/Engine.cpp`: VCO (Sinus) + MOD VCO (Dreieck, Sync), Ring, Thru-Zero-FM, Noise mit Tone, übersteuernder Mixer, Wavefolder (glatt, BIAS), 2-Pol-SVF LP>BP, ORDER (parallel / W>F / F>W), zwei VCAs (EG2), BLEND, VOLUME, U MIX; zwei Decay-EGs mit EG TRIG MIX; zwei 8-Bit-Shift-Register-Sequencer (Flip, Shift, Length, Chain mit zwei Playheads, Corrupt, CV Range, 16 Skalen, Write-Head-Offset, Buffer); Patchbay 12 Out / 20 In (Kabel lesen die Ausgänge des vorigen Samples); Clock intern oder Host (1/4–1/32, Triolen); MIDI-Noten transponieren bzw. spielen den VCO (KBD); Gehörschutz; Leerlauf ohne Rechenlast. Läuft mit 2x Oversampling, ca. 2 % eines Kerns.
- Tests `tests/engine_tests.cpp`: alle grün (Stimmung, Keyboard, lange Decays, keine Preset klingt von selbst, Sequencer, Shift/Rotate/Chain/Clear, Corrupt, Quantizer, Host-Clock, alle 240 Ein-Kabel-Patches + Schrei-Patch ≤ −3 dBFS, CC 74, Leerlauf).
- GUI `src/PluginEditor.cpp`: 2104×860, Positionen und Größen vom Original-Foto abgemessen (Tabelle `KNOBS`, `BU/BV`, `PBU/PBV` als Bruchteile des Panels), keine Rahmen wie beim Original. Fast schwarzer Lack (Theme 7 in `src/ui/Look.cpp`), Walnuss-Seiten, schmale fette Schrift (`cfont`), große Regler nach swtdr34mz' Foto von oben: schwarzer Ring mit zehn weichen Wellen, große Alu-Kappe mit konischem Schliff (zwei helle, zwei dunkle Viertel), weißer Punkt im Ring, kleine Regler nach swtdr34mz' Fotos: matter schwarzer Plastikzylinder, leicht von vorn gesehen, gerändelte Seite, flache Oberseite, kurzer weißer Balken, dünne Metallscheibe am Fuß (`src/ui/MoogKnob.cpp`: `drawBig`/`drawSmall`, beide bekommen per `lightAt()` das Licht ihrer Stelle: Lampenrichtung, Schattenlänge, Raumdunkel wie das Panel dort; Buchsen und Tasten ebenso; jeder Regler eigener Gebrauch: Politur, Staub in Wellen/Rändeln, Kratzer, abgegriffener/vergilbter/abgeplatzter Punkt bzw. Balken, minimal schief, Kappe von KONSEQUENT 73; Rock und Punkt drehen, die Kappe mit ihren Lichtkeilen bleibt), Buchsen nach swtdr34mz' Nahfoto (seidenmatte Chrom-Sechskantmutter mit gerundeten Ecken, jede anders gedreht, polierter Bund mit Stufe, weites schwarzes Loch), gedämpfte Studiostimmung (Lack fast schwarz, Lichtinsel links, Ränder ins Dunkel), farbige Gummitasten (TRIGGER grau, RUN rot, LENGTH blau, BIT SHIFT rot, BIT FLIP petrol), Bit-LEDs Cyan (Bit an) und Lila (Playhead), Klick flippt das Bit, Patchbay mit hängenden Kabeln, Tastenkombis als Rechtsklick-Menüs, SETTINGS-Menü. Programmfenster und Tasten unten in der Mitte (wo beim Original das Logo sitzt). Layout-Prüfung: `HOLZWEG_LAYCHECK=1 HolzwegShot shot.png 1` → „LAYOUT: 0 problems“.
- Presets: Init + SIG Lost Trail, SIG Tree Knock, SIG Folded Root.
- Manual: Eintrag `holzweg` in der Homepage (`tools/manuals/content.py`), Seite `manuals/holzweg/`, Tooltips (`src/TipsText.h`) und Offline-Manual (`src/ManualText.h`) daraus erzeugt.

## SPACE (12.12.2026, Wunsch)
- Eigener Hall auf einem kleinen Regler über BITS (`P_SPACE`, `Space` in `dsp/Engine.cpp`): FDN mit 8 Leitungen, Predelay, 4 Diffusoren, leicht modulierte Leitungen, Dämpfung. Ein Regler steuert Anteil, Größe, Nachhall (0,7–14 s), Predelay, Dämpfung, Modulation. Ab hier ist der Ausgang Stereo (Guard verlinkt beide Seiten). Kosten ca. 0,6 % eines Kerns. SIGNATURE-Presets mit wenig SPACE (380/140/220).

## Offen
- Homepage-PR (Karte + Manual) erst mergen, wenn der Release v1.0.0 komplett gebaut ist (alle Plattformen).
- swtdr34mz' Rückmeldung zu Farben/Klang nach dem ersten Test einarbeiten.

## Nächster Schritt
- Rückmeldung von swtdr34mz abwarten.

## Prüfung 12.12.2026 (vor dem Release)
- Prüfstand `/home/claude/audit/audit*.cpp` (nicht im Repo), Ergebnisse jetzt als Tests in `tests/engine_tests.cpp`:
  jede Patchbuchse wirkt (mit dem Regler, der sie durchlässt), U MIX erreicht seinen Ausgang, ein Kabel in TRIGGER schläft nicht ein (Leerlauf-Fehler behoben), Resonanz mit klarer Spitze am Cutoff ohne Bassverlust (Integrator-Sättigung 1.4 → 3.2).
- Knackser: alle Regler schnell hin und her gemessen, kein Sprung über dem Normalwert; ORDER-Umschaltung ohne Knack.
- Aliasing Wavefolder bei 1,5 kHz und Fold max: −42 dB.
- Speichern: `HOLZWEG_MUTATE=1 HolzwegShot` prüft Regler, Sequenzen, BUFFER und Kabel nach Speichern/Laden („state round trip: ok“).
- GUI-Last: Schatten der Regler zwischengespeichert, ein Regler 3,7 → 0,4 ms; Kabelziehen zeichnet nur noch den Kabelbereich neu.
- Offen: echter Test in FL Studio/Windows und auf dem Mac (hier nur Linux).

## 12.12.2026 evening
- SPACE: no predelay (six short diffusers); right-click on SPACE: Room ROOM/HALL/SPACE (`space_room`) and Colour DARK/WARM/BRIGHT (`space_tone`), default HALL/WARM, tested.
- GUI: keys rendered pixel by pixel (`src/ui/Keys.cpp`, BA-55 Pad material), bit LEDs each their own die/halo/tint, patch points with plug wear and their own lamp glint, spun caps each their own shine/contrast/scratches.
- Open: homepage manual page (PR #126) still to be rebuilt with `one.sh holzweg` (content.py already has the SPACE menu line); PR #1 keeps `hold` until "raus".

## 12.12.2026 night: host clock in Bitwig
- Bug report (Discord, Linux/Bitwig, 1.0.0): host clock on, transport PLAY, the sequence does not run. Engine is fine (host clock gives steps and sound in a test harness); cause: tail 6 s, Bitwig puts a plugin to sleep when nothing comes in and the tail is over, and transport start does not wake it. Fix: infinite tail (CLAP: INT32_MAX samples). Needs a real check in Bitwig after the release.

## 13.12.2026: EDIT view (branch `edit-view`)
- `src/ui/EditView.*` over the panel (EDIT/PANEL key under the panel, `proc.uiView` 1 = EDIT), look from `src/ui/EditLook.h` (HERZRASEN's EDIT, shared with U-BOOT).
- Per cell in `SeqMem` (saved after the first 20 numbers of the seq/buffer text, older versions ignore them): `lock` (CORRUPT skips the cell), `skip` (chance a trigger is skipped), `rat` (0..3 more triggers spread over the measured step). Engine `setCell` via the processor's `C_CELL`, `Engine::cellVolts` for the note names. Tests in `tests/engine_tests.cpp`.
- Snapshot: `HOLZWEG_VIEW=1` EDIT view, `HOLZWEG_NOMENU=1` skips the right-click menus (no display), EDIT layout check.
- Bottom keys moved 60 px left for EDIT (screw beside ? stays free).
- Open: homepage manual (content.py) still without the EDIT line; real test in a DAW.
