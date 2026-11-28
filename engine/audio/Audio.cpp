#include "Audio.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <numbers>
#include <random>
#include <stdexcept>

namespace haskap {
namespace {
constexpr double cycle = 2 * std::numbers::pi;
constexpr std::size_t maxFrames = 24'000'000;

std::uint32_t little(std::span<const std::uint8_t> bytes)
{
    std::uint32_t result = 0;
    for (std::size_t index = 0; index < bytes.size(); ++index)
        result |= std::uint32_t(bytes[index]) << (8 * index);
    return result;
}

bool tag(std::span<const std::uint8_t> bytes, const char *name)
{
    return bytes.size() >= 4 && std::memcmp(bytes.data(), name, 4) == 0;
}

double oscillator(Voice voice, double phase, double seconds)
{
    switch (voice) {
    case Voice::Sine: return std::sin(phase);
    case Voice::Triangle: return 2 * std::asin(std::sin(phase)) / std::numbers::pi;
    case Voice::Pulse: return std::sin(phase) >= 0 ? 0.7 : -0.7;
    case Voice::Drum: return std::sin(phase * (0.2 + 0.8 * std::exp(-seconds * 28)))
        * std::exp(-seconds * 13);
    }
    return 0;
}
}

Audio tone(unsigned rate)
{
    Audio audio{rate, std::vector<StereoFrame>(rate)};
    for (unsigned frame = 0; frame < rate; ++frame) {
        const double edge = std::min({1.0, frame / (rate * 0.01), (rate - frame - 1) / (rate * 0.01)});
        const float value = float(0.15 * edge * std::sin(cycle * 440 * frame / rate));
        audio.frames[frame] = {value, value};
    }
    return audio;
}

Audio renderPattern(const Pattern &pattern, int bpm, unsigned rate, int beats, int denominator)
{
    const double stepFrames = rate * 240.0 * std::clamp(beats, 1, 16)
        / (std::clamp(bpm, 30, 300) * std::clamp(denominator, 2, 16) * stepsPerBar);
    Audio audio{rate, std::vector<StereoFrame>(std::size_t(std::ceil(stepFrames * stepsPerBar)))};
    if (!rate)
        return audio;
    std::mt19937 random(std::random_device{}());
    std::uniform_int_distribution<int> chance(1, 100);
    const bool solo = std::ranges::any_of(pattern.channels, &Channel::solo);
    for (const auto &channel : pattern.channels) {
        if (channel.mute || (solo && !channel.solo))
            continue;
        const double volume = channel.gain * 0.0018;
        const double left = volume * (1 - std::max(0, channel.pan) / 100.0);
        const double right = volume * (1 + std::min(0, channel.pan) / 100.0);
        const int length = std::clamp(channel.cycleLength, 1, stepsPerBar);
        for (const auto &note : channel.notes) {
            if (note.step < 0 || note.step >= length || note.length < 1)
                continue;
            const double frequency = 440 * std::exp2((note.pitch - 69) / 12.0);
            for (int step = note.step; step < stepsPerBar; step += length) {
                const int probability = channel.probability * note.probability / 100;
                if (probability < 100 && chance(random) > probability)
                    continue;
                const double swing = step % 2 ? std::clamp(pattern.swing, 0, 100) * 0.004 : 0;
                const auto offset = std::clamp(note.offset, -40, 40) / 100.0;
                const auto start = std::size_t(std::max(0.0, step + swing + offset) * stepFrames);
                const auto count = std::min(audio.frames.size() - start,
                                            std::size_t(std::min(note.length, length) * stepFrames));
                for (std::size_t frame = 0; frame < count; ++frame) {
                    const double seconds = double(frame) / rate;
                    const double envelope = std::min({1.0, seconds * 200, (count - frame - 1) * 100.0 / rate});
                    const double value = oscillator(channel.voice, cycle * frequency * seconds, seconds)
                        * envelope * (note.velocity / 127.0);
                    audio.frames[start + frame].left += float(value * left);
                    audio.frames[start + frame].right += float(value * right);
                }
            }
        }
    }
    return audio;
}

Audio decodeWave(std::span<const std::uint8_t> bytes)
{
    if (bytes.size() < 12 || !tag(bytes, "RIFF") || !tag(bytes.subspan(8), "WAVE"))
        throw std::runtime_error("RIFF/WAVE");
    const auto declared = std::size_t(little(bytes.subspan(4, 4)));
    if (declared < 4 || declared > bytes.size() - 8)
        throw std::runtime_error("RIFF");
    bytes = bytes.first(declared + 8);
    std::span<const std::uint8_t> format;
    std::span<const std::uint8_t> data;
    for (std::size_t offset = 12; bytes.size() - offset >= 8;) {
        const auto header = bytes.subspan(offset);
        const auto length = std::size_t(little(header.subspan(4, 4)));
        if (length > header.size() - 8 || length % 2 > header.size() - 8 - length)
            throw std::runtime_error("WAV chunk");
        if (tag(header, "fmt ") && format.empty())
            format = header.subspan(8, length);
        if (tag(header, "data") && data.empty())
            data = header.subspan(8, length);
        offset += 8 + length + length % 2;
    }
    if (format.size() < 16 || data.empty())
        throw std::runtime_error("WAV format");
    const auto type = little(format.first(2));
    const auto channels = little(format.subspan(2, 2));
    const auto rate = little(format.subspan(4, 4));
    const auto stride = little(format.subspan(12, 2));
    const auto bits = little(format.subspan(14, 2));
    const bool pcm = type == 1 && (bits == 8 || bits == 16 || bits == 24 || bits == 32);
    if ((!pcm && !(type == 3 && bits == 32)) || channels < 1 || channels > 2
        || rate < 8000 || rate > 192000 || stride != channels * (bits / 8)
        || data.size() % stride || data.size() / stride > maxFrames)
        throw std::runtime_error("WAV encoding");
    const auto sample = [type, bits](std::span<const std::uint8_t> part) {
        const auto word = little(part.first(bits / 8));
        if (type == 3) {
            const auto value = std::bit_cast<float>(word);
            return std::isfinite(value) ? std::clamp(value, -1.0f, 1.0f) : 0.0f;
        }
        if (bits == 8)
            return (int(word) - 128) / 128.0f;
        const std::uint32_t shifted = word << (32 - bits);
        return float(double(std::bit_cast<std::int32_t>(shifted)) / 2147483648.0);
    };
    Audio audio{rate, std::vector<StereoFrame>(data.size() / stride)};
    for (auto &frame : audio.frames) {
        frame.left = sample(data);
        frame.right = channels == 2 ? sample(data.subspan(bits / 8)) : frame.left;
        data = data.subspan(stride);
    }
    return audio;
}

Audio resample(const Audio &audio, unsigned rate)
{
    if (!rate || !audio.rate || audio.frames.empty())
        return {rate, {}};
    if (audio.rate == rate)
        return audio;
    const double ratio = double(audio.rate) / rate;
    const auto count = std::size_t(std::ceil(audio.frames.size() / ratio));
    if (count > maxFrames)
        throw std::runtime_error("WAV duration");
    Audio output{rate, std::vector<StereoFrame>(count)};
    for (std::size_t index = 0; index < count; ++index) {
        const double source = index * ratio;
        const auto first = std::min(std::size_t(source), audio.frames.size() - 1);
        const auto second = std::min(first + 1, audio.frames.size() - 1);
        const float fraction = float(source - first);
        output.frames[index] = {
            std::lerp(audio.frames[first].left, audio.frames[second].left, fraction),
            std::lerp(audio.frames[first].right, audio.frames[second].right, fraction)
        };
    }
    return output;
}
}
