/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (FLUEGELSCHLAG) */
/* The player's own sounds: one small file each, in Documents/swtdr34mz/FLUEGELSCHLAG/Presets (they stay through every update). VOLUME and SAG are not part of a sound. */
#pragma once
#include "PluginProcessor.h"
#include "SwtdFolder.h"

namespace userpresets {
inline juce::File folder()
{
    const juce::File now = swtd::folder::of("FLUEGELSCHLAG").getChildFile("Presets");
    return now;
}
inline juce::File file(const juce::String &name) { return folder().getChildFile(name + ".fluegelschlag"); }
inline juce::StringArray names()
{
    juce::StringArray n; for (auto &f : folder().findChildFiles(juce::File::findFiles, false, "*.fluegelschlag")) n.add(f.getFileNameWithoutExtension());
    n.sortNatural(); return n;
}
/* returns the name it was kept under, empty if it could not be written; over = this one may be replaced */
inline juce::String save(FluegelschlagProcessor &p, juce::String name, const juce::String &over)
{
    name = juce::File::createLegalFileName(name.trim()).trim().substring(0, 24).trimCharactersAtEnd(". ").toUpperCase(); if (name.isEmpty()) return {};
    juce::String n = name; for (int i = 2; n != over && file(n).exists(); i++) n = name + " " + juce::String(i);
    juce::XmlElement x("FLUEGELSCHLAG"); x.setAttribute("format", 1);
    for (int i = 0; i < fs::NPARAM; i++) if (fs::ofTheSound(i)) x.setAttribute(fs::DEF[i].id, (double)p.value(i));
    if (!folder().createDirectory() || !x.writeTo(file(n))) return {};
    p.setUserName(n); return n;
}
inline bool load(FluegelschlagProcessor &p, const juce::String &name)
{
    const auto x = juce::parseXML(file(name)); if (x == nullptr || !x->hasTagName("FLUEGELSCHLAG")) return false;
    for (int i = 0; i < fs::NPARAM; i++) if (fs::ofTheSound(i)) { auto *q = p.param(i); double v = x->getDoubleAttribute(fs::DEF[i].id, fs::DEF[i].def); if (!std::isfinite(v)) v = fs::DEF[i].def; q->setValueNotifyingHost(q->convertTo0to1(juce::jlimit(fs::DEF[i].lo, fs::DEF[i].hi, (float)v))); }
    p.setUserName(name); return true;
}
}
