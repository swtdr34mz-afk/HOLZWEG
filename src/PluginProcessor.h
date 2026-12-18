/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HOLZWEG) */
/* HOLZWEG as a plugin (VST3, AU on the Mac, LV2 and CLAP) and a standalone app: the engine (dsp/Engine.h), its
 * parameters for the host (automation, saved with the project), the factory programs and the player's own as the host's
 * programs, MIDI in (notes transpose the quantized sequences or play the VCO, CC 74), the host's tempo and transport
 * (the HOST clock). A program also keeps the two sequences, the BUFFER and the patch cables. The panel's buttons come
 * through a small queue; what the sequencers hold comes back as a snapshot for the panel and the saved state. */
#pragma once
#include <memory>
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "Engine.h"
#include "SwtdMidiLearn.h"
#include "Presets.h"
#include "SwtdRemote.h"

class HolzwegProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    std::shared_ptr<void> uiKeep;   /* (the editor's drawn parts, see createEditor) */
private:
public:
    swtd::MidiLearn midiLearn;                   /* the plugin's own MIDI learn (saved with the project) */
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    HolzwegProcessor();
    ~HolzwegProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "HOLZWEG"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    /* never "done": the sequencer runs from the host's transport with no notes coming in, and hosts that
       put a quiet plugin to sleep once its tail is over (Bitwig) would never wake it for PLAY.
       VST3/AU/LV2: infinity (kInfiniteTail); CLAP (the extension leaves wrapperType undefined):
       INT32_MAX samples, CLAP's "infinite" - the wrapper rounds it to an int, so no real infinity there */
    double getTailLengthSeconds() const override
    {
        if (wrapperType != wrapperType_Undefined) return std::numeric_limits<double>::infinity();
        const double sr = getSampleRate();
        return sr > 0.0 ? 2147483647.0 / sr : 1.0e4;
    }

    static constexpr int HOST_PROGRAMS = 1024;
    int getNumPrograms() override { return wrapperType == wrapperType_VST3 ? juce::jmax(HOST_PROGRAMS, programCount()) : programCount(); }
    int programCount() const { return hw::NFACTORY + (int)userPrograms.size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    int value(int p) const;
    void setValue(int p, int v);

    enum Cmd { C_BUTTON, C_TOGGLE, C_PANIC, C_CELL };
    void command(Cmd c, int v = 0);
    void button(hw::Engine::Button b, int seq = 0) { command(C_BUTTON, (int)b * 2 + (seq ? 1 : 0)); }
    /* the EDIT view: a cell's voltage, lock, skip, ratchets or bit (hw::Engine::CellWhat) */
    void setCell(int what, int seq, int cell, int v) { command(C_CELL, ((what & 7) << 16) | ((seq & 1) << 15) | ((cell & 7) << 12) | ((v + 1000) & 0xfff)); }

    /* the patch cables (message thread) */
    std::vector<hw::Cable> cables() const;
    void setCables(const std::vector<hw::Cable> &c);

    /* what the engine shows (the panel's lights) */
    std::atomic<int> playHead[2] = {}, writeHead[2] = {};
    std::atomic<float> led[6] = {};
    std::atomic<float> jack[hw::NOUT] = {};
    std::atomic<float> meter{0.0f}, midiLed{0.0f};
    std::atomic<int> lenWant[2] = {{-1}, {-1}};
    hw::SeqMem seqShown() const;
    juce::MidiKeyboardState keyboardState;
    juce::MidiMessageCollector uiMidi;
    std::atomic<float> uiScale{0.9f};
    std::atomic<int> uiView{0};
    std::atomic<bool> uiScaleSet{false};

    juce::String programName() const;
    void setProgramName(const juce::String &);

    std::vector<hw::Program> userPrograms;
    std::vector<juce::String> userCategories;
    std::vector<juce::File> userFiles;
    static juce::File programFolder();
    void loadUserPrograms();
    void rescanUser()
    {
        auto cur = getProgramName(program);
        loadUserPrograms();
        if (getProgramName(program) != cur)
            for (int i = programCount(); --i >= 0;)
                if (getProgramName(i) == cur) {
                    program = i;
                    break;
                }
        updateHostDisplay(ChangeDetails().withProgramChanged(true));
    }
    int writeProgram(const juce::String &name);
    hw::Program currentProgram() const;
    bool compare = false;
    void setCompare(bool on);
    bool edited() const;
    void loadSound(const hw::Program &p);
    static void programToXml(const hw::Program &p, juce::XmlElement &x);
    static bool programFromXml(const juce::XmlElement &x, hw::Program &p);

private:
    hw::Engine engine;
    juce::RangedAudioParameter *params[hw::NPARAM] = {};
    int16_t sent[hw::NPARAM] = {};
    int program = 0;

    mutable juce::SpinLock progLock, seqLock;
    hw::Program pending, live;
    hw::SeqMem seqSnap, bufSnap;
    std::atomic<bool> pendingSet{false}, cablesSet{false};
    hw::Program editKept;

    struct Command {
        int c, v;
    };
    juce::AbstractFifo fifo{256};
    std::array<Command, 256> cmds;

    void handleMidi(const juce::MidiMessage &m);
    void applyProgram(const hw::Program &p, bool toHost);
    const hw::Program &storedProgram() const;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

public:
    swtd::remote::Remote remote{"HOLZWEG", juce::Colour(0xffd8cfbd), this};

private:
    void setupRemote();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HolzwegProcessor)
};
