#include "Midi.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <stdexcept>
#include <tuple>

namespace haskap {
namespace {
constexpr int ticksPerStep = 120;
using Bytes = std::vector<std::uint8_t>;

class Reader {
public:
    explicit Reader(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}
    bool empty() const { return bytes_.empty(); }

    std::span<const std::uint8_t> take(std::size_t size)
    {
        if (size > bytes_.size())
            throw std::runtime_error("MIDI truncated");
        const auto result = bytes_.first(size);
        bytes_ = bytes_.subspan(size);
        return result;
    }

    unsigned integer(int size)
    {
        unsigned value = 0;
        for (auto byte : take(size))
            value = (value << 8) | byte;
        return value;
    }

    unsigned variable()
    {
        unsigned value = 0;
        for (int index = 0; index < 4; ++index) {
            const auto byte = integer(1);
            value = (value << 7) | (byte & 127);
            if (byte < 128)
                return value;
        }
        throw std::runtime_error("MIDI delta");
    }

    Reader chunk(const char *tag)
    {
        if (std::memcmp(take(4).data(), tag, 4) != 0)
            throw std::runtime_error("MIDI chunk");
        const auto size = integer(4);
        return Reader(take(size));
    }

private:
    std::span<const std::uint8_t> bytes_;
};

void appendInteger(Bytes &bytes, unsigned value, int size)
{
    while (size > 0)
        bytes.push_back(std::uint8_t(value >> (8 * --size)));
}

void appendVariable(Bytes &bytes, unsigned value)
{
    unsigned shift = 0;
    while ((value >> shift) > 127)
        shift += 7;
    while (shift > 0) {
        bytes.push_back(std::uint8_t(((value >> shift) & 127) | 128));
        shift -= 7;
    }
    bytes.push_back(std::uint8_t(value & 127));
}
}

std::vector<Note> importMidi(std::span<const std::uint8_t> data)
{
    Reader file(data);
    auto header = file.chunk("MThd");
    const auto format = header.integer(2);
    const auto tracks = header.integer(2);
    const auto division = header.integer(2);
    if (format > 1 || !tracks || (format == 0 && tracks != 1) || !division || division >= 0x8000)
        throw std::runtime_error("MIDI header");
    std::vector<Note> notes;
    for (unsigned index = 0; index < tracks; ++index) {
        auto track = file.chunk("MTrk");
        std::array<std::array<std::pair<std::uint64_t, int>, 128>, 16> active{};
        std::uint64_t tick = 0;
        unsigned running = 0;
        while (!track.empty()) {
            tick += track.variable();
            auto status = track.integer(1);
            unsigned first = 0;
            const bool abbreviated = status < 128;
            if (abbreviated) {
                first = status;
                status = running;
            }
            if (status == 0xff || status == 0xf0 || status == 0xf7) {
                running = 0;
                const auto kind = status == 0xff ? track.integer(1) : 0;
                track.take(track.variable());
                if (status == 0xff && kind == 0x2f)
                    break;
                continue;
            }
            if (status < 0x80 || status >= 0xf0)
                throw std::runtime_error("MIDI status");
            running = status;
            const unsigned command = status & 0xf0;
            if (!abbreviated)
                first = track.integer(1);
            const unsigned second = command == 0xc0 || command == 0xd0 ? 0 : track.integer(1);
            if (first >= 128 || second >= 128)
                throw std::runtime_error("MIDI data");
            if (command != 0x80 && command != 0x90)
                continue;
            auto &[start, velocity] = active[status & 15][first];
            if (command == 0x90 && second) {
                start = tick;
                velocity = int(second);
                continue;
            }
            if (!velocity)
                continue;
            const auto step = (start * 4 + division / 2) / division;
            if (step >= stepsPerBar || tick * 4 > std::uint64_t(stepsPerBar) * division)
                throw std::runtime_error("MIDI pattern length");
            const auto length = int(((tick - start) * 4 + division / 2) / division);
            std::erase_if(notes, [step, first](const Note &note) {
                return note.step == int(step) && note.pitch == int(first);
            });
            notes.push_back({int(step), int(first), std::clamp(length, 1, stepsPerBar - int(step)), velocity});
            velocity = 0;
        }
    }
    if (notes.empty())
        throw std::runtime_error("MIDI no notes");
    return notes;
}

std::vector<std::uint8_t> exportMidi(const std::vector<Note> &notes, int bpm)
{
    using Event = std::tuple<int, int, int, int>;
    std::vector<Event> events;
    for (const auto &note : notes) {
        const auto start = std::max(0, note.step * ticksPerStep + note.offset * ticksPerStep / 100);
        const auto end = std::min(stepsPerBar * ticksPerStep, start + note.length * ticksPerStep);
        events.emplace_back(start, 0x90, note.pitch, note.velocity);
        events.emplace_back(end, 0x80, note.pitch, 0);
    }
    std::ranges::sort(events);
    Bytes track{0, 0xff, 0x51, 3};
    appendInteger(track, 60'000'000 / std::clamp(bpm, 30, 300), 3);
    int previous = 0;
    for (const auto &[tick, command, pitch, velocity] : events) {
        appendVariable(track, tick - previous);
        track.insert(track.end(), {std::uint8_t(command), std::uint8_t(pitch), std::uint8_t(velocity)});
        previous = tick;
    }
    track.insert(track.end(), {0, 0xff, 0x2f, 0});
    Bytes file{'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 1, 224, 'M', 'T', 'r', 'k'};
    appendInteger(file, unsigned(track.size()), 4);
    file.insert(file.end(), track.begin(), track.end());
    return file;
}
}
