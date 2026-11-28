#include "Output.h"

#include <portaudio.h>
#include <algorithm>
#include <cmath>
#include <utility>

namespace haskap {
Output::Output() : initialized_(Pa_Initialize() == paNoError) {}

Output::~Output()
{
    stop();
    if (initialized_)
        Pa_Terminate();
}

std::vector<Device> Output::devices() const
{
    std::vector<Device> result;
    if (!initialized_)
        return result;
    const int count = Pa_GetDeviceCount();
    for (int id = 0; id < count; ++id) {
        const auto *info = Pa_GetDeviceInfo(id);
        if (info && info->maxOutputChannels >= 2 && info->defaultSampleRate > 0)
            result.push_back({id, info->name, unsigned(info->defaultSampleRate)});
    }
    return result;
}

int Output::defaultDevice() const
{
    return initialized_ ? Pa_GetDefaultOutputDevice() : paNoDevice;
}

bool Output::play(int id, Audio audio, bool loop)
{
    stop();
    if (!initialized_ || audio.frames.empty() || !audio.rate)
        return false;
    const auto *info = Pa_GetDeviceInfo(id);
    if (!info || info->maxOutputChannels < 2)
        return false;
    const PaStreamParameters parameters{id, 2, paFloat32, info->defaultLowOutputLatency, nullptr};
    audio_ = std::move(audio);
    loop_ = loop;
    cursor_ = 0;
    xruns_.store(0, std::memory_order_relaxed);
    const auto callback = [](const void *, void *output, unsigned long frames,
                             const PaStreamCallbackTimeInfo *, PaStreamCallbackFlags flags, void *user) {
        return static_cast<Output *>(user)->render(static_cast<float *>(output), frames, flags);
    };
    if (Pa_OpenStream(&stream_, nullptr, &parameters, audio_.rate, paFramesPerBufferUnspecified,
                      paClipOff, callback, this) != paNoError) {
        stream_ = nullptr;
        audio_ = {};
        return false;
    }
    if (Pa_StartStream(stream_) != paNoError) {
        stop();
        return false;
    }
    return true;
}

void Output::stop()
{
    if (stream_) {
        Pa_AbortStream(stream_);
        Pa_CloseStream(stream_);
        stream_ = nullptr;
    }
    audio_ = {};
    peak_.store(0, std::memory_order_relaxed);
    position_.store(0, std::memory_order_relaxed);
}

void Output::setGain(float gain) { gain_.store(std::clamp(gain, 0.0f, 1.0f), std::memory_order_relaxed); }
float Output::peak() const { return peak_.load(std::memory_order_relaxed); }
float Output::position() const { return position_.load(std::memory_order_relaxed); }
bool Output::active() const { return stream_ && Pa_IsStreamActive(stream_) == 1; }
int Output::xruns() const { return xruns_.load(std::memory_order_relaxed); }

int Output::render(float *output, unsigned long frames, unsigned long flags) noexcept
{
    if (flags & paOutputUnderflow)
        xruns_.fetch_add(1, std::memory_order_relaxed);
    const auto gain = gain_.load(std::memory_order_relaxed);
    float peak = 0;
    for (unsigned long frame = 0; frame < frames; ++frame) {
        StereoFrame sample{};
        if (cursor_ < audio_.frames.size())
            sample = audio_.frames[cursor_++];
        if (loop_ && cursor_ == audio_.frames.size())
            cursor_ = 0;
        const float left = std::clamp(sample.left * gain, -1.0f, 1.0f);
        const float right = std::clamp(sample.right * gain, -1.0f, 1.0f);
        *output++ = left;
        *output++ = right;
        peak = std::max({peak, std::abs(left), std::abs(right)});
    }
    peak_.store(peak, std::memory_order_relaxed);
    position_.store(float(cursor_) / float(audio_.frames.size()), std::memory_order_relaxed);
    return cursor_ == audio_.frames.size() ? paComplete : paContinue;
}
}
