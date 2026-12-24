/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (FLUEGELSCHLAG) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "Player.h"
#include "SwtdMidiLearn.h"
#include "SwtdTuning.h"

/* the parameters (their IDs never change after a release) */
namespace fs {
enum Param { VOL, WIDTH, FELT, TOUCH, SUSTAIN, STRINGS, BASS, AIR, STAGE, HALL, TIME, COLOUR, CLEANUP, SAG, NPARAM };
constexpr int SHOWN = 88;
/* how the keys and the player's room are set up: not part of a sound */
juce::String shownAs(int param, float value);      /* a value as the display and the host show it */
inline bool ofTheSound(int p) { return p != VOL && p != SAG; }
struct Def { const char *id, *name; float lo, hi, def, mid; const char *unit; };       /* mid: the value at the knob's middle */
inline const Def DEF[NPARAM] = {
    { "vol", "VOLUME", -30, 12, 0, -6, "dB" }, { "width", "WIDTH", 0, 1.5f, 1, 0.75f, "" },
    { "felt", "FELT", -1, 1, 0, 0, "" }, { "touch", "TOUCH", 0.4f, 1.5f, 1, 0.95f, "" }, { "sustain", "SUSTAIN", 0.4f, 2.5f, 1, 1, "x" }, { "strings", "STRINGS", 0, 6, 1, 1, "x" },
    { "bass", "BASS", -9, 9, 0, 0, "dB" }, { "air", "AIR", -9, 9, 0, 0, "dB" },
    { "stage", "STAGE", 0, 1, 0.5f, 0.5f, "" }, { "hall", "HALL", 0, 1, 0.16f, 0.3f, "" }, { "time", "TIME", 0.6f, 9, 2.1f, 2.4f, "sec" }, { "colour", "COLOUR", 0, 1, 0.38f, 0.5f, "" },
    { "cleanup", "CLEAN UP", 0, 1, 1, 0.5f, "" }, { "sag", "SAG", 0, 3, 3, 1.5f, "" } };
inline const char *const GROUP[NPARAM] = { "output", "output", "grand", "grand", "grand", "grand", "tone", "tone", "room", "room", "room", "room", "grand", "feel" };
/* sounds to learn from; whatever is not named stands on its start value */
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", {} },
        { "MOONLIGHT", { { WIDTH, 1.1f }, { FELT, -0.45f }, { SUSTAIN, 1.25f }, { STRINGS, 1.5f }, { BASS, 1 }, { AIR, -1.5f }, { STAGE, 0.6f }, { HALL, 0.32f }, { TIME, 3.6f }, { COLOUR, 0.3f } } },
        { "BLACK VELVET", { { WIDTH, 0.7f }, { FELT, -0.8f }, { TOUCH, 0.75f }, { STRINGS, 0.7f }, { BASS, 2.5f }, { AIR, -4 }, { STAGE, 0.25f }, { HALL, 0.07f }, { TIME, 1.1f }, { COLOUR, 0.25f } } },
        { "NEON RAIN", { { WIDTH, 1.35f }, { FELT, 0.2f }, { SUSTAIN, 1.7f }, { STRINGS, 2.2f }, { BASS, 2 }, { STAGE, 0.75f }, { HALL, 0.55f }, { TIME, 6.5f }, { COLOUR, 0.45f } } } };
    return p;
}
}

class FluegelschlagProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    FluegelschlagProcessor();
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "FLUEGELSCHLAG"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 15.0; }
    int getNumPrograms() override { return (int)fs::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override { return index >= 0 && index < getNumPrograms() ? fs::presets()[(size_t)index].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;

    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    float level(int key) const { return shown[key].load(); }
    int strikes(int key) const { return struck[key].load(); }      /* for the panel: how often a hammer hit, and whether the damper is off the strings */
    bool open(int key) const { return lifted[key].load(); }
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }      /* the player's own sound that is loaded, else empty */
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    juce::AudioProcessorValueTreeState apvts;
private:
    swtd::Tuning tuning;                                                /* M1CR0 or another MTS-ESP master sets the scale */
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &);
    void render(float *l, float *r, int n);
    fl::Player player; fl::Voicing voicing() const; fl::Settings settings() const;
    juce::RangedAudioParameter *params[fs::NPARAM] {};
    std::atomic<float> *raw[fs::NPARAM] {};
    std::atomic<float> shown[fs::SHOWN] {};
    std::atomic<int> struck[fs::SHOWN] {}; std::atomic<bool> lifted[fs::SHOWN] {};
    juce::CriticalSection nameLock; juce::String user;
    float soft = 0;
    std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FluegelschlagProcessor)
};
