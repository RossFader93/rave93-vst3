// SPDX-License-Identifier: GPL-3.0-only
#include "DistrhoPlugin.hpp"
#include "engine.hpp"
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
START_NAMESPACE_DISTRHO
class Rave93Plugin final : public Plugin {
 enum Param : uint32_t { Preset, Gain, Cutoff, Attack, Release, Space, Count };
 rave93::Engine engine;
 std::array<std::atomic<float>,Count> params;
 std::array<float,Count> applied;
 bool wasPlaying=false;
 static float valid(uint32_t p,float v) noexcept {
  if(!std::isfinite(v))return p==Gain?100.0f:0.0f;
  if(p==Preset)return std::round(std::max(0.0f,std::min(159.0f,v)));
  if(p==Gain)return std::max(0.0f,std::min(100.0f,v));
  return std::round(std::max(-100.0f,std::min(100.0f,v)));
 }
 void update() noexcept {
  std::array<float,Count> next{};
  for(uint32_t j=0;j<Count;j++)next[j]=params[j].load(std::memory_order_relaxed);
  if(next==applied)return;
  if(next[Preset]!=applied[Preset])engine.setPreset(int(next[Preset]));
  if(next[Gain]!=applied[Gain])engine.setGain(next[Gain]/100.0f);
  if(next[Cutoff]!=applied[Cutoff]||next[Attack]!=applied[Attack]||
     next[Release]!=applied[Release]||next[Space]!=applied[Space])
   engine.setOffsets(int(next[Cutoff]),int(next[Attack]),int(next[Release]),int(next[Space]));
  applied=next;
 }
public:
 Rave93Plugin():Plugin(Count,0,0){
  for(uint32_t j=0;j<Count;j++)params[j].store(j==Gain?100.0f:0.0f,std::memory_order_relaxed);
  applied.fill(-999.0f);
 }
protected:
 const char* getLabel() const override {return "RAVE93";}
 const char* getMaker() const override {return "Ross Fader";}
 const char* getLicense() const override {return "GPL-3.0-only";}
 uint32_t getVersion() const override {return d_version(0,1,0);}
 int64_t getUniqueId() const override {return d_cconst('R','F','9','3');}
 const char* getDescription() const override {return "Jungle technology: RAVE 93 native synthesiser prototype.";}
 const char* getHomePage() const override {return "https://rossfader93.github.io/rave93/";}
 void initParameter(uint32_t index,Parameter& p) override {
  static const char* names[]={"Factory Preset","Output","Cutoff Offset","Attack Offset","Release Offset","Space Offset"};
  static const char* symbols[]={"preset","output","cutoff_offset","attack_offset","release_offset","space_offset"};
  if(index>=Count)return;
  p.name=names[index];p.symbol=symbols[index];p.hints=kParameterIsAutomatable;
  p.ranges.def=0.0f;p.ranges.min=-100.0f;p.ranges.max=100.0f;
  if(index==Preset){
   p.ranges.min=0.0f;p.ranges.max=159.0f;p.hints|=kParameterIsInteger;
   p.enumValues.count=160;p.enumValues.restrictedMode=true;
   p.enumValues.values=new ParameterEnumerationValue[160];
   for(unsigned i=0;i<160;i++){p.enumValues.values[i].value=float(i);p.enumValues.values[i].label=rave93::Engine::presetName(int(i));}
  }else if(index==Gain){
   p.unit="%";p.ranges.min=0.0f;p.ranges.def=100.0f;
  }else p.hints|=kParameterIsInteger;
 }
 float getParameterValue(uint32_t index) const override {return index<Count?params[index].load(std::memory_order_relaxed):0.0f;}
 void setParameterValue(uint32_t index,float value) override {if(index<Count)params[index].store(valid(index,value),std::memory_order_relaxed);}
 void activate() override {
  const double sr=getSampleRate();engine.prepare(sr);applied.fill(-999.0f);update();wasPlaying=false;
  setLatency(sr==44100.0?0u:static_cast<uint32_t>(std::ceil(sr/44100.0)));
 }
 void deactivate() override {engine.reset();wasPlaying=false;}
 void run(const float**,float** outputs,uint32_t frames,const MidiEvent* ev,uint32_t count) override {
  update();
  bool playing=getTimePosition().playing;
  // Stopping the transport should release notes, but live playing while stopped still works.
  if(wasPlaying&&!playing)for(unsigned ch=0;ch<16;ch++)engine.midi(uint8_t(0xb0|ch),123,0);
  wasPlaying=playing;
  uint32_t j=0;
  for(uint32_t i=0;i<frames;i++){
   while(j<count&&ev&&ev[j].frame<=i){
    const auto& m=ev[j++];
    if(m.size==3){engine.midi(m.data[0],m.data[1],m.data[2]);}
   }
   const auto s=engine.next();outputs[0][i]=s.left;outputs[1][i]=s.right;
  }
 }
 DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Rave93Plugin)
};
Plugin* createPlugin(){return new Rave93Plugin();}
END_NAMESPACE_DISTRHO
