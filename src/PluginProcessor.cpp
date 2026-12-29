/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (HEILANDZACK) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace hzp;

namespace {
/* which registration of dsp/sounds.h a drawstop pulls, and its level: a full chord is equally loud with every stop and passes the guard (tools/hz_test.cpp) */
struct Pull { const char *name; float gain; };
constexpr Pull PULL[NSOUNDS] = { { "BREATH", .232f }, { "WARM", .137f }, { "CHORALE", .214f }, { "DEEP", .180f }, { "FULL", .227f } };
const hz::Sound &registration(int i) { static const auto all = hz::sounds(); for (auto &s : all) if (std::strcmp(s.name, PULL[i].name) == 0) return s; return all[0]; }
constexpr float NET = .82f;
}
juce::String hzp::shownAs(int p, float v)
{
    if (p == SOUND) return SOUNDNAME[juce::jlimit(0, NSOUNDS - 1, juce::roundToInt(v))];
    if (p == VOL || p == BASS) return (v > .05f ? "+" : "") + juce::String(std::abs(v) < .05f ? 0.f : v, 1) + " dB";
    return juce::String(juce::roundToInt(v * 100));
}
juce::AudioProcessorValueTreeState::ParameterLayout HeilandzackProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (p == SOUND) { juce::StringArray a; for (auto *n : SOUNDNAME) a.add(n); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { return t.getFloatValue() * (p == VOL || p == BASS ? 1.f : .01f); })));
    }
    return l;
}
HeilandzackProcessor::HeilandzackProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "HEILANDZACK", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
}
bool HeilandzackProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void HeilandzackProcessor::prepareToPlay(double sr, int)
{
    for (int i = 0; i < NSOUNDS; i++) { auto &o = organ[i]; o = hz::Organ(); o.tuned = tuning.semis; o.prepare((float)sr); hz::choose(o, registration(i)); rings[i] = 0; sizeNow[i] = mixNow[i] = -1; }
    guard.prepare((float)sr, NET); std::fill(std::begin(down), std::end(down), false); std::fill(std::begin(waits), std::end(waits), false); for (auto &l : lit) l = 0;
    pedal = false; wheel = bend = 0; cc11 = cc2 = 1; played = -1; at = hz::BL; now = juce::roundToInt(value(SOUND)); vol = volS = juce::Decibels::decibelsToGain(value(VOL), -30.f); setLatencySamples((int)(sr * .002));
}
/* the knobs, once for every 32 samples. 50 on MIX, SIZE, SHINE and WIND is the organ as it was voiced */
void HeilandzackProcessor::controls()
{
    if (const int s = juce::roundToInt(value(SOUND)); s != now) change(s);
    if (const int f = finger.load(); f != played) { if (played >= 0 && !down[played]) { for (auto &o : organ) o.off(played); } played = f; if (f >= 0 && !down[f]) organ[now].on(f, .5f); }
    const float w = value(WIND), wind = (w < .5f ? 2 * w : 1 + 4 * (w - .5f)) + 2 * wheel, sh = value(SHINE) - .5f, m = value(MIX), z = std::exp2((value(SIZE) - .5f) * (value(SIZE) < .5f ? 3.4f : 2.2f)), sw = value(SWELL) * cc11 * cc2;
    for (int i = 0; i < NSOUNDS; i++) {
        auto &o = organ[i]; if (i == now || rings[i] > 0) {
            o.windKnob = juce::jmin(3.f, wind); o.bassKnob = juce::Decibels::decibelsToGain(value(BASS)); o.shine = sh > 0 ? 3.2f * sh : 1.5f * sh; o.tremGo = value(TREM); o.swell = sw; o.bend = bend;
            if (z != sizeNow[i] || m != mixNow[i]) { if (z != sizeNow[i]) o.sizeAs(z); sizeNow[i] = z; mixNow[i] = m; o.mixAs(m < .5f ? 1 + .8f * (.5f - m) : 2 * (1 - m), (m < .5f ? 2 * m : 1 + 2.6f * (m - .5f)) * std::pow(z, -.4f)); } } }
}
/* another drawstop under held keys: they go on speaking with the new pipes */
void HeilandzackProcessor::change(int s)
{
    auto &a = organ[now]; a.pedalSustain(false); for (int n = 0; n < 128; n++) a.off(n);
    now = s; auto &b = organ[now]; b.pedalSustain(false); for (int n = 0; n < 128; n++) b.off(n);
    b.pedalSustain(pedal); for (int n = 0; n < 128; n++) if (down[n] || waits[n] || n == played) { b.on(n, .5f); if (!down[n] && n != played) b.off(n); }
}
void HeilandzackProcessor::on(int n, float v) { juce::ignoreUnused(v); down[n] = true; waits[n] = false; organ[now].on(n, .5f); }      /* a key of an organ is open or shut: velocity means nothing to it */
void HeilandzackProcessor::off(int n) { if (!down[n]) return; down[n] = false; waits[n] = pedal; if (n != played) organ[now].off(n); }
void HeilandzackProcessor::silence() { std::fill(std::begin(down), std::end(down), false); std::fill(std::begin(waits), std::end(waits), false); pedal = false; for (auto &o : organ) { o.pedalSustain(false); for (int n = 0; n < 128; n++) o.off(n); } }
void HeilandzackProcessor::handle(const juce::MidiMessage &m)
{
    if (m.isNoteOn()) { if (!tuning.skips(m.getNoteNumber())) on(m.getNoteNumber(), m.getFloatVelocity()); }
    else if (m.isNoteOff()) off(m.getNoteNumber());
    else if (m.isPitchWheel()) bend = 2.f * (float)(m.getPitchWheelValue() - 8192) / 8192.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) silence();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) {
        case 1: wheel = x; break; case 2: cc2 = x; break; case 11: cc11 = x; break;
        case 121:   /* all controllers back: the pedal is up */
        case 64: pedal = m.getControllerNumber() == 64 && x >= .5f; organ[now].pedalSustain(pedal); if (!pedal) std::fill(std::begin(waits), std::end(waits), false); break; default: break; } }
}
/* the next 32 samples */
void HeilandzackProcessor::fill()
{
    controls(); at = 0; std::fill(std::begin(fl), std::end(fl), 0.f); std::fill(std::begin(fr), std::end(fr), 0.f);
    for (int i = 0; i < NSOUNDS; i++) {
        auto &o = organ[i]; if (!o.silent()) rings[i] = juce::jmax(1.f, o.t60 * sizeNow[i] * 1.7f); if (rings[i] <= 0) continue;
        rings[i] -= (float)hz::BL / (float)getSampleRate(); float a[hz::BL], b[hz::BL]; o.block(a, b);
        for (int q = 0; q < hz::BL; q++) if (!std::isfinite(a[q] + b[q])) { const bool same = i == now; o.prepare((float)getSampleRate()); hz::choose(o, registration(i)); sizeNow[i] = mixNow[i] = -1; std::fill(std::begin(a), std::end(a), 0.f); std::fill(std::begin(b), std::end(b), 0.f); if (same) silence(); break; }
        for (int q = 0; q < hz::BL; q++) { fl[q] += PULL[i].gain * a[q]; fr[q] += PULL[i].gain * b[q]; } }
    const float to = juce::Decibels::decibelsToGain(value(VOL), -30.f);
    for (int q = 0; q < hz::BL; q++) {
        volS += (to - volS) * .0015f; vol += (volS - vol) * .0015f; float x = vol * fl[q], y = vol * fr[q]; guard.run(x, y);
        auto safe = [](float v) { return v > .9f ? .9f + .07f * std::tanh((v - .9f) / .07f) : v < -.9f ? -.9f + .07f * std::tanh((v + .9f) / .07f) : v; };
        fl[q] = safe(x); fr[q] = safe(y); if (!std::isfinite(fl[q]) || !std::isfinite(fr[q])) { fl[q] = fr[q] = 0; guard.prepare((float)getSampleRate(), NET); } }
}
void HeilandzackProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(), chans = buf.getNumChannels(); if (organ[0].stops.empty()) { buf.clear(); return; }
    tuning.update();
    int pos = 0; auto out = [&](int to) { while (pos < to) { if (at >= hz::BL) fill(); const int k = juce::jmin(to - pos, hz::BL - at);
        if (chans >= 2) { buf.copyFrom(0, pos, fl + at, k); buf.copyFrom(1, pos, fr + at, k); } else if (chans == 1) for (int i = 0; i < k; i++) buf.setSample(0, pos + i, .5f * (fl[at + i] + fr[at + i]));
        at += k; pos += k; } };
    for (const auto meta : midi) { out(juce::jlimit(pos, n, meta.samplePosition)); if (meta.numBytes > 3) continue; const auto m = meta.getMessage(); if (!midiLearn.handle(m, *this, false)) handle(m); }
    out(n); for (int ch = 2; ch < chans; ch++) buf.clear(ch, 0, n);
    uint32_t l[4] {}; for (int k = 0; k < 128; k++) if (down[k] || waits[k] || k == played) l[k >> 5] |= 1u << (k & 31);
    for (int i = 0; i < 4; i++) lit[i] = l[i];
}
void HeilandzackProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program = i; setUserName({}); float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : presets()[(size_t)i].set) v[s.p] = s.v;
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
void HeilandzackProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); midiLearn.save(st, *this);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void HeilandzackProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); midiLearn.load(t, *this); apvts.replaceState(t); }
}
juce::AudioProcessorEditor *HeilandzackProcessor::createEditor() { return new HeilandzackEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new HeilandzackProcessor(); }
