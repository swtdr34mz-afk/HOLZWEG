/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HOLZWEG) */
/* HOLZWEG's engine: a parallel generative analog-style synthesizer, as the manual of the instrument it is modelled on
 * describes it.
 *
 *   VCO         sine, 20 Hz - 5 kHz, EG1 (bipolar) and SEQ1 (up to the quantized CV) to the pitch, thru-zero FM from
 *               the MOD VCO; 1V/OCT in
 *   MOD VCO     triangle, 0.05 Hz - 1.3 kHz, EG1 and SEQ2 to the pitch, SYNC and 1V/OCT in
 *   MIXER       VCO, RING (VCO x MOD VCO), MOD VCO, NOISE (variable tone); every channel but RING overdrives past noon
 *   VCW         a smooth wave folder (no hard break points), FOLD (EG1 normalled to its CV in, SEQ1), BIAS
 *   VCF         2-pole state-variable, LP <> BP, CUTOFF (EG1 normalled, SEQ2), RESONANCE nearly self-oscillating
 *   VCAs        one for each path, EG2 normalled to both; ORDER: parallel, VCW into VCF, VCF into VCW; BLEND between
 *   EG1, EG2    decay only, 10 ms - 6 s, triggered by the sequencers through EG TRIG MIX (or TRIGGER / EG2 TRIG)
 *   SEQ1, SEQ2  eight bits each, shift registers: BIT FLIP, BIT SHIFT, LENGTH, CHAIN (16 steps, two play heads),
 *               CORRUPT (the voltages, past noon the bits too), CV RANGE, 16 scales, the write head's offset, BUFFER
 *   patch bay   12 outputs, 20 inputs, normalled like the panel; cables read the outputs of the sample before
 *   clock       TEMPO or the host's (a division), CLOCK 1 normalled to CLOCK 2
 *
 * The audio runs at twice the rate. All calls from the audio thread. */
#pragma once
#include "Dsp.h"
#include "Params.h"

namespace hw
{
class Engine
{
public:
    Engine();
    ~Engine();
    void prepare(double sampleRate);
    void setProgram(const Program &p);       /* the knobs, the sequences, the cables */
    void setParam(int p, int v);
    void setCables(const Cable *c);
    void setFinish(bool on) { finishOn = on; }
    void noteOn(int note, float vel);
    void noteOff(int note);
    void cutoffCC(float v);                  /* CC 74, 0..1: the cutoff around its knob */
    void allOff();
    void panic();
    /* the panel's buttons */
    enum Button { B_TRIGGER, B_RESET, B_ADVANCE, B_BUFFER_SAVE, B_CLEAR, B_LEN, B_SHIFT, B_FLIP, B_LEN_RESET,
                  B_ROTATE_RESET, B_WRITE_SHIFT, B_WRITE_RESET, B_CHAIN_OFS, B_CHAIN_OFS_RESET, B_RECALL };
    void button(Button b, int seq = 0);
    void toggleBit(int cell);                /* a click on a bit's light: 0..7 SEQ1, 8..15 SEQ2 */
    /* the EDIT view: a cell's voltage (-1000..1000), lock (0/1), skip chance (0..100), ratchets (0..3), bit (0/1) */
    enum CellWhat { CELL_CV, CELL_LOCK, CELL_SKIP, CELL_RAT, CELL_BIT };
    void setCell(int what, int seq, int cell, int v);
    static float cellVolts(const Program &p, const SeqMem &m, int seq, int cell);
    /* the host's transport */
    void host(bool playing, double ppq, double bpm);
    void render(float *L, float *R, int n);

    /* the panel's lights and the program's memory */
    const SeqMem &seqMem() const { return mem; }
    const SeqMem &bufMem() const { return buf; }
    int playHead(int s) const;
    int writeHead(int s) const;
    float led(int what) const;               /* 0 clock, 1 EG1, 2 EG2, 3 run */
    float jackLevel(int out) const { return out >= 0 && out < NOUT ? outShow[out] : 0.0f; }
    float meter() const { return meterLvl; }
    float seqCv(int s) const;                /* the sequencer's CV out, volts */
    /* RUN as the panel and the host see it: the engine asks the processor to switch the parameter */
    int runRequest() { int r = runReq; runReq = -1; return r; }
    int lenRequest(int s) { int r = lenReq[s]; lenReq[s] = -1; return r; }
    struct Impl;

private:
    Program prog;
    SeqMem mem, buf;
    float sr = 44100.0f;
    bool finishOn = true;
    float outShow[NOUT] = {}, meterLvl = 0.0f;
    int runReq = -1, lenReq[2] = {-1, -1};
    Impl *d = nullptr;
    friend struct Impl;
};
} // namespace hw
