#pragma once

#include <string>
#include <vector>

namespace haskap {
inline constexpr int stepsPerBar = 16;

enum class Voice { Sine, Triangle, Pulse, Drum };

struct Note {
    int step{};
    int pitch{60};
    int length{1};
    int velocity{100};
    int probability{100};
    int offset{};
    bool operator==(const Note &) const = default;
};

struct Channel {
    std::string name;
    Voice voice{Voice::Sine};
    int gain{75};
    int pan{};
    int probability{100};
    int cycleLength{stepsPerBar};
    bool mute{};
    bool solo{};
    std::vector<Note> notes;
};

struct Pattern {
    std::vector<Channel> channels{Channel{}};
    int swing{};
};
}
