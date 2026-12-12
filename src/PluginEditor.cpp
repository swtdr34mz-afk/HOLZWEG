/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HOLZWEG) */
#include "PluginEditor.h"
#include <cstdlib>
#include "SwtdPresets.h"
#include "PanelDialog.h"
#include "PatchFolderIO.h"
#include "WindowSize.h"
#include "BinaryData.h"
#include "ui/MoogKnob.h"

using namespace rvui;
using namespace hw;
using Panel = HolzwegPanel;

namespace
{
constexpr float PI = 3.14159265f;
constexpr float LG = 1.0f;                      /* (the legends' print factor: one place for all of them) */
inline float deg(float d) { return d * PI / 180.0f; }
/* the knobs' sizes: big (ivory) and small (khaki) */
constexpr float DB = 74, DS = 38;
/* the walnut cheeks */
constexpr float CHEEK = 40;
/* the top: the oscillators' frame, the folder over the filter, BLEND / VOLUME; the two rows of knobs */
constexpr float OSC0 = 60, OSC1 = 740, TOP0 = 40, TOP1 = 486, RY1 = 150, RY2 = 380;
constexpr float VW0 = 756, VW1 = 1236, VWB = 248, VF0 = 756, VF1 = 1380, VFT = 268, BL0 = 1250, BL1 = 1506;
constexpr float C1 = 835, C2 = 940, C3 = 1015, XORD = 1078, C4 = 1170, C5 = 1300, XBLEND = 1324, XVOL = 1444, XUMIX = 1440;
/* the bottom: the sequencers' frame and the envelopes */
constexpr float SQ0 = 60, SQ1 = 1256, BOT0 = 500, BOT1 = 800, EG0 = 1270;
constexpr float BX[4] = {400, 480, 560, 640}, BYR[3] = {588, 668, 748};
constexpr float LEDX0 = 840, LEDDX = 42, LEDY1 = 594, LEDY2 = 744, XCOR = 742, XRANGE = 1195;
/* the patch bay */
constexpr float PB0 = 1522, PB1 = 1846, PBY0 = 122, PBDY = 84;
constexpr float PBX[4] = {1566, 1644, 1722, 1800};
/* the patch bay's grid as printed: (in: index into In, out: -1 - index into Out) */
const int GRID[8][4] = {
    {I_VCO_VOCT, I_MVCO_SYNC, I_MVCO_VOCT, -1 - O_VCA},
    {I_BLEND, -1 - O_MVCO, -1 - O_NOISE, -1 - O_MIXER},
    {I_VCW_IN, I_FOLD, I_VCW_VCA, -1 - O_EG1},
    {I_VCF_IN, I_CUTOFF, I_VCF_VCA, -1 - O_EG2},
    {I_UMIX1, I_UMIX2, -1 - O_UMIX, I_EG2_TRIG},
    {I_CLOCK1, I_FLIP1, -1 - O_SEQ1CV, -1 - O_SEQ1TRIG},
    {I_CLOCK2, I_FLIP2, -1 - O_SEQ2CV, -1 - O_SEQ2TRIG},
    {I_MIDI, I_TRIGGER, I_RESET, -1 - O_CLOCK},
};
/* the cables' colours: as patch cables come, a little faded */
const juce::uint32 CABLE_COL[] = {0xffd2372a, 0xffe7b52c, 0xff2f6fc2, 0xff3c9a4c, 0xffe0762a, 0xffd8d4cc, 0xff8d4fb0, 0xff2a2a2c};

/* NIGHT: the studio dark, one warm desk lamp up to the left of the synth. Its light falls on everything alike - steel,
 * print, knobs, switches, jacks - so they sit in one picture; what glows by itself (the LEDs, the program window) is
 * drawn after it, untouched. lum: how much of the lamp a point of the panel gets (0..1) */
bool nightLook = false;   /* (tried 11.12.2026, not wanted: the calm palette instead) */
inline float lampAt(float x, float y)
{
    const float cx = 600.0f, cy = 330.0f, R = 600.0f;                /* (the pool of light under the shade) */
    const float dx = (x - cx) / R, dy = (y - cy) / (R * 0.82f);
    return juce::jlimit(0.0f, 1.0f, 0.06f + 0.97f * std::exp(-(dx * dx + dy * dy)));
}
/* the bulb's colour (linear), what it does to everything it lights */
constexpr float BULB_R = 1.0f, BULB_G = 0.80f, BULB_B = 0.56f;
/* a part drawn under the bulb: painted, then each pixel multiplied by its warm light */
template <class F> void underBulb(juce::Component &c, juce::Graphics &g, F &&paintIt)
{
    if (!nightLook) { paintIt(g); return; }
    const float sc = juce::jmax(1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    juce::Image im(juce::Image::ARGB, juce::jmax(1, (int)std::ceil((float)c.getWidth() * sc)), juce::jmax(1, (int)std::ceil((float)c.getHeight() * sc)), true);
    {
        juce::Graphics ig(im);
        ig.addTransform(juce::AffineTransform::scale(sc));
        paintIt(ig);
    }
    juce::Image::BitmapData bd(im, juce::Image::BitmapData::readWrite);
    const float kr = std::pow(BULB_R, 1.0f / 2.2f), kg = std::pow(BULB_G, 1.0f / 2.2f), kb = std::pow(BULB_B, 1.0f / 2.2f);
    for (int y = 0; y < bd.height; y++)
        for (int x = 0; x < bd.width; x++) {
            auto *p = (juce::PixelARGB *)bd.getPixelPointer(x, y);
            p->setARGB(p->getAlpha(), (juce::uint8)(p->getRed() * kr), (juce::uint8)(p->getGreen() * kg), (juce::uint8)(p->getBlue() * kb));
        }
    g.drawImage(im, c.getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
}

static bool hostMenu(juce::Component &c, const juce::MouseEvent &e, juce::RangedAudioParameter *p)
{
    if (!e.mods.isPopupMenu())
        return false;
    if (p != nullptr)
        if (auto *ed = c.findParentComponentOfClass<juce::AudioProcessorEditor>())
            if (auto *ctx = ed->getHostContext())
                if (auto menu = ctx->getContextMenuForParameter(p))
                    menu->showNativeMenu(ed->getMouseXYRelative());
    return true;
}

/* ------------------------------------------------------------------------------- a knob --- */
/* a star knob on a parameter: turned as a whole (the rendered knob at its angle); a switch-knob (angles: its printed
 * positions) clicks from one to the next */
class Knob : public juce::Component, public Panel::Live
{
public:
    Knob(Panel &pn, int param, rvart::Tone t, float capD, std::vector<float> positions = {})
        : panel(pn), p(param), tone(t), d(capD), angles(std::move(positions))
    {
        bipolar = PARAMS[p].lo < 0;
    }
    static juce::Rectangle<float> boundsAt(float x, float y, float capD) { const float s = juce::jmax(capD * 1.62f, capD + 30.0f); return juce::Rectangle<float>(s, s).withCentre({x, y}); }
    juce::Rectangle<float> cap() const { return getLocalBounds().toFloat().withSizeKeepingCentre(d, d); }
    float angleNow() const
    {
        const int v = panel.proc.value(p);
        if (!angles.empty()) return deg(angles[(size_t)juce::jlimit(0, (int)angles.size() - 1, v - PARAMS[p].lo)]);
        const float t = (float)(v - PARAMS[p].lo) / (float)(PARAMS[p].hi - PARAMS[p].lo);
        return deg(-150.0f + 300.0f * t);
    }
    /* the Moog knob (KONSEQUENT 73's): the rendered skirt and cap, the white line on the skirt where it points */
    void paint(juce::Graphics &g) override
    {
        auto c = getLocalBounds().toFloat().getCentre();
        const float size = d + 26.0f, R = d * 0.5f, rc = R * (d > 44.0f ? 0.64f : 0.6f);
        g.drawImage(mknob::knob(d, (juce::uint32)seed), juce::Rectangle<float>(c.x - size * 0.5f, c.y - size * 0.5f + 2.0f, size, size),
                    juce::RectanglePlacement::stretchToFit);
        const float a = angleNow(), sx = std::sin(a), sy = -std::cos(a);
        g.setColour(juce::Colours::black.withAlpha(0.7f));
        g.drawLine(c.x + sx * (rc + 1.5f) + 0.6f, c.y + sy * (rc + 1.5f) + 0.8f, c.x + sx * (R - 1.0f) + 0.6f, c.y + sy * (R - 1.0f) + 0.8f, d > 44.0f ? 3.0f : 2.6f);
        /* the pointer's paint: not every one as fresh (a little worn, a shade warmer) */
        juce::uint32 v = (juce::uint32)seed * 2654435761u;
        float wear = (float)((v >> 8) & 255) / 255.0f;
        g.setColour(juce::Colour(0xfff7f7f5).interpolatedWith(juce::Colour(0xffe9e2d2), wear * 0.6f).withAlpha(0.86f + 0.14f * (1.0f - wear)));
        g.drawLine(c.x + sx * (rc + 1.5f), c.y + sy * (rc + 1.5f), c.x + sx * (R - 1.0f), c.y + sy * (R - 1.0f), d > 44.0f ? 2.6f : 2.1f);
        g.setColour(juce::Colour(0x55000000));
        g.fillEllipse(c.x + sx * (rc - 3.2f) - 1.3f, c.y + sy * (rc - 3.2f) - 1.3f, 2.6f, 2.6f);
    }
    void poll() override
    {
        int v = panel.proc.value(p);
        if (v != shown) {
            shown = v;
            repaint();
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        rightClick = e.mods.isPopupMenu();
        if (hostMenu(*this, e, panel.proc.param(p)))
            return;
        startY = e.position.y;
        startV = panel.proc.value(p);
        panel.proc.param(p)->beginChangeGesture();
        panel.touch(p);
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (rightClick || e.mods.isPopupMenu())
            return;
        float dy = startY - e.position.y;
        const int lo = PARAMS[p].lo, hi = PARAMS[p].hi, range = hi - lo;
        float px = juce::jlimit(0.22f, 22.0f, 240.0f / (float)juce::jmax(1, range)) * (e.mods.isShiftDown() ? 4.0f : 1.0f);
        rvart::setFastRender(true);
        set(juce::jlimit(lo, hi, startV + (int)std::lround(dy / px)));
        panel.touch(p);
    }
    void mouseUp(const juce::MouseEvent &) override
    {
        if (rightClick) { rightClick = false; return; }
        panel.proc.param(p)->endChangeGesture();
        rvart::setFastRender(false);
        repaint();
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        int dir = w.deltaY > 0 ? 1 : w.deltaY < 0 ? -1 : 0;
        if (!dir) return;
        const int range = PARAMS[p].hi - PARAMS[p].lo;
        auto *q = panel.proc.param(p);
        q->beginChangeGesture();
        set(juce::jlimit(PARAMS[p].lo, PARAMS[p].hi, panel.proc.value(p) + dir * (range > 100 ? 10 : 1)));
        q->endChangeGesture();
        panel.touch(p);
    }
    void mouseDoubleClick(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) return;
        auto *q = panel.proc.param(p);
        q->beginChangeGesture();
        q->setValueNotifyingHost(q->getDefaultValue());
        q->endChangeGesture();
    }
    swtd::Found tip() const { swtd::Found f; f.param = panel.proc.param(p); f.label = juce::String(tipName(p)); return f; }
    bool isBipolar() const { return bipolar; }
    bool isSwitch() const { return !angles.empty(); }
    int seed = 1;
    const int p;

private:
    Panel &panel;
    rvart::Tone tone;
    float d;
    std::vector<float> angles;
    bool bipolar = false, rightClick = false;
    int shown = -99999, startV = 0;
    float startY = 0.0f;
    void set(int v)
    {
        auto *q = panel.proc.param(p);
        q->setValueNotifyingHost(q->convertTo0to1((float)v));
    }
};

/* --------------------------------------------------------------------------- a slide switch --- */
/* the chrome lever in its black slot (vertical: positions top to bottom; across: left to right), a value for each */
class Slide : public juce::Component, public Panel::Live
{
public:
    Slide(Panel &pn, int param, bool across, std::vector<int> values) : panel(pn), p(param), horiz(across), vals(std::move(values)) {}
    static constexpr float LEN = 62, WID = 22;
    static juce::Rectangle<float> boundsAt(float x, float y, bool across) { return across ? juce::Rectangle<float>(LEN + 34, WID + 44).withCentre({x, y}) : juce::Rectangle<float>(WID + 44, LEN + 34).withCentre({x, y}); }
    int index() const
    {
        int v = panel.proc.value(p);
        for (size_t i = 0; i < vals.size(); i++) if (vals[i] == v) return (int)i;
        return 0;
    }
    juce::Point<float> posOf(int i) const
    {
        auto c = getLocalBounds().toFloat().getCentre();
        float t = vals.size() < 2 ? 0.0f : ((float)i / (float)(vals.size() - 1) - 0.5f) * (LEN - WID);
        return horiz ? c.translated(t, 0.0f) : c.translated(0.0f, t);
    }
    void paint(juce::Graphics &g) override { underBulb(*this, g, [this](juce::Graphics &gg) { paintSlide(gg); }); }
    void paintSlide(juce::Graphics &g)
    {
        using namespace juce;
        auto c = getLocalBounds().toFloat().getCentre();
        auto slot = horiz ? Rectangle<float>(LEN, WID).withCentre(c) : Rectangle<float>(WID, LEN).withCentre(c);
        /* the slot: a black hole in the steel, its far edge catching a hair of light */
        g.setColour(Colour(0xff050506));
        g.fillRoundedRectangle(slot, WID * 0.5f);
        g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.8f), slot.getX(), slot.getY(), Colours::transparentBlack, slot.getX(), slot.getY() + 6.0f, false));
        g.fillRoundedRectangle(slot, WID * 0.5f);
        g.setColour(Colours::white.withAlpha(0.07f));
        g.drawRoundedRectangle(slot.expanded(0.6f), WID * 0.5f, 0.8f);
        /* the lever: rendered chrome, leaning to its position */
        auto tip = posOf(index());
        float off = horiz ? tip.x - c.x : tip.y - c.y;
        rvart::chromeLever(g, c, horiz, off, LEN, WID);
    }
    void poll() override
    {
        int i = index();
        if (i != shown) { shown = i; repaint(); }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (hostMenu(*this, e, panel.proc.param(p)))
            return;
        pick(e.position);
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (!e.mods.isPopupMenu()) pick(e.position);
    }
    swtd::Found tip() const { swtd::Found f; f.param = panel.proc.param(p); f.label = juce::String(tipName(p)); return f; }
    const int p;

private:
    Panel &panel;
    bool horiz;
    std::vector<int> vals;
    int shown = -1;
    void pick(juce::Point<float> at)
    {
        int best = 0;
        float bd = 1e9f;
        for (size_t i = 0; i < vals.size(); i++) {
            float dd = posOf((int)i).getDistanceFrom(at);
            if (dd < bd) { bd = dd; best = (int)i; }
        }
        if (vals[(size_t)best] != panel.proc.value(p)) {
            panel.proc.setValue(p, vals[(size_t)best]);
            panel.touch(p);
        }
    }
};

/* ---------------------------------------------------------------------------- a round key --- */
class Cap : public juce::Component, public Panel::Live
{
public:
    Cap(std::function<void(bool)> press, std::function<bool()> lit = {}) : onPress(std::move(press)), isLit(std::move(lit)) {}
    static constexpr float D = 26;
    void paint(juce::Graphics &g) override
    {
        rvart::roundCap(g, getLocalBounds().toFloat().withSizeKeepingCentre(D, D), seed, down);
    }
    void poll() override {}
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) { if (menu && isShowing()) menu(); return; }
        down = true;
        repaint();
        if (onPress) onPress(true);
    }
    void mouseUp(const juce::MouseEvent &e) override
    {
        if (!down) return;
        down = false;
        repaint();
        if (onPress && !e.mods.isPopupMenu()) onPress(false);
    }
    juce::String label;
    std::function<void()> menu;      /* (right-click: what the original does with two keys at once) */
    int seed = 3;
    swtd::Found tip() const { swtd::Found f; f.label = label; return f; }

private:
    std::function<void(bool)> onPress;
    std::function<bool()> isLit;
    bool down = false;
};

/* ------------------------------------------------------------------------------- an LED --- */
/* a round 3 mm lens: dark amber when off, lit from inside with its glow on the steel (inside its own square) */
class Led : public juce::Component, public Panel::Live
{
public:
    explicit Led(std::function<float()> lv) : level(std::move(lv)) { setInterceptsMouseClicks(false, false); }
    static juce::Rectangle<float> boundsAt(float x, float y) { return juce::Rectangle<float>(30, 30).withCentre({x, y}); }
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        auto c = getLocalBounds().toFloat().getCentre();
        const float r = 4.2f, v = nightLook ? 0.0f : jlimit(0.0f, 1.0f, shown);
        const Colour a = col::accent;
        if (v > 0.02f) {
            ColourGradient glow(a.withAlpha(0.42f * v), c.x, c.y, a.withAlpha(0.0f), c.x + 14.0f, c.y, true);
            g.setGradientFill(glow);
            g.fillEllipse(Rectangle<float>(28.0f, 28.0f).withCentre(c));
        }
        g.setColour(Colours::black.withAlpha(0.7f));
        g.fillEllipse(Rectangle<float>(r * 2.6f, r * 2.6f).withCentre(c.translated(0.5f, 0.8f)));
        Colour off = col::accentOff.brighter(0.25f), on = a.interpolatedWith(Colours::white, 0.55f);
        ColourGradient lens(off.interpolatedWith(on, v), c.x - r * 0.3f, c.y - r * 0.3f, off.interpolatedWith(col::accentDeep, v), c.x + r, c.y + r, true);
        g.setGradientFill(lens);
        g.fillEllipse(Rectangle<float>(r * 2.0f, r * 2.0f).withCentre(c));
        g.setColour(Colours::white.withAlpha(0.55f + 0.3f * v));
        g.fillEllipse(Rectangle<float>(r * 0.7f, r * 0.55f).withCentre(c.translated(-r * 0.35f, -r * 0.4f)));
    }
    void poll() override
    {
        float v = level ? level() : 0.0f;
        if (std::abs(v - shown) > 0.03f) { shown = v; repaint(); }
    }
    /* its light, over the lamp's (the panel calls it at night) */
    void paintGlow(juce::Graphics &g, juce::Point<float> c) const
    {
        using namespace juce;
        const float r = 4.2f, v = jlimit(0.0f, 1.0f, shown);
        if (v < 0.02f) return;
        const Colour a = col::accent;
        ColourGradient glow(a.withAlpha(0.55f * v), c.x, c.y, a.withAlpha(0.0f), c.x + 15.0f, c.y, true);
        g.setGradientFill(glow);
        g.fillEllipse(Rectangle<float>(30.0f, 30.0f).withCentre(c));
        ColourGradient lens(a.interpolatedWith(Colours::white, 0.6f).withAlpha(v), c.x - r * 0.3f, c.y - r * 0.3f, col::accentDeep.withAlpha(v), c.x + r, c.y + r, true);
        g.setGradientFill(lens);
        g.fillEllipse(Rectangle<float>(r * 2.0f, r * 2.0f).withCentre(c));
        g.setColour(Colours::white.withAlpha(0.6f * v));
        g.fillEllipse(Rectangle<float>(r * 0.7f, r * 0.55f).withCentre(c.translated(-r * 0.35f, -r * 0.4f)));
    }

private:
    std::function<float()> level;
    float shown = -1.0f;
};

/* ---------------------------------------------------------------------------- a bit's light --- */
/* a bicolour 3 mm lens: red where a bit is on, green where the play head stands (orange on an on bit), the write head
 * blinking red when it runs ahead of the play head; for a moment the scale or a length instead. A click flips the bit. */
class BitLed : public juce::Component, public Panel::Live
{
public:
    BitLed(Panel &pn, int c) : panel(pn), cell(c) {}
    static juce::Rectangle<float> boundsAt(float x, float y) { return juce::Rectangle<float>(34, 34).withCentre({x, y}); }
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        auto c = getLocalBounds().toFloat().getCentre();
        const float r = 6.0f;
        float lr = red, lg = green;
        float v = jmax(lr, lg);
        Colour lit = Colour::fromFloatRGBA(jlimit(0.0f, 1.0f, lr + 0.25f * lg), jlimit(0.0f, 1.0f, lg * 0.85f + 0.3f * lr * lg), 0.06f, 1.0f);
        if (v > 0.02f) {
            ColourGradient glow(lit.withAlpha(0.45f * v), c.x, c.y, lit.withAlpha(0.0f), c.x + 16.0f, c.y, true);
            g.setGradientFill(glow);
            g.fillEllipse(Rectangle<float>(32.0f, 32.0f).withCentre(c));
        }
        /* the bezel, the lens lit from inside: the middle nearly white, deeper to the rim */
        g.setColour(Colours::black.withAlpha(0.7f));
        g.fillEllipse(Rectangle<float>(r * 2.7f, r * 2.7f).withCentre(c.translated(0.6f, 1.0f)));
        g.setColour(Colour(0xff0c0d0c));
        g.fillEllipse(Rectangle<float>(r * 2.45f, r * 2.45f).withCentre(c));
        Colour off(0xff2a1612);
        Colour mid = off.interpolatedWith(lit.interpolatedWith(Colours::white, 0.55f), v), rim = off.interpolatedWith(lit.darker(0.4f), v);
        g.setGradientFill(ColourGradient(mid, c.x - r * 0.2f, c.y - r * 0.2f, rim, c.x + r, c.y + r, true));
        g.fillEllipse(Rectangle<float>(r * 2.0f, r * 2.0f).withCentre(c));
        g.setColour(Colours::white.withAlpha(0.35f + 0.3f * v));
        g.fillEllipse(Rectangle<float>(r * 0.7f, r * 0.5f).withCentre(c.translated(-r * 0.35f, -r * 0.42f)));
    }
    void poll() override
    {
        const double now = juce::Time::getMillisecondCounterHiRes();
        const int s = cell / 8, b = cell % 8;
        float r = 0.0f, gg = 0.0f;
        if (panel.overlay != 0 && now < panel.overlayUntil) {
            if (panel.overlay == 1) {            /* the scale: all green, the chosen one red */
                const int q = panel.proc.value(P_QUANT);
                if (q == cell) r = 1.0f; else gg = 0.55f;
            } else if (panel.overlay == 2 || panel.overlay == 3) {
                const int ls = panel.overlay - 2;
                if (s == ls && b < panel.proc.value(ls ? P_LEN2 : P_LEN1)) gg = 1.0f;
            } else if (panel.overlay == 4)
                gg = ((int)(now / 120.0) % 2) ? 1.0f : 0.15f;
        } else {
            auto m = panel.proc.seqShown();
            const bool on = (m.bits[s] >> b) & 1;
            const bool run = panel.proc.led[3].load() > 0.5f;
            int ph[2] = {panel.proc.playHead[0].load(), panel.proc.playHead[1].load()};
            int wh[2] = {panel.proc.writeHead[0].load(), panel.proc.writeHead[1].load()};
            bool play = ph[0] == cell || ph[1] == cell;
            bool write = (wh[0] == cell && wh[0] != ph[0]) || (wh[1] == cell && wh[1] != ph[1]);
            bool inLen = b < panel.proc.value(s ? P_LEN2 : P_LEN1) || panel.proc.value(P_CHAIN);
            if (on) r = inLen ? 0.85f : 0.25f;
            if (play) { gg = run || true ? 1.0f : 0.0f; if (on) r = 1.0f; }
            if (write && ((int)(now / 160.0) % 2)) r = 1.0f;
        }
        if (std::abs(r - red) > 0.02f || std::abs(gg - green) > 0.02f) {
            red = r;
            green = gg;
            repaint();
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) return;
        panel.proc.command(HolzwegProcessor::C_TOGGLE, cell);
    }
    swtd::Found tip() const { swtd::Found f; f.label = "BIT"; return f; }

private:
    Panel &panel;
    int cell;
    float red = -1.0f, green = -1.0f;
};

/* ------------------------------------------------------------------------- a patch point --- */
/* a 3.5 mm socket: its knurled chrome nut on the coat, the dark hole. Pull a cable from it: from an output to an
 * input or back; a click on a patched input takes its cable up again (let it go anywhere else: it is gone).
 * Right-click: the cables at this point. */
class PatchJack : public juce::Component
{
public:
    PatchJack(Panel &pn, bool isOut, int idx) : panel(pn), out(isOut), index(idx) {}
    static juce::Rectangle<float> boundsAt(float x, float y) { return juce::Rectangle<float>(48, 48).withCentre({x, y}); }
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        auto c = getLocalBounds().toFloat().getCentre();
        g.setColour(Colours::black.withAlpha(0.45f));
        g.fillEllipse(Rectangle<float>(34.0f, 34.0f).withCentre(c.translated(1.4f, 2.2f)));
        /* the nut: knurled at its rim, each facet its own light */
        const float R = 15.0f;
        for (int k = 0; k < 24; k++) {
            float a0 = deg(15.0f * (float)k), a1 = deg(15.0f * (float)(k + 1)), am = 0.5f * (a0 + a1);
            Path f;
            f.startNewSubPath(c);
            f.lineTo(c.x + R * std::sin(a0), c.y - R * std::cos(a0));
            f.lineTo(c.x + R * std::sin(a1), c.y - R * std::cos(a1));
            f.closeSubPath();
            float lit = 0.5f + 0.5f * std::cos(am - deg(-40.0f));
            float rib = (k % 2) ? 0.85f : 1.0f;
            Colour fc = Colour(0xff2a2c2e).interpolatedWith(Colour(0xffe8eaec), std::pow(lit, 1.7f) * rib);
            g.setColour(fc);
            g.fillPath(f);
        }
        ColourGradient face(Colour(0xffc9ccd0), c.x - 6.0f, c.y - 8.0f, Colour(0xff55585c), c.x + 7.0f, c.y + 8.0f, false);
        g.setGradientFill(face);
        g.fillEllipse(Rectangle<float>(22.0f, 22.0f).withCentre(c));
        g.setColour(Colour(0xff040404));
        g.fillEllipse(Rectangle<float>(10.0f, 10.0f).withCentre(c));
        g.setColour(Colours::white.withAlpha(0.12f));
        g.drawEllipse(Rectangle<float>(10.0f, 10.0f).withCentre(c.translated(0.3f, 0.6f)), 0.8f);
        /* (the wear: a little brass showing through on the most used ones) */
        Random rr(index * 31 + (out ? 7 : 3));
        if (rr.nextFloat() < 0.4f) {
            g.setColour(Colour(0xffb08a4a).withAlpha(0.18f));
            float a = rr.nextFloat() * 6.28f;
            g.fillEllipse(Rectangle<float>(4.0f, 3.0f).withCentre(c.translated(12.0f * std::sin(a), -12.0f * std::cos(a))));
        }
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (e.mods.isPopupMenu()) { panel.cableMenu(out, index); return; }
        if (!out && index == I_MIDI) { panel.say("MIDI comes from the host"); return; }
        panel.cableDown(out, index);
    }
    void mouseDrag(const juce::MouseEvent &e) override
    {
        if (!e.mods.isPopupMenu()) panel.cableDrag(e.getEventRelativeTo(&panel).position);
    }
    void mouseUp(const juce::MouseEvent &e) override
    {
        if (!e.mods.isPopupMenu()) panel.cableUp(e.getEventRelativeTo(&panel).position);
    }
    swtd::Found tip() const
    {
        swtd::Found f;
        f.label = out ? juce::String(OUT_NAME[index]) + " OUT" : juce::String(IN_NAME[index]) + " IN";
        return f;
    }
    const bool out;
    const int index;

private:
    Panel &panel;
};

/* ------------------------------------------------------------------------ the program window --- */
class Window : public juce::Component, public Panel::Live
{
public:
    explicit Window(Panel &pn) : panel(pn) {}
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        auto r = getLocalBounds().toFloat().reduced(4.0f);
        g.setColour(Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(r.translated(1.0f, 2.0f), 5.0f);
        g.setColour(Colour(0xff070605));
        g.fillRoundedRectangle(r, 5.0f);
        if (!nightLook) paintText(g, r);
        drawGlass(g, r, 5.0f);
        g.setColour(Colours::white.withAlpha(0.08f));
        g.drawRoundedRectangle(r.expanded(1.0f), 6.0f, 1.0f);
    }
    /* the letters and their glow (at night drawn by the panel, after the lamp's light) */
    void paintText(juce::Graphics &g, juce::Rectangle<float> r) const
    {
        using namespace juce;
        auto t = panel.windowText();
        g.setFont(font(Face::mono, 22.0f));
        auto tr = r.reduced(14.0f, 4.0f);
        g.setColour(col::accent.withAlpha(0.18f));
        for (auto o : {Point<float>(-0.8f, 0.0f), Point<float>(0.8f, 0.0f), Point<float>(0.0f, -0.8f), Point<float>(0.0f, 0.8f)})
            g.drawFittedText(t, tr.translated(o.x, o.y).toNearestInt(), Justification::centredLeft, 1, 0.8f);
        g.setColour(col::accent.interpolatedWith(Colours::white, 0.12f));
        g.drawFittedText(t, tr.toNearestInt(), Justification::centredLeft, 1, 0.8f);
    }
    void poll() override
    {
        auto t = panel.windowText();
        if (t != shown) { shown = t; repaint(); }
    }
    void mouseDown(const juce::MouseEvent &e) override { if (!e.mods.isPopupMenu()) panel.programMenu(getScreenBounds()); }
    swtd::Found tip() const { swtd::Found f; f.label = "PROGRAM"; return f; }

private:
    Panel &panel;
    juce::String shown;
};

/* ------------------------------------------------------------------------- small printed keys --- */
class TextKey : public juce::Component
{
public:
    TextKey(juce::String t, std::function<void()> f) : text(std::move(t)), onClick(std::move(f)) { setRepaintsOnMouseActivity(true); }
    void paint(juce::Graphics &g) override { underBulb(*this, g, [this](juce::Graphics &gg) { paintKey(gg); }); }
    void paintKey(juce::Graphics &g)
    {
        using namespace juce;
        auto r = getLocalBounds().toFloat().reduced(3.0f);
        g.setColour(Colours::black.withAlpha(0.5f));
        g.fillRoundedRectangle(r.translated(0.8f, 1.5f), 4.0f);
        g.setGradientFill(ColourGradient(Colour(0xff2c2c30), r.getX(), r.getY(), Colour(0xff151517), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle(r, 4.0f);
        g.setColour(col::line.withAlpha(isMouseOver() ? 0.9f : 0.5f));
        g.drawRoundedRectangle(r, 4.0f, 1.0f);
        g.setColour(col::legend);
        g.setFont(font(Face::label, 13.0f * LG));
        g.drawText(text, r, Justification::centred);
    }
    void mouseDown(const juce::MouseEvent &e) override
    {
        if (!e.mods.isPopupMenu() && onClick) onClick();
    }
    juce::String text, tipLabel;
    std::function<void()> onClick;
    swtd::Found tip() const { swtd::Found f; f.label = tipLabel.isNotEmpty() ? tipLabel : text; return f; }
};
} // namespace


/* ================================================================================= the panel === */
template <class T, class... A> T *Panel::add(A &&...a)
{
    auto c = std::make_unique<T>(std::forward<A>(a)...);
    T *raw = c.get();
    addAndMakeVisible(raw);
    if (auto *l = dynamic_cast<Live *>(raw))
        live.push_back(l);
    parts.push_back(std::move(c));
    return raw;
}

Panel::HolzwegPanel(HolzwegProcessor &p) : proc(p)
{
    setOpaque(true);
    rvart::setHQ(winsize::setting("HOLZWEG", "hq", 1.0) > 0.5);
    rvui::setTheme(7);
    rvart::setTint(1.0f, 1.0f, 1.0f);
    setLookAndFeel(&look);
    build();
    startTimerHz(30);
}
Panel::~HolzwegPanel()
{
    stopTimer();
    if (dialog)
        dialog->exitModalState(0);
    delete dialog.getComponent();
    setLookAndFeel(nullptr);
}

void Panel::touch(int p)
{
    shownParam = p;
    shownAt = juce::Time::getMillisecondCounterHiRes();
}
void Panel::say(const juce::String &m)
{
    message = m;
    messageAt = juce::Time::getMillisecondCounterHiRes();
}

juce::String Panel::windowText() const
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (message.isNotEmpty() && now - messageAt < 2500.0)
        return message;
    if (shownParam >= 0 && now - shownAt < 2500.0) {
        char t[40];
        paramText(shownParam, proc.value(shownParam), t, sizeof t);
        return juce::String(PARAMS[shownParam].name).toUpperCase() + "  " + juce::String(t);
    }
    int pr = proc.getCurrentProgram();
    juce::String num = pr < NFACTORY ? juce::String(pr + 1).paddedLeft('0', 2) : "U" + juce::String(pr - NFACTORY + 1);
    return num + "  " + proc.programName() + (proc.edited() ? "  *" : "");
}

void Panel::stepProgram(int d)
{
    const int n = proc.programCount();
    if (n <= 0) return;
    proc.setCurrentProgram((juce::jlimit(0, n - 1, proc.getCurrentProgram()) + d + n) % n);
    shownParam = -1;
}

void Panel::programMenu(juce::Rectangle<int> screen)
{
    juce::PopupMenu m;
    m.addSectionHeader("HOLZWEG");
    for (int i = 0; i < NFACTORY; i++)
        m.addItem(i + 1, juce::String(i + 1).paddedLeft('0', 2) + "   " + proc.getProgramName(i), true, i == proc.getCurrentProgram());
    m.addSectionHeader("YOUR PROGRAMS");
    swtd::presets::addGrouped(m, proc.userCategories, proc.getCurrentProgram() - NFACTORY, [this](juce::PopupMenu &t, int u) {
        int i = NFACTORY + u;
        t.addItem(i + 1, "U" + juce::String(u + 1).paddedLeft('0', 2) + "   " + proc.getProgramName(i), true, i == proc.getCurrentProgram());
    });
    if (proc.userPrograms.empty())
        m.addItem(-1, "(SAVE keeps the sound as a program of your own)", false, false);
    m.addSeparator();
    m.addItem(-2, "Save the sound...");
    m.addItem(-3, "Graphics: " + juce::String(rvart::isHQ() ? "HQ (switch to SQ, lighter)" : "SQ (switch to HQ)"));
    juce::Component::SafePointer<Panel> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(screen).withMinimumWidth(300), [self](int r) {
        if (!self) return;
        if (r > 0) { self->proc.setCurrentProgram(r - 1); self->shownParam = -1; }
        else if (r == -2) self->writeDialog();
        else if (r == -3) {
            rvart::setHQ(!rvart::isHQ());
            winsize::remember("HOLZWEG", {{"hq", rvart::isHQ() ? 1.0 : 0.0}});
            rvart::releaseRendered();
            for (auto *c : self->getChildren()) c->repaint();
            self->redrawPanel();
        }
    });
}

void Panel::writeDialog()
{
    auto *w = new juce::AlertWindow("SAVE", "Keep the sound as a program of your own:", juce::MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel(&look);
    w->addTextEditor("name", proc.programName(), "Name");
    w->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    pfio::addButtons(*w);
    juce::Component::SafePointer<Panel> self(this);
    dialog = w;
    pdlg::showInside(*this, w);
    w->enterModalState(true, juce::ModalCallbackFunction::create([self, w](int r) {
                           if (self && pfio::handle(r, *self, HolzwegProcessor::programFolder(), ".holzweg", "program", [self] { if (self) { self->proc.rescanUser(); self->repaint(); } }))
                               return;
                           if (self && r == 1)
                               if (pdlg::checked(self->proc.writeProgram(w->getTextEditorContents("name")), *self) >= 0)
                                   self->say("Saved");
                       }),
                       true);
}

void Panel::showOverlay(int what, double ms)
{
    overlay = what;
    overlayUntil = juce::Time::getMillisecondCounterHiRes() + ms;
}

/* the SETTINGS menu: what the original keeps in its button combinations and its global settings */
void Panel::settingsMenu(juce::Rectangle<int> screen)
{
    juce::PopupMenu m, clk, sc, buf;
    for (int i = 0; i < NCLOCK; i++) clk.addItem(100 + i, CLOCK_NAME[i], true, proc.value(P_CLOCK) == i);
    for (int i = 0; i < NSCALE; i++) sc.addItem(200 + i, juce::String(i + 1) + "  " + SCALE_NAME[i], true, proc.value(P_QUANT) == i);
    m.addSectionHeader("SETTINGS");
    m.addSubMenu("Clock: " + juce::String(CLOCK_NAME[proc.value(P_CLOCK)]), clk);
    m.addSubMenu("Quantizer: " + juce::String(SCALE_NAME[proc.value(P_QUANT)]), sc);
    m.addItem(1, "Keyboard plays the VCO's pitch", true, proc.value(P_KBD) != 0);
    m.addItem(2, "RESET in recalls the BUFFER", true, proc.value(P_RESET_RECALL) != 0);
    m.addItem(3, "CV outs unipolar (0..+5 V)", true, proc.value(P_UNIPOLAR) != 0);
    m.addSeparator();
    m.addItem(4, "BUFFER: save the sequences");
    m.addItem(5, "BUFFER: recall them");
    m.addItem(6, "Clear the sequences");
    m.addItem(7, "Pull all cables");
    m.addSeparator();
    m.addItem(8, "Graphics: " + juce::String(rvart::isHQ() ? "HQ (switch to SQ, lighter)" : "SQ (switch to HQ)"));
    juce::Component::SafePointer<Panel> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(screen).withMinimumWidth(300), [self](int r) {
        if (!self) return;
        auto &P = self->proc;
        if (r >= 100 && r < 100 + NCLOCK) { P.setValue(P_CLOCK, r - 100); self->touch(P_CLOCK); }
        else if (r >= 200 && r < 200 + NSCALE) { P.setValue(P_QUANT, r - 200); self->touch(P_QUANT); self->showOverlay(1); }
        else if (r == 1) P.setValue(P_KBD, P.value(P_KBD) ? 0 : 1);
        else if (r == 2) P.setValue(P_RESET_RECALL, P.value(P_RESET_RECALL) ? 0 : 1);
        else if (r == 3) P.setValue(P_UNIPOLAR, P.value(P_UNIPOLAR) ? 0 : 1);
        else if (r == 4) { P.button(Engine::B_BUFFER_SAVE); self->showOverlay(4, 700); self->say("BUFFER saved"); }
        else if (r == 5) { P.button(Engine::B_RECALL); self->say("BUFFER recalled"); }
        else if (r == 6) { P.button(Engine::B_CLEAR); self->say("Sequences cleared"); }
        else if (r == 7) { P.setCables({}); self->repaint(); }
        else if (r == 8) {
            rvart::setHQ(!rvart::isHQ());
            winsize::remember("HOLZWEG", {{"hq", rvart::isHQ() ? 1.0 : 0.0}});
            rvart::releaseRendered();
            for (auto *c : self->getChildren()) c->repaint();
            self->redrawPanel();
        }
    });
}

/* ---------------------------------------------------------------------------- the cables --- */
juce::Point<float> Panel::jackCentre(bool out, int index) const
{
    for (auto &j : jacks)
        if (j.out == out && j.index == index) return j.c->getBounds().toFloat().getCentre();
    return {};
}

void Panel::cableDown(bool out, int index)
{
    auto cab = proc.cables();
    dragOut = dragIn = -1;
    if (!out) {
        /* a patched input: its cable comes up again, held at its output */
        for (auto &c : cab)
            if (c.in == index) {
                dragOut = c.out;
                c = Cable{};
                proc.setCables(cab);
                break;
            }
        if (dragOut < 0) dragIn = index;
    } else
        dragOut = index;
    dragAt = jackCentre(out, index);
    repaint();
}

void Panel::cableDrag(juce::Point<float> p)
{
    if (dragOut < 0 && dragIn < 0) return;
    dragAt = p;
    repaint();
}

void Panel::cableUp(juce::Point<float> p)
{
    if (dragOut < 0 && dragIn < 0) return;
    const JackRef *hit = nullptr;
    for (auto &j : jacks)
        if (j.c->getBounds().toFloat().expanded(6.0f).contains(p)) hit = &j;
    auto cab = proc.cables();
    int o = dragOut, i = dragIn;
    if (hit != nullptr) {
        if (dragOut >= 0 && !hit->out) i = hit->index;
        if (dragIn >= 0 && hit->out) o = hit->index;
    }
    if (o >= 0 && i >= 0 && i != I_MIDI) {
        for (auto &c : cab)
            if (c.in == i) c = Cable{};          /* (an input takes one cable: the new one) */
        for (auto &c : cab)
            if (c.out < 0) {
                c = Cable{(int8_t)o, (int8_t)i};
                break;
            }
        proc.setCables(cab);
        say(juce::String(OUT_NAME[o]) + " > " + IN_NAME[i]);
    } else if (i == I_MIDI)
        say("MIDI comes from the host");
    dragOut = dragIn = -1;
    repaint();
}

void Panel::cableMenu(bool out, int index)
{
    auto cab = proc.cables();
    juce::PopupMenu m;
    m.addSectionHeader(out ? OUT_NAME[index] : IN_NAME[index]);
    int n = 0;
    for (int k = 0; k < (int)cab.size(); k++)
        if ((out && cab[(size_t)k].out == index) || (!out && cab[(size_t)k].in == index)) {
            m.addItem(k + 1, "Pull " + juce::String(OUT_NAME[cab[(size_t)k].out]) + " > " + IN_NAME[cab[(size_t)k].in]);
            n++;
        }
    if (n == 0) m.addItem(-1, "(no cable here)", false, false);
    if (n > 1) m.addItem(1000, "Pull them all");
    juce::Component::SafePointer<Panel> self(this);
    m.showMenuAsync(juce::PopupMenu::Options(), [self, out, index](int r) {
        if (!self || r <= 0) return;
        auto c = self->proc.cables();
        for (int k = 0; k < (int)c.size(); k++)
            if (r == k + 1 || (r == 1000 && ((out && c[(size_t)k].out == index) || (!out && c[(size_t)k].in == index))))
                c[(size_t)k] = Cable{};
        self->proc.setCables(c);
        self->repaint();
    });
}

/* a cable hanging between two points: it sags under its weight, throws a soft shadow on the panel; its plugs sit in the
 * jacks (a coloured boot, a black grip) */
void Panel::paintCable(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, juce::Colour c, int seed, bool plugA, bool plugB) const
{
    using namespace juce;
    const float dist = a.getDistanceFrom(b);
    const float sag = 34.0f + 0.28f * dist + 6.0f * (float)(seed % 3);
    auto mid = (a + b) * 0.5f;
    Point<float> ctl(mid.x + 0.08f * (b.y - a.y), mid.y + sag);
    Path p;
    p.startNewSubPath(a);
    p.quadraticTo(ctl, b);
    {
        Graphics::ScopedSaveState ss(g);
        g.setColour(Colours::black.withAlpha(0.32f));
        g.strokePath(p, PathStrokeType(9.0f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation(5.0f, 11.0f));
        g.setColour(Colours::black.withAlpha(0.18f));
        g.strokePath(p, PathStrokeType(14.0f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation(7.0f, 15.0f));
    }
    g.setColour(c.darker(0.55f));
    g.strokePath(p, PathStrokeType(8.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour(c);
    g.strokePath(p, PathStrokeType(6.2f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour(c.interpolatedWith(Colours::white, 0.55f).withAlpha(0.55f));
    g.strokePath(p, PathStrokeType(1.6f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation(-1.2f, -1.6f));
    auto plug = [&](Point<float> q) {
        g.setColour(Colours::black.withAlpha(0.4f));
        g.fillEllipse(Rectangle<float>(26.0f, 26.0f).withCentre(q.translated(2.0f, 3.5f)));
        g.setGradientFill(ColourGradient(c.brighter(0.25f), q.x - 6.0f, q.y - 8.0f, c.darker(0.7f), q.x + 8.0f, q.y + 9.0f, false));
        g.fillEllipse(Rectangle<float>(24.0f, 24.0f).withCentre(q));
        g.setGradientFill(ColourGradient(Colour(0xff3a3a3c), q.x - 4.0f, q.y - 5.0f, Colour(0xff080808), q.x + 5.0f, q.y + 6.0f, false));
        g.fillEllipse(Rectangle<float>(15.0f, 15.0f).withCentre(q));
        g.setColour(Colours::white.withAlpha(0.22f));
        g.drawEllipse(Rectangle<float>(21.0f, 21.0f).withCentre(q.translated(-0.6f, -0.8f)), 1.0f);
    };
    if (plugA) plug(a);
    if (plugB) plug(b);
}

void Panel::build()
{
    int seed = 1;
    auto knob = [&](int p, float x, float y, bool big, std::vector<float> ang = {}) {
        auto *k = add<Knob>(*this, p, big ? rvart::IVORY : rvart::KHAKI, big ? DB : DS, std::move(ang));
        k->setBounds(Knob::boundsAt(x, y, big ? DB : DS).toNearestInt());
        k->seed = seed++ * 7919 + (int)x * 3 + (int)y;
        return k;
    };
    auto slide = [&](int p, float x, float y, bool across, std::vector<int> vals) {
        auto *s = add<Slide>(*this, p, across, std::move(vals));
        s->setBounds(Slide::boundsAt(x, y, across).toNearestInt());
        return s;
    };
    auto led = [&](float x, float y, std::function<float()> f) {
        auto *l = add<Led>(std::move(f));
        l->setBounds(Led::boundsAt(x, y).toNearestInt());
    };
    auto cap = [&](float x, float y, float d, const juce::String &label, std::function<void(bool)> f) {
        auto *c = add<Cap>(std::move(f));
        c->setBounds(juce::Rectangle<float>(d + 14, d + 14).withCentre({x, y}).toNearestInt());
        c->label = label;
        c->seed = 300 + seed++;
        return c;
    };
    /* the oscillators and the mixer */
    knob(P_VCO_FREQ, 165, RY1, true);
    knob(P_VCO_EG1, 300, RY1, false);
    knob(P_VCO_SEQ1, 400, RY1, false);
    knob(P_FM, 350, 268, false);
    knob(P_MOD_FREQ, 165, RY2, true);
    knob(P_MOD_EG1, 300, RY2, false);
    knob(P_MOD_SEQ2, 400, RY2, false);
    knob(P_VCO_LVL, 530, 140, false);
    knob(P_RING_LVL, 530, 268, false);
    knob(P_MOD_LVL, 530, 396, false);
    knob(P_NOISE_LVL, 655, 200, false);
    knob(P_NOISE_TONE, 655, 336, false);
    /* the wave folder, the filter, ORDER */
    knob(P_FOLD, C1, RY1, true);
    knob(P_VCW_EG1, C2, RY1, false);
    knob(P_VCW_SEQ1, C3, RY1, false);
    knob(P_BIAS, C4, RY1, true);
    slide(P_ORDER, XORD, 258, false, {OR_VCW_VCF, OR_PARALLEL, OR_VCF_VCW});
    knob(P_CUTOFF, C1, RY2, true);
    knob(P_VCF_EG1, C2, RY2, false);
    knob(P_VCF_SEQ2, C3, RY2, false);
    knob(P_RES, C4, RY2, true);
    knob(P_FMODE, C5, RY2, true);
    knob(P_BLEND, XBLEND, RY1, true);
    knob(P_VOLUME, XVOL, RY1, true);
    knob(P_UMIX1, XUMIX, RY2, true);
    /* the sequencers: TRIGGER, RUN / STOP, TEMPO, the keys */
    cap(118, 588, 40, "TRIGGER", [this](bool down) { if (down) proc.button(Engine::B_TRIGGER); });
    cap(118, 728, 40, "RUN-STOP", [this](bool down) {
        if (!down) return;
        if (proc.value(P_CLOCK) != CK_INT) { say("Host clock: the DAW's transport runs it"); return; }
        proc.setValue(P_RUN, proc.value(P_RUN) ? 0 : 1);
    });
    led(82, 728, [this] { return proc.led[3].load(); });
    knob(P_TEMPO, 268, 668, true);
    led(330, 604, [this] { return proc.led[0].load(); });
    auto key = [&](float x, float y, const juce::String &l, std::function<void(bool)> f) { return cap(x, y, 26, l, std::move(f)); };
    struct Hold : juce::Timer {
        std::function<void()> fire;
        void timerCallback() override { stopTimer(); if (fire) fire(); }
    };
    auto *hold = new Hold();
    holdTimer.reset(hold);
    hold->fire = [this] { proc.button(Engine::B_BUFFER_SAVE); showOverlay(4, 700); say("BUFFER saved"); };
    auto *bufKey = key(BX[0], BYR[0], "BUFFER", [hold](bool down) { if (down) hold->startTimer(1000); else hold->stopTimer(); });
    bufKey->menu = [this] {
        juce::PopupMenu m;
        m.addItem(1, "Save the sequences (hold 1 s)");
        m.addItem(2, "Recall them");
        m.addItem(3, "Clear the sequences (BUFFER + RESET)");
        juce::Component::SafePointer<Panel> self(this);
        m.showMenuAsync(juce::PopupMenu::Options(), [self](int r) {
            if (!self) return;
            if (r == 1) { self->proc.button(Engine::B_BUFFER_SAVE); self->showOverlay(4, 700); self->say("BUFFER saved"); }
            if (r == 2) { self->proc.button(Engine::B_RECALL); self->say("BUFFER recalled"); }
            if (r == 3) { self->proc.button(Engine::B_CLEAR); self->say("Sequences cleared"); }
        });
    };
    for (int s = 0; s < 2; s++) {
        const float y = BYR[s ? 2 : 0];
        auto *ln = key(BX[1], y, "LENGTH", [this, s](bool down) {
            if (!down) return;
            proc.button(Engine::B_LEN, s);
            showOverlay(2 + s);
        });
        ln->menu = [this, s] {
            juce::PopupMenu m;
            m.addItem(1, "Length back to 8 (LENGTH + RESET)");
            if (s == 0) m.addItem(2, "Quantizer: previous scale (BIT SHIFT 1 + LENGTH 1)");
            else m.addItem(3, "Host clock: shorter division (BIT SHIFT 2 + LENGTH 2)");
            juce::Component::SafePointer<Panel> self(this);
            m.showMenuAsync(juce::PopupMenu::Options(), [self, s](int r) {
                if (!self) return;
                auto &P = self->proc;
                if (r == 1) { P.button(Engine::B_LEN_RESET, s); self->showOverlay(2 + s); }
                if (r == 2) { P.setValue(P_QUANT, (P.value(P_QUANT) + NSCALE - 1) % NSCALE); self->touch(P_QUANT); self->showOverlay(1); }
                if (r == 3) { P.setValue(P_CLOCK, juce::jmax(0, P.value(P_CLOCK) - 1)); self->touch(P_CLOCK); }
            });
        };
        auto *sh = key(BX[2], y, "BIT SHIFT", [this, s](bool down) { if (down) proc.button(Engine::B_SHIFT, s); });
        sh->menu = [this, s] {
            juce::PopupMenu m;
            m.addItem(1, "Rotate back to the start (BIT SHIFT + RESET)");
            m.addItem(2, "Write head one ahead (BIT SHIFT + ADVANCE)");
            m.addItem(3, "Write head back to the play head (+ ADVANCE + RESET)");
            if (s == 0) m.addItem(4, "Quantizer: next scale (BIT SHIFT 1 + BIT FLIP 1)");
            if (s == 1) m.addItem(5, "Chained: SEQ2's play head back to SEQ1's");
            juce::Component::SafePointer<Panel> self(this);
            m.showMenuAsync(juce::PopupMenu::Options(), [self, s](int r) {
                if (!self) return;
                auto &P = self->proc;
                if (r == 1) P.button(Engine::B_ROTATE_RESET, s);
                if (r == 2) P.button(Engine::B_WRITE_SHIFT, s);
                if (r == 3) P.button(Engine::B_WRITE_RESET, s);
                if (r == 4) { P.setValue(P_QUANT, (P.value(P_QUANT) + 1) % NSCALE); self->touch(P_QUANT); self->showOverlay(1); }
                if (r == 5) P.button(Engine::B_CHAIN_OFS_RESET, s);
            });
        };
        key(BX[3], y, "BIT FLIP", [this, s](bool down) { if (down) proc.button(Engine::B_FLIP, s); });
    }
    key(BX[0], BYR[1], "RESET", [this](bool down) { if (down) proc.button(Engine::B_RESET); });
    key(BX[1], BYR[1], "CHAIN SEQ", [this](bool down) { if (down) { proc.setValue(P_CHAIN, proc.value(P_CHAIN) ? 0 : 1); touch(P_CHAIN); } });
    led(BX[2], BYR[1], [this] { return proc.value(P_CHAIN) ? 1.0f : 0.0f; });
    key(BX[0], BYR[2], "ADVANCE", [this](bool down) { if (down) proc.button(Engine::B_ADVANCE); });
    /* the bits, CORRUPT, CV RANGE */
    knob(P_CORRUPT1, XCOR, LEDY1, false);
    knob(P_CORRUPT2, XCOR, LEDY2, false);
    for (int c = 0; c < 16; c++) {
        auto *b = add<BitLed>(*this, c);
        b->setBounds(BitLed::boundsAt(LEDX0 + LEDDX * (float)(c % 8), c < 8 ? LEDY1 : LEDY2).toNearestInt());
    }
    knob(P_RANGE1, XRANGE, LEDY1, false);
    knob(P_RANGE2, XRANGE, LEDY2, false);
    /* the envelopes */
    knob(P_TRIGMIX, 1345, 668, true);
    knob(P_EG1_DEC, 1458, 596, false);
    knob(P_EG2_DEC, 1458, 744, false);
    led(1410, 596, [this] { return proc.led[1].load(); });
    led(1410, 744, [this] { return proc.led[2].load(); });
    /* the patch bay */
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 4; c++) {
            const int g = GRID[r][c];
            const bool out = g < 0;
            const int idx = out ? -1 - g : g;
            auto *j = add<PatchJack>(*this, out, idx);
            j->setBounds(PatchJack::boundsAt(PBX[c], PBY0 + PBDY * (float)r).toNearestInt());
            jacks.push_back({j, out, idx});
        }
    /* under the panel: the program's window and keys, SETTINGS, PHONE */
    auto *win = add<Window>(*this);
    win->setBounds(760, 814, 400, 54);
    auto *pv = add<TextKey>(juce::String::fromUTF8("\xe2\x97\x80"), [this] { stepProgram(-1); });
    pv->setBounds(716, 821, 40, 40);
    pv->tipLabel = "PROGRAM DOWN";
    auto *nx = add<TextKey>(juce::String::fromUTF8("\xe2\x96\xb6"), [this] { stepProgram(1); });
    nx->setBounds(1164, 821, 40, 40);
    nx->tipLabel = "PROGRAM UP";
    auto *sv = add<TextKey>("SAVE", [this] { writeDialog(); });
    sv->setBounds(1212, 821, 66, 40);
    auto *st = add<TextKey>("SETTINGS", [] {});
    st->setBounds(1286, 821, 100, 40);
    st->onClick = [this, st] { settingsMenu(localAreaToGlobal(st->getBounds())); };
    auto *ph = add<TextKey>("PHONE", [] {});
    ph->setBounds(1394, 821, 80, 40);
    ph->onClick = [this, ph] { proc.remote.showPanel(*this, ph->getBounds()); };
    phoneR = ph->getBounds().toFloat();
}

/* ----------------------------------------------------------------------------- the picture --- */
namespace
{
/* the layout's own check (HOLZWEG_LAYCHECK): every scale ring, legend, tab and line of the panel noted as it is
 * drawn, then measured against each other, so that nothing touches (a tick on a line, a tab on a scale) */
namespace lay {
struct Ring { juce::Point<float> c; float r, span; };
struct Box { juce::Rectangle<float> r; juce::String name; bool tab; };
struct Rec { std::vector<Ring> rings; std::vector<Box> boxes; std::vector<juce::Line<float>> lines; };
Rec *rec = nullptr;
void line(juce::Graphics &g, float x1, float y1, float x2, float y2, float lw)
{
    g.drawLine(x1, y1, x2, y2, lw);
    if (rec) rec->lines.push_back({x1, y1, x2, y2});
}
float distTo(juce::Rectangle<float> r, juce::Point<float> p, juce::Point<float> *near = nullptr)
{
    juce::Point<float> q(juce::jlimit(r.getX(), r.getRight(), p.x), juce::jlimit(r.getY(), r.getBottom(), p.y));
    if (near) *near = q;
    return p.getDistanceFrom(q);
}
bool hits(juce::Line<float> l, juce::Rectangle<float> r)
{
    for (int i = 0; i <= 40; i++)
        if (r.contains(l.getPointAlongLineProportionally((float)i / 40.0f))) return true;
    return false;
}
int report(const Rec &R)
{
    int bad = 0;
    auto say = [&](const juce::String &m) { std::fprintf(stderr, "LAYOUT: %s\n", m.toRawUTF8()); bad++; };
    auto where = [](juce::Point<float> c) { return "(" + juce::String((int)c.x) + "," + juce::String((int)c.y) + ")"; };
    for (auto &k : R.rings) {
        for (auto &l : R.lines) {
            juce::Point<float> q;
            float d = l.getDistanceFromPoint(k.c, q);
            if (d < k.r + 1.0f + 8.0f) say("scale " + where(k.c) + " r" + juce::String(k.r, 0) + " is " + juce::String(d - k.r - 1.0f, 1) + " from a line");
        }
        for (auto &b : R.boxes) {
            juce::Point<float> q;
            float d = distTo(b.r, k.c, &q);
            float ang = std::atan2(q.x - k.c.x, -(q.y - k.c.y)) * 180.0f / 3.14159f;
            if (std::fabs(ang) > k.span + 8.0f && !b.tab) continue;    /* (in the scale's open bottom: its own name) */
            if (d < k.r + (b.tab ? 8.0f : 3.0f)) say("scale " + where(k.c) + " touches '" + b.name + "' (" + juce::String(d - k.r, 1) + ")");
        }
        for (auto &o : R.rings)
            if (&o < &k && o.r > 4.0f && k.r > 4.0f && o.c.getDistanceFrom(k.c) < o.r + k.r + 6.0f)
                say("scales " + where(k.c) + " and " + where(o.c) + " too close");
    }
    for (auto &b : R.boxes) {
        if (!b.tab)
            for (auto &l : R.lines)
                if (hits(l, b.r.expanded(4.0f))) say("'" + b.name + "' " + where(b.r.getCentre()) + " on a line");
        for (auto &o : R.boxes)
            if (&o < &b && o.r.expanded(1.0f).intersects(b.r)) say("'" + b.name + "' and '" + o.name + "' overlap");
    }
    return bad;
}
} // namespace lay
void legend(juce::Graphics &g, const juce::String &t, float cx, float y, float size = 13.0f, float w = 120.0f,
            juce::Justification j = juce::Justification::centred)
{
    g.setColour(col::legend);
    g.setFont(font(Face::label, size * LG));
    g.drawFittedText(t, juce::Rectangle<float>(cx - w * 0.5f, y, w, size * 1.4f).toNearestInt(), j, 1, 0.82f);
    if (lay::rec) {
        float tw = juce::jmin(w, textWidth(font(Face::label, size * LG), t)), x = cx - w * 0.5f;
        if (j.testFlags(juce::Justification::horizontallyCentred)) x = cx - tw * 0.5f;
        else if (j.testFlags(juce::Justification::right)) x = cx + w * 0.5f - tw;
        lay::rec->boxes.push_back({{x, y + size * 0.2f, tw, size * 1.0f}, t, false});
    }
}
/* the scale round a knob: fine ticks over its sweep, a dot at its start (at the top for the ones with a middle) */
void scale(juce::Graphics &g, float x, float y, float capD, bool bipolar, float span = 150.0f, int n = 31)
{
    const float r0 = capD * 0.5f + 3.0f, r1 = capD * 0.5f + 9.0f;
    g.setColour(col::legend.withAlpha(0.86f));
    for (int i = 0; i < n; i++) {
        float a = deg(-span + 2.0f * span * (float)i / (float)(n - 1));
        bool lng = i == 0 || i == n - 1 || (bipolar && i == n / 2);
        float rr = lng ? r1 + 3.0f : r1;
        g.drawLine(x + r0 * std::sin(a), y - r0 * std::cos(a), x + rr * std::sin(a), y - rr * std::cos(a), 1.15f);
    }
    if (lay::rec && n > 2) lay::rec->rings.push_back({{x, y}, r1 + 3.6f, span});
}
/* two small names by a scale's open ends (left and right, outside the ticks) */
void endNames(juce::Graphics &g, float x, float y, float capD, const juce::String &l, const juce::String &r, float size)
{
    const float rr = capD * 0.5f + 12.6f + 15.0f, cx = 0.707f * rr, cy = 0.707f * rr;
    legend(g, l, x - cx, y + cy - 0.7f * size, size, 34);
    legend(g, r, x + cx, y + cy - 0.7f * size, size, 34);
}
/* the small waveform pictures */
void glyph(juce::Graphics &g, int kind, juce::Point<float> c, float s)
{
    juce::Path p;
    const float w = s, h = s * 0.62f, x0 = c.x - w * 0.5f, y0 = c.y - h * 0.5f;
    if (lay::rec) lay::rec->boxes.push_back({{x0, y0, w, h}, "glyph " + juce::String(kind), false});
    switch (kind) {
    case 0:   /* sine */
        for (int i = 0; i <= 20; i++) {
            float t = (float)i / 20.0f;
            juce::Point<float> q(x0 + w * t, c.y - h * 0.5f * std::sin(t * 2.0f * PI));
            if (i == 0) p.startNewSubPath(q); else p.lineTo(q);
        }
        break;
    case 1: p.startNewSubPath(x0, y0 + h); p.lineTo(c.x, y0); p.lineTo(x0 + w, y0 + h); break;   /* triangle */
    case 2: p.startNewSubPath(x0, y0 + h); p.lineTo(x0 + w * 0.2f, y0 + h); p.lineTo(x0 + w * 0.2f, y0); p.lineTo(x0 + w * 0.6f, y0);
            p.lineTo(x0 + w * 0.6f, y0 + h); p.lineTo(x0 + w, y0 + h); p.lineTo(x0 + w, y0); break;    /* square */
    case 3: p.startNewSubPath(x0, y0 + h); p.lineTo(x0 + w, y0); p.lineTo(x0 + w, y0 + h); break;     /* saw */
    case 4: {   /* noise */
        juce::Random r(5);
        for (int i = 0; i < 9; i++) {
            float hh = h * (0.3f + 0.7f * r.nextFloat());
            p.startNewSubPath(x0 + w * (float)i / 8.0f, c.y - hh * 0.5f);
            p.lineTo(x0 + w * (float)i / 8.0f, c.y + hh * 0.5f);
        }
        break;
    }
    case 5: p.startNewSubPath(x0, y0); p.lineTo(x0 + w * 0.5f, y0 + h); p.lineTo(x0 + w, y0); p.lineTo(x0 + w, y0 + h); break;   /* saw down */
    default: break;
    }
    g.setColour(col::legend);
    g.strokePath(p, juce::PathStrokeType(1.5f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
}
/* a section's tab on a frame line: a pale pill with the name in dark italic */
void tab(juce::Graphics &g, const juce::String &t, float cx, float y, float w = 50.0f)
{
    auto r = juce::Rectangle<float>(w, 20.0f).withCentre({cx, y});
    g.setColour(col::line);
    g.fillRoundedRectangle(r, 6.0f);
    if (lay::rec) lay::rec->boxes.push_back({r, "tab " + t, true});
    g.setColour(col::ink);
    g.setFont(font(Face::label, 14.0f * LG).italicised());
    g.drawText(t, r, juce::Justification::centred);
}
void pill(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r)
{
    g.setColour(col::line);
    g.fillRoundedRectangle(r, r.getHeight() * 0.5f);
    if (lay::rec) lay::rec->boxes.push_back({r, "pill " + t, false});
    g.setColour(col::ink);
    g.setFont(font(Face::label, 12.5f * LG));
    g.drawText(t, r, juce::Justification::centred);
}
} // namespace

namespace
{
/* a knob's printed scale and its name above it; ends: the names at its open ends */
void knobPrint(juce::Graphics &g, float x, float y, bool big, bool bipolar, const juce::String &name, const juce::String &l = {},
               const juce::String &r = {}, float nameSize = 0.0f)
{
    const float d = big ? DB : DS;
    scale(g, x, y, d, bipolar, 150.0f, big ? 31 : 21);
    const float ns = nameSize > 0.0f ? nameSize : (big ? 15.0f : 12.5f);
    legend(g, name, x, y - d * 0.5f - 13.0f - ns * 1.55f, ns, big ? 170.0f : 112.0f);
    if (l.isNotEmpty() || r.isNotEmpty()) {
        /* the names at the scale's open ends: outside the ticks, wide enough for 1.3kHz */
        const float sz = big ? 11.5f : 10.5f, rr = d * 0.5f + 12.6f + 19.0f, cx = 0.74f * rr, cy = 0.68f * rr;
        if (l.isNotEmpty()) legend(g, l, x - cx - 4.0f, y + cy - 0.7f * sz, sz, 46);
        if (r.isNotEmpty()) legend(g, r, x + cx + 4.0f, y + cy - 0.7f * sz, sz, 46);
    }
}
/* a frame with its title tab in the top line (gaps: x ranges where the line is left out, for a switch across it) */
void frame(juce::Graphics &g, juce::Rectangle<float> r, const juce::String &title, std::vector<juce::Range<float>> gapsTop = {},
           std::vector<juce::Range<float>> gapsBottom = {})
{
    const float lw = 2.0f, rad = 10.0f;
    g.setColour(col::line);
    auto hline = [&](float y, const std::vector<juce::Range<float>> &gaps) {
        float x = r.getX() + rad;
        std::vector<juce::Range<float>> gs = gaps;
        std::sort(gs.begin(), gs.end(), [](auto a, auto b) { return a.getStart() < b.getStart(); });
        for (auto gp : gs) {
            lay::line(g, x, y, gp.getStart(), y, lw);
            x = gp.getEnd();
        }
        lay::line(g, x, y, r.getRight() - rad, y, lw);
    };
    hline(r.getY(), gapsTop);
    hline(r.getBottom(), gapsBottom);
    lay::line(g, r.getX(), r.getY() + rad, r.getX(), r.getBottom() - rad, lw);
    lay::line(g, r.getRight(), r.getY() + rad, r.getRight(), r.getBottom() - rad, lw);
    juce::Path c;
    const float x0 = r.getX(), y0 = r.getY(), x1 = r.getRight(), y1 = r.getBottom();
    c.startNewSubPath(x0, y0 + rad); c.quadraticTo(x0, y0, x0 + rad, y0);
    c.startNewSubPath(x1 - rad, y0); c.quadraticTo(x1, y0, x1, y0 + rad);
    c.startNewSubPath(x0, y1 - rad); c.quadraticTo(x0, y1, x0 + rad, y1);
    c.startNewSubPath(x1 - rad, y1); c.quadraticTo(x1, y1, x1, y1 - rad);
    g.strokePath(c, juce::PathStrokeType(lw));
    if (title.isNotEmpty()) {
        auto f = font(Face::title, 17.0f);
        const float tw = textWidth(f, title) + 18.0f;
        auto tr = juce::Rectangle<float>(r.getX() + 18.0f, r.getY() - 11.0f, tw, 22.0f);
        g.setColour(col::chassis);
        g.fillRect(tr);
        g.setColour(col::legend);
        g.setFont(f);
        g.drawText(title, tr, juce::Justification::centred);
        if (lay::rec) lay::rec->boxes.push_back({tr, "tab " + title, true});
        szoom::record(r, tr);
    }
}
/* a patch point's name: inputs printed light on the coat, outputs dark in a light box (as on the instrument) */
void jackName(juce::Graphics &g, const juce::String &t, float cx, float y, bool out)
{
    auto f = font(Face::label, 11.5f * LG);
    const float w = 76.0f;
    auto r = juce::Rectangle<float>(cx - w * 0.5f, y, w, 15.0f);
    if (out) {
        float tw = juce::jmin(w, textWidth(f, t) + 8.0f);
        auto b = r.withSizeKeepingCentre(tw, 15.0f);
        g.setColour(col::legend.withAlpha(0.92f));
        g.fillRoundedRectangle(b, 2.0f);
        g.setColour(col::ink);
        g.setFont(f);
        g.drawFittedText(t, b.toNearestInt(), juce::Justification::centred, 1, 0.8f);
        if (lay::rec) lay::rec->boxes.push_back({b, t, false});
    } else
        legend(g, t, cx, y - 1.0f, 11.5f, w);
}
} // namespace

void Panel::paintBackground(juce::Graphics &g, float sc)
{
    using namespace juce;
    auto face = Rectangle<float>(0, 0, (float)W, (float)H);
    drawPanelFace(g, face.withTrimmedLeft(CHEEK).withTrimmedRight(CHEEK), sc);
    lay::Rec rec;
    static const bool check = std::getenv("HOLZWEG_LAYCHECK") != nullptr;
    if (check) lay::rec = &rec;
    /* the oscillators and the mixer */
    frame(g, {OSC0, TOP0, OSC1 - OSC0, TOP1 - TOP0}, "OSCILLATORS");
    knobPrint(g, 165, RY1, true, false, "VCO FREQUENCY", "20Hz", "5kHz");
    knobPrint(g, 300, RY1, false, true, "EG1 AMT", "(-)", "(+)");
    knobPrint(g, 400, RY1, false, false, "SEQ1 AMT", "", "QTZ");
    knobPrint(g, 350, 268, false, false, juce::String::fromUTF8("MOD\xe2\x86\x92VCO FM AMT"));
    knobPrint(g, 165, RY2, true, false, "MOD VCO FREQUENCY", "LO", "1.3kHz");
    knobPrint(g, 300, RY2, false, true, "EG1 AMT", "(-)", "(+)");
    knobPrint(g, 400, RY2, false, false, "SEQ2 AMT", "", "QTZ");
    lay::line(g, 466, TOP0 + 30, 466, TOP1 - 30, 1.2f);
    knobPrint(g, 530, 140, false, false, "VCO LVL");
    knobPrint(g, 530, 268, false, false, "RING MOD LVL");
    knobPrint(g, 530, 396, false, false, "MOD VCO LVL");
    knobPrint(g, 655, 200, false, false, "NOISE LVL");
    knobPrint(g, 655, 336, false, false, "NOISE TONE", "DARK", "BRIGHT");
    legend(g, "MIXER", 592, 448, 13.0f, 80);
    /* the folder, the filter, ORDER (the switch across both frames, their lines left out for it) */
    frame(g, {VW0, TOP0, VW1 - VW0, VWB - TOP0}, "WAVEFOLDER", {}, {{XORD - 26, XORD + 26}});
    knobPrint(g, C1, RY1, true, false, "VCW FOLD");
    knobPrint(g, C2, RY1, false, true, "EG1 / CV AMT", "(-)", "(+)");
    knobPrint(g, C3, RY1, false, false, "SEQ1 AMT");
    knobPrint(g, C4, RY1, true, true, "VCW BIAS", "(-)", "(+)");
    frame(g, {VF0, VFT, VF1 - VF0, TOP1 - VFT}, "FILTER", {{XORD - 26, XORD + 26}});
    knobPrint(g, C1, RY2, true, false, "VCF CUTOFF", "20Hz", "20kHz");
    knobPrint(g, C2, RY2, false, true, "EG1 / CV AMT", "(-)", "(+)");
    knobPrint(g, C3, RY2, false, false, "SEQ2 AMT");
    knobPrint(g, C4, RY2, true, false, "RESONANCE");
    knobPrint(g, C5, RY2, true, false, "FILTER MODE", "LP", "BP");
    legend(g, "ORDER", XORD, 196, 12.0f, 60);
    legend(g, juce::String::fromUTF8("W\xe2\x86\x92" "F"), XORD + 42, 230, 11.0f, 36);
    legend(g, "PAR", XORD + 42, 250, 11.0f, 36);
    legend(g, juce::String::fromUTF8("F\xe2\x86\x92W"), XORD + 42, 270, 11.0f, 36);
    frame(g, {BL0, TOP0, BL1 - BL0, VWB - TOP0}, "");
    knobPrint(g, XBLEND, RY1, true, false, "BLEND", "VCW", "VCF");
    knobPrint(g, XVOL, RY1, true, false, "VOLUME");
    knobPrint(g, XUMIX, RY2, true, false, "U MIX 1 LVL");
    /* the sequencers */
    frame(g, {SQ0, BOT0, SQ1 - SQ0, BOT1 - BOT0}, "DUAL SEQUENCER");
    legend(g, "TRIGGER", 118, 548, 12.5f, 90);
    legend(g, "RUN / STOP", 118, 688, 12.5f, 100);
    knobPrint(g, 268, 668, true, false, "TEMPO");
    legend(g, "(HOLD TO SAVE)", BX[0], 526, 10.0f, 84);
    legend(g, juce::String::fromUTF8("\xe2\x86\x90  (QTZ SCALE)  \xe2\x86\x92"), (BX[1] + BX[3]) * 0.5f, 526, 10.0f, 200);
    const char *k1[4] = {"BUFFER", "LENGTH", "BIT SHIFT", "BIT FLIP"}, *k3[4] = {"ADVANCE", "LENGTH", "BIT SHIFT", "BIT FLIP"};
    for (int i = 0; i < 4; i++) {
        legend(g, k1[i], BX[i], BYR[0] - 40, 11.5f, 78);
        legend(g, k3[i], BX[i], BYR[2] - 40, 11.5f, 78);
    }
    legend(g, "RESET", BX[0], BYR[1] - 40, 11.5f, 78);
    legend(g, "CHAIN SEQ", BX[1], BYR[1] - 40, 11.5f, 78);
    lay::line(g, 694, BOT0 + 24, 694, BOT1 - 24, 1.2f);
    knobPrint(g, XCOR, LEDY1, false, false, "CORRUPT");
    knobPrint(g, XCOR, LEDY2, false, false, "CORRUPT");
    legend(g, "SEQ1", 795, LEDY1 - 8, 12.0f, 40);
    legend(g, "SEQ2", 795, LEDY2 - 8, 12.0f, 40);
    legend(g, "BITS", LEDX0 + LEDDX * 3.5f, 530, 14.0f, 80);
    for (int i = 0; i < 8; i++) legend(g, String(i + 1), LEDX0 + LEDDX * (float)i, (LEDY1 + LEDY2) * 0.5f - 9.0f, 12.0f, 24);
    knobPrint(g, XRANGE, LEDY1, false, false, "SEQ1 CV RANGE", {}, {}, 11.0f);
    knobPrint(g, XRANGE, LEDY2, false, false, "SEQ2 CV RANGE", {}, {}, 11.0f);
    /* the envelopes */
    frame(g, {EG0, BOT0, BL1 - EG0, BOT1 - BOT0}, "ENVELOPES");
    knobPrint(g, 1345, 668, true, false, "EG TRIG MIX", "SEQ1", "SEQ2");
    knobPrint(g, 1458, 596, false, false, "EG1 DECAY", {}, {}, 11.5f);
    knobPrint(g, 1458, 744, false, false, "EG2 (VCA) DECAY", {}, {}, 11.0f);
    /* the patch bay */
    frame(g, {PB0, TOP0, PB1 - PB0, BOT1 - TOP0}, "");
    {
        auto f = font(Face::title, 17.0f);
        g.setFont(f);
        g.setColour(col::legend);
        float cx = (PB0 + PB1) * 0.5f, w1 = textWidth(f, "IN / "), w2 = textWidth(f, "OUT") + 10.0f;
        float x = cx - (w1 + w2) * 0.5f;
        g.drawText("IN / ", Rectangle<float>(x, 52, w1, 22), Justification::centredLeft);
        g.fillRoundedRectangle(Rectangle<float>(x + w1, 53, w2, 20), 2.0f);
        g.setColour(col::ink);
        g.drawText("OUT", Rectangle<float>(x + w1, 53, w2, 20), Justification::centred);
        szoom::record(Rectangle<float>(PB0, TOP0, PB1 - PB0, BOT1 - TOP0), Rectangle<float>(x, 52, w1 + w2, 22));
    }
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 4; c++) {
            const int gi = GRID[r][c];
            const bool out = gi < 0;
            jackName(g, out ? OUT_NAME[-1 - gi] : IN_NAME[gi], PBX[c], PBY0 + PBDY * (float)r - 42.0f, out);
        }
    /* the name, under the panel */
    {
        auto f = font(Face::title, 40.0f);
        g.setFont(f);
        g.setColour(col::legend);
        const float x = 72.0f, y = 818.0f;
        g.drawText("HOLZWEG", Rectangle<float>(x, y, 260, 48), Justification::centredLeft);
        float w = textWidth(f, "HOLZWEG");
        g.fillRect(Rectangle<float>(x + w + 14.0f, y + 8.0f, 2.0f, 32.0f));
        g.setFont(font(Face::label, 14.5f));
        g.drawText("PARALLEL GENERATIVE", Rectangle<float>(x + w + 26.0f, y + 6.0f, 300, 18), Justification::centredLeft);
        g.drawText("SYNTHESIZER", Rectangle<float>(x + w + 26.0f, y + 24.0f, 300, 18), Justification::centredLeft);
    }
    /* the maker's tag: a worn sticker bottom right */
    {
        Graphics::ScopedSaveState ss(g);
        g.addTransform(AffineTransform::rotation(-0.016f, 1700, (float)H - 40));
        drawTag(g, Rectangle<float>(1620, (float)H - 60, 170, 40), col::legend.withAlpha(0.92f), RectanglePlacement::centred);
    }
    for (Point<float> s : {Point<float>(CHEEK + 16, 18), Point<float>((float)W - CHEEK - 16, 18), Point<float>(CHEEK + 16, (float)H - 18),
                           Point<float>((float)W - CHEEK - 16, (float)H - 18), Point<float>(746, 18), Point<float>(1514, 18)})
        drawScrew(g, s, 5.0f);
    drawPanelEdge(g, face.withTrimmedLeft(CHEEK).withTrimmedRight(CHEEK));
    /* a few years of use: dust and smudges between the controls, never on them */
    std::vector<Rectangle<float>> keepOut, knobs;
    for (auto *c : getChildren())
        if (c->isVisible()) {
            if (auto *k = dynamic_cast<Knob *>(c)) knobs.push_back(k->cap() + k->getPosition().toFloat());
            else keepOut.push_back(c->getBounds().toFloat());
        }
    if (check) {
        lay::rec = nullptr;
        std::fprintf(stderr, "LAYOUT: %d problems\n", lay::report(rec));
    }
    rvart::wear(g, face.withTrimmedLeft(CHEEK).withTrimmedRight(CHEEK), 1.0f / sc, {{C1, RY2}, {268, 668}, {C1, RY1}, {XBLEND, RY1}, {165, RY1}}, keepOut, knobs);
    /* the walnut cheeks */
    drawWood(g, Rectangle<float>(0, 0, CHEEK, (float)H), 11);
    drawWood(g, Rectangle<float>((float)W - CHEEK, 0, CHEEK, (float)H), 23);
}

void Panel::paint(juce::Graphics &g)
{
    float sc = g.getInternalContext().getPhysicalPixelScaleFactor();
    float full = sharp.full(sc);
    if (sharp.remake(background, backgroundScale, full)) {
        backgroundScale = full;
        background = juce::Image(juce::Image::RGB, juce::jmax(1, (int)std::ceil(W * full)), juce::jmax(1, (int)std::ceil(H * full)), true);
        juce::Graphics bg(background);
        bg.addTransform(juce::AffineTransform::scale(full));
        paintBackground(bg, full);
    }
    g.drawImage(background, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    sharp.draw(g, sc, backgroundScale, [this](juce::Graphics &zg, float d) { paintBackground(zg, d); });
}

void Panel::paintOverChildren(juce::Graphics &g)
{
    auto cab = proc.cables();
    int n = 0;
    for (auto &c : cab)
        if (c.out >= 0 && c.in >= 0) {
            auto a = jackCentre(true, c.out), b = jackCentre(false, c.in);
            paintCable(g, a, b, juce::Colour(CABLE_COL[(c.out * 3 + c.in) % 8]), c.in, true, true);
            n++;
        }
    if (dragOut >= 0)
        paintCable(g, jackCentre(true, dragOut), dragAt, juce::Colour(CABLE_COL[(dragOut * 5) % 8]), 1, true, true);
    else if (dragIn >= 0)
        paintCable(g, dragAt, jackCentre(false, dragIn), juce::Colour(CABLE_COL[(dragIn * 5) % 8]), 1, true, true);
}

void Panel::timerCallback()
{
    for (auto *l : live)
        l->poll();
    for (int s = 0; s < 2; s++) {
        int w = proc.lenWant[s].exchange(-1);
        if (w > 0) {
            proc.setValue(s ? P_LEN2 : P_LEN1, w);
            showOverlay(2 + s);
        }
    }
    auto cab = proc.cables();
    bool same = cab.size() == cablesShown.size();
    for (size_t i = 0; same && i < cab.size(); i++) same = cab[i].out == cablesShown[i].out && cab[i].in == cablesShown[i].in;
    if (!same) {
        cablesShown = cab;
        repaint();
    }
    if (int i = watch.poll(proc); i >= 0 && isShowing()) {
        auto *moved = proc.getParameters()[i];
        for (int p = 0; p < NPARAM; p++)
            if (proc.param(p) == moved) { touch(p); break; }
    }
}

std::vector<szoom::Section> Panel::zoomSections()
{
    auto v = szoom::collect([this](juce::Graphics &g) { paintBackground(g, 1.0f); });
    return v;
}

/* ============================================================================== the editor === */
HolzwegEditor::HolzwegEditor(HolzwegProcessor &p) : AudioProcessorEditor(&p), proc(p), panel(p)
{
    addAndMakeVisible(panel);
    panel.setBounds(0, 0, HolzwegPanel::W, HolzwegPanel::H);
    zoom.setSections(swtd::HelpSettings::zoom() ? panel.zoomSections() : std::vector<szoom::Section>());
    const double W = HolzwegPanel::W, H = HolzwegPanel::H;
    auto area = juce::Rectangle<int>(0, 0, 1920, 1080);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        area = d->userArea;
    double fit = juce::jmin((area.getWidth() - 40) / W, (area.getHeight() - 90) / H);
    fit = juce::jlimit(0.3, 1.6, fit);
    /* the first time: at most 100 % and about 70 % of the screen (a host's own frame round it); after that as it was
       left, never larger than the screen */
    double first = juce::jmin(1.0, 0.70 * area.getWidth() / W, 0.70 * area.getHeight() / H);
    const double keptScale = (double)proc.uiScale.load();
    const bool keptSet = proc.uiScaleSet;
    setResizable(true, true);
    setResizeLimits((int)(W * 0.3), (int)(H * 0.3), (int)(W * juce::jmax(0.5, fit)), (int)(H * juce::jmax(0.5, fit)));
    getConstrainer()->setFixedAspectRatio(W / H);
    double s = keptSet ? keptScale : winsize::last("HOLZWEG", first);
    s = juce::jlimit(0.3, fit, s);
    sized = true;
    setSize((int)std::lround(W * s), (int)std::lround(H * s));
    help.withManual(kManual, juce::String::fromUTF8("HOLZWEG"));
    help.withZoom();
    help.onChange = [this] { zoom.setSections(swtd::HelpSettings::zoom() ? panel.zoomSections() : std::vector<szoom::Section>()); };
    addAndMakeVisible(help);
    placeHelp();
    swtd::fitToScreen(*this);
    tips.setFinder([](juce::Component &c, juce::Point<int>) -> swtd::Found {
        if (auto *k = dynamic_cast<Knob *>(&c)) return k->tip();
        if (auto *k = dynamic_cast<Slide *>(&c)) return k->tip();
        if (auto *k = dynamic_cast<Cap *>(&c)) return k->tip();
        if (auto *k = dynamic_cast<Window *>(&c)) return k->tip();
        if (auto *k = dynamic_cast<TextKey *>(&c)) return k->tip();
        if (auto *k = dynamic_cast<BitLed *>(&c)) return k->tip();
        if (auto *k = dynamic_cast<PatchJack *>(&c)) return k->tip();
        return {};
    });
    if (welcome::pending("HOLZWEG")) {
        welcome::Card::Info wi;
        wi.plugin = "HOLZWEG";
        wi.title = "HOLZWEG";
        wi.glow = rvui::col::accent;
        for (int i = 1; i < hw::NFACTORY && i <= 3; i++) {
            juce::String n(hw::FACTORY[i].name);
            wi.signature.add(n.startsWith("SIG ") ? n.substring(4) : n);
        }
        welcomeCard = std::make_unique<welcome::Card>(wi);
        welcomeCard->onClose = [sp = juce::Component::SafePointer<HolzwegEditor>(this)] {
            if (sp != nullptr) sp->welcomeCard.reset();
        };
        addAndMakeVisible(*welcomeCard);
        welcomeCard->setBounds(getLocalBounds());
    }
}

HolzwegEditor::~HolzwegEditor()
{
    mknob::release();
    if (sized && getWidth() > 0) {
        double s = (double)getWidth() / (double)HolzwegPanel::W;
        proc.uiScale = (float)s;
        proc.uiScaleSet = true;
        winsize::remember("HOLZWEG", s);
    }
}

void HolzwegEditor::placeHelp()
{
    /* (under the panel, right of PHONE) */
    help.placeBesidePhone(panel.phoneArea(), (float)HolzwegPanel::W, (float)HolzwegPanel::H);
}

void HolzwegEditor::resized()
{
    const float s = (float)getWidth() / (float)HolzwegPanel::W;
    if (welcomeCard != nullptr)
        welcomeCard->setBounds(getLocalBounds());
    placeHelp();
    zoom.resized();
    if (!sized)
        return;
    proc.uiScale = s;
    proc.uiScaleSet = true;
    winsize::remember("HOLZWEG", (double)s);
}
