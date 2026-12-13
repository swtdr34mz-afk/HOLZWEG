/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HOLZWEG) */
/* HOLZWEG's parameters: the panel's knobs (0..1000, bipolar -500..500), the ORDER switch, the sequencers' settings
 * (LENGTH, CHAIN SEQ, the quantizer's scale, RUN) and HOLZWEG's own (the clock source, the keyboard, the global
 * settings). A program also keeps what is no knob: the two sequences (bits and voltages), the BUFFER and the patch
 * cables. */
#pragma once
#include <cstdint>
#include <string>

namespace hw
{
enum Order { OR_PARALLEL, OR_VCW_VCF, OR_VCF_VCW, NORDER };
enum ClockSrc { CK_INT, CK_HOST_4, CK_HOST_8, CK_HOST_16, CK_HOST_32, CK_HOST_8T, CK_HOST_16T, NCLOCK };
constexpr int NSCALE = 16;

enum Param {
    P_VCO_FREQ, P_VCO_EG1, P_VCO_SEQ1, P_MOD_FREQ, P_MOD_EG1, P_MOD_SEQ2, P_FM,
    P_VCO_LVL, P_RING_LVL, P_MOD_LVL, P_NOISE_LVL, P_NOISE_TONE,
    P_FOLD, P_VCW_EG1, P_VCW_SEQ1, P_BIAS,
    P_CUTOFF, P_VCF_EG1, P_VCF_SEQ2, P_RES, P_FMODE,
    P_BLEND, P_ORDER, P_VOLUME, P_UMIX1,
    P_TRIGMIX, P_EG1_DEC, P_EG2_DEC,
    P_TEMPO, P_CORRUPT1, P_CORRUPT2, P_RANGE1, P_RANGE2,
    P_LEN1, P_LEN2, P_CHAIN, P_QUANT, P_RUN,
    /* HOLZWEG's own */
    P_CLOCK, P_KBD, P_RESET_RECALL, P_UNIPOLAR,
    P_SPACE, P_SPACE_ROOM, P_SPACE_TONE,
    NPARAM
};

enum Kind : uint8_t { K_KNOB, K_BIPOLAR, K_CHOICE, K_ONOFF, K_NUM };

struct ParamDef {
    const char *id;            /* the host's id (stable: saved projects) */
    const char *name;
    int lo, hi, def;
    Kind kind;
    const char *const *choice;
};

extern const ParamDef PARAMS[NPARAM];
extern const char *const SCALE_NAME[NSCALE];
extern const char *const ORDER_NAME[NORDER];
extern const char *const CLOCK_NAME[NCLOCK];

void paramText(int p, int v, char *out, int n);
std::string tipName(int p);

/* the patch bay: 12 outputs, 20 inputs (the panel's grid, left to right, top to bottom, is in the editor) */
enum Out { O_VCA, O_MVCO, O_NOISE, O_MIXER, O_EG1, O_EG2, O_UMIX, O_SEQ1CV, O_SEQ1TRIG, O_SEQ2CV, O_SEQ2TRIG, O_CLOCK, NOUT };
enum In {
    I_VCO_VOCT, I_MVCO_SYNC, I_MVCO_VOCT, I_BLEND, I_VCW_IN, I_FOLD, I_VCW_VCA, I_VCF_IN, I_CUTOFF, I_VCF_VCA,
    I_UMIX1, I_UMIX2, I_EG2_TRIG, I_CLOCK1, I_FLIP1, I_CLOCK2, I_FLIP2, I_MIDI, I_TRIGGER, I_RESET, NIN
};
extern const char *const OUT_NAME[NOUT];
extern const char *const IN_NAME[NIN];

constexpr int NCABLE = 32;
constexpr int NAME_LEN = 20;
struct Cable {
    int8_t out = -1, in = -1;       /* -1: no cable */
};
/* a sequencer's memory: 8 bits, a voltage at each (-1000..1000 = -5 V..+5 V) */
struct SeqMem {
    uint8_t bits[2] = {};
    int16_t cv[2][8] = {};
    int8_t writeOfs[2] = {};
    /* the EDIT view's, per cell (all 0: as the hardware): locked (CORRUPT leaves it alone), the chance it skips a
       trigger (0..100 %), its ratchets (0..3 more triggers within the step) */
    uint8_t lock[2] = {};
    uint8_t skip[2][8] = {};
    uint8_t rat[2][8] = {};
};
struct Program {
    char name[NAME_LEN];
    int16_t p[NPARAM];
    SeqMem seq;          /* the sequences as they are */
    SeqMem buf;          /* BUFFER: the saved ones */
    Cable cab[NCABLE];
};
void programInit(Program &p);
} // namespace hw
