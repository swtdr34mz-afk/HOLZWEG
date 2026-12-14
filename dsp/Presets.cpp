/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HOLZWEG) */
#include "Presets.h"
#include <cstdio>
#include <initializer_list>
#include <vector>

namespace hw
{
namespace
{
struct Set {
    int p, v;
};
struct Seq {
    uint8_t bits;
    int16_t cv[8];
};
Program make(const char *name, std::initializer_list<Set> sets, Seq s1, Seq s2, std::initializer_list<Cable> cables = {})
{
    Program p;
    programInit(p);
    std::snprintf(p.name, NAME_LEN, "%s", name);
    for (auto &s : sets) p.p[s.p] = (int16_t)s.v;
    p.seq.bits[0] = s1.bits;
    p.seq.bits[1] = s2.bits;
    for (int i = 0; i < 8; i++) {
        p.seq.cv[0][i] = s1.cv[i];
        p.seq.cv[1][i] = s2.cv[i];
    }
    p.buf = p.seq;
    int c = 0;
    for (auto &k : cables) p.cab[c++] = k;
    return p;
}
/* (bit 0 is step 1) */
std::vector<Program> build()
{
    std::vector<Program> v;
    /* the home base: a sine and a rhythm already in the sequencers - press RUN, turn SEQ1 CV RANGE; a touch of filter
       pluck and a little room, so the first note already breathes */
    v.push_back(make("Init Patch", {{P_VCF_EG1, 140}, {P_RES, 260}, {P_SPACE, 160}},
                     {0b01011011, {-120, 340, 80, 610, -420, 220, -260, 480}},
                     {0b10010101, {300, -500, 150, 700, -90, 420, -300, 60}}));
    /* SIGNATURE 1, the melody: a pentatonic line from SEQ1 that slowly loses its way (CORRUPT 1 just above zero),
       SEQ2 at five steps against it opening the filter and, by a cable, swinging BLEND between the folded and the
       filtered path - the same two bars never come back exactly */
    v.push_back(make("SIG Lost Trail",
                     {{P_VCO_FREQ, 460}, {P_VCO_SEQ1, 1000}, {P_RANGE1, 420}, {P_QUANT, 3}, {P_CORRUPT1, 170},
                      {P_VCO_LVL, 580}, {P_RING_LVL, 230}, {P_MOD_FREQ, 560}, {P_MOD_LVL, 0},
                      {P_FOLD, 200}, {P_VCW_EG1, 180}, {P_BIAS, 60},
                      {P_CUTOFF, 500}, {P_VCF_EG1, 230}, {P_VCF_SEQ2, 300}, {P_RES, 420}, {P_FMODE, 180},
                      {P_RANGE2, 450}, {P_LEN2, 5}, {P_BLEND, 620}, {P_TRIGMIX, 260},
                      {P_EG1_DEC, 330}, {P_EG2_DEC, 540}, {P_TEMPO, 440}, {P_VOLUME, 680}, {P_SPACE, 380}},
                     {0b10110101, {0, 420, -180, 610, 250, -330, 120, 800}},
                     {0b00011011, {-600, 380, 900, -200, 500, 0, 0, 0}},
                     {Cable{O_SEQ2CV, I_BLEND}}));
    /* SIGNATURE 2, the percussion: the sine as a kick (EG1 throws the pitch down), noise for skin, the folder for
       wood; SEQ2 (six steps) adds ghost hits through EG TRIG MIX, a little CORRUPT on SEQ2 keeps the groove alive */
    v.push_back(make("SIG Tree Knock",
                     {{P_VCO_FREQ, 160}, {P_VCO_EG1, 330}, {P_VCO_SEQ1, 1000}, {P_RANGE1, 180}, {P_QUANT, 3},
                      {P_VCO_LVL, 640}, {P_NOISE_LVL, 260}, {P_NOISE_TONE, 720}, {P_MOD_FREQ, 700}, {P_RING_LVL, 120},
                      {P_FOLD, 160}, {P_VCW_EG1, 200}, {P_BIAS, -80},
                      {P_CUTOFF, 640}, {P_VCF_EG1, 150}, {P_RES, 260},
                      {P_BLEND, 380}, {P_TRIGMIX, 480}, {P_EG1_DEC, 170}, {P_EG2_DEC, 300},
                      {P_LEN2, 6}, {P_CORRUPT2, 160}, {P_RANGE2, 300}, {P_VCF_SEQ2, 220},
                      {P_TEMPO, 500}, {P_VOLUME, 700}, {P_SPACE, 140}},
                     {0b10010001, {-400, 0, 0, 0, 120, 0, 0, 300}},
                     {0b00110100, {0, 0, 500, -200, 0, 800, 0, 0}}));
    /* SIGNATURE 3, the bass: FM from a slow MOD VCO into the sine, the wave folder before the filter (ORDER VCW > VCF),
       a minor-seventh arpeggio with seven steps against five; the MOD VCO, patched to FOLD, makes the folds growl */
    v.push_back(make("SIG Folded Root",
                     {{P_VCO_FREQ, 250}, {P_VCO_SEQ1, 1000}, {P_RANGE1, 300}, {P_QUANT, 12}, {P_CORRUPT1, 120},
                      {P_MOD_FREQ, 610}, {P_FM, 430}, {P_MOD_SEQ2, 380}, {P_RANGE2, 380},
                      {P_VCO_LVL, 620}, {P_MOD_LVL, 90},
                      {P_ORDER, OR_VCW_VCF}, {P_FOLD, 380}, {P_VCW_EG1, 180}, {P_VCW_SEQ1, 200}, {P_BIAS, 140},
                      {P_CUTOFF, 430}, {P_VCF_EG1, 280}, {P_RES, 470}, {P_FMODE, 260},
                      {P_BLEND, 860}, {P_EG1_DEC, 420}, {P_EG2_DEC, 580}, {P_LEN1, 7}, {P_LEN2, 5},
                      {P_TRIGMIX, 150}, {P_TEMPO, 400}, {P_VOLUME, 650}, {P_SPACE, 220}},
                     {0b01101011, {-500, 0, 260, 0, 0, 700, -260, 0}},
                     {0b00010111, {200, -300, 600, 0, -100, 0, 0, 0}},
                     {Cable{O_MVCO, I_FOLD}}));
    return v;
}
const std::vector<Program> &all()
{
    static const std::vector<Program> v = build();
    return v;
}
} // namespace
const int NFACTORY = (int)all().size();
const Program *const FACTORY = all().data();
} // namespace hw
