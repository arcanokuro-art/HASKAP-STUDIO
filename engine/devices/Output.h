#pragma once

#include "engine/audio/Audio.h"

#include <atomic>

namespace haskap {
struct Device {
    int id;
    std::string name;
    unsigned rate;
};

class Output {
public:
    Output();
    ~Output();

    Output(const Output &) = delete;
    Output &operator=(const Output &) = delete;
    std::vector<Device> devices() const;
    int defaultDevice() const;
    bool play(int id, Audio audio, bool loop);
    void stop();
    void setGain(float gain);
    float peak() const;
    float position() const;
    bool active() const;
    int xruns() const;

private:
    bool initialized_{};
    void *stream_{};
    Audio audio_;
    std::size_t cursor_{};
    bool loop_{};
    std::atomic<float> gain_{0.75f};
    std::atomic<float> peak_{};
    std::atomic<float> position_{};
    std::atomic<int> xruns_{};
    int render(float *output, unsigned long frames, unsigned long flags) noexcept;
};
}
