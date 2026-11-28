#include "composition/Midi.h"
#include "engine/audio/Audio.h"
#include "engine/devices/Output.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string_view>
#include <thread>

namespace {
constexpr std::uint8_t wave[] = {
    'R','I','F','F', 40,0,0,0, 'W','A','V','E',
    'f','m','t',' ', 16,0,0,0, 1,0, 1,0, 0x80,0xbb,0,0, 0,0x77,1,0, 2,0, 16,0,
    'd','a','t','a', 4,0,0,0, 0,0x40, 0,0x80
};

bool check(bool condition, const char *message)
{
    if (!condition)
        std::fprintf(stderr, "%s\n", message);
    return condition;
}

bool reachesOutput()
{
    haskap::Output output;
    const int defaultId = output.defaultDevice();
    const auto devices = output.devices();
    const auto device = std::ranges::find(devices, defaultId, &haskap::Device::id);
    if (!check(device != devices.end(), "No default stereo output"))
        return false;
    if (!check(output.play(defaultId, haskap::tone(device->rate), false), "Could not open default audio output"))
        return false;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (output.active() && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    const bool completed = !output.active() && output.position() == 1.0f && output.xruns() == 0;
    output.stop();
    return check(completed && output.position() == 0, "Output never completed or stop failed");
}

bool core()
{
    auto audio = haskap::decodeWave(wave);
    const auto resampled = haskap::resample(audio, 96000);
    if (!check(audio.rate == 48000 && audio.frames.size() == 2 && audio.frames[0].left == 0.5f
               && audio.frames[0].right == 0.5f && audio.frames[1].left == -1.0f
               && resampled.frames.size() == 4 && resampled.frames[1].left == -0.25f,
               "WAV decode or resampling failed"))
        return false;
    try {
        haskap::decodeWave(std::span(wave).first(sizeof(wave) - 1));
        return check(false, "Truncated WAV was accepted");
    } catch (const std::exception &) {
    }
    haskap::Pattern pattern;
    auto &channel = pattern.channels.front();
    channel.notes = {{0, 60, 2, 100}, {4, 62, 3, 88}};
    channel.pan = -100;
    const auto sequence = haskap::renderPattern(pattern, 120, 48000);
    if (!check(sequence.frames.size() == 96000
               && std::ranges::any_of(sequence.frames, [](auto frame) { return std::abs(frame.left) > 0.01f; })
               && std::ranges::none_of(sequence.frames, [](auto frame) { return frame.right != 0; }),
               "Pattern timing or pan failed"))
        return false;
    channel.probability = 0;
    const auto silent = haskap::renderPattern(pattern, 120, 48000);
    if (!check(std::ranges::none_of(silent.frames, [](auto frame) { return frame.left != 0; }),
               "Zero probability must produce silence"))
        return false;
    channel.notes = {{0, 60, 1, 100}};
    channel.probability = 100;
    channel.cycleLength = 3;
    const auto cycles = haskap::renderPattern(pattern, 120, 48000);
    if (!check(std::ranges::any_of(std::span(cycles.frames).subspan(18000, 6000),
                                  [](auto frame) { return std::abs(frame.left) > 0.01f; }),
               "A three-step cycle must repeat at step four"))
        return false;
    channel.cycleLength = haskap::stepsPerBar;
    channel.notes.front().probability = 0;
    const auto silentNote = haskap::renderPattern(pattern, 120, 48000);
    if (!check(std::ranges::none_of(silentNote.frames, [](auto frame) { return frame.left != 0; }),
               "A note with zero probability must be silent"))
        return false;
    channel.notes.front().probability = 100;
    channel.notes.front().offset = 40;
    const auto delayed = haskap::renderPattern(pattern, 120, 48000);
    if (!check(std::ranges::none_of(std::span(delayed.frames).first(2400), [](auto frame) { return frame.left != 0; })
               && std::ranges::any_of(std::span(delayed.frames).subspan(2400, 6000),
                                     [](auto frame) { return std::abs(frame.left) > 0.01f; }),
               "A positive note offset must leave the beginning silent"))
        return false;
    channel.notes.front().offset = 0;
    const auto oddMeter = haskap::renderPattern(pattern, 120, 48000, 7, 8);
    if (!check(oddMeter.frames.size() == 84000, "A 7/8 bar must render for 1.75 seconds at 120 BPM"))
        return false;
    const auto midi = haskap::exportMidi(channel.notes, 120);
    return check(haskap::importMidi(midi) == channel.notes, "MIDI round-trip failed");
}
void benchmark()
{
    using Clock = std::chrono::steady_clock;
    for (int count : {1, 8, 32}) {
        haskap::Pattern pattern;
        pattern.channels.resize(count);
        for (auto &channel : pattern.channels)
            channel.notes = {{0, 60, 4, 100}, {4, 64, 4, 88}, {8, 67, 4, 100}, {12, 72, 4, 88}};
        std::vector<double> times;
        for (int iteration = 0; iteration < 21; ++iteration) {
            const auto start = Clock::now();
            const auto audio = haskap::renderPattern(pattern, 120, 48000);
            const auto end = Clock::now();
            if (iteration && audio.frames.size() == 96000)
                times.push_back(std::chrono::duration<double, std::milli>(end - start).count());
        }
        std::ranges::sort(times);
        std::printf("%d canales: mediana %.3f ms, p95 %.3f ms\n", count, times.at(9), times.at(18));
    }
}

}

int main(int argc, char **argv)
{
    if (argc == 2 && std::string_view(argv[1]) == "--device")
        return reachesOutput() ? 0 : 1;
    if (argc == 2 && std::string_view(argv[1]) == "--benchmark") {
        benchmark();
        return 0;
    }
    return core() ? 0 : 1;
}
