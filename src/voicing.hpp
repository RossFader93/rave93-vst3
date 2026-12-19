// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "voice_display.hpp"
#include <algorithm>
namespace rave93 {
struct CatalogEntry {const char* name;int group,cutoff,attack,release,space,tune;
 const char* quality;int count;int intervals[5];};
inline constexpr CatalogEntry catalog[]={
#include "preset_catalog.inc"
};
static_assert(sizeof(catalog)/sizeof(catalog[0])==160,"160 factory patches required");
struct Voicing {int root=0;int count=0;std::array<int,5> notes{};bool constrained=false;};
inline Voicing voicing(DisplayVoice voice) noexcept {
 Voicing out;
 if(voice.preset<0||voice.preset>=160||voice.note<0||voice.note>127)return out;
 const auto& p=catalog[voice.preset];
 const bool analog=p.group>=3;
 const int nominal=voice.note+p.tune;
 out.root=std::clamp(nominal,0,analog?119:127);
 out.constrained=out.root!=nominal;
 out.count=p.count;
 for(int i=0;i<p.count;++i){
  int n=(analog?nominal:out.root)+p.intervals[i];
  out.notes[i]=analog?std::clamp(n,0,119):n;
  out.constrained|=out.notes[i]!=n;
 }
 return out;
}
constexpr int pitch_class(int note) noexcept {return (note%12+12)%12;}
constexpr int pitch_octave(int note) noexcept {return (note-pitch_class(note))/12-1;}
}
