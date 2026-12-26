// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <vector>
namespace piano {
constexpr unsigned bankRootCount=30, bankLayerCount=3, bankRate=44100;
struct Sample {int root=0;std::vector<int16_t> pcm;unsigned frames()const noexcept{return unsigned(pcm.size()/2);}};
struct Bank {
 std::array<std::array<Sample,bankRootCount>,bankLayerCount> data;
 std::array<float,bankRootCount> gain{};
 // Call only from non-audio thread; immutable data is shared across instances.
 static std::shared_ptr<const Bank> load(const std::filesystem::path& directory) noexcept;
};
}
