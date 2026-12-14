/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HOLZWEG) */
#include "Engine.h"
#include "Finish.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace hw
{
/* the scales as pitch classes (a bit each, 0 = the root) */
static const uint16_t SCALE_SET[NSCALE] = {
    0,                                                                  /* unquantized */
    0xFFF,                                                              /* chromatic */
    (1 << 0) | (1 << 2) | (1 << 4) | (1 << 5) | (1 << 7) | (1 << 9) | (1 << 11),
    (1 << 0) | (1 << 2) | (1 << 4) | (1 << 7) | (1 << 9),
    (1 << 0) | (1 << 2) | (1 << 3) | (1 << 5) | (1 << 7) | (1 << 9) | (1 << 11),
    (1 << 0) | (1 << 2) | (1 << 3) | (1 << 5) | (1 << 7) | (1 << 8) | (1 << 11),
    (1 << 0) | (1 << 2) | (1 << 4) | (1 << 5) | (1 << 7) | (1 << 8) | (1 << 9) | (1 << 11),   /* diminished 6th */
    (1 << 0) | (1 << 2) | (1 << 4) | (1 << 6) | (1 << 8) | (1 << 10),
    (1 << 0) | (1 << 2) | (1 << 3) | (1 << 7) | (1 << 8),                                     /* hirajoshi */
    (1 << 0) | (1 << 5) | (1 << 7) | (1 << 10),                                               /* 1 4 5 b7 */
    (1 << 0) | (1 << 4) | (1 << 7) | (1 << 11),                                               /* 1 3 5 7 */
    (1 << 0) | (1 << 2) | (1 << 4) | (1 << 7) | (1 << 9) | (1 << 11),                         /* 1 3 5 6 7 9 */
    (1 << 0) | (1 << 3) | (1 << 7) | (1 << 10),                                               /* 1 b3 5 b7 */
    (1 << 0) | (1 << 2) | (1 << 3) | (1 << 5) | (1 << 7) | (1 << 10),                         /* 1 b3 4 5 b7 9 */
    (1 << 0) | (1 << 2) | (1 << 3) | (1 << 7) | (1 << 8) | (1 << 10),                         /* hang drum */
    (1 << 0) | (1 << 3) | (1 << 6) | (1 << 9),                                                /* minor thirds */
};

/* a knob that glides to its value (no zipper noise) */
struct Smooth {
    float v = 0.0f, t = 0.0f;
    inline float tick(float k) { return v += (t - v) * k; }
};

/* the 2-pole state-variable filter (trapezoidal), its input driven, the resonance to the edge of oscillation */
struct Svf {
    float s1 = 0.0f, s2 = 0.0f;
    inline void tick(float x, float g, float k, float &lp, float &bp)
    {
        x = 1.6f * softT((x + 0.06f * x * x) * 0.625f);  /* (a little lopsided: the transistors' even harmonics) */
        float a1 = 1.0f / (1.0f + g * (g + k));
        float v1 = a1 * (s1 + g * (x - s2));
        v1 = 3.2f * softT(v1 * (1.0f / 3.2f));          /* the integrator's swing: room for the resonance, no runaway */
        float v2 = s2 + g * v1;
        s1 = flushDn(2.0f * v1 - s1);
        s2 = flushDn(2.0f * v2 - s2);
        lp = v2;
        bp = v1;
    }
};

struct Eg {
    float lvl = 0.0f, peak = 0.0f;
    bool attack = false;
    inline void trig(float vel)
    {
        peak = maxf(vel, 0.05f);
        attack = true;
    }
    inline float tick(float atk, float dec)
    {
        if (attack) {
            lvl += (peak * 1.02f - lvl) * atk;
            if (lvl >= peak) { lvl = peak; attack = false; }
        } else
            lvl = flushDn(lvl * dec);
        return lvl;
    }
};

/* SPACE: one knob for a whole room, in the manner of a modern "space" reverb - an eight-line feedback delay network
 * behind six short diffusers (no predelay: the room starts with the note, the rhythm stays as it is), its lines
 * breathing a little (modulated reads), the highs damped in the loop.
 * The knob moves everything at once: from a short, quiet room near zero, through a wide hall, to a long blooming
 * space at the top - its level kept in taste (the dry sound always stays). Stereo out of the mono voice. */
struct Space {
    static constexpr int NL = 8;
    float sr = 48000.0f;
    std::vector<float> line[NL], ap[6];
    int wp[NL] = {}, apW[6] = {};
    float lp[NL] = {}, lfo = 0.0f;
    float x = 0.0f;                                  /* the knob, smoothed */
    static constexpr float LEN[NL] = {29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.1f, 73.3f};
    static constexpr float APL[6] = {1.9f, 2.9f, 3.7f, 5.3f, 7.1f, 8.9f};
    void prepare(float s)
    {
        sr = s;
        for (int i = 0; i < NL; i++) line[i].assign((size_t)(0.125f * sr) + 8, 0.0f);
        for (int i = 0; i < 6; i++) ap[i].assign((size_t)(APL[i] * 0.001f * sr) + 1, 0.0f);
        clear();
    }
    void clear()
    {
        for (auto &l : line) std::fill(l.begin(), l.end(), 0.0f);
        for (auto &a : ap) std::fill(a.begin(), a.end(), 0.0f);
        for (float &v : lp) v = 0.0f;
    }
    static float rd(const std::vector<float> &b, int w, float d)
    {
        const int n = (int)b.size();
        float p = (float)w - d;
        while (p < 0.0f) p += (float)n;
        int i0 = (int)p;
        float f = p - (float)i0;
        int i1 = i0 + 1 >= n ? 0 : i0 + 1;
        return b[(size_t)i0] + (b[(size_t)i1] - b[(size_t)i0]) * f;
    }
    /* room: 0 a small room, 1 a hall, 2 a huge space; tone: 0 dark, 1 warm, 2 bright (none with a predelay) */
    void process(float *L, float *R, int n, float knob, int room = 1, int tone = 1)
    {
        if (knob <= 0.0005f && x <= 0.0005f) { x = 0.0f; return; }
        const float k = 1.0f - std::exp(-1.0f / (0.08f * sr));
        float mix = 0, size = 1, damp = 0.5f, diff = 0.6f, mod = 0, g[NL] = {};
        for (int i = 0; i < n; i++) {
            x += (knob - x) * k;
            if ((i & 15) == 0) {
                /* what the knob means, all at once (worked out every 16 samples) */
                mix = 0.55f * std::pow(x, 0.75f);
                static constexpr float RS[3] = {0.55f, 1.0f, 1.22f}, RT[3] = {0.32f, 1.0f, 1.6f}, TF[3] = {0.45f, 1.0f, 1.55f};
                const int ro = room < 0 ? 0 : room > 2 ? 2 : room, to = tone < 0 ? 0 : tone > 2 ? 2 : tone;
                size = (0.35f + 0.75f * x) * RS[ro];
                const float t60 = 0.7f * std::pow(20.0f, std::pow(x, 1.2f)) * RT[ro];  /* hall: 0.7 s .. 14 s */
                damp = 1.0f - std::exp(-2.0f * PI * std::min(18000.0f, (11000.0f - 5500.0f * x) * TF[to]) / sr);
                diff = 0.62f + 0.12f * x;
                mod = (0.15f + 1.6f * x) * (ro == 2 ? 1.4f : 1.0f) * 0.001f * sr;
                for (int l = 0; l < NL; l++) g[l] = std::pow(10.0f, -3.0f * LEN[l] * 0.001f * size / t60);
            }
            lfo += 0.31f / sr;
            if (lfo >= 1.0f) lfo -= 1.0f;
            float in = L[i];
            float s = in;                                    /* (no predelay: the room starts with the note) */
            for (int a = 0; a < 6; a++) {                   /* the diffusers: the attack smeared into a cloud */
                auto &b = ap[(size_t)a];
                float d = b[(size_t)apW[a]];
                float v = s + diff * d;
                b[(size_t)apW[a]] = flushDn(v);
                s = d - diff * v;
                if (++apW[a] >= (int)b.size()) apW[a] = 0;
            }
            float o[NL], sum = 0.0f;
            for (int l = 0; l < NL; l++) {
                float m = mod * sinTurn(lfo + 0.125f * (float)l) * ((l & 1) ? 1.0f : -1.0f);
                float d = LEN[l] * 0.001f * sr * size + m;
                float v = rd(line[l], wp[l], juce_clamp(d, 2.0f, (float)line[l].size() - 4.0f));
                lp[l] += (v - lp[l]) * damp;
                o[l] = flushDn(lp[l]);
                sum += o[l];
            }
            const float hh = sum * (2.0f / (float)NL);       /* Householder: every line feeds every line */
            for (int l = 0; l < NL; l++) {
                float w = (s * 0.35f + (o[l] - hh) * g[l]);
                line[l][(size_t)wp[l]] = 1.8f * softT(w * (1.0f / 1.8f));
                if (++wp[l] >= (int)line[l].size()) wp[l] = 0;
            }
            /* the output: the lines, and the diffused sound itself at once, so the room has no gap before it */
            float wl = o[0] - o[2] + o[4] - o[6] + 0.5f * (o[1] - o[7]) + 0.45f * s;
            float wr = o[1] - o[3] + o[5] - o[7] + 0.5f * (o[2] - o[6]) + 0.45f * s;
            const float dry = 1.0f - 0.22f * x;
            L[i] = in * dry + wl * mix;
            R[i] = R[i] * dry + wr * mix;
        }
    }
    static float juce_clamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
};

struct Engine::Impl {
    Engine &e;
    explicit Impl(Engine &o) : e(o) {}
    float srOS = 88200.0f;
    HalfBand hb;
    Finish finish;
    Space space;
    float dcXR = 0.0f, dcYR = 0.0f, hfLpR = 0.0f;
    uint32_t rng = 0x1234567u;

    /* the patch bay: what feeds each input (-1: its normal), the outputs one sample ago */
    int inSrc[NIN];
    float o[NOUT] = {}, oPrev[NOUT] = {};

    Smooth k[NPARAM];
    float kSm = 0.002f;

    /* oscillators */
    float vcoPh = 0.0f, modPh = 0.25f, syncPrev = 0.0f;
    /* the analogue drift (as OBERBUERGERMEISTER's): each oscillator wanders slowly to a new place every few seconds,
       never a jitter - in octaves */
    float drift[2] = {0.0f, 0.0f}, driftTo[2] = {0.0f, 0.0f};
    int driftLeft[2] = {0, 0};
    uint32_t driftSeed = 0x9e3779b9u;
    float nLp = 0.0f, nHp = 0.0f, nHpX = 0.0f;
    float foldDc = 0.0f;
    Svf vcf;
    Eg eg1, eg2;
    float vcaW = 0.0f, vcaF = 0.0f;

    /* the sequencers */
    int head[2] = {0, 0};
    bool fresh = true;
    int chainOfs = 0;
    int rot[2] = {0, 0};
    float cvOut[2] = {0.0f, 0.0f};
    int trigLeft[2] = {0, 0};
    /* the steps' lengths (measured between clock edges) and the ratchets still to come */
    int since[2] = {0, 0}, per[2] = {4096, 4096}, ratLeft[2] = {0, 0}, ratGap[2] = {0, 0}, ratIn[2] = {0, 0};
    float edgePrev[6] = {};      /* clock1, clock2, flip1, flip2, trigger, eg2 trig, (reset) */
    float resetPrev = 0.0f;

    /* the clock */
    float clockPh = 0.0f;
    bool hostPlaying = false, hostWas = false;
    double hostPpq = 0.0, hostBpm = 120.0;
    long long hostStep = -1;
    float hostGate = 0.0f;

    /* the keyboard */
    int held[16] = {}, nHeld = 0;
    float kbdOct = 0.0f;
    int transpose = 0;
    float cc74 = 0.0f;

    /* the output's guard and the idle check */
    float dcX = 0.0f, dcY = 0.0f, lim = 1.0f, hfLp = 0.0f, hfEnv = 0.0f, meter = 0.0f;
    int quiet = 0;
    bool wake = true;

    int P(int p) const { return e.prog.p[p]; }
    float kn(int p) const { return P(p) * 0.001f; }
    float bi(int p) const { return P(p) * 0.002f; }
    bool running() const { return P(P_CLOCK) == CK_INT ? P(P_RUN) != 0 : hostPlaying; }
    bool chained() const { return P(P_CHAIN) != 0; }
    int len(int s) const { return std::clamp((int)P(s ? P_LEN2 : P_LEN1), 1, 8); }
    int total() const { return chained() ? len(0) + len(1) : 0; }

    /* a cell of the sequence: (seq, bit) */
    void cell(int s, int c, int &cs, int &cb) const
    {
        if (chained()) {
            int T = total();
            c = ((c % T) + T) % T;
            if (c < len(0)) { cs = 0; cb = c; }
            else { cs = 1; cb = c - len(0); }
        } else {
            int L = len(s);
            cs = s;
            cb = ((c % L) + L) % L;
        }
    }
    int span(int s) const { return chained() ? total() : len(s); }
    int playCell(int s) const { return chained() ? (s == 0 ? head[0] : head[0] + chainOfs) : head[s]; }
    int writeCell(int s) const { return playCell(s) + e.mem.writeOfs[s]; }
    bool bitAt(int cs, int cb) const { return (e.mem.bits[cs] >> cb) & 1; }
    void setBit(int cs, int cb, bool on)
    {
        if (on) {
            e.mem.bits[cs] = (uint8_t)(e.mem.bits[cs] | (1 << cb));
            e.mem.cv[cs][cb] = (int16_t)std::lround(rndF(rng) * 1000.0f);
        } else
            e.mem.bits[cs] = (uint8_t)(e.mem.bits[cs] & ~(1 << cb));
    }
    void flip(int s)
    {
        int cs, cb;
        cell(s, writeCell(s), cs, cb);
        setBit(cs, cb, !bitAt(cs, cb));
    }

    /* a stored voltage through CV RANGE and the quantizer: volts */
    float seqVolts(int s)
    {
        int cs, cb;
        cell(s, playCell(s), cs, cb);
        float raw = e.mem.cv[cs][cb] * 0.005f;                      /* -5..5 V */
        float r = std::pow(kn(s ? P_RANGE2 : P_RANGE1), 1.6f);
        float v = raw * r;
        if (P(P_UNIPOLAR)) v = (v + 5.0f * r) * 0.5f;
        int q = P(P_QUANT);
        if (q > 0 && q < NSCALE) {
            float semis = v * 12.0f;
            int base = (int)std::floor(semis), best = base;
            float bestD = 1e9f;
            for (int c = base - 6; c <= base + 6; c++) {
                int pc = ((c % 12) + 12) % 12;
                if (!((SCALE_SET[q] >> pc) & 1)) continue;
                float dd = std::fabs((float)c - semis);
                if (dd < bestD) { bestD = dd; best = c; }
            }
            v = (float)(best + (P(P_KBD) ? 0 : transpose)) / 12.0f;
        }
        return v;
    }

    void corrupt(int s)
    {
        float kc = kn(s ? P_CORRUPT2 : P_CORRUPT1);
        if (kc <= 0.001f) return;
        int cs, cb;
        cell(s, writeCell(s), cs, cb);
        if ((e.mem.lock[cs] >> cb) & 1) return;              /* (locked in the EDIT view) */
        float pv = kc <= 0.5f ? 0.5f * kc : 0.25f + 0.5f * (kc - 0.5f);
        float pb = kc > 0.5f ? kc - 0.5f : 0.0f;
        if (bitAt(cs, cb) && (rndF(rng) * 0.5f + 0.5f) < pv)
            e.mem.cv[cs][cb] = (int16_t)std::lround(rndF(rng) * 1000.0f);
        if (pb > 0.0f && (rndF(rng) * 0.5f + 0.5f) < pb) setBit(cs, cb, !bitAt(cs, cb));
    }

    void trigEgs(float v1, float v2)
    {
        float m = kn(P_TRIGMIX);
        float a = minf(1.0f, 2.0f * (1.0f - m)), b = minf(1.0f, 2.0f * m);
        float vel = maxf(v1 * a, v2 * b);
        if (vel <= 0.01f) return;
        eg1.trig(vel);
        eg2.trig(vel);
        wake = true;
    }

    /* a sequencer's step: the heads move on, CORRUPT works at the write head, an on bit fires */
    void step(int s, bool &fired)
    {
        fired = false;
        if (!fresh) {
            int T = span(s);
            if (chained() && s == 1) return;          /* one play head pair moves with CLOCK 1 */
            head[s] = (head[s] + 1) % T;
        }
        auto fire = [&](int ss) {
            corrupt(ss);
            int cs, cb;
            cell(ss, playCell(ss), cs, cb);
            cvOut[ss] = seqVolts(ss);
            const int sk = e.mem.skip[cs][cb];
            if (bitAt(cs, cb) && (sk == 0 || (rndF(rng) * 0.5f + 0.5f) * 100.0f >= (float)sk)) {
                trigLeft[ss] = (int)(0.005f * srOS);
                fired = true;
                /* ratchets: more triggers spread over the step */
                const int r = std::min(3, (int)e.mem.rat[cs][cb]);
                ratLeft[ss] = r;
                ratGap[ss] = r > 0 ? std::max(64, per[chained() ? 0 : ss] / (r + 1)) : 0;
                ratIn[ss] = ratGap[ss];
            } else
                ratLeft[ss] = 0;
        };
        if (chained()) {
            bool f1 = false;
            fire(0);
            f1 = fired;
            fired = false;
            fire(1);
            if (f1 || fired) {
                trigEgs(f1 ? 1.0f : 0.0f, fired ? 1.0f : 0.0f);
            }
            fired = false;
            return;
        }
        fire(s);
    }
    void resetHeads()
    {
        head[0] = head[1] = 0;
        fresh = true;
        if (P(P_RESET_RECALL)) e.mem = e.buf;
    }

    float in(int i, float normal) const { return inSrc[i] >= 0 ? oPrev[inSrc[i]] : normal; }
    bool patched(int i) const { return inSrc[i] >= 0; }
    bool rising(int idx, float v)
    {
        bool r = v > 1.0f && edgePrev[idx] <= 1.0f;
        edgePrev[idx] = v;
        return r;
    }
};

Engine::Engine()
{
    programInit(prog);
    d = new Impl(*this);
    for (int &s : d->inSrc) s = -1;
}
Engine::~Engine() { delete d; }

void Engine::prepare(double s)
{
    sr = (float)s;
    d->srOS = 2.0f * sr;
    d->kSm = 1.0f - std::exp(-1.0f / (0.004f * d->srOS));
    d->finish.prepare(s);
    d->space.prepare(sr);
    for (int p = 0; p < NPARAM; p++) d->k[p].v = d->k[p].t = (float)prog.p[p];
    d->wake = true;
}

void Engine::setProgram(const Program &p)
{
    prog = p;
    mem = p.seq;
    buf = p.buf;
    for (int i = 0; i < NPARAM; i++) d->k[i].t = (float)prog.p[i];
    setCables(p.cab);
    d->head[0] = d->head[1] = 0;
    d->fresh = true;
    d->wake = true;
}

void Engine::setParam(int p, int v)
{
    if (p < 0 || p >= NPARAM) return;
    bool wasRun = d->running();
    prog.p[p] = (int16_t)v;
    d->k[p].t = (float)v;
    if (p == P_CHAIN || p == P_LEN1 || p == P_LEN2) {
        for (int s = 0; s < 2; s++) d->head[s] = d->head[s] % std::max(1, d->span(s));
        d->chainOfs = 0;
    }
    if (!wasRun && d->running()) d->fresh = true;   /* a start plays the current bit first */
    d->wake = true;
}

void Engine::setCables(const Cable *c)
{
    for (int &s : d->inSrc) s = -1;
    for (int i = 0; i < NCABLE; i++) {
        prog.cab[i] = c[i];
        if (c[i].out >= 0 && c[i].out < NOUT && c[i].in >= 0 && c[i].in < NIN && c[i].in != I_MIDI)
            d->inSrc[c[i].in] = c[i].out;
    }
    d->wake = true;
}

void Engine::noteOn(int note, float vel)
{
    Impl &D = *d;
    if (D.nHeld < 16) D.held[D.nHeld++] = note;
    D.transpose = note - 60;
    D.kbdOct = (float)(note - 60) / 12.0f;
    if (!D.running()) {
        D.eg1.trig(0.35f + 0.65f * vel);
        D.eg2.trig(0.35f + 0.65f * vel);
    }
    D.wake = true;
}
void Engine::noteOff(int note)
{
    Impl &D = *d;
    for (int i = 0; i < D.nHeld; i++)
        if (D.held[i] == note) {
            D.held[i] = D.held[--D.nHeld];
            break;
        }
    if (D.nHeld > 0) {
        D.transpose = D.held[D.nHeld - 1] - 60;
        D.kbdOct = (float)D.transpose / 12.0f;
    }
}
void Engine::cutoffCC(float v) { d->cc74 = (v - 0.5f) * 4.0f; }
void Engine::allOff() { d->nHeld = 0; }
void Engine::panic()
{
    Impl &D = *d;
    D.nHeld = 0;
    D.eg1 = Eg{};
    D.eg2 = Eg{};
    D.vcf = Svf{};
    D.hb = HalfBand{};
    for (float &x : D.o) x = 0.0f;
    for (float &x : D.oPrev) x = 0.0f;
    D.dcX = D.dcY = D.hfLp = D.hfEnv = 0.0f;
    D.lim = 1.0f;
    D.foldDc = D.nLp = D.nHp = D.nHpX = 0.0f;
    D.finish.clear();
    D.space.clear();
    D.dcXR = D.dcYR = D.hfLpR = 0.0f;
}

void Engine::button(Button b, int s)
{
    Impl &D = *d;
    s = s ? 1 : 0;
    D.wake = true;
    switch (b) {
    case B_TRIGGER:
        D.eg1.trig(1.0f);
        D.eg2.trig(1.0f);
        break;
    case B_RESET: D.resetHeads(); break;
    case B_ADVANCE:
        if (!D.running()) {
            bool f;
            D.fresh = false;
            D.step(0, f);
            if (!D.chained()) D.step(1, f);
        }
        break;
    case B_BUFFER_SAVE: buf = mem; break;
    case B_RECALL: mem = buf; break;
    case B_CLEAR: mem = SeqMem{}; D.chainOfs = 0; break;
    case B_LEN: lenReq[s] = D.len(s) <= 1 ? 8 : D.len(s) - 1; break;
    case B_LEN_RESET: lenReq[s] = 8; break;
    case B_SHIFT: {
        /* every bit one to the right, the last back to the first; chained: SHIFT 1 all sixteen */
        auto rotate = [&](int ss) {
            int T = D.span(ss);
            int cs, cb, ls, lb;
            D.cell(ss, T - 1, ls, lb);
            bool lastB = D.bitAt(ls, lb);
            int16_t lastV = mem.cv[ls][lb];
            for (int c = T - 1; c > 0; c--) {
                int ps, pb;
                D.cell(ss, c, cs, cb);
                D.cell(ss, c - 1, ps, pb);
                bool on = D.bitAt(ps, pb);
                mem.bits[cs] = (uint8_t)(on ? mem.bits[cs] | (1 << cb) : mem.bits[cs] & ~(1 << cb));
                mem.cv[cs][cb] = mem.cv[ps][pb];
            }
            D.cell(ss, 0, cs, cb);
            mem.bits[cs] = (uint8_t)(lastB ? mem.bits[cs] | (1 << cb) : mem.bits[cs] & ~(1 << cb));
            mem.cv[cs][cb] = lastV;
            D.rot[ss] = (D.rot[ss] + 1) % T;
        };
        if (D.chained() && s == 1) D.chainOfs = (D.chainOfs + 1) % D.total();
        else rotate(D.chained() ? 0 : s);
        break;
    }
    case B_ROTATE_RESET: {
        int ss = D.chained() ? 0 : s;
        int T = D.span(ss), n = (T - D.rot[ss] % T) % T;
        for (int i = 0; i < n; i++) button(B_SHIFT, ss);
        D.rot[ss] = 0;
        break;
    }
    case B_FLIP: D.flip(s); break;
    case B_WRITE_SHIFT: mem.writeOfs[s] = (int8_t)((mem.writeOfs[s] + 1) % 8); break;
    case B_WRITE_RESET: mem.writeOfs[s] = 0; break;
    case B_CHAIN_OFS: if (D.chained()) D.chainOfs = (D.chainOfs + 1) % D.total(); break;
    case B_CHAIN_OFS_RESET: D.chainOfs = 0; break;
    }
}

void Engine::setCell(int what, int seq, int c, int v)
{
    if (seq < 0 || seq > 1 || c < 0 || c > 7) return;
    switch (what) {
    case CELL_CV: mem.cv[seq][c] = (int16_t)std::clamp(v, -1000, 1000); break;
    case CELL_LOCK: mem.lock[seq] = (uint8_t)(v ? mem.lock[seq] | (1 << c) : mem.lock[seq] & ~(1 << c)); break;
    case CELL_SKIP: mem.skip[seq][c] = (uint8_t)std::clamp(v, 0, 100); break;
    case CELL_RAT: mem.rat[seq][c] = (uint8_t)std::clamp(v, 0, 3); break;
    case CELL_BIT: if (d->bitAt(seq, c) != (v != 0)) d->setBit(seq, c, v != 0); break;
    default: break;
    }
    d->wake = true;
}

/* a cell's voltage as the sequencer sends it (CV RANGE, the polarity, the quantizer; no keyboard): volts */
float Engine::cellVolts(const Program &p, const SeqMem &m, int seq, int c)
{
    seq = seq ? 1 : 0;
    c &= 7;
    float r = std::pow(p.p[seq ? P_RANGE2 : P_RANGE1] * 0.001f, 1.6f);
    float v = m.cv[seq][c] * 0.005f * r;
    if (p.p[P_UNIPOLAR]) v = (v + 5.0f * r) * 0.5f;
    int q = p.p[P_QUANT];
    if (q > 0 && q < NSCALE) {
        float semis = v * 12.0f;
        int base = (int)std::floor(semis), best = base;
        float bestD = 1e9f;
        for (int k = base - 6; k <= base + 6; k++) {
            int pc = ((k % 12) + 12) % 12;
            if (!((SCALE_SET[q] >> pc) & 1)) continue;
            float dd = std::fabs((float)k - semis);
            if (dd < bestD) { bestD = dd; best = k; }
        }
        v = (float)best / 12.0f;
    }
    return v;
}

void Engine::toggleBit(int cell)
{
    if (cell < 0 || cell > 15) return;
    d->setBit(cell / 8, cell % 8, !d->bitAt(cell / 8, cell % 8));
    d->wake = true;
}

void Engine::host(bool playing, double ppq, double bpm)
{
    Impl &D = *d;
    D.hostPlaying = playing;
    D.hostPpq = ppq;
    D.hostBpm = bpm > 1.0 ? bpm : 120.0;
    if (playing && !D.hostWas && D.P(P_CLOCK) != CK_INT) {
        D.head[0] = D.head[1] = 0;
        D.fresh = true;
        D.hostStep = -1;
    }
    D.hostWas = playing;
}

int Engine::playHead(int s) const
{
    int cs, cb;
    d->cell(s, d->playCell(s), cs, cb);
    return cs * 8 + cb;
}
int Engine::writeHead(int s) const
{
    int cs, cb;
    d->cell(s, d->writeCell(s), cs, cb);
    return cs * 8 + cb;
}
float Engine::seqCv(int s) const { return d->cvOut[s ? 1 : 0]; }
float Engine::led(int what) const
{
    switch (what) {
    case 0: return d->o[O_CLOCK] > 1.0f ? 1.0f : 0.0f;
    case 1: return d->eg1.lvl;
    case 2: return d->eg2.lvl;
    case 3: return d->running() ? 1.0f : 0.0f;
    case 4: return d->trigLeft[0] > 0 ? 1.0f : 0.0f;
    case 5: return d->trigLeft[1] > 0 ? 1.0f : 0.0f;
    default: return 0.0f;
    }
}

void Engine::render(float *L, float *R, int n)
{
    Impl &D = *d;
    const float sro = D.srOS;
    /* idle: nothing sounds, nothing runs, nothing patched could wake it - no work */
    bool vcaPatched = false;                     /* (any cable: it may wake the voice by itself - TRIGGER from an LFO, a VCA held open) */
    for (int i = 0; i < NIN; i++) vcaPatched = vcaPatched || D.patched(i);
    if (!D.wake && !D.running() && !vcaPatched && D.eg1.lvl < 1e-5f && D.eg2.lvl < 1e-5f && D.quiet > (int)sr) {
        std::fill(L, L + n, 0.0f);
        std::fill(R, R + n, 0.0f);
        for (float &x : outShow) x = 0.0f;
        meterLvl = D.meter *= 0.5f;
        return;
    }
    D.wake = false;

    const float atk = 1.0f - std::exp(-1.0f / (0.0007f * sro));
    const float a5 = 1.0f - std::exp(-2.0f * PI * 5000.0f / sr);
    const bool hostClock = D.P(P_CLOCK) != CK_INT;
    static const double DIV[NCLOCK] = {0.0, 1.0, 0.5, 0.25, 0.125, 1.0 / 3.0, 1.0 / 6.0};
    const double div = DIV[std::clamp((int)D.P(P_CLOCK), 0, NCLOCK - 1)];
    double ppq = D.hostPpq;
    const double ppqStep = D.hostBpm / 60.0 / sro;
    float show[NOUT] = {};
    /* what changes slowly: worked out once a block */
    auto decOf = [&](int p) { return std::exp(-6.9f / (0.01f * std::pow(600.0f, D.kn(p)) * sro)); };
    const float dec1 = decOf(P_EG1_DEC), dec2 = decOf(P_EG2_DEC);
    const float tempoInc = 15.0f * std::pow(40.0f, D.kn(P_TEMPO)) / 15.0f / sro;
    const float toneK = D.kn(P_NOISE_TONE);
    const float nLpA = minf(0.9f, 2.0f * PI * 150.0f * std::pow(120.0f, minf(1.0f, toneK * 2.0f)) / sro);
    const float nHpA = minf(0.9f, 2.0f * PI * 20.0f * std::pow(250.0f, maxf(0.0f, toneK * 2.0f - 1.0f)) / sro);
    static const float LOG20 = std::log2(20.0f), LOG250 = std::log2(250.0f), LOG005 = std::log2(0.05f),
                       LOG26K = std::log2(26000.0f), LOG1000 = std::log2(1000.0f);

    /* the drift: a new target every 1.5-4 s, reached over about a second (VCO +-4 cents, MOD VCO +-6) */
    for (int o = 0; o < 2; o++) {
        D.driftLeft[o] -= n;
        if (D.driftLeft[o] <= 0) {
            D.driftSeed = D.driftSeed * 1664525u + 1013904223u;
            float r = (float)(D.driftSeed >> 9) / 8388608.0f * 2.0f - 1.0f;
            D.driftTo[o] = r * (o ? 6.0f : 4.0f) / 1200.0f;
            D.driftSeed = D.driftSeed * 1664525u + 1013904223u;
            D.driftLeft[o] = (int)((1.5f + 2.5f * (float)(D.driftSeed >> 9) / 8388608.0f) * sro * 0.5f);
        }
        D.drift[o] += (D.driftTo[o] - D.drift[o]) * (1.0f - std::exp(-(float)n * 2.0f / (1.2f * sro)));
    }
    for (int i = 0; i < n; i++) {
        float y2[2];
        for (int h = 0; h < 2; h++) {
            for (int p = 0; p < NPARAM; p++) D.k[p].tick(D.kSm);
            auto K = [&](int p) { return D.k[p].v * 0.001f; };
            auto B = [&](int p) { return D.k[p].v * 0.002f; };
            std::copy(D.o, D.o + NOUT, D.oPrev);

            /* ---- the clock */
            float clockGate;
            if (hostClock) {
                if (D.hostPlaying) {
                    long long st = (long long)std::floor(ppq / div + 1e-7);
                    double fr = ppq / div - (double)st;
                    D.hostGate = fr < 0.5 ? 5.0f : 0.0f;
                    if (st != D.hostStep) { D.hostStep = st; D.hostGate = 5.0f; }
                    ppq += ppqStep;
                } else
                    D.hostGate = 0.0f;
                clockGate = D.hostGate;
            } else {
                D.clockPh += tempoInc;                     /* sixteenths */
                if (D.clockPh >= 1.0f) D.clockPh -= 1.0f;
                clockGate = D.clockPh < 0.5f ? 5.0f : 0.0f;
            }
            D.o[O_CLOCK] = clockGate;
            float c1 = D.in(I_CLOCK1, clockGate), c2 = D.in(I_CLOCK2, c1);
            bool e1 = D.rising(0, c1), e2 = D.rising(1, c2);
            for (int s = 0; s < 2; s++) {
                if (s ? e2 : e1) {
                    if (D.since[s] > 16) D.per[s] = D.since[s];
                    D.since[s] = 0;
                } else if (D.since[s] < (1 << 28))
                    D.since[s]++;
            }
            if (D.rising(2, D.in(I_FLIP1, 0.0f))) D.flip(0);
            if (D.rising(3, D.in(I_FLIP2, 0.0f))) D.flip(1);
            {
                float r = D.in(I_RESET, 0.0f);
                if (r > 1.0f && D.resetPrev <= 1.0f) D.resetHeads();
                D.resetPrev = r;
            }
            if (D.running()) {
                bool f1 = false, f2 = false;
                if (D.chained()) {
                    if (e1) { D.step(0, f1); D.fresh = false; }
                } else {
                    bool wasFresh = D.fresh;
                    if (e1) D.step(0, f1);
                    if (e2) { D.fresh = wasFresh; D.step(1, f2); }
                    if (e1 || e2) D.fresh = false;
                    if (f1 || f2) D.trigEgs(f1 ? 1.0f : 0.0f, f2 ? 1.0f : 0.0f);
                }
            }
            for (int s = 0; s < 2; s++)
                if (D.ratLeft[s] > 0 && --D.ratIn[s] <= 0) {
                    D.ratLeft[s]--;
                    D.ratIn[s] = D.ratGap[s];
                    D.trigLeft[s] = (int)(0.005f * D.srOS);
                    D.trigEgs(s == 0 ? 1.0f : 0.0f, s == 1 ? 1.0f : 0.0f);
                }
            for (int s = 0; s < 2; s++) {
                D.o[s ? O_SEQ2CV : O_SEQ1CV] = D.cvOut[s];
                D.o[s ? O_SEQ2TRIG : O_SEQ1TRIG] = D.trigLeft[s] > 0 ? 5.0f : 0.0f;
                if (D.trigLeft[s] > 0) D.trigLeft[s]--;
            }

            /* ---- the envelopes */
            bool eg2Patched = D.patched(I_EG2_TRIG);
            if (D.rising(4, D.in(I_TRIGGER, 0.0f))) {
                D.eg1.trig(1.0f);
                if (!eg2Patched) D.eg2.trig(1.0f);
            }
            if (D.rising(5, D.in(I_EG2_TRIG, 0.0f))) D.eg2.trig(1.0f);
            float eg1 = D.eg1.tick(atk, dec1) * 8.0f, eg2 = D.eg2.tick(atk, dec2) * 8.0f;
            D.o[O_EG1] = eg1;
            D.o[O_EG2] = eg2;

            /* ---- the oscillators */
            float seq1 = D.cvOut[0], seq2 = D.cvOut[1];
            float kb = D.P(P_KBD) ? D.kbdOct : 0.0f;
            float vOct = LOG20 + K(P_VCO_FREQ) * LOG250 + D.in(I_VCO_VOCT, 0.0f) +
                         B(P_VCO_EG1) * (eg1 / 8.0f) * 4.0f + K(P_VCO_SEQ1) * seq1 + kb + D.drift[0];
            float mOct = LOG005 + K(P_MOD_FREQ) * LOG26K + D.in(I_MVCO_VOCT, 0.0f) +
                         B(P_MOD_EG1) * (eg1 / 8.0f) * 4.0f + K(P_MOD_SEQ2) * seq2 + D.drift[1];
            float fMod = minf(std::exp2(clampf(mOct, -6.0f, 13.0f)), 0.4f * sro);
            float sy = D.in(I_MVCO_SYNC, 0.0f);
            if (sy > 1.0f && D.syncPrev <= 1.0f) D.modPh = 0.25f;
            D.syncPrev = sy;
            D.modPh += fMod / sro;
            D.modPh -= std::floor(D.modPh);
            float tri = 1.0f - 4.0f * std::fabs(D.modPh - 0.5f);
            tri = -tri;                                     /* (0.25: the rising zero) */
            float f = minf(std::exp2(clampf(vOct, 0.0f, 14.5f)), 0.42f * sro);
            float fmK = K(P_FM) * K(P_FM) * 5.0f;
            D.vcoPh += f * (1.0f + fmK * tri) / sro;        /* thru-zero: the phase may run backwards */
            D.vcoPh -= std::floor(D.vcoPh);
            /* the VCO's sine is shaped from a triangle core, as on the hardware: never quite pure - a breath of 2nd
               and 3rd harmonic (about -34 dB), the body a pure digital sine lacks */
            float sine = sinTurn(D.vcoPh);
            sine = 1.02f * softT(sine * 1.12f) * (1.0f / 1.08f) + 0.02f * (sine * sine - 0.5f);
            float ring = sine * tri;
            /* noise: dark to the left, bright to the right */
            float wn = rndF(D.rng);
            D.nLp += (wn - D.nLp) * nLpA;
            D.nHp += (D.nLp - D.nHp) * nHpA;
            float noise = (D.nLp - (toneK > 0.5f ? D.nHp : 0.0f)) * 1.3f;
            D.o[O_MVCO] = tri * 5.0f;
            D.o[O_NOISE] = noise * 5.0f;

            /* ---- the mixer: past noon every channel but RING overdrives */
            auto ch = [](float x, float lvl) { float g = 2.0f * lvl * lvl * 1.6f; return g <= 1.0f ? x * g : softT(x * g * 0.8f) * 1.25f; };
            float mix = ch(sine, K(P_VCO_LVL)) + ring * 2.0f * K(P_RING_LVL) * K(P_RING_LVL) * 1.6f +
                        ch(tri, K(P_MOD_LVL)) + ch(noise, K(P_NOISE_LVL));
            mix = 1.5f * softT((mix * 1.06f + 0.05f * mix * mix) * (1.0f / 1.5f));   /* (run hot, lopsided: rasp and weight) */
            D.o[O_MIXER] = mix * 5.0f;

            /* ---- the two paths */
            int order = D.P(P_ORDER);
            float foldCv = D.in(I_FOLD, eg1) / 8.0f;
            float F = clampf(K(P_FOLD) + B(P_VCW_EG1) * foldCv + K(P_VCW_SEQ1) * seq1 * 0.2f, 0.0f, 1.3f);
            float bias = B(P_BIAS);
            auto folder = [&](float x) {
                float g = 1.0f + F * F * 14.0f;
                float t = g * x + bias * 1.2f;
                float w = minf(1.0f, F * 5.0f);
                float fo = sinTurn(t * 0.25f) - sinTurn(bias * 0.3f);
                float y = (1.0f - w) * (x + 0.15f * bias * F) + w * fo;
                D.foldDc += (y - D.foldDc) * 0.0002f;
                return y - D.foldDc;
            };
            float cutOct = LOG20 + K(P_CUTOFF) * LOG1000 +
                           B(P_VCF_EG1) * (D.in(I_CUTOFF, eg1) / 8.0f) * 6.0f + K(P_VCF_SEQ2) * seq2 + D.cc74;
            float fc = std::exp2(clampf(cutOct, 3.5f, 14.6f));
            float g = tanW(minf(PI * fc / sro, 1.1f));
            float res = K(P_RES);
            float kq = 2.0f - 1.97f * res * (1.3f - 0.3f * res);
            float m = K(P_FMODE);
            auto filter = [&](float x) {
                float lp, bp;
                D.vcf.tick(x, g, kq, lp, bp);
                return (1.0f - m) * lp + m * bp * maxf(kq, 0.6f);
            };
            float wIn, fIn, wOut, fOut;
            if (order == OR_VCW_VCF) {
                wIn = D.in(I_VCW_IN, mix * 5.0f) * 0.2f;
                wOut = folder(wIn);
                fIn = D.in(I_VCF_IN, wOut * 5.0f) * 0.2f;
                fOut = filter(fIn);
            } else if (order == OR_VCF_VCW) {
                fIn = D.in(I_VCF_IN, mix * 5.0f) * 0.2f;
                fOut = filter(fIn);
                wIn = D.in(I_VCW_IN, fOut * 5.0f) * 0.2f;
                wOut = folder(wIn);
            } else {
                wIn = D.in(I_VCW_IN, mix * 5.0f) * 0.2f;
                fIn = D.in(I_VCF_IN, mix * 5.0f) * 0.2f;
                wOut = folder(wIn);
                fOut = filter(fIn);
            }
            /* the VCAs (EG2 normalled to both), BLEND, VOLUME */
            float tw = clampf(D.in(I_VCW_VCA, eg2) / 8.0f, 0.0f, 1.25f), tf = clampf(D.in(I_VCF_VCA, eg2) / 8.0f, 0.0f, 1.25f);
            D.vcaW += (tw - D.vcaW) * 0.3f;
            D.vcaF += (tf - D.vcaF) * 0.3f;
            float bl = clampf(K(P_BLEND) + D.in(I_BLEND, 0.0f) * 0.1f, 0.0f, 1.0f);
            float out = wOut * D.vcaW * std::cos(bl * 0.5f * PI) * 1.2f + fOut * D.vcaF * std::sin(bl * 0.5f * PI) * 1.2f;
            float vol = K(P_VOLUME);
            out *= vol * vol * 1.6f;
            D.o[O_VCA] = clampf(out * 5.0f, -6.0f, 6.0f);
            D.o[O_UMIX] = D.in(I_UMIX1, ring * 5.0f) * K(P_UMIX1) + D.in(I_UMIX2, 0.0f);
            for (int q = 0; q < NOUT; q++) show[q] = maxf(show[q], std::fabs(D.o[q]));
            y2[h] = std::isfinite(out) ? out : 0.0f;
        }
        float y = D.hb.down(y2[0], y2[1]) * 0.55f;
        L[i] = R[i] = y;
    }
    D.hostPpq = ppq;
    D.hb.flush();
    for (int q = 0; q < NOUT; q++) outShow[q] = show[q];

    /* SPACE, then the console's finish, then the guard - in stereo from here */
    D.space.process(L, R, n, prog.p[P_SPACE] * 0.001f, prog.p[P_SPACE_ROOM], prog.p[P_SPACE_TONE]);
    if (finishOn) {
        D.finish.setContext(1, 48);
        D.finish.process(L, R, n);
    }
    /* ---- the output's guard (no NaN, no DC, a limit at -3 dBFS, the shrill highs tamed), both sides linked */
    bool loud = false;
    for (int i = 0; i < n; i++) {
        float x = L[i], xr = R[i];
        if (!std::isfinite(x) || !std::isfinite(xr)) {
            panic();
            x = xr = 0.0f;
        }
        float y = x - D.dcX + 0.9995f * D.dcY;
        D.dcX = x;
        D.dcY = flushDn(y);
        float yr = xr - D.dcXR + 0.9995f * D.dcYR;
        D.dcXR = xr;
        D.dcYR = flushDn(yr);
        D.hfLp += (y - D.hfLp) * a5;
        D.hfLpR += (yr - D.hfLpR) * a5;
        float hi = y - D.hfLp, hiR = yr - D.hfLpR;
        float hiPk = maxf(std::fabs(hi), std::fabs(hiR));
        D.hfEnv = hiPk > D.hfEnv ? D.hfEnv + (hiPk - D.hfEnv) * 0.05f : D.hfEnv * 0.9997f;
        float hiG = D.hfEnv > 0.35f ? 0.35f / D.hfEnv : 1.0f;
        x = D.hfLp + hi * hiG;
        xr = D.hfLpR + hiR * hiG;
        const float ceil = 0.7079f;
        float pk = maxf(std::fabs(x), std::fabs(xr));
        float want = pk * D.lim > ceil ? ceil / pk : 1.0f;
        D.lim = want < D.lim ? want : D.lim + (1.0f - D.lim) * 0.0004f;
        L[i] = clampf(x * D.lim, -ceil, ceil);
        R[i] = clampf(xr * D.lim, -ceil, ceil);
        D.meter = maxf(D.meter * 0.9995f, pk);
        if (pk > 1e-4f) loud = true;
    }
    D.quiet = loud ? 0 : D.quiet + n;
    meterLvl = D.meter;
}
} // namespace hw
