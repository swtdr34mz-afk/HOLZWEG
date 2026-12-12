/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HOLZWEG) */
#include "Params.h"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace hw
{
static const char *const ONOFF[] = {"Off", "On"};
static const char *const POLAR[] = {"Bipolar", "Unipolar"};
static const char *const ROOMS[] = {"Room", "Hall", "Space"};
static const char *const TONES[] = {"Dark", "Warm", "Bright"};
static const char *const RECALL[] = {"Reset", "Reset + Recall"};
const char *const SCALE_NAME[NSCALE] = {"Unquantized", "Chromatic", "Major", "Pentatonic", "Melodic Minor",
                                        "Harmonic Minor", "Diminished 6th", "Whole Tone", "Hirajoshi", "7 Sus 4",
                                        "Major 7th", "Major 13th", "Minor 7th", "Minor 11th", "Hang Drum", "Quads"};
const char *const ORDER_NAME[NORDER] = {"Parallel", "VCW > VCF", "VCF > VCW"};
const char *const CLOCK_NAME[NCLOCK] = {"Internal", "Host 1/4", "Host 1/8", "Host 1/16", "Host 1/32", "Host 1/8T", "Host 1/16T"};
const char *const OUT_NAME[NOUT] = {"VCA", "M VCO", "NOISE", "MIXER", "EG1", "EG2", "U MIX 1+2", "SEQ1 CV", "SEQ1 TRIG",
                                    "SEQ2 CV", "SEQ2 TRIG", "CLOCK"};
const char *const IN_NAME[NIN] = {"VCO 1V/OCT", "M VCO SYNC", "M VCO 1V/OCT", "BLEND", "VCW IN", "FOLD", "VCW VCA CV",
                                  "VCF IN", "CUTOFF", "VCF VCA CV", "U MIX 1 (RING)", "U MIX 2", "EG2 TRIG", "CLOCK 1",
                                  "BIT FLIP 1", "CLOCK 2", "BIT FLIP 2", "MIDI", "TRIGGER", "RESET"};

#define KN(id, nm, def) {id, nm, 0, 1000, def, K_KNOB, nullptr}
#define BI(id, nm, def) {id, nm, -500, 500, def, K_BIPOLAR, nullptr}
#define CH(id, nm, n, def, list) {id, nm, 0, (n) - 1, def, K_CHOICE, list}
#define OO(id, nm, def) {id, nm, 0, 1, def, K_ONOFF, ONOFF}

const ParamDef PARAMS[NPARAM] = {
    KN("vco_freq", "VCO Frequency", 420), BI("vco_eg1", "VCO EG1 Amt", 0), KN("vco_seq1", "VCO SEQ1 Amt", 1000),
    KN("mod_freq", "MOD VCO Frequency", 300), BI("mod_eg1", "MOD VCO EG1 Amt", 0), KN("mod_seq2", "MOD VCO SEQ2 Amt", 0),
    KN("fm", "MOD > VCO FM Amt", 0),
    KN("vco_lvl", "VCO Level", 500), KN("ring_lvl", "Ring Mod Level", 0), KN("mod_lvl", "MOD VCO Level", 0),
    KN("noise_lvl", "Noise Level", 0), KN("noise_tone", "Noise Tone", 500),
    KN("fold", "VCW Fold", 0), BI("vcw_eg1", "VCW EG1/CV Amt", 0), KN("vcw_seq1", "VCW SEQ1 Amt", 0),
    BI("bias", "VCW Bias", 0),
    KN("cutoff", "VCF Cutoff", 620), BI("vcf_eg1", "VCF EG1/CV Amt", 0), KN("vcf_seq2", "VCF SEQ2 Amt", 0),
    KN("res", "Resonance", 150), KN("fmode", "Filter Mode", 0),
    KN("blend", "Blend", 1000), CH("order", "Order", NORDER, OR_PARALLEL, ORDER_NAME), KN("volume", "Volume", 700),
    KN("umix1", "U MIX 1 Level", 500),
    KN("trigmix", "EG Trig Mix", 0), KN("eg1_dec", "EG1 Decay", 350), KN("eg2_dec", "EG2 (VCA) Decay", 450),
    KN("tempo", "Tempo", 450), KN("corrupt1", "Corrupt 1", 0), KN("corrupt2", "Corrupt 2", 0),
    KN("range1", "SEQ1 CV Range", 0), KN("range2", "SEQ2 CV Range", 0),
    {"len1", "SEQ1 Length", 1, 8, 8, K_NUM, nullptr}, {"len2", "SEQ2 Length", 1, 8, 8, K_NUM, nullptr},
    OO("chain", "Chain Seq", 0), CH("quant", "Quantize", NSCALE, 2, SCALE_NAME), OO("run", "Run", 0),
    CH("clock", "Clock", NCLOCK, CK_INT, CLOCK_NAME), OO("kbd", "Keyboard Pitch", 1),
    CH("reset_recall", "Reset In", 2, 0, RECALL), CH("unipolar", "CV Out Polarity", 2, 0, POLAR),
    KN("space", "Space", 0),
    CH("space_room", "Space Room", 3, 1, ROOMS), CH("space_tone", "Space Tone", 3, 1, TONES),
};

void paramText(int p, int v, char *out, int n)
{
    if (p < 0 || p >= NPARAM) { std::snprintf(out, (size_t)n, "%d", v); return; }
    const ParamDef &d = PARAMS[p];
    switch (d.kind) {
    case K_CHOICE:
    case K_ONOFF: std::snprintf(out, (size_t)n, "%s", d.choice[v < d.lo ? d.lo : v > d.hi ? d.hi : v]); return;
    case K_NUM: std::snprintf(out, (size_t)n, "%d", v); return;
    case K_BIPOLAR: std::snprintf(out, (size_t)n, "%+.1f", v / 50.0); return;
    default: break;
    }
    /* the knobs with a unit */
    float x = v / 1000.0f;
    switch (p) {
    case P_VCO_FREQ: std::snprintf(out, (size_t)n, "%.0f Hz", 20.0 * std::pow(250.0, x)); return;
    case P_MOD_FREQ: std::snprintf(out, (size_t)n, x < 0.35f ? "%.2f Hz" : "%.0f Hz", 0.05 * std::pow(26000.0, x)); return;
    case P_CUTOFF: std::snprintf(out, (size_t)n, "%.0f Hz", 20.0 * std::pow(1000.0, x)); return;
    case P_EG1_DEC:
    case P_EG2_DEC: std::snprintf(out, (size_t)n, "%.0f ms", 10.0 * std::pow(600.0, x)); return;
    case P_TEMPO: std::snprintf(out, (size_t)n, "%.0f BPM", 15.0 * std::pow(40.0, x)); return;
    case P_VCO_SEQ1:
    case P_MOD_SEQ2:
        if (v >= 995) { std::snprintf(out, (size_t)n, "QTZ"); return; }
        break;
    default: break;
    }
    std::snprintf(out, (size_t)n, "%.1f", v / 100.0);
}

std::string tipName(int p) { return p >= 0 && p < NPARAM ? PARAMS[p].name : std::string(); }

void programInit(Program &p)
{
    p = Program{};
    std::snprintf(p.name, NAME_LEN, "Init Patch");
    for (int i = 0; i < NPARAM; i++) p.p[i] = (int16_t)PARAMS[i].def;
}
} // namespace hw
