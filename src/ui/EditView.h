/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HOLZWEG) */
/* The EDIT view: the two shift-register sequences cell by cell, for a mouse in a DAW.
 *  - SEQ 1, SEQ 2: per cell its gate (the bit), its voltage as a bar to drag with the note it plays (through CV
 *    RANGE and the quantizer), LOCK (CORRUPT leaves the cell alone), its chance (a trigger it may skip) and its
 *    ratchets (1x..4x within the step); the play head lit, the write head marked. Per sequence LENGTH, CORRUPT,
 *    RANGE, FLIP, SHIFT.
 *  - on top: RUN, RESET, CHAIN, the scale, SNAPSHOT (keeps the sequences in the BUFFER) and RECALL.
 *  - MODULATION: every amount that sends the envelope or a sequence somewhere, in one row.
 *  - ENVELOPES: both decays as curves, drag their ends; EG TRIG MIX.
 *  - CABLES: what is patched on the panel.
 * Drag up/down (Shift: fine), the wheel works too, double click: back to the default. */
#pragma once
#include "../PluginProcessor.h"

namespace hwui
{
class EditView : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 2104, H = 790;
    explicit EditView(HolzwegProcessor &p) : proc(p) { setOpaque(true); }
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void visibilityChanged() override
    {
        if (isVisible()) { startTimerHz(30); shownSig = 0; repaint(); }
        else { stopTimer(); img = {}; }
    }

    enum What { H_NONE, H_RUN, H_RESET, H_CHAIN, H_QUANT, H_SNAP, H_RECALL,
                H_LEN, H_CORRUPT, H_RANGE, H_FLIP, H_SHIFT,
                H_GATE, H_CV, H_LOCK, H_RAT, H_CHANCE, H_MOD, H_EG, H_TRIGMIX };
    struct Where {
        What what = H_NONE;
        int a = 0, b = 0;
    };
    Where at(juce::Point<float> q) const;
    static juce::Rectangle<float> rect(What w, int a = 0, int b = 0);
    static std::vector<std::pair<juce::Rectangle<float>, juce::String>> layout();
    int renders = 0;                         /* (how often the picture was drawn anew: the snapshot tool checks it) */

private:
    /* the view is drawn into a picture and only drawn again when something it shows changed (checked 30 times a
       second): a drag, the hover, a head moving - many mouse moves between two checks cost one picture */
    void timerCallback() override
    {
        if (signature() != shownSig) repaint();
    }
    uint64_t signature() const;
    void render(juce::Graphics &);
    void dragTo(int p, int v);
    void cellTo(int what, int s, int c, int v);
    juce::Image img;
    float imgScale = 0.0f;
    uint64_t shownSig = 0;
    int paramOf(const Where &w) const;
    HolzwegProcessor &proc;
    double flash = 0.0;              /* (SNAPSHOT lights a moment) */
    struct Drag {
        Where w;
        int start = 0;
        float x0 = 0.0f, y0 = 0.0f;
        bool on = false;
    } drag;
};
} // namespace hwui
