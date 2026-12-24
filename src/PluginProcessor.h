/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (HEILANDZACK) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "sounds.h"
#include "SwtdMidiLearn.h"
#include "SwtdTuning.h"

namespace hzp {
enum Param { SOUND, BASS, SHINE, WIND, TREM, MIX, SIZE, SWELL, VOL, NPARAM };
enum { BREATH, WARM, CHORALE, DEEP, FULL, NSOUNDS };      /* the five drawstops, left to right */
inline const char *const SOUNDNAME[NSOUNDS] = { "BREATH", "WARM", "CHORALE", "DEEP", "FULL" };
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p != VOL; }
struct Def { const char *id, *name; float lo, hi, def; };
inline const Def DEF[NPARAM] = {
    { "sound", "SOUND", 0, NSOUNDS - 1, BREATH }, { "bass", "BASS", -9, 9, 0 }, { "shine", "SHINE", 0, 1, .5f }, { "wind", "WIND", 0, 1, .5f }, { "trem", "TREMULANT", 0, 1, 0 },
    { "mix", "MIX", 0, 1, .5f }, { "size", "SIZE", 0, 1, .5f }, { "swell", "SWELL", 0, 1, 1 }, { "vol", "VOLUME", -30, 12, 0 } };
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", {} },                                                     /* BREATH as it was voiced */
        { "SILENT NIGHT", { { SOUND, WARM }, { SIZE, .58f } } },
        { "MIDNIGHT MASS", { { SOUND, DEEP }, { WIND, .58f }, { SHINE, .42f }, { SIZE, .60f } } },
        { "HALLELUJAH", { { SOUND, FULL }, { SIZE, .56f } } } };
    return p;
}
}
class HeilandzackProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    HeilandzackProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "HEILANDZACK"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    int getNumPrograms() override { return (int)hzp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? hzp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    bool speaks(int key) const { return key >= 0 && key < 128 && (lit[key >> 5].load() >> (key & 31) & 1u) != 0; }      /* for the picture */
    void touch(int key) { finger = key; }                               /* a pipe of the picture is held down (-1: none) */
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    float passed() const { return guard.g; }                            /* what the guard lets through, 1: everything */
    int awake() const { int n = 0; for (float r : rings) n += r > 0; return n; }      /* organs that are being computed */
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &);
    void on(int note, float vel); void off(int note); void silence(); void change(int sound); void controls(); void fill();
    /* one organ for every drawstop: while the new one speaks the old one rings on in its church. an organ that is silent is not computed */
    swtd::Tuning tuning;                                                /* M1CR0 or another MTS-ESP master sets the scale */
    hz::Organ organ[hzp::NSOUNDS]; float rings[hzp::NSOUNDS] {}, sizeNow[hzp::NSOUNDS] {}, mixNow[hzp::NSOUNDS] {}; int now = 0; pk::Guard guard;
    bool down[128] {}, pedal = false, waits[128] {}; float wheel = 0, cc11 = 1, cc2 = 1, bend = 0, vol = 1, volS = 1; int played = -1; std::atomic<int> finger { -1 };
    float fl[hz::BL] {}, fr[hz::BL] {}; int at = hz::BL;
    juce::RangedAudioParameter *params[hzp::NPARAM] {}; std::atomic<float> *raw[hzp::NPARAM] {};
    std::atomic<uint32_t> lit[4] {};
    juce::CriticalSection nameLock; juce::String user;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HeilandzackProcessor)
};
