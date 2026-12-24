/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WUESTENWIND) */
/* The recorded tones and the breath's noises: made once for all windows of the plugin (juce::SharedResourcePointer). */
#pragma once
#include <juce_core/juce_core.h>
#include "BinaryData.h"
#include "ney.h"
struct Tones { Tones() { static_assert(BinaryData::tones_rawSize >= ww::alive::RAWLEN * 2, "res/tones.raw and dsp/tones.inc belong together"); pcm.resize((size_t)ww::alive::RAWLEN); std::memcpy(pcm.data(), BinaryData::tones_raw, pcm.size() * 2); bank.make(pcm.data()); } std::vector<int16_t> pcm; ww::alive::Bank bank; };
