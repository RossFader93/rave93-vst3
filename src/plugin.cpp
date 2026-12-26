// SPDX-License-Identifier: GPL-3.0-only
#include "DistrhoPlugin.hpp"
#include "layers.hpp"
#include <string>
#include "voice_display.hpp"
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
START_NAMESPACE_DISTRHO
using rave93::Preset;using rave93::Gain;using rave93::Cutoff;using rave93::Attack;
using rave93::Release;using rave93::Space;using rave93::InputCount;using rave93::Count;
using rave93::voice_count;using rave93::voice_display_max;using rave93::encode_voice;
class Rave93Plugin final : public Plugin {
 rave93::LayeredEngine engine;
 std::array<std::atomic<float>,rave93::AllCount> params;
 rave93::LayerValues applied=rave93::layerDefaults();
 void update(bool immediate=false) noexcept {
  auto next=applied;
  for(unsigned j=0;j<rave93::AllCount;++j)if(!rave93::isFeedback(j))next[j]=params[j].load(std::memory_order_relaxed);
  if(immediate||next!=applied){engine.setParams(next,immediate);applied=next;}
 }
public:
 Rave93Plugin():Plugin(rave93::AllCount,0,0){
  const auto d=rave93::layerDefaults();for(unsigned j=0;j<rave93::AllCount;++j)params[j].store(d[j],std::memory_order_relaxed);
 }
protected:
 const char* getLabel() const override {return "RAVE93";}
 const char* getMaker() const override {return "Ross Fader";}
 const char* getLicense() const override {return "GPL-3.0-only";}
 uint32_t getVersion() const override {return d_version(0,5,0);}
 int64_t getUniqueId() const override {return d_cconst('R','F','9','3');}
 const char* getDescription() const override {return "Jungle technology: five-layer RAVE 93 native synthesiser with MUTATOR and PIANO SYNDICATE.";}
 const char* getHomePage() const override {return "https://rossfader93.github.io/rave93/";}
 void initParameter(uint32_t index,Parameter& p) override {
  static const char* names[]={"Factory Preset","Output","Cutoff Offset","Attack Offset","Release Offset","Space Offset"};
  static const char* symbols[]={"preset","output","cutoff_offset","attack_offset","release_offset","space_offset"};
  if(index>=rave93::AllCount)return;
  if(index==rave93::PianoReady){
   p.name="Piano sample bank ready";p.symbol="piano_bank_ready";p.hints=kParameterIsOutput|kParameterIsInteger;
   p.ranges.def=0;p.ranges.min=0;p.ranges.max=1;return;
  }
  if(index>=Count){
   if(rave93::isFeedback(index)){
    const unsigned k=index-rave93::ExtraFeedback;
    static const char* labels[]={"B live voice 1","B live voice 2","B live voice 3","B live voice 4","B last trigger","C live voice 1","C live voice 2","C live voice 3","C live voice 4","C last trigger"};
    static const char* ids[]={"b_live_1","b_live_2","b_live_3","b_live_4","b_last_trigger","c_live_1","c_live_2","c_live_3","c_live_4","c_last_trigger"};
    p.name=labels[k];p.symbol=ids[k];p.hints=kParameterIsOutput|kParameterIsInteger;
    p.ranges.def=0;p.ranges.min=0;p.ranges.max=float(voice_display_max);return;
   }
   const auto d=rave93::descriptor(index);
   const bool isPiano=index>=rave93::PianoStart;
   const bool mut=index>=rave93::MutStart&&index<rave93::ExtraFeedback;
   const std::string name=isPiano?std::string("PIANO ")+d.name:mut?std::string("MUTATOR ")+d.name:d.name;
   const std::string symbol=isPiano?std::string("piano_")+d.symbol:mut?std::string("mut_")+d.symbol:d.symbol;
   p.name=name.c_str();p.symbol=symbol.c_str();p.unit=d.unit;
   p.hints=kParameterIsAutomatable|(d.integer?kParameterIsInteger:0);
   p.ranges.min=d.lo;p.ranges.max=d.hi;p.ranges.def=d.def;
   if(index==rave93::BPreset||index==rave93::CPreset){
    p.enumValues.count=160;p.enumValues.restrictedMode=true;p.enumValues.values=new ParameterEnumerationValue[160];
    for(unsigned i=0;i<160;++i){p.enumValues.values[i].value=float(i);p.enumValues.values[i].label=rave93::Engine::presetName(int(i));}
   }else if(index==rave93::PianoStart+piano::Preset){
    p.enumValues.count=piano::presetCount;p.enumValues.restrictedMode=true;p.enumValues.values=new ParameterEnumerationValue[piano::presetCount];
    for(unsigned i=0;i<piano::presetCount;++i){p.enumValues.values[i].value=float(i);p.enumValues.values[i].label=piano::patches[i].name;}
   }else if(index==rave93::PianoStart+piano::Chord){
    p.enumValues.count=piano::ChordCount;p.enumValues.restrictedMode=true;p.enumValues.values=new ParameterEnumerationValue[piano::ChordCount];
    for(unsigned i=0;i<piano::ChordCount;++i){p.enumValues.values[i].value=float(i);p.enumValues.values[i].label=piano::chordNames[i];}
   }else if(index==rave93::MutStart+mutator::Division){
    p.enumValues.count=6;p.enumValues.restrictedMode=true;p.enumValues.values=new ParameterEnumerationValue[6];
    for(unsigned i=0;i<6;++i){p.enumValues.values[i].value=float(i);p.enumValues.values[i].label=mutator::divisionNames[i];}
   }
   return;
  }
  if(index>=InputCount){
   static const char* labels[]={"Live voice 1","Live voice 2","Live voice 3","Live voice 4","Last MIDI trigger"};
   static const char* ids[]={"live_voice_1","live_voice_2","live_voice_3","live_voice_4","last_midi_trigger"};
   p.name=labels[index-InputCount];p.symbol=ids[index-InputCount];
   p.hints=kParameterIsOutput | kParameterIsInteger;
   p.ranges.def=0;p.ranges.min=0;p.ranges.max=float(voice_display_max);
   return;
  }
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
 float getParameterValue(uint32_t index) const override {return index<rave93::AllCount?params[index].load(std::memory_order_relaxed):0;}
 void setParameterValue(uint32_t index,float value) override {if(index<rave93::AllCount&&!rave93::isFeedback(index))params[index].store(rave93::validLayer(index,value),std::memory_order_relaxed);}
 void clearFeedback() noexcept {for(unsigned i=0;i<rave93::AllCount;++i)if(rave93::isFeedback(i))params[i].store(0.0f,std::memory_order_relaxed);}
 void activate() override {
  clearFeedback();
  // Resource I/O occurs during activation, never in run().
  if(!engine.pianoBankReady()){
   try{
    const char* bundle=getBundlePath();
    if(bundle&&*bundle){
     const auto base=std::filesystem::u8path(bundle);
     for(const auto& dir:{base/"Contents"/"Resources",base/"Resources",base,base.parent_path()/"Resources",base.parent_path().parent_path()/"Resources"})
      if(engine.loadPianoBank(dir))break;
    }
   }catch(...){}
  }
  const double sr=getSampleRate();engine.prepare(sr);update(true);
  params[rave93::PianoReady].store(engine.pianoBankReady()?1.f:0.f,std::memory_order_relaxed);
  setLatency(sr==44100.0?0u:static_cast<uint32_t>(std::ceil(sr/44100.0)));
 }
 void deactivate() override {engine.reset();clearFeedback();}
 void run(const float**,float** outputs,uint32_t frames,const MidiEvent* ev,uint32_t count) override {
  params[rave93::PianoReady].store(engine.pianoBankReady()?1.f:0.f,std::memory_order_relaxed);
  update();const auto& pos=getTimePosition();const auto& b=pos.bbt;
  const bool timing=b.valid&&b.ticksPerBeat>0&&b.beatsPerBar>0&&b.beatType>0;
  const double quarter=timing?((double(b.bar)-1)*b.beatsPerBar+(double(b.beat)-1)+b.tick/b.ticksPerBeat)*4./b.beatType:0.;
  engine.transport(timing?b.beatsPerMinute:0.,pos.playing,timing,quarter);
  uint32_t j=0;
  for(uint32_t i=0;i<frames;++i){
   while(j<count&&ev&&ev[j].frame<=i){const auto& m=ev[j++];if(m.size==3)engine.midi(m.data[0],m.data[1],m.data[2]);}
   const auto sample=engine.next();outputs[0][i]=sample.left;outputs[1][i]=sample.right;
  }
  for(unsigned k=0;k<3;++k){
   const auto live=engine.live(k);const unsigned base=rave93::feedbackBase[k];
   for(unsigned v=0;v<voice_count;++v)params[base+v].store(float(live[v]),std::memory_order_relaxed);
   params[base+voice_count].store(float(engine.lastTrigger(k)),std::memory_order_relaxed);
  }
 }
 DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Rave93Plugin)
};
Plugin* createPlugin(){return new Rave93Plugin();}
END_NAMESPACE_DISTRHO
