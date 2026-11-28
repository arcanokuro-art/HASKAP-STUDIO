#include "MidiInput.h"

#include <RtMidi.h>

namespace haskap {
MidiInput::MidiInput() = default;
MidiInput::~MidiInput() = default;

bool MidiInput::initialize()
{
    if (input_)
        return true;
    try {
        input_ = std::make_unique<RtMidiIn>(RtMidi::UNSPECIFIED, "Haskap Studio", 256);
        return true;
    } catch (const RtMidiError &) {
        return false;
    }
}

std::vector<std::string> MidiInput::ports()
{
    std::vector<std::string> ports;
    if (!initialize())
        return ports;
    try {
        const auto count = input_->getPortCount();
        for (unsigned index = 0; index < count; ++index)
            ports.push_back(input_->getPortName(index));
    } catch (const RtMidiError &) {
        ports.clear();
    }
    return ports;
}

bool MidiInput::open(unsigned port)
{
    if (!initialize())
        return false;
    try {
        input_->closePort();
        input_->openPort(port);
        return input_->isPortOpen();
    } catch (const RtMidiError &) {
        return false;
    }
}

void MidiInput::close()
{
    if (input_)
        input_->closePort();
}

std::optional<KeyPress> MidiInput::nextKey()
{
    if (!input_ || !input_->isPortOpen())
        return {};
    try {
        for (int index = 0; index < 64; ++index) {
            input_->getMessage(&message_);
            if (message_.empty())
                break;
            if (message_.size() == 3 && (message_[0] & 0xf0) == 0x90
                && message_[1] < 128 && message_[2] > 0 && message_[2] < 128)
                return KeyPress{message_[1], message_[2]};
        }
    } catch (const RtMidiError &) {
        close();
    }
    return {};
}
}
