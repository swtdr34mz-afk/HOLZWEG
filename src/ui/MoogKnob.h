/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HOLZWEG) */
/* The Moog knob (from KONSEQUENT 73): knurled black skirt, spun-aluminium cap. */
#pragma once
#include <juce_graphics/juce_graphics.h>

namespace mknob {
constexpr float SCALE = 3.0f;            /* the images' pixels per panel unit */
/* the knob without its pointer, d its diameter; the image is d + 26 square, its knob centred 2 units above the middle */
juce::Image knob(float d, juce::uint32 variant);
void release();                          /* (freed with the last window) */
/* the Labyrinth's knobs, drawn where they stand: c the centre, d the skirt's diameter, angle the pointer's (radians,
 * 0 up, clockwise). Big: a glossy black fluted skirt (it turns: its flutes and its white dot) under a big spun-
 * aluminium cap (its wedges stay with the light). Small: a glossy black dome with a white line. */
void drawBig(juce::Graphics &g, juce::Point<float> c, float d, float angle, juce::uint32 seed);
void drawSmall(juce::Graphics &g, juce::Point<float> c, float d, float angle, juce::uint32 seed);
} // namespace mknob
