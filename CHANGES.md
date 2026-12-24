# Changes

## Unreleased

## 1.6
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner the panel is only stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 1.5
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 1.4
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.3
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 1.2
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 1.1.6
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 1.1.5
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 1.1.4
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 1.1.3
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->
- Fix: program changes no longer click for a moment; MPE no longer switches itself on after a stuck note; MIDI Learn now writes clean automation; a project keeps its program by name. <!-- no-announce -->

## 1.1.2
- Sound: more analogue - both oscillators drift slowly like real VCOs (a gentle wander every few seconds, never a wobble), the VCO's sine carries a breath of 2nd and 3rd harmonic as from a triangle core, the mixer runs hot and a little lopsided (rasp and weight when pushed), the filter's input rounds off with even harmonics; the Init Patch opens with a touch of filter pluck and a little room

## 1.1.1
- Fixed: moving a control in the EDIT view could stall the whole plugin for seconds (Linux/Bitwig) - the view now only redraws what changed, the panel under it rests, and a drag sends each value once

## 1.1.0
- New EDIT view (key under the panel): both sequences cell by cell - gate, voltage with its note, LOCK against CORRUPT, chance, ratchets - plus SNAPSHOT/RECALL, all modulation amounts in one row, the envelopes as curves and the patched cables

## 1.0.4
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 1.0.3
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 1.0.2
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 1.0.1
- Host clock: the sequence now starts with the DAW's transport in Bitwig (and other hosts that send a quiet plugin to sleep) - HOLZWEG tells the host it never stops sounding, so it stays awake for PLAY.

## 1.0.0
- HOLZWEG: the first version - a parallel generative synthesizer in the spirit of the Moog Labyrinth.
- A sine VCO and a triangle MOD VCO (down to LFO rates) with ring mod and thru-zero FM, noise with a tone control, a mixer that overdrives.
- Two paths side by side: a smooth wave folder with BIAS and a 2-pole state-variable filter from low pass to band pass; ORDER puts them in parallel or in series, BLEND fades between them.
- Two decay envelopes, fired by the sequencers through EG TRIG MIX.
- SPACE: one small knob for a lush room - a little air at first, a big space at the top; no predelay, so the room starts with the note and the rhythm stays as it is. Right-click it for Room (ROOM, HALL, SPACE) and Colour (DARK, WARM, BRIGHT)
- Two 8-bit shift-register sequencers: BIT FLIP, BIT SHIFT, LENGTH, CHAIN SEQ (16 bits, two play heads), CORRUPT, CV RANGE, 16 scales, the write head, BUFFER. Click a bit's light to flip it; the bits light cyan, the play head lila.
- A 32-point patch bay (20 inputs, 12 outputs) with real cables: drag from jack to jack.
- The internal clock or the DAW's (1/4 to 1/32, triplets); MIDI notes transpose the sequences or play the VCO.
- Init and three SIGNATURE sounds, tooltips, the manual, section zoom, the phone remote.
- Windows VST3 and CLAP, Mac VST3, AU, CLAP and Standalone with installer, Linux VST3, LV2, CLAP and Standalone.

