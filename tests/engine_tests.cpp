/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HOLZWEG) */
/* HOLZWEG's engine alone (no JUCE): it plays in tune, the envelopes are as long as they say, no program sounds by itself,
 * the sequencers step, shift, rotate back, chain and corrupt as the manual says, the quantizer keeps its scale, the
 * host's clock drives them, every program and every one-cable patch (and a screaming one) stays finite and under
 * -3 dBFS (the ear's guard), CC 74 never holds the cutoff, and nothing costs anything when nothing plays.
 * Run: build-tests/engine_tests (exit 1 on a failure). */
#include "Engine.h"
#include "Presets.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace hw;
static int fails = 0;
#define CHECK(c, ...)                                                                                                  \
    do {                                                                                                               \
        if (!(c)) {                                                                                                    \
            std::printf("FAIL: " __VA_ARGS__);                                                                         \
            std::printf("\n");                                                                                         \
            fails++;                                                                                                   \
        }                                                                                                              \
    } while (0)

static const float SR = 48000.0f;
struct Run {
    std::vector<float> L;
    float peak = 0.0f;
    bool finite = true;
};
static Run play(Engine &e, int samples)
{
    Run r;
    r.L.resize((size_t)samples);
    std::vector<float> R((size_t)samples);
    for (int at = 0; at < samples; at += 256) {
        int n = std::min(256, samples - at);
        e.render(r.L.data() + at, R.data() + at, n);
    }
    for (float x : r.L) {
        if (!std::isfinite(x)) r.finite = false;
        r.peak = std::max(r.peak, std::fabs(x));
    }
    return r;
}
static float rms(const std::vector<float> &x, size_t a, size_t b)
{
    double s = 0.0;
    for (size_t i = a; i < b && i < x.size(); i++) s += (double)x[i] * x[i];
    return (float)std::sqrt(s / (double)std::max<size_t>(1, b - a));
}
static float pitchHz(const std::vector<float> &x, size_t a, size_t b)
{
    int n = 0;
    size_t first = 0, last = 0;
    for (size_t i = a + 1; i < b; i++)
        if (x[i - 1] <= 0.0f && x[i] > 0.0f) {
            if (!n) first = i;
            last = i;
            n++;
        }
    return n > 1 ? (float)(n - 1) * SR / (float)(last - first) : 0.0f;
}
static int bitsOn(const SeqMem &m) { return __builtin_popcount(m.bits[0]) + __builtin_popcount(m.bits[1]); }

int main()
{
    /* ---- in tune: the sine at its knob (Init: 20 Hz * 250^0.42), long decay */
    {
        Engine e;
        e.prepare(SR);
        Program p = FACTORY[0];
        p.p[P_EG2_DEC] = 1000;
        e.setProgram(p);
        e.setFinish(false);
        e.button(Engine::B_TRIGGER);
        Run r = play(e, (int)SR);
        float want = 20.0f * std::pow(250.0f, 0.42f);
        float hz = pitchHz(r.L, 2000, 20000);
        CHECK(std::fabs(hz / want - 1.0f) < 0.03f, "VCO at %.1f Hz, want %.1f", hz, want);
        /* the longest decay (EG2 at max, > 5 s): one second on, still clearly sounding */
        float a = rms(r.L, 2000, 4000), b = rms(r.L, (size_t)SR - 2000, (size_t)SR);
        CHECK(b > a * 0.2f, "long decay died: %.4f -> %.4f", a, b);
    }
    /* ---- the keyboard: a note a fifth up plays a fifth up (KBD on) */
    {
        Engine e;
        e.prepare(SR);
        e.setProgram(FACTORY[0]);
        e.setFinish(false);
        e.noteOn(67, 1.0f);
        Run r = play(e, 12000);
        float want = 20.0f * std::pow(250.0f, 0.42f) * std::pow(2.0f, 7.0f / 12.0f);
        float hz = pitchHz(r.L, 1000, 9000);
        CHECK(std::fabs(hz / want - 1.0f) < 0.03f, "note 67 at %.1f Hz, want %.1f", hz, want);
    }
    /* ---- no program sounds by itself; every program, run, stays finite and under -3 dBFS */
    for (int i = 0; i < NFACTORY; i++) {
        Engine e;
        e.prepare(SR);
        e.setProgram(FACTORY[i]);
        Run quiet = play(e, (int)SR / 2);
        CHECK(quiet.peak < 1e-3f, "%s sounds by itself (%.4f)", FACTORY[i].name, quiet.peak);
        e.setParam(P_RUN, 1);
        Run r = play(e, (int)SR * 6);
        CHECK(r.finite && r.peak <= 0.7080f, "%s: finite %d peak %.3f", FACTORY[i].name, r.finite, r.peak);
        CHECK(rms(r.L, 0, r.L.size()) > 0.005f, "%s runs silent", FACTORY[i].name);
    }
    /* ---- the sequencer: steps at TEMPO, triggers only on bits that are on */
    {
        Engine e;
        e.prepare(SR);
        Program p = FACTORY[0];
        p.seq.bits[0] = 0b00000001;
        p.seq.bits[1] = 0;
        p.p[P_TEMPO] = 500;                            /* 15 * 40^0.5 = 94.9 BPM, sixteenths: 6.32 steps a second */
        e.setProgram(p);
        e.setParam(P_RUN, 1);
        int hits = 0, last = 0;
        bool prev = false;
        for (int b = 0; b < (int)(SR * 5.064f) / 256; b++) {
            std::vector<float> L(256), R(256);
            e.render(L.data(), R.data(), 256);
            bool on = e.led(4) > 0.5f;
            if (on && !prev) hits++;
            prev = on;
            last = e.playHead(0);
        }
        /* 5.06 s * 6.32 = 32 steps: 4 times round eight, one bit on */
        CHECK(hits >= 3 && hits <= 5, "one bit in eight fired %d times in 32 steps", hits);
        (void)last;
    }
    /* ---- BIT SHIFT and its reset, LENGTH, CHAIN, CLEAR */
    {
        Engine e;
        e.prepare(SR);
        Program p = FACTORY[0];
        e.setProgram(p);
        SeqMem a = e.seqMem();
        e.button(Engine::B_SHIFT, 0);
        CHECK(e.seqMem().bits[0] == (uint8_t)((a.bits[0] << 1) | (a.bits[0] >> 7)), "BIT SHIFT 1 is not a rotation right");
        CHECK(e.seqMem().cv[0][1] == a.cv[0][0], "BIT SHIFT left the voltage behind");
        e.button(Engine::B_SHIFT, 0);
        e.button(Engine::B_ROTATE_RESET, 0);
        CHECK(e.seqMem().bits[0] == a.bits[0] && e.seqMem().cv[0][3] == a.cv[0][3], "rotate reset did not bring it back");
        e.button(Engine::B_LEN, 1);
        CHECK(e.lenRequest(1) == 7, "LENGTH 2 did not ask for 7");
        e.setParam(P_CHAIN, 1);
        e.setParam(P_RUN, 1);
        bool seen[16] = {};
        for (int b = 0; b < 2000; b++) {
            std::vector<float> L(256), R(256);
            e.render(L.data(), R.data(), 256);
            int h = e.playHead(0);
            if (h >= 0 && h < 16) seen[h] = true;
        }
        int n = 0;
        for (bool s : seen) n += s;
        CHECK(n == 16, "CHAIN SEQ: the play head saw %d of 16 bits", n);
        e.button(Engine::B_CLEAR);
        CHECK(bitsOn(e.seqMem()) == 0, "CLEAR left bits");
    }
    /* ---- CORRUPT: at zero the loop stays, at full it changes */
    {
        for (int full = 0; full < 2; full++) {
            Engine e;
            e.prepare(SR);
            Program p = FACTORY[0];
            p.p[P_CORRUPT1] = full ? 1000 : 0;
            p.p[P_TEMPO] = 900;
            e.setProgram(p);
            SeqMem a = e.seqMem();
            e.setParam(P_RUN, 1);
            play(e, (int)SR * 3);
            bool same = a.bits[0] == e.seqMem().bits[0];
            for (int i = 0; i < 8; i++) same = same && a.cv[0][i] == e.seqMem().cv[0][i];
            CHECK(full ? !same : same, "CORRUPT %s: the sequence %s", full ? "full" : "off", same ? "stayed" : "changed");
        }
    }
    /* ---- the quantizer: major scale, every SEQ1 CV lands on a scale note */
    {
        Engine e;
        e.prepare(SR);
        Program p = FACTORY[0];
        p.p[P_RANGE1] = 1000;
        p.p[P_QUANT] = 2;
        p.seq.bits[0] = 0xFF;
        p.p[P_TEMPO] = 900;
        p.p[P_CORRUPT1] = 400;
        e.setProgram(p);
        e.setParam(P_RUN, 1);
        static const bool MAJ[12] = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
        int bad = 0, seen = 0;
        for (int b = 0; b < 600; b++) {
            std::vector<float> L(256), R(256);
            e.render(L.data(), R.data(), 256);
            float semis = e.seqCv(0) * 12.0f;
            int n = (int)std::lround(semis);
            if (std::fabs(semis - (float)n) > 0.01f || !MAJ[((n % 12) + 12) % 12]) bad++;
            if (n != 0) seen++;
        }
        CHECK(bad == 0 && seen > 50, "major scale: %d notes off the scale (%d seen)", bad, seen);
    }
    /* ---- the host's clock: sixteenths while the host plays, nothing when it stops */
    {
        Engine e;
        e.prepare(SR);
        Program p = FACTORY[0];
        p.seq.bits[0] = 0xFF;
        p.p[P_CLOCK] = CK_HOST_16;
        e.setProgram(p);
        double ppq = 0.0;
        int hits = 1, prevHead = 0;
        for (int b = 0; b < (int)(SR * 2.0f) / 256; b++) {
            e.host(true, ppq, 120.0);
            std::vector<float> L(256), R(256);
            e.render(L.data(), R.data(), 256);
            ppq += 256.0 / SR * 2.0;
            if (e.playHead(0) != prevHead) hits++;
            prevHead = e.playHead(0);
        }
        CHECK(hits >= 15 && hits <= 17, "host 1/16 at 120 BPM: %d steps in 2 s, want 16", hits);
        e.host(false, ppq, 120.0);
        Run r = play(e, (int)SR * 3);
        int h0 = e.playHead(0);
        play(e, (int)SR);
        CHECK(e.playHead(0) == h0, "host stopped, still stepping");
    }
    /* ---- the ear's guard: every one-cable patch, and a screaming one, finite and under -3 dBFS */
    {
        int bad = 0;
        for (int o = 0; o < NOUT; o++)
            for (int i = 0; i < NIN; i++) {
                Engine e;
                e.prepare(SR);
                Program p = FACTORY[1];
                p.cab[0] = Cable{(int8_t)o, (int8_t)i};
                p.p[P_RUN] = 1;
                p.p[P_TEMPO] = 800;
                e.setProgram(p);
                Run r = play(e, (int)SR / 3);
                if (!r.finite || r.peak > 0.7080f) {
                    bad++;
                    if (bad < 4) std::printf("  patch %s -> %s: finite %d peak %.3f\n", OUT_NAME[o], IN_NAME[i], r.finite, r.peak);
                }
            }
        CHECK(bad == 0, "%d one-cable patches broke the guard", bad);
        Engine e;
        e.prepare(SR);
        Program p = FACTORY[0];
        for (int q : {P_VCO_LVL, P_RING_LVL, P_MOD_LVL, P_NOISE_LVL, P_FOLD, P_RES, P_FM, P_VOLUME, P_UMIX1, P_RANGE1, P_RANGE2,
                      P_CORRUPT1, P_CORRUPT2, P_TEMPO, P_MOD_FREQ, P_VCO_FREQ, P_CUTOFF})
            p.p[q] = 1000;
        p.p[P_VCW_EG1] = p.p[P_VCF_EG1] = p.p[P_BIAS] = 500;
        p.p[P_EG1_DEC] = p.p[P_EG2_DEC] = 1000;
        p.p[P_RUN] = 1;
        p.cab[0] = Cable{O_VCA, I_VCO_VOCT};
        p.cab[1] = Cable{O_MIXER, I_CUTOFF};
        p.cab[2] = Cable{O_VCA, I_VCW_IN};
        p.cab[3] = Cable{O_NOISE, I_FOLD};
        e.setProgram(p);
        Run r = play(e, (int)SR * 3);
        CHECK(r.finite && r.peak <= 0.7080f, "screaming patch: finite %d peak %.3f", r.finite, r.peak);
    }
    /* ---- CC 74 moves the cutoff around its knob, never holds it */
    {
        auto bright = [](int cut, bool cc) {
            Engine e;
            e.prepare(SR);
            Program p = FACTORY[0];
            p.p[P_EG2_DEC] = 1000;
            p.p[P_VCO_LVL] = 1000;
            p.p[P_NOISE_LVL] = 700;
            p.p[P_CUTOFF] = 300;
            e.setProgram(p);
            e.setFinish(false);
            if (cc) e.cutoffCC(0.5f);
            e.setParam(P_CUTOFF, cut);
            e.button(Engine::B_TRIGGER);
            Run r = play(e, 9600);
            float d = 0.0f;
            for (size_t i = 1; i < r.L.size(); i++) d += std::fabs(r.L[i] - r.L[i - 1]);
            return d;
        };
        CHECK(bright(900, true) > bright(300, true) * 1.5f, "after CC 74 the cutoff knob does nothing");
    }
    /* ---- nothing playing costs nothing */
    {
        Engine e;
        e.prepare(SR);
        e.setProgram(FACTORY[0]);
        play(e, (int)SR * 2);
        auto t0 = std::chrono::steady_clock::now();
        play(e, (int)SR * 10);
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        CHECK(ms < 20.0, "idle: 10 s took %.1f ms", ms);
    }
    std::printf(fails ? "%d FAILED\n" : "all good\n", fails);
    return fails ? 1 : 0;
}
