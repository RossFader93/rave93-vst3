// SPDX-License-Identifier: GPL-3.0-only
#include "../src/layers.hpp"
#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>
#include <vector>
using namespace rave93;
static double rms(LayeredEngine& e,unsigned n){
 double x=0;
 for(unsigned i=0;i<n;++i){auto s=e.next();assert(std::isfinite(s.left)&&std::isfinite(s.right));assert(std::abs(s.left)<=1&&std::abs(s.right)<=1);x+=s.left*s.left+s.right*s.right;}
 return std::sqrt(x/(2*n));
}
static void exact(double sr,int preset){
 Engine original;original.prepare(sr);
 LayeredEngine layered;layered.prepare(sr);auto p=layerDefaults();
 p[Preset]=float(preset);p[Gain]=87.3f;p[Cutoff]=-3;p[Attack]=5;p[Release]=-9;p[Space]=2;
 original.setPreset(preset);original.setGain(p[Gain]/100.f);original.setOffsets(-3,5,-9,2);
 layered.setParams(p,true);
 for(unsigned i=0;i<6000;++i){
  if(i==0){original.midi(0x90,55,115);layered.midi(0x90,55,115);}
  if(i==777){original.midi(0x91,62,95);layered.midi(0x91,62,95);}
  if(i==2000){original.midi(0xb0,64,127);layered.midi(0xb0,64,127);}
  if(i==3000){original.midi(0x80,55,0);layered.midi(0x80,55,0);}
  if(i==3500){original.midi(0xb0,64,0);layered.midi(0xb0,64,0);}
  if(i==4500){original.midi(0x81,62,0);layered.midi(0x81,62,0);}
  auto a=original.next(),b=layered.next();assert(std::memcmp(&a,&b,sizeof(Stereo))==0);
 }
 assert(original.displayVoices()==layered.live(0));
}
static void factorySelection(){
 // Start with every editable parameter changed away from its default.
 // The callback below is the same factory-selection path the editor uses.
 for(unsigned layer:{0u,1u,2u,4u}){
  const int count=layer==4?int(piano::presetCount):160;
  for(int index=0;index<count;++index){
   auto params=layerDefaults();
   for(unsigned i=0;i<AllCount;++i)if(!isFeedback(i)){
    const auto d=descriptor(i);params[i]=d.def==d.hi?d.lo:d.hi;
   }
   const auto before=params;
   // Exercise both loading a new preset and reloading the same one.
   for(int pass=0;pass<2;++pass){
    if(pass==1){
     if(layer==4){params[PianoStart+piano::Brightness]=75;params[PianoStart+piano::Chord]=piano::Minor9;}
     else params[legacyParam[layer][Cutoff]]=75;
    }
    unsigned calls=0, last=AllCount;std::array<bool,AllCount> touched{};
    const auto snapshot=params;
    selectFactorySound(layer,index,[&](unsigned id,float v){
     assert(id<AllCount&&!isFeedback(id)&&!touched[id]);
     assert(v==validLayer(id,v));touched[id]=true;params[id]=v;++calls;last=id;
    });
    if(layer==4){
     assert(calls==piano::Count&&last==PianoStart+piano::Preset);
     for(unsigned j=0;j<piano::Count;++j){
      assert(touched[PianoStart+j]);
      assert(params[PianoStart+j]==(j==piano::Preset?float(index):piano::desc[j].def));
     }
    }else{
     assert(calls==5&&last==legacyParam[layer][Preset]);
     assert(params[last]==float(index));
     for(unsigned j=Cutoff;j<=Space;++j){
      const unsigned id=legacyParam[layer][j];
      assert(touched[id]&&params[id]==descriptor(id).def);
     }
    }
    for(unsigned i=0;i<AllCount;++i)if(!touched[i])assert(params[i]==snapshot[i]&&params[i]==before[i]);
   }
  }
 }
 std::cout<<"PASS factory reloads for all A/B/C and PCM presets; mixer, other layers and chopper unchanged\n";
}
int main(){
 factorySelection();
 for(int i=0;i<160;++i)exact(44100,i);
 for(double sr:{48000.,96000.})for(int i:{0,12,128,144,159})exact(sr,i);
 std::cout<<"PASS exact (bitwise) old engine output with original offsets/gain: 160 presets at 44.1 kHz; five at 48/96 kHz\n";
 {
  LayeredEngine e;e.prepare(44100);auto p=layerDefaults();p[BOn]=p[COn]=p[MOn]=1;
  p[ALow]=48;p[AHigh]=72;p[BLow]=60;p[BHigh]=84;p[CLow]=0;p[CHigh]=47;
  p[MLow]=48;p[MHigh]=127;e.setParams(p,true);
  e.midi(0x90,55,100);assert(e.lastTrigger(0)==encode_voice(55,0));assert(e.lastTrigger(1)==0);assert(e.lastTrigger(2)==0);
  e.midi(0x90,67,110);assert(e.lastTrigger(1)==encode_voice(67,12));
  e.midi(0x91,36,105);assert(e.lastTrigger(2)==encode_voice(36,144));
  assert(rms(e,4096)>.001);
  // Note-off reaches original note even after split changes.
  p[ALow]=75;p[BLow]=75;p[CLow]=75;e.setParams(p);
  e.midi(0x80,55,0);e.midi(0x80,67,0);e.midi(0x81,36,0);
  const VoiceFrame empty{};assert(e.live(0)==empty&&e.live(1)==empty&&e.live(2)==empty);
  for(unsigned j=0;j<4;++j)p[onParam[j]]=0;
  e.setParams(p);rms(e,8192);assert(rms(e,8192)==0);
  std::cout<<"PASS independent MIDI splits, telemetry, post-split note-off, mute and silence\n";
 }
 {
  LayeredEngine e;e.prepare(44100);auto p=layerDefaults();p[AOn]=0;p[MOn]=1;
  e.setParams(p,true);mutator::Engine m;m.prepare(44100);m.setParams(mutator::defaults(),true);
  e.transport(140,false,false,0);m.transport(140,false,true,0);e.midi(0x90,55,107);m.midi(0x90,55,107);
  for(unsigned i=0;i<12000;++i){auto a=e.next();auto b=m.next();assert(a.left==b.left&&a.right==b.right);}
  std::cout<<"PASS MUTATOR solo integration equals approved C++ core at 44.1 kHz\n";
 }
 {
  LayeredEngine e;e.prepare(48000);auto p=layerDefaults();p[BOn]=p[COn]=p[MOn]=1;p[Preset]=0;p[BPreset]=12;p[CPreset]=144;
  p[Gain]=p[BGain]=p[CGain]=100;p[MutStart+mutator::Output]=100;
  p[MutStart+mutator::Drive]=100;p[MutStart+mutator::Resonance]=100;
  e.setParams(p,true);e.transport(170,true,true,0);
  for(int n:{48,55,60,67})e.midi(0x90,uint8_t(n),127);
  assert(rms(e,48000)>.001);
  e.transport(170,false,false,0);rms(e,48000);
  const VoiceFrame empty{};assert(e.live(0)==empty&&e.live(1)==empty&&e.live(2)==empty);
  std::cout<<"PASS four simultaneous layers under high output, independent releases and peak safety\n";
 }
 {
  LayeredEngine e;e.prepare(44100);auto p=layerDefaults();p[Preset]=128;p[AChop]=100;p[MutStart+mutator::Gate]=100;
  for(unsigned i=0;i<16;++i)p[MutStart+mutator::Step1+i]=0;
  p[MutStart+mutator::Step1]=100;e.setParams(p,true);
  e.transport(120,true,true,0);e.midi(0x90,55,110);
  double on=rms(e,5000);
  e.transport(120,true,true,.25);rms(e,1000);double off=rms(e,4000);
  assert(on>off*10+.001);
  std::cout<<"PASS legacy layer chopper using shared sequencer\n";
 }
 {
  LayeredEngine a,b;a.prepare(44100);b.prepare(44100);auto p=layerDefaults();
  p[AOn]=0;p[MOn]=1;b.setParams(p,true);a.midi(0x90,55,110);assert(rms(a,4096)>0);assert(rms(b,4096)==0);
  b.midi(0x90,55,110);a.reset();assert(rms(a,4096)==0);assert(rms(b,4096)>0);
  std::cout<<"PASS independent plugin instances and reset\n";
 }
 std::cout<<"ALL INTEGRATION TESTS PASSED\n";
}
