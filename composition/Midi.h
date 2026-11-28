#pragma once

#include "Pattern.h"

#include <cstdint>
#include <span>

namespace haskap {
std::vector<Note> importMidi(std::span<const std::uint8_t> data);
std::vector<std::uint8_t> exportMidi(const std::vector<Note> &notes, int bpm);
}
