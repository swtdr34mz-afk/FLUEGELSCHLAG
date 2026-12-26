/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (FLUEGELSCHLAG) */
#include "WindowSize.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace fs;

juce::String fs::shownAs(int param, float v)
{
    auto &d = DEF[param];
    if (param == SAG) { const char *n[] = { "OFF", "LIGHT", "MEDIUM", "HEAVY" }; return n[juce::jlimit(0, 3, juce::roundToInt(v))]; }
    if (param == CLEANUP) return v > 0.5f ? "ON" : "OFF";
    const juce::String u(d.unit);
    if (u == "dB") return (v > 0.05f ? "+" : "") + juce::String(v, 1) + " dB";
    if (u == "Hz") return (v < 10 ? juce::String(v, 2) : juce::String(juce::roundToInt(v))) + " Hz";
    if (u == "s") return juce::String(juce::roundToInt(v * 1000)) + " ms";
    if (u == "sec") return juce::String(v, 1) + " s";
    if (u == "x") return juce::String(v, 2) + " x";
    const int pc = juce::roundToInt(v * 100); return (d.lo < 0 && pc > 0 ? "+" : "") + juce::String(pc);
}
juce::AudioProcessorValueTreeState::ParameterLayout FluegelschlagProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p];
        const juce::ParameterID id { d.id, 1 };
        const juce::String name = juce::String(GROUP[p]) + " " + juce::String(d.name).toLowerCase();
        if (p == SAG) { l.add(std::make_unique<juce::AudioParameterChoice>(id, name, juce::StringArray { "off", "light", "medium", "heavy" }, 3)); continue; }
        if (p == CLEANUP) { l.add(std::make_unique<juce::AudioParameterChoice>(id, name, juce::StringArray { "off", "on" }, 1)); continue; }
        juce::NormalisableRange<float> r(d.lo, d.hi);
        r.setSkewForCentre(d.mid);
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, r, d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { const float v = t.getFloatValue(); const juce::String u(DEF[p].unit); return u == "s" ? v * 0.001f : u.isEmpty() ? v * 0.01f : v; })));
    }
    return l;
}
FluegelschlagProcessor::FluegelschlagProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "FLUEGELSCHLAG", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
    if (const int k = juce::jlimit(0, 3, winsize::kept("touch", 3)); k != 3) params[SAG]->setValueNotifyingHost((float)k / 3.0f);
}
bool FluegelschlagProcessor::isBusesLayoutSupported(const BusesLayout &l) const
{
    auto o = l.getMainOutputChannelSet();
    return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo();
}
fl::Voicing FluegelschlagProcessor::voicing() const
{
    fl::Voicing v; v.hardness = value(FELT); v.dynamic = value(TOUCH); v.decay = value(SUSTAIN); v.sympathy = value(STRINGS); v.soft = soft; return v;
}
fl::Settings FluegelschlagProcessor::settings() const
{
    fl::Settings s; s.sag = juce::roundToInt(value(SAG)); s.cleanUp = value(CLEANUP) > 0.5f ? 1.0f : 0.0f; s.level = juce::Decibels::decibelsToGain(value(VOL), -30.0f); s.width = value(WIDTH); s.bass = value(BASS); s.air = value(AIR);
    s.stage = value(STAGE); s.hall = value(HALL); s.hallTime = value(TIME); s.hallTone = value(COLOUR); return s;
}
void FluegelschlagProcessor::prepareToPlay(double sr, int block)
{
    soft = 0; player.prepare(sr, voicing(), settings()); setLatencySamples(player.latency());
    L.assign((size_t)juce::jmax(block, 512), 0.0f); R = L;
}
void FluegelschlagProcessor::handle(const juce::MidiMessage &m)
{
    if (m.isNoteOn()) { if (!tuning.skips(m.getNoteNumber())) player.noteOn(m.getNoteNumber(), m.getFloatVelocity()); }
    else if (m.isNoteOff()) player.noteOff(m.getNoteNumber());
    else if (m.isController() && m.getControllerNumber() == 64) player.pedal((float)m.getControllerValue() / 127.0f);
    else if (m.isController() && m.getControllerNumber() == 67) { soft = (float)m.getControllerValue() / 127.0f; player.setVoicing(voicing()); }
    else if (m.isAllNotesOff() || m.isAllSoundOff()) player.allOff();
}
void FluegelschlagProcessor::render(float *l, float *r, int n)
{
    while (n > 0) { const int part = juce::jmin(n, 32); player.set(settings()); player.setVoicing(voicing()); player.render(l, r, part); l += part; r += part; n -= part; }
}
void FluegelschlagProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; tuning.update(); player.grand().tuned = tuning.semis;
    const int n = buf.getNumSamples();
    if (L.empty()) return;
    /* in pieces of the buffer's size: a host may send more than it announced, and nothing is allocated here */
    auto out = [&](int from, int to) { while (from < to) { const int c = juce::jmin(to - from, (int)L.size()); render(L.data(), R.data(), c);
        if (buf.getNumChannels() >= 2) { buf.copyFrom(0, from, L.data(), c); buf.copyFrom(1, from, R.data(), c); }
        else if (buf.getNumChannels() == 1) for (int i = 0; i < c; i++) buf.setSample(0, from + i, 0.5f * (L[(size_t)i] + R[(size_t)i]));
        from += c; } };
    int pos = 0;
    for (const auto meta : midi) {
        const int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > pos) { out(pos, at); pos = at; }
        const auto msg = meta.getMessage();
        if (!midiLearn.handle(msg, *this)) handle(msg);
    }
    if (pos < n) out(pos, n);
    for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
    const auto &g = player.grand(); for (int k = 0; k < SHOWN; k++) { shown[k] = g.lv[k]; lifted[k] = g.open(k); struck[k] = g.hits[k]; }
}
void FluegelschlagProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    program = index; setUserName({});
    float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def;
    for (auto &s : presets()[(size_t)index].set) v[s.p] = s.v;
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
void FluegelschlagProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState();
    st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr);
    midiLearn.save(st, *this);
    if (auto xml = st.createXml()) copyXmlToBinary(*xml, dest);
}
void FluegelschlagProcessor::setStateInformation(const void *data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType())) {
            auto t = juce::ValueTree::fromXml(*xml);
            uiScale = (double)t.getProperty("uiScale", 0.0);
            program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString());
            midiLearn.load(t, *this); apvts.replaceState(t);
        }
}
juce::AudioProcessorEditor *FluegelschlagProcessor::createEditor() { return new FluegelschlagEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new FluegelschlagProcessor(); }
