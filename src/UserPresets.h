/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WUESTENWIND) */
/* The player's own sounds: one small file each, in Documents/swtdr34mz/WUESTENWIND/Presets (they stay through every update). VOLUME and MPE are not part of a sound. */
#pragma once
#include "PluginProcessor.h"
#include "SwtdFolder.h"

namespace userpresets {
inline juce::File folder()
{
    const juce::File now = swtd::folder::of("WUESTENWIND").getChildFile("Presets");
    return now;
}
inline juce::File file(const juce::String &name) { return folder().getChildFile(name + ".wuestenwind"); }
inline juce::StringArray names()
{
    juce::StringArray n; for (auto &f : folder().findChildFiles(juce::File::findFiles, false, "*.wuestenwind")) n.add(f.getFileNameWithoutExtension());
    n.sortNatural(); return n;
}
/* returns the name it was kept under, empty if it could not be written; over = this one may be replaced */
inline juce::String save(WuestenwindProcessor &p, juce::String name, const juce::String &over)
{
    name = juce::File::createLegalFileName(name.trim()).trim().substring(0, 24).trimCharactersAtEnd(". ").toUpperCase(); if (name.isEmpty()) return {};
    juce::String n = name; for (int i = 2; n != over && file(n).exists(); i++) n = name + " " + juce::String(i);
    juce::XmlElement x("WUESTENWIND"); x.setAttribute("format", 1);
    for (int i = 0; i < wwp::NPARAM; i++) if (wwp::ofTheSound(i)) x.setAttribute(wwp::DEF[i].id, (double)p.value(i));
    if (!folder().createDirectory() || !x.writeTo(file(n))) return {};
    p.setUserName(n); return n;
}
inline bool load(WuestenwindProcessor &p, const juce::String &name)
{
    const auto x = juce::parseXML(file(name)); if (x == nullptr || !x->hasTagName("WUESTENWIND")) return false;
    for (int i = 0; i < wwp::NPARAM; i++) if (wwp::ofTheSound(i)) { auto *q = p.param(i); double v = x->getDoubleAttribute(wwp::DEF[i].id, i == wwp::SPLIT ? 0 : wwp::DEF[i].def); /* (sounds from 1.0 have one ney) */ if (!std::isfinite(v)) v = wwp::DEF[i].def; q->setValueNotifyingHost(q->convertTo0to1(juce::jlimit(wwp::DEF[i].lo, wwp::DEF[i].hi, (float)v))); }
    p.setUserName(name); return true;
}
}
