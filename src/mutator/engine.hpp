// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "params.hpp"
#include <array>
#include <vector>
#include <cstdint>
namespace mutator {
struct Stereo {float left=0,right=0;};
constexpr unsigned voiceCount=4;
class Engine {
 struct Voice {
  bool active=false,held=false,sustained=false,releasing=false;
  uint8_t channel=0,note=0;
  uint64_t age=0;
  double phase=0,elapsed=0;
  double detPhase[4]{};
  float env=0,velocity=0,noiseHP=0,noiseLP=0;
  Stereo last{},tail{};
  float filterL=0,filterR=0,bandL=0,bandR=0;
  float hpL=0,hpR=0,decL=0,decR=0,dec2L=0,dec2R=0;
  uint32_t rng=93;
 };
 std::array<Voice,voiceCount> voices{};
 std::array<bool,16> sustain{};
 std::array<float,16> bend{};
 std::vector<float> chorusL,chorusR,delayL,delayR;
 size_t chorusPos=0,delayPos=0;
 Params target=defaults(),p=target;
 double sr=44100,tempo=140,beat=0,chorusPhase=0;
 float bassState=0,gateState=1,echoSamples=0;
 Stereo lastOut{},killTail{};
 uint64_t serial=0;
 unsigned currentStep=0;
 bool hostPlaying=false;
 static constexpr unsigned oversampling=4;
 static float saturate(float x) noexcept;
 static float wavSaw(double z,double dt) noexcept;
 static float wavPulse(double z,double width,double dt) noexcept;
 static float alphaWave(double z,double w,double dt) noexcept;
 static float triangle(double z) noexcept;
 static float pitchCurve(double t,double time,float rebound) noexcept;
 float smoothCoeff=0,gateCoeff=0,bassCoeff=0,dcCoeff=0,decCoeff=0,noiseHC=0,noiseLC=0,tailCoeff=0;
 float cutoffHz=0,filterF=0,filterQ=0;
 Stereo renderVoice(Voice& v,float attackStep,float releaseStep) noexcept;
 float tap(const std::vector<float>& a,size_t pos,float delay) const noexcept;
 void noteOn(uint8_t ch,uint8_t n,uint8_t vel) noexcept;
 void noteOff(uint8_t ch,uint8_t n) noexcept;
 void releaseAll(uint8_t ch,bool hard) noexcept;
public:
 Engine()=default;
 void prepare(double rate);
 void reset() noexcept;
 void setParams(const Params& a,bool immediate=false) noexcept;
 void midi(uint8_t status,uint8_t d1,uint8_t d2) noexcept;
 // Host beat is the position in quarter notes measured from project origin.
 // When stopped or BBT is unavailable, the internal clock runs.
 void transport(double bpm,bool playing,bool positionValid,double quarterBeat) noexcept;
 Stereo next() noexcept;
 unsigned step() const noexcept {return currentStep;}
 unsigned activeVoices() const noexcept;
};
}
