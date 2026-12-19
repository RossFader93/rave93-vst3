// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <memory>
#include "voice_display.hpp"
namespace rave93 {
constexpr int preset_count=160;
struct MidiEvent { uint32_t frame; uint8_t status, data1, data2; };
struct Stereo { float left, right; };
class Engine {
public:
    Engine();
    ~Engine();
    Engine(const Engine&)=delete;
    Engine& operator=(const Engine&)=delete;
    void prepare(double rate) noexcept;
    void reset() noexcept;
    void setPreset(int index) noexcept;
    void setGain(float linear) noexcept;
    void setOffsets(int cutoff, int attack, int release, int space) noexcept;
    void midi(uint8_t status, uint8_t data1, uint8_t data2) noexcept;
    Stereo next() noexcept;
    void process(float* left, float* right, uint32_t frames,
                 const MidiEvent* events=nullptr, uint32_t count=0) noexcept;
    // Audio-thread-only observational snapshot of held/sustained, non-ended voices.
    VoiceFrame displayVoices() const noexcept;
    static const char* presetName(int index) noexcept;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
