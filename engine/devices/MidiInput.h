#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

class RtMidiIn;

namespace haskap {
struct KeyPress { int pitch; int velocity; };

class MidiInput {
public:
    MidiInput();
    ~MidiInput();
    std::vector<std::string> ports();
    bool open(unsigned port);
    void close();
    std::optional<KeyPress> nextKey();

private:
    bool initialize();
    std::unique_ptr<RtMidiIn> input_;
    std::vector<unsigned char> message_;
};
}
