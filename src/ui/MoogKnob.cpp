/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HOLZWEG) */
/* The Moog knob, from KONSEQUENT 73 (src/Art.cpp): a black knurled skirt, a spun-aluminium cap with its concentric
 * grain and the two bright wedges spun metal throws back, its shadow; each one its own wear. Rendered once per size
 * and variant, without its pointer (the white line on the skirt is drawn by the knob as it turns). */
#include "MoogKnob.h"
#include <cmath>
#include <map>

using juce::Colour;
using juce::Image;

namespace mknob {
namespace {
constexpr float PI = 3.14159265f;
constexpr float LIGHT = -2.36f;          /* the light's direction (radians, 0 = up, clockwise): the top left */
struct Rng {
    juce::uint32 s;
    explicit Rng(juce::uint32 seed) : s(seed | 1u) {}
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) / 16777216.0f; }
    float bi() { return next() * 2.0f - 1.0f; }
};
inline juce::uint8 clamp8(float v) { return (juce::uint8)juce::jlimit(0, 255, (int)std::lround(v)); }
std::map<long, Image> *knobCache = nullptr;
} // namespace

void release()
{
    delete knobCache;
    knobCache = nullptr;
}

Image knob(float d, juce::uint32 variant)
{
    if (knobCache == nullptr) knobCache = new std::map<long, Image>();
    auto &cache = *knobCache;
    int key = (int)std::lround(d * 10.0f);
    long ck = (long)key * 100000L + (long)(variant % 99991u);
    if (auto it = cache.find(ck); it != cache.end()) return it->second;
    /* each knob its own: the cap's brightness and warmth a hair different, its grain and its wedges, a worn ridge or
       two on the skirt, scuffs, now and then a fingerprint, a few specks of dust */
    Rng rv(variant * 2654435761u + 0x51EDu);
    const float bright = 1.0f + rv.bi() * 0.045f, warm = rv.bi() * 0.025f, wedge = rv.bi() * 0.10f;
    float size = d + 26.0f;
    Image img(Image::ARGB, (int)(size * SCALE), (int)(size * SCALE), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    float cx = size * 0.5f, cy = size * 0.5f - 2.0f, R = d * 0.5f;
    juce::Path disc; disc.addEllipse(cx - R, cy - R, d, d);
    /* the shadow on the panel */
    juce::DropShadow(Colour(0xb0000000), 9, { 0, 5 }).drawForPath(g, disc);
    juce::DropShadow(Colour(0x90000000), 3, { 0, 2 }).drawForPath(g, disc);
    /* the skirt: black anodised, knurled; each ridge catches the light by its angle */
    juce::ColourGradient sk(Colour(0xff222326), cx, cy, Colour(0xff0a0a0b), cx + R, cy, true);
    g.setGradientFill(sk); g.fillPath(disc);
    const int N = (int)(d * 1.5f);
    for (int i = 0; i < N; i++) {
        float a = 2.0f * PI * ((float)i + 0.5f) / (float)N;
        float L = 0.5f + 0.5f * std::cos(a - LIGHT);
        float b = 14.0f + 70.0f * L * L * L;
        if (rv.next() < 0.05f) b = b * 1.45f + 8.0f;           /* (a ridge polished by a thumb) */
        g.setColour(Colour(clamp8(b), clamp8(b + 1), clamp8(b + 3)));
        float r0 = R * 0.74f, r1 = R - 0.7f;
        g.drawLine(cx + std::sin(a) * r0, cy - std::cos(a) * r0, cx + std::sin(a) * r1, cy - std::cos(a) * r1, 1.0f);
        g.setColour(Colour(0xff060607));
        float a2 = a + PI / (float)N;
        g.drawLine(cx + std::sin(a2) * r0, cy - std::cos(a2) * r0, cx + std::sin(a2) * r1, cy - std::cos(a2) * r1, 0.8f);
    }
    /* the skirt's rim: lit top left */
    juce::ColourGradient rim(Colour(0x90ffffff), cx - R * 0.7f, cy - R * 0.7f, Colour(0x00ffffff), cx + R * 0.3f, cy + R * 0.3f, false);
    g.setGradientFill(rim); g.drawEllipse(cx - R + 0.6f, cy - R + 0.6f, d - 1.2f, d - 1.2f, 1.0f);
    /* the shoulder under the cap */
    float rc = R * (d > 44.0f ? 0.64f : 0.6f);
    g.setColour(Colour(0xff050506)); g.fillEllipse(cx - rc - 1.8f, cy - rc - 1.2f, 2 * rc + 3.6f, 2 * rc + 3.6f);
    /* the cap: spun aluminium, concentric grain and the two bright wedges spun metal throws back */
    juce::Rectangle<float> cap(cx - rc, cy - rc, 2 * rc, 2 * rc);
    auto tint = [&](float r, float gg, float bb) {
        return Colour(clamp8(r * bright * (1.0f + warm)), clamp8(gg * bright), clamp8(bb * bright * (1.0f - warm)));
    };
    juce::ColourGradient cb(tint(201, 204, 206), cap.getX(), cap.getY(), tint(142, 146, 149), cap.getRight(), cap.getBottom(), false);
    g.setGradientFill(cb); g.fillEllipse(cap);
    Rng rng((juce::uint32)key * 7919u + variant * 31u);
    for (float r = rc; r > 0.5f; r -= 0.3f) {
        float v = rng.bi();
        g.setColour(v > 0 ? Colour(0xffffffff).withAlpha(0.06f * v) : Colour(0xff000000).withAlpha(-0.07f * v));
        g.drawEllipse(cx - r, cy - r, 2 * r, 2 * r, 0.3f);
    }
    for (int i = 0; i < 180; i++) {
        float a0 = 2.0f * PI * (float)i / 180.0f, a1 = a0 + 2.0f * PI / 180.0f + 0.004f;
        float c = std::cos(a0 + PI / 180.0f - LIGHT + wedge), s = std::sin(a0 + PI / 180.0f - LIGHT + wedge);
        float hi = std::pow(std::abs(c), 7.0f), lo = std::pow(std::abs(s), 5.0f);
        juce::Path w; w.addPieSegment(cap, a0, a1, 0.0f);
        if (hi > 0.01f) { g.setColour(Colour(0xffffffff).withAlpha(0.62f * hi)); g.fillPath(w); }
        if (lo > 0.01f) { g.setColour(Colour(0xff000000).withAlpha(0.22f * lo)); g.fillPath(w); }
    }
    /* the cap's chamfer and a soft dimple */
    juce::ColourGradient ch(Colour(0xe0ffffff), cap.getX(), cap.getY(), Colour(0x90000000), cap.getRight(), cap.getBottom(), false);
    g.setGradientFill(ch); g.drawEllipse(cap.reduced(0.4f), 0.9f);
    juce::ColourGradient dm(Colour(0x22000000), cx, cy, Colour(0x00000000), cx + rc * 0.45f, cy, true);
    g.setGradientFill(dm); g.fillEllipse(cap.reduced(rc * 0.55f));
    /* use: fine scuffs across the cap, short arcs and strokes */
    {
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path cp; cp.addEllipse(cap);
        g.reduceClipRegion(cp);
        int n = 2 + (int)(rv.next() * 6.0f);
        for (int i = 0; i < n; i++) {
            float a = rv.next() * 2.0f * PI, rr = rc * (0.25f + 0.7f * rv.next()), len = 0.2f + rv.next() * 0.6f;
            juce::Path arc;
            arc.addCentredArc(cx, cy, rr, rr, 0.0f, a, a + len, true);
            g.setColour((rv.next() < 0.6f ? Colour(0xffffffff) : Colour(0xff000000)).withAlpha(0.05f + 0.08f * rv.next()));
            g.strokePath(arc, juce::PathStrokeType(0.35f));
        }
        if (rv.next() < 0.4f) {                                   /* a fingerprint: a soft oily sheen, faint ridges */
            float fx = cx + rv.bi() * rc * 0.35f, fy = cy + rv.bi() * rc * 0.35f, fw = rc * (0.7f + 0.4f * rv.next());
            juce::ColourGradient fp(Colour(0x16ffffff), fx, fy, Colour(0x00ffffff), fx + fw, fy, true);
            g.setGradientFill(fp); g.fillEllipse(fx - fw, fy - fw * 0.8f, 2 * fw, 1.6f * fw);
            g.setColour(Colour(0x0d000000));
            for (float r = 1.0f; r < fw; r += 0.85f) g.drawEllipse(fx - r, fy - r * 0.78f, 2 * r, 1.56f * r, 0.25f);
        }
    }
    for (int i = 0, n = 1 + (int)(rv.next() * 4.0f); i < n; i++) {   /* dust: pale on the dark skirt, a soft grey on the cap */
        float a = rv.next() * 2.0f * PI, rr = R * (0.3f + 0.68f * rv.next()), sz = 0.15f + rv.next() * 0.22f;
        bool onCap = rr < rc;
        g.setColour(onCap ? Colour(0xff7d786e).withAlpha(0.10f + 0.12f * rv.next()) : Colour(0xffd8d6cf).withAlpha(0.22f + 0.3f * rv.next()));
        g.fillEllipse(cx + std::sin(a) * rr - sz, cy - std::cos(a) * rr - sz, 2 * sz, 2 * sz);
    }
    cache[ck] = img;
    return img;
}
} // namespace mknob
