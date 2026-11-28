#pragma once

#include "composition/Pattern.h"

#include <cstdint>
#include <span>
#include <vector>

namespace haskap {
struct StereoFrame { float left; float right; };

struct Audio {
    unsigned rate{};
    std::vector<StereoFrame> frames;
};

Audio tone(unsigned rate);
Audio renderPattern(const Pattern &pattern, int bpm, unsigned rate, int beats = 4, int denominator = 4);
Audio decodeWave(std::span<const std::uint8_t> bytes);
Audio resample(const Audio &audio, unsigned rate);
}
