// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "params.hpp"
#include "bank.hpp"
#include <array>
#include <vector>
#include <cstdint>
namespace piano {
struct Stereo {float left=0,right=0;};
constexpr unsigned voiceCount=32;
class Engine {
 struct Voice {
  bool active=false,held=false,sustained=false;
  uint8_t channel=0,key=0,note=0;
  uint64_t serial=0;
  const Sample* source=nullptr;const Sample* upper=nullptr;
  double pos=0,upPos=0,detL=0,detR=0,rate=1,upRate=1,detRateL=1,detRateR=1;
  float env=0,attackStep=0,release=0,velocity=0,damping=1,life=1,detMix=0,upperMix=0,age=0;
  Stereo last{},tail{};
 };
 struct Line {std::vector<float> data;size_t pos=0;void resize(size_t n){data.assign(n,0);pos=0;}
  void clear() noexcept{std::fill(data.begin(),data.end(),0.f);pos=0;}
  float read(float delay) const noexcept;
  void push(float x) noexcept {if(!data.empty()){data[pos]=x;if(++pos==data.size())pos=0;}}
 };
 struct Filter {
  float b0=1,b1=0,b2=0,a1=0,a2=0;
  Stereo s1{},s2{};
  void peak(double hz,float db,float q,double sr)noexcept;
  void pass(double hz,bool high,double sr)noexcept;
  Stereo process(Stereo x)noexcept;
  void reset()noexcept{s1=s2={};}
 };
 std::shared_ptr<const Bank> bank;
 std::array<Voice,voiceCount> voices{};std::array<bool,16> sustain{};
 Params p=defaults();std::array<float,12> current{},target{};
 double sr=44100,tempo=140,lfo=0,quantClock=1;
 float smooth=0,tailDecay=0,compEnv=0,compAttack=0,compRelease=0;
 Stereo heldPCM{},dc{};
 unsigned filterClock=0;
 uint64_t serial=0;
 Filter hp,low,mid,high,air,antiAlias,reconstruct;
 Line chorusL,chorusR,echoL,echoR,roomL,roomR;
 Stereo renderVoice(Voice& v) noexcept;
 void trigger(uint8_t channel,uint8_t key,uint8_t note,uint8_t vel,float chordGain) noexcept;
 void release(uint8_t ch,bool hard) noexcept;
 void updateFilters()noexcept;
public:
 Engine()=default;
 bool loadBank(const std::filesystem::path& path) noexcept{reset();bank=Bank::load(path);return bool(bank);}
 bool bankReady()const noexcept{return bool(bank);}
 void prepare(double rate);
 void reset() noexcept;
 void setParams(const Params& values,bool immediate=false) noexcept;
 void setTempo(double bpm) noexcept;
 void midi(uint8_t status,uint8_t d1,uint8_t d2) noexcept;
 Stereo next(float gate=1.f) noexcept;
 unsigned activeVoices() const noexcept;
 unsigned heldVoices() const noexcept;
};
}
