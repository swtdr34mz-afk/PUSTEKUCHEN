/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (PUSTEKUCHEN) */
/* The player's own sounds: one small file each, in Documents/swtdr34mz/PUSTEKUCHEN/Presets (they stay through every update). VOLUME and MPE are not part of a sound. */
#pragma once
#include "PluginProcessor.h"
#include "SwtdFolder.h"

namespace userpresets {
inline juce::File folder()
{
    const juce::File now = swtd::folder::of("PUSTEKUCHEN").getChildFile("Presets");
    return now;
}
inline juce::File file(const juce::String &name) { return folder().getChildFile(name + ".pustekuchen"); }
inline juce::StringArray names()
{
    juce::StringArray n; for (auto &f : folder().findChildFiles(juce::File::findFiles, false, "*.pustekuchen")) n.add(f.getFileNameWithoutExtension());
    n.sortNatural(); return n;
}
/* returns the name it was kept under, empty if it could not be written; over = this one may be replaced */
inline juce::String save(PustekuchenProcessor &p, juce::String name, const juce::String &over)
{
    name = juce::File::createLegalFileName(name.trim()).trim().substring(0, 24).trimCharactersAtEnd(". ").toUpperCase(); if (name.isEmpty()) return {};
    juce::String n = name; for (int i = 2; n != over && file(n).exists(); i++) n = name + " " + juce::String(i);
    juce::XmlElement x("PUSTEKUCHEN"); x.setAttribute("format", 1);
    for (int i = 0; i < pkp::NPARAM; i++) if (pkp::ofTheSound(i)) x.setAttribute(pkp::DEF[i].id, (double)p.value(i));
    if (!folder().createDirectory() || !x.writeTo(file(n))) return {};
    p.setUserName(n); p.soundInst = juce::roundToInt(p.value(pkp::INST)); return n;
}
inline bool load(PustekuchenProcessor &p, const juce::String &name)
{
    const auto x = juce::parseXML(file(name)); if (x == nullptr || !x->hasTagName("PUSTEKUCHEN")) return false;
    for (int i = 0; i < pkp::NPARAM; i++) if (pkp::ofTheSound(i)) { auto *q = p.param(i); double v = x->getDoubleAttribute(pkp::DEF[i].id, pkp::addedLater(i) ? 0.0 : (double)pkp::DEF[i].def); if (!std::isfinite(v)) v = pkp::DEF[i].def; q->setValueNotifyingHost(q->convertTo0to1(juce::jlimit(pkp::DEF[i].lo, pkp::DEF[i].hi, (float)v))); }
    p.setUserName(name); p.soundInst = juce::roundToInt(p.value(pkp::INST)); return true;
}
}
