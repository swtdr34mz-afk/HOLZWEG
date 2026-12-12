# HOLZWEG as the template for the next Moog-style instrument

Read this first when a new plugin should look and work like HOLZWEG (the next one: a clone of the Moog Subharmonicon,
same family as the Labyrinth / DFAM / Mother-32 - semi-modular, dark panel, patch bay with real cables, wood cheeks).
Start the new repo from HOLZWEG, not from scratch: copy, rename, then change only what the new instrument needs.

## Start (in this order)
1. The new public repo is empty. Copy HOLZWEG's `.github/workflows/`, `VERSION` (0.0.0), `CHANGES.md` (empty
   `## Unreleased`), `LICENSE`, `.github/FUNDING.yml`, `CLAUDE.md` onto `main` first (one commit), so the first PR merges
   by itself. `auto-release.yml` already turns 0.0.0 into 1.0.0 with `[major]` and never releases 0.0.0.
2. Branch from that `main`, copy `CMakeLists.txt`, `src/`, `dsp/`, `tests/`, `tools/`, rename: namespace `hw` -> new short
   one, plugin code `HlzW` -> new 4 letters, product name, `HolzwegProcessor` etc. (`grep -ril holzweg`).
3. Draft PR at once with the label `hold` (and `mac`); the label comes off when the user says "raus".

## What to keep 1:1 (the look the user signed off on, 12.12.2026)
- `src/ui/MoogKnob.cpp/.h`: `drawBig` (the scalloped Moog knob, spun-aluminium cap from `spunCap`: every cap its own
  shine, contrast, wedge angle, fingerprint, scratches) and `drawSmall` (the small knurled black plastic knob, white bar,
  wear). Shadows cached (`cachedShadow`), one knob repaint ~0.4 ms.
- `src/ui/Keys.cpp/.h`: round plastic keys rendered pixel by pixel (BA-55's step-button material): lamp upper left, the
  room in the gloss, colour inside the plastic, each key its own fade/polish/grime/scratches. Big keys glossier
  (`Cap::big`, TRIGGER/RUN).
- `src/PluginEditor.cpp`: `PatchJack` (rounded satin hex nut, bushing, deep hole; per jack its own wear, plug scratches,
  lamp glint), cables in `paintOverChildren` (sag, plugs, drag repaints only the cable's area), `BitLed` (frosted 3 mm
  lens, off-centre die, uneven halo, epoxy bloom, tint - all inside the component), `Led`, `lightAt()` (desk lamp at
  X(-0.15), y -700; the room's darkness map matching the vignette), mood vignette + 0.42 black in `paintBackground`,
  wood cheeks 36 px, no frames, section titles = section zoom.
- Colours: theme 7 in `src/ui/Look.cpp` (chassis 0xff0d0e10, legend 0xffbfc1c0, line 0xff8f9193); one light colour for
  everything that glows (HOLZWEG: cyan on / lila play head - pick the new one with the user).
- Layout: positions as fractions of a photo of the original (`X(u)=36+u*2032`, `Y(v)=v*860` for a 2104x860 panel);
  measure them from a top-view photo, keep the proportions; `HOLZWEG_LAYCHECK=1` -> "LAYOUT: 0 problems" before any
  picture goes to the user. Fonts: `cfont` condensed (Face::title, horizontal scale 0.80).
- Program window bottom middle, settings menu, right-click on knobs -> host menu (MIDI learn), CC 74 on cutoff,
  window size saved and first open small enough, tooltips from the manual (`tips.py`), ? button.

## Engine pieces to reuse
- `dsp/Engine.cpp`: 2x oversampling (half band), per-sample smoothing, patch bay that reads the previous sample's
  outputs (any out to any in, feedback safe), idle skip (off when a cable is in), output guard (NaN -> panic, DC block,
  HF tamer > 5 kHz, limiter -3 dBFS, stereo linked), TPT state-variable filter (Moog-ish resonance that keeps the lows,
  integrator clamp 3.2), the `Space` reverb (8-line FDN, six short diffusers, NO predelay - the user wants the rhythm
  untouched; macro knob + right-click Room ROOM/HALL/SPACE and Colour DARK/WARM/BRIGHT).
- `tests/engine_tests.cpp`: every one-cable patch + a screaming patch finite and <= -3 dBFS, every input has an effect,
  knob/switch moves without clicks, no preset sounds by itself, state round trip (`tools/snapshot.cpp`).

## Presets and release
Init + 3 SIGNATURE presets (researched, sound-designer quality, a little SPACE), welcome card, manual entry in the
homepage's `tools/manuals/content.py` (one label per row, jacks "… IN"/"… OUT"), homepage card (200-255 chars,
"<Kind> in the spirit of the Moog <Model>: …"), card merged only when the release has every platform's file.
