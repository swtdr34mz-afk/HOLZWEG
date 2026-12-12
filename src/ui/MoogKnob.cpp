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
inline float deg(float d) { return d * PI / 180.0f; }
constexpr float LIGHT = -2.36f;          /* (KONSEQUENT 73's light for its cap's wedges) */
constexpr float LAMP = -0.79f;           /* the lamp, as on HOLZWEG's panel: top left (radians, 0 up, clockwise) */
struct Rng {
    juce::uint32 s;
    explicit Rng(juce::uint32 seed) : s(seed | 1u) {}
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) / 16777216.0f; }
    float bi() { return next() * 2.0f - 1.0f; }
};
inline juce::uint8 clamp8(float v) { return (juce::uint8)juce::jlimit(0, 255, (int)std::lround(v)); }
std::map<long, Image> *knobCache = nullptr;
std::map<long, Image> *capCache = nullptr;
} // namespace

void release()
{
    delete knobCache;
    knobCache = nullptr;
    delete capCache;
    capCache = nullptr;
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

/* ----------------------------------------------------------------------- the Labyrinth's knobs --- */
namespace {
/* a spun-aluminium cap, rendered once per size and variant (KONSEQUENT 73's cap: grain, the two wedges, chamfer, use) */
Image spunCap(float dc, juce::uint32 variant)
{
    if (capCache == nullptr) capCache = new std::map<long, Image>();
    long ck = (long)std::lround(dc * 10.0f) * 100000L + (long)(variant % 99991u);
    if (auto it = capCache->find(ck); it != capCache->end()) return it->second;
    Rng rv(variant * 2654435761u + 0x51EDu);
    const float bright = 1.0f + rv.bi() * 0.04f, warm = rv.bi() * 0.02f, wedge = rv.bi() * 0.10f;
    const float size = dc + 4.0f;
    Image img(Image::ARGB, (int)(size * SCALE), (int)(size * SCALE), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    const float cx = size * 0.5f, cy = size * 0.5f, rc = dc * 0.5f;
    juce::Rectangle<float> cap(cx - rc, cy - rc, 2 * rc, 2 * rc);
    auto tint = [&](float r, float gg, float bb) { return Colour(clamp8(r * bright * (1.0f + warm)), clamp8(gg * bright), clamp8(bb * bright * (1.0f - warm))); };
    g.setGradientFill(juce::ColourGradient(tint(214, 216, 218), cap.getX(), cap.getY(), tint(150, 153, 156), cap.getRight(), cap.getBottom(), false));
    g.fillEllipse(cap);
    /* conical spun grain, as the photo from above: two opposite quarters bright, two dark, soft between them, fine
       radial streaks through all of it */
    Rng rng(variant * 31u + 7u);
    const float a0 = LIGHT + wedge;
    for (int i = 0; i < 720; i++) {
        float t0 = 2.0f * PI * (float)i / 720.0f, t1 = t0 + 2.0f * PI / 720.0f + 0.003f;
        float q = std::cos(2.0f * (t0 - a0));
        float lit = 0.5f + 0.5f * q;
        lit = lit * lit * (3.0f - 2.0f * lit);
        lit = lit * lit * (3.0f - 2.0f * lit);
        float streak = rng.bi() * 0.06f;
        float v = juce::jlimit(0.0f, 1.0f, 0.06f + 0.92f * lit + streak);
        juce::Path w;
        w.addPieSegment(cap, t0, t1, 0.0f);
        g.setColour(tint(96.0f + 152.0f * v, 99.0f + 151.0f * v, 103.0f + 150.0f * v));
        g.fillPath(w);
    }
    /* the centre where the cone's grain meets: a hair brighter, a soft falloff to the rim */
    g.setGradientFill(juce::ColourGradient(Colour(0x18ffffff), cx, cy, Colour(0x00ffffff), cx + rc * 0.3f, cy, true));
    g.fillEllipse(cap.reduced(rc * 0.7f));
    g.setGradientFill(juce::ColourGradient(Colour(0x00000000), cx, cy, Colour(0x28000000), cx + rc, cy, true));
    g.fillEllipse(cap);
    g.setGradientFill(juce::ColourGradient(Colour(0xe0ffffff), cap.getX(), cap.getY(), Colour(0x90000000), cap.getRight(), cap.getBottom(), false));
    g.drawEllipse(cap.reduced(0.4f), 1.0f);
    {
        juce::Graphics::ScopedSaveState ss(g);
        juce::Path cp;
        cp.addEllipse(cap);
        g.reduceClipRegion(cp);
        for (int i = 0, n = 2 + (int)(rv.next() * 6.0f); i < n; i++) {
            float a = rv.next() * 2.0f * PI, rr = rc * (0.25f + 0.7f * rv.next()), len = 0.2f + rv.next() * 0.6f;
            juce::Path arc;
            arc.addCentredArc(cx, cy, rr, rr, 0.0f, a, a + len, true);
            g.setColour((rv.next() < 0.6f ? Colour(0xffffffff) : Colour(0xff000000)).withAlpha(0.05f + 0.08f * rv.next()));
            g.strokePath(arc, juce::PathStrokeType(0.35f));
        }
        if (rv.next() < 0.4f) {
            float fx = cx + rv.bi() * rc * 0.35f, fy = cy + rv.bi() * rc * 0.35f, fw = rc * (0.6f + 0.4f * rv.next());
            g.setGradientFill(juce::ColourGradient(Colour(0x16ffffff), fx, fy, Colour(0x00ffffff), fx + fw, fy, true));
            g.fillEllipse(fx - fw, fy - fw * 0.8f, 2 * fw, 1.6f * fw);
            g.setColour(Colour(0x0d000000));
            for (float r = 1.0f; r < fw; r += 0.85f) g.drawEllipse(fx - r, fy - r * 0.78f, 2 * r, 1.56f * r, 0.25f);
        }
        for (int i = 0, n = (int)(rv.next() * 3.0f); i < n; i++) {
            float a = rv.next() * 2.0f * PI, rr = rc * rv.next() * 0.9f, sz = 0.15f + rv.next() * 0.2f;
            g.setColour(Colour(0xff6d6a64).withAlpha(0.12f + 0.12f * rv.next()));
            g.fillEllipse(cx + std::sin(a) * rr - sz, cy - std::cos(a) * rr - sz, 2 * sz, 2 * sz);
        }
    }
    (*capCache)[ck] = img;
    return img;
}
/* the fluted skirt's outline: N rounded lobes, turned by angle */
juce::Path flutes(juce::Point<float> c, float R, int N, float depth, float angle)
{
    juce::Path p;
    const int M = 240;
    for (int i = 0; i <= M; i++) {
        float t = 2.0f * PI * (float)i / (float)M;
        float lobe = std::pow(std::abs(std::cos(0.5f * (float)N * (t - angle))), 0.55f);
        float r = R * (1.0f - depth + depth * lobe);
        juce::Point<float> q(c.x + r * std::sin(t), c.y - r * std::cos(t));
        if (i == 0) p.startNewSubPath(q); else p.lineTo(q);
    }
    p.closeSubPath();
    return p;
}
} // namespace

void drawBig(juce::Graphics &g, juce::Point<float> c, float d, float angle, juce::uint32 seed)
{
    /* seen from above, as the photo: a black ring with ten soft scallops round a big spun cap, a white dot on the ring */
    const float R = d * 0.5f;
    Rng rv(seed * 2246822519u + 3u);
    const int N = 10;
    auto body = flutes(c, R, N, 0.075f, angle);
    juce::DropShadow(Colour(0xc8000000), (int)(R * 0.42f), {-(int)(R * 0.08f), (int)(R * 0.16f) + 2}).drawForPath(g, body);
    /* glossy black: almost flat from above, the lamp's sheen along the top left of the ring */
    g.setGradientFill(juce::ColourGradient(Colour(0xff1c1d1f), c.x - R * 0.6f, c.y - R * 0.6f, Colour(0xff060607), c.x + R * 0.6f, c.y + R * 0.6f, false));
    g.fillPath(body);
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(body);
        /* each scallop's crest a faint lighter edge where it faces the lamp */
        for (int i = 0; i < N; i++) {
            float a = angle + 2.0f * PI * (float)i / (float)N;
            float face = 0.5f + 0.5f * std::cos(a - LAMP);
            juce::Point<float> q(c.x + R * 0.94f * std::sin(a), c.y - R * 0.94f * std::cos(a));
            float w = R * 0.16f;
            g.setGradientFill(juce::ColourGradient(Colour(0xffffffff).withAlpha(0.05f + 0.40f * face * face * face), q.x, q.y, Colour(0x00ffffff), q.x + w, q.y, true));
            g.fillEllipse(q.x - w, q.y - w, 2 * w, 2 * w);
        }
        /* the ring's gloss: a soft band top left, the bevel down to the cap darker */
        juce::Path band;
        band.addCentredArc(c.x, c.y, R * 0.86f, R * 0.86f, 0.0f, LAMP - 0.8f, LAMP + 0.8f, true);
        g.setColour(Colour(0x24ffffff));
        g.strokePath(band, juce::PathStrokeType(R * 0.09f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill(juce::ColourGradient(Colour(0x00000000), c.x, c.y, Colour(0x00000000), c.x + R, c.y, true));
        for (int i = 0, n = 2 + (int)(rv.next() * 4.0f); i < n; i++) {          /* dust on the ring, turning with it */
            float a = angle + rv.next() * 2.0f * PI, rr = R * (0.76f + 0.18f * rv.next()), sz = 0.2f + 0.3f * rv.next();
            g.setColour(Colour(0xffd6d3cb).withAlpha(0.2f + 0.25f * rv.next()));
            g.fillEllipse(c.x + rr * std::sin(a) - sz, c.y - rr * std::cos(a) - sz, 2 * sz, 2 * sz);
        }
    }
    g.setGradientFill(juce::ColourGradient(Colour(0x55ffffff), c.x - R, c.y - R, Colour(0x06ffffff), c.x + R * 0.4f, c.y + R * 0.4f, false));
    g.strokePath(body, juce::PathStrokeType(0.9f));
    /* the spun cap, sunk in the ring: a thin dark gap round it */
    const float dc = d * 0.70f;
    g.setColour(Colour(0xff020203));
    g.fillEllipse(c.x - dc * 0.5f - 1.6f, c.y - dc * 0.5f - 1.6f, dc + 3.2f, dc + 3.2f);
    auto img = spunCap(dc, seed);
    const float s = dc + 4.0f;
    g.drawImage(img, juce::Rectangle<float>(c.x - s * 0.5f, c.y - s * 0.5f, s, s), juce::RectanglePlacement::stretchToFit);
    /* the white dot in the ring, between the cap and the edge */
    {
        float rr = (dc * 0.5f + R) * 0.5f + 0.5f;
        juce::Point<float> q(c.x + rr * std::sin(angle), c.y - rr * std::cos(angle));
        float dr = R * 0.062f;
        g.setColour(Colour(0xfff6f6f2));
        g.fillEllipse(q.x - dr, q.y - dr, 2 * dr, 2 * dr);
        g.setColour(Colour(0x40000000));
        g.drawEllipse(q.x - dr, q.y - dr, 2 * dr, 2 * dr, 0.5f);
    }
}

void drawSmall(juce::Graphics &g, juce::Point<float> c, float d, float angle, juce::uint32 seed)
{
    /* as on the photos: a small matte black plastic cylinder, seen a little from the front - its flat top, its finely
       knurled side below it, a thin metal washer at its foot, a short white bar on the top */
    const float R = d * 0.5f;
    Rng rv(seed * 2246822519u + 9u);
    const juce::Point<float> top = c.translated(-R * 0.04f, -R * 0.20f), foot = c.translated(R * 0.10f, R * 0.34f);
    /* the shadow, down and to the right */
    g.setColour(Colour(0x90000000));
    g.fillEllipse(foot.x - R * 1.05f + R * 0.18f, foot.y - R * 0.70f + R * 0.30f, R * 2.2f, R * 1.7f);
    juce::DropShadow(Colour(0x70000000), (int)(R * 0.5f), {(int)(R * 0.15f), (int)(R * 0.3f)}).drawForPath(g, [&] { juce::Path s; s.addEllipse(foot.x - R, foot.y - R * 0.9f, 2 * R, 1.8f * R); return s; }());
    /* the washer at its foot: a thin ring, a hair of light along its edge */
    {
        juce::Rectangle<float> w(foot.x - R * 1.13f, foot.y - R * 0.86f, R * 2.26f, R * 1.72f);
        g.setColour(Colour(0xff0b0b0c));
        g.fillEllipse(w);
        juce::Path rim;
        rim.addCentredArc(w.getCentreX(), w.getCentreY(), w.getWidth() * 0.5f, w.getHeight() * 0.5f, 0.0f, deg(110.0f), deg(250.0f), true);
        g.setColour(Colour(0xffaeb0b2).withAlpha(0.55f));
        g.strokePath(rim, juce::PathStrokeType(0.9f));
        juce::Path rim2;
        rim2.addCentredArc(w.getCentreX(), w.getCentreY(), w.getWidth() * 0.5f, w.getHeight() * 0.5f, 0.0f, deg(-80.0f), deg(60.0f), true);
        g.setColour(Colour(0xff9a9c9e).withAlpha(0.45f));
        g.strokePath(rim2, juce::PathStrokeType(0.7f));
    }
    /* the side: from the top's circle down to the foot's, knurled */
    juce::Path side;
    {
        const int M = 64;
        for (int i = 0; i <= M; i++) {                          /* the top's back half, then the foot's front half */
            float a = deg(-90.0f) + deg(180.0f) * (float)i / (float)M;
            juce::Point<float> q(top.x + R * std::sin(a - deg(90.0f)) * -1.0f, top.y - R * std::cos(a - deg(90.0f)) * -1.0f);
            (void)q;
        }
        side.addEllipse(top.x - R, top.y - R, 2 * R, 2 * R);
        side.addEllipse(foot.x - R * 0.97f, foot.y - R * 0.97f, R * 1.94f, R * 1.94f);
        juce::Path hull;
        hull.startNewSubPath(top.x - R, top.y);
        hull.lineTo(foot.x - R * 0.97f, foot.y);
        hull.lineTo(foot.x + R * 0.97f, foot.y);
        hull.lineTo(top.x + R, top.y);
        hull.closeSubPath();
        side.addPath(hull);
        side.setUsingNonZeroWinding(true);
    }
    g.setGradientFill(juce::ColourGradient(Colour(0xff1c1d1f), foot.x - R, foot.y, Colour(0xff060607), foot.x + R, foot.y, false));
    g.fillPath(side);
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(side);
        /* the knurls: fine ridges down the side, each catching a little light by where it faces */
        const int K = 44;
        for (int i = 0; i < K; i++) {
            float a = 2.0f * PI * ((float)i + 0.5f) / (float)K;
            float sx = std::sin(a), sy = std::cos(a);
            if (sy < -0.15f) continue;                           /* (only the front half shows) */
            float face = 0.5f + 0.5f * std::cos(a - deg(235.0f));
            float al = 0.10f + 0.42f * face * face;
            juce::Point<float> p0(top.x + R * sx, top.y + R * sy * 0.62f), p1(foot.x + R * 0.97f * sx, foot.y + R * 0.97f * sy * 0.62f);
            g.setColour(Colour(0xffffffff).withAlpha(al));
            g.drawLine(p0.x, p0.y, p1.x, p1.y, 0.55f);
            g.setColour(Colour(0xff000000).withAlpha(0.6f));
            g.drawLine(p0.x + 0.9f, p0.y, p1.x + 0.9f, p1.y, 0.5f);
        }
        /* the side's sheen: soft, broad, left of the front */
        g.setGradientFill(juce::ColourGradient(Colour(0x1effffff), foot.x - R * 0.55f, foot.y + R * 0.1f, Colour(0x00ffffff), foot.x - R * 0.1f, foot.y + R * 0.1f, false));
        g.fillRect(foot.x - R, top.y, R, foot.y - top.y + R);
    }
    /* the top: flat matte plastic, a soft bevel round it, the knurls just showing at its rim */
    juce::Rectangle<float> tr(top.x - R, top.y - R, 2 * R, 2 * R);
    g.setGradientFill(juce::ColourGradient(Colour(0xff2b2c2f), tr.getX() + R * 0.3f, tr.getY() + R * 0.2f, Colour(0xff0f1011), tr.getRight() - R * 0.2f, tr.getBottom(), false));
    g.fillEllipse(tr);
    g.setGradientFill(juce::ColourGradient(Colour(0x40ffffff), tr.getX(), tr.getY(), Colour(0x00ffffff), tr.getCentreX(), tr.getCentreY(), false));
    g.drawEllipse(tr.reduced(0.7f), 1.2f);
    g.setColour(Colour(0xff050506));
    g.drawEllipse(tr.reduced(R * 0.12f), 0.6f);
    for (int i = 0; i < 60; i++) {                                /* the rim's serration */
        float a = 2.0f * PI * (float)i / 60.0f;
        g.setColour(Colour(0xff000000).withAlpha(0.35f));
        g.drawLine(top.x + R * 0.90f * std::sin(a), top.y - R * 0.90f * std::cos(a), top.x + R * 0.99f * std::sin(a), top.y - R * 0.99f * std::cos(a), 0.4f);
    }
    /* use: specks of dust and a polished thumb mark */
    for (int i = 0, n = 2 + (int)(rv.next() * 4.0f); i < n; i++) {
        float a = rv.next() * 2.0f * PI, rr = R * 0.8f * rv.next(), sz = 0.18f + 0.22f * rv.next();
        g.setColour(Colour(0xffcfcac0).withAlpha(0.22f + 0.25f * rv.next()));
        g.fillEllipse(top.x + rr * std::sin(a) - sz, top.y - rr * std::cos(a) - sz, 2 * sz, 2 * sz);
    }
    if (rv.next() < 0.5f) {
        g.setGradientFill(juce::ColourGradient(Colour(0x14ffffff), top.x - R * 0.2f, top.y - R * 0.2f, Colour(0x00ffffff), top.x + R * 0.3f, top.y, true));
        g.fillEllipse(tr.reduced(R * 0.25f));
    }
    /* the white bar on the top, by the edge */
    {
        const float sx = std::sin(angle), sy = -std::cos(angle);
        juce::Path bar;
        bar.addRoundedRectangle(-R * 0.13f, -R * 0.88f, R * 0.26f, R * 0.36f, R * 0.05f);
        bar.applyTransform(juce::AffineTransform::rotation(angle).translated(top.x, top.y));
        g.setColour(Colour(0xffefeeea));
        g.fillPath(bar);
        g.setColour(Colour(0x30000000));
        g.strokePath(bar, juce::PathStrokeType(0.4f));
        (void)sx; (void)sy;
    }
}
} // namespace mknob
