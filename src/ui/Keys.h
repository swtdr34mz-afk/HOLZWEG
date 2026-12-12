/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HOLZWEG) */
/* HOLZWEG's round keys, rendered pixel by pixel as BA-55 renders its step buttons: a domed cap with a rounded
 * shoulder in its dark hole, lit by the desk lamp (upper left), the studio mirrored in its satin gloss with Fresnel,
 * the colour inside the plastic, not painted on. Every key its own life: the colour a little faded or deeper, the
 * middle polished by thumbs, grime in the shoulder, scratches, dust. Rendered once per size, colour, key and zoom. */
#pragma once
#include <juce_graphics/juce_graphics.h>

namespace keys
{
/* the image, S = d + 2 * margin units square at px pixels a unit; gloss: 0 matte rubber .. 1 glossy plastic */
juce::Image key(float d, float margin, juce::Colour base, juce::uint32 variant, float gloss, float px);
void release();
} // namespace keys
