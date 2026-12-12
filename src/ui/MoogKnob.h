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
} // namespace mknob
