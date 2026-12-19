// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <cstdint>
#include <cmath>
namespace rave93 {
// Read-only voice telemetry. Zero is inactive. All packed values are exactly
// representable in a float, and decode after normalized parameter transport.
constexpr int voice_count=4;
constexpr int voice_display_max=160*128;
struct DisplayVoice { int note=-1; int preset=-1; };
constexpr int encode_voice(int note,int preset) noexcept {
 return note>=0&&note<128&&preset>=0&&preset<160?1+note+128*preset:0;
}
inline DisplayVoice decode_voice(float v) noexcept {
 if(!std::isfinite(v)||v<0.5f||v>voice_display_max+0.5f)return {};
 const int n=static_cast<int>(std::lround(v))-1;
 if(n<0||n>=voice_display_max)return {};
 return {n%128,n/128};
}
using VoiceFrame=std::array<int,voice_count>;
// Append feedback parameters after the six unchanged input parameters.
enum Param : uint32_t { Preset, Gain, Cutoff, Attack, Release, Space,
 InputCount, Voice1=InputCount, Voice2, Voice3, Voice4, LastTrigger, Count };
}
