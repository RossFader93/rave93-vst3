// SPDX-License-Identifier: GPL-3.0-only
#include "../src/piano/engine.hpp"
#include "../src/layers.hpp"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <set>
#include <vector>
static double energy(piano::Engine& e,unsigned samples,float gate=1.f){
 double s=0;for(unsigned i=0;i<samples;++i){auto v=e.next(gate);assert(std::isfinite(v.left)&&std::isfinite(v.right));assert(std::abs(v.left)<=1&&std::abs(v.right)<=1);s+=v.left*v.left+v.right*v.right;}
 return std::sqrt(s/(2*samples));
}
static double energy(rave93::LayeredEngine& e,unsigned samples){
 double s=0;for(unsigned i=0;i<samples;++i){auto v=e.next();assert(std::isfinite(v.left)&&std::isfinite(v.right));assert(std::abs(v.left)<=1&&std::abs(v.right)<=1);s+=v.left*v.left+v.right*v.right;}
 return std::sqrt(s/(2*samples));
}
static piano::Params dry(){
 auto p=piano::defaults();for(auto i:{piano::Crunch,piano::Drive,piano::Chorus,piano::Space,piano::Echo,piano::Feedback})p[i]=-100;return p;
}
int main(int argc,char** argv){
 const std::filesystem::path bankPath=argc>1?argv[1]:"resources";
 auto bank= piano::Bank::load(bankPath);assert(bank);
 for(unsigned l=0;l<piano::bankLayerCount;++l)for(unsigned i=0;i<piano::bankRootCount;++i){assert(bank->data[l][i].frames()>1000);if(i)assert(bank->data[l][i].root>bank->data[l][i-1].root);}
 {piano::Engine silent;silent.prepare(44100);assert(!silent.loadBank(bankPath/"missing"));silent.midi(0x90,60,127);assert(energy(silent,2000)==0);}
 std::cout<<"PASS complete 90-sample PCM bank, missing-bank silence\n";
 using namespace piano;
 static_assert(rave93::POn==94&&rave93::PianoStart==100&&rave93::AllCount==101+piano::Count);
 for(unsigned j=0;j<rave93::LegacyCount;++j)assert(rave93::isFeedback(j)==((j>=6&&j<11)||(j>=84&&j<94)));
 for(unsigned j=rave93::POn;j<rave93::AllCount;++j)assert(rave93::isFeedback(j)==(j==rave93::PianoReady));
 auto p=defaults();p[Chord]=Minor9;auto chord=voicing(60,p);
 assert(chord.count==5&&chord.notes[0]==60&&chord.notes[1]==63&&chord.notes[2]==67&&chord.notes[3]==70&&chord.notes[4]==74);
 p[Chord]=Custom;p[Interval1]=3;p[Interval2]=3;p[Interval3]=0;p[Interval4]=-12;chord=voicing(60,p);
 assert(chord.count==3&&chord.notes[0]==48&&chord.notes[1]==60&&chord.notes[2]==63);
 for(unsigned mode=0;mode<ChordCount;++mode)for(int n=0;n<128;++n)for(int inv=0;inv<=3;++inv)for(int sp=0;sp<=2;++sp){
  p[Chord]=float(mode);p[Inversion]=float(inv);p[Spread]=float(sp);p[Double]=1;chord=voicing(n,p);
  assert(chord.count>0&&chord.count<=8);for(unsigned j=0;j<chord.count;++j){assert(chord.notes[j]>=0&&chord.notes[j]<=127);if(j)assert(chord.notes[j]>chord.notes[j-1]);}
 }
 std::cout<<"PASS all chord modes, custom deduplication, inversion, spread, sub octave and MIDI bounds\n";
 for(double rate:{44100.,48000.,96000.}){
  Engine e;assert(e.loadBank(bankPath));e.prepare(rate);std::set<uint64_t> hashes;
  for(unsigned preset=0;preset<presetCount;++preset){
   p=defaults();p[Preset]=float(preset);e.reset();e.setParams(p,true);e.midi(0x90,60,110);
   double power=0;uint64_t h=1469598103934665603ull;for(unsigned i=0;i<unsigned(rate*.14);++i){
    auto s=e.next();assert(std::isfinite(s.left)&&std::isfinite(s.right));power+=s.left*s.left+s.right*s.right;
    uint32_t b=0;std::memcpy(&b,&s.left,4);h=(h^b)*1099511628211ull;
   }
   assert(power>1e-4);hashes.insert(h);e.midi(0x80,60,0);
  }
  assert(hashes.size()==presetCount);
 }
 std::cout<<"PASS 6 distinct finite audible piano patches at 44.1/48/96 kHz\n";
 {
  Engine e;assert(e.loadBank(bankPath));e.prepare(44100);p=dry();p[Chord]=Minor9;e.setParams(p,true);e.midi(0x90,60,110);assert(e.heldVoices()==5);assert(energy(e,2000)>.003);
  e.midi(0xb0,64,127);e.midi(0x80,60,0);assert(e.heldVoices()==5);
  p[Chord]=Major;e.setParams(p);e.midi(0x91,60,95);assert(e.heldVoices()==8);
  e.midi(0xb0,64,0);assert(e.heldVoices()==3);e.midi(0x81,60,0);assert(e.heldVoices()==0);
  e.midi(0xb1,120,0);e.midi(0xb0,120,0);assert(e.activeVoices()==0);
  e.reset();p[Chord]=Dom13;e.setParams(p,true);for(int n=45;n<70;++n)e.midi(0x90,uint8_t(n),120);
  assert(e.activeVoices()==voiceCount);assert(energy(e,15000)>.001);e.midi(0xb0,123,0);assert(e.heldVoices()==0);
 }
 std::cout<<"PASS channel-aware sustain, chord changes, note off, panic, and 32-pitch voice stealing\n";
 {
  Engine a,b;assert(a.loadBank(bankPath)&&b.loadBank(bankPath));a.prepare(48000);b.prepare(48000);p=dry();a.setParams(p,true);b.setParams(p,true);
  a.midi(0x90,62,35);b.midi(0x90,62,116);assert(energy(b,4000)>2*energy(a,4000));
  for(unsigned i=0;i<80;++i){p[Preset]=float(i%presetCount);for(unsigned j=Hammer;j<=Feedback;++j)p[j]=i%2?100:-100;p[Chord]=Dom13;p[Double]=1;
   a.setParams(p);a.midi(0x90,uint8_t(42+i%40),127);energy(a,500);if(i%3==0)a.midi(0x80,uint8_t(42+i%40),0);}
  b.reset();assert(energy(b,4096)==0);assert(energy(a,4096)>.0001);
 }
 std::cout<<"PASS velocity dynamics, automation extremes, independent instances and reset\n";
 {
  rave93::LayeredEngine e;assert(e.loadPianoBank(bankPath));e.prepare(44100);auto q=rave93::layerDefaults();assert(q[rave93::POn]==0);q[rave93::AOn]=0;q[rave93::POn]=1;q[rave93::PLow]=48;q[rave93::PHigh]=72;
  auto a=dry();a[Chord]=Minor7;for(unsigned j=0;j<Count;++j)q[rave93::PianoStart+j]=a[j];e.setParams(q,true);
  e.midi(0x90,36,100);assert(e.pianoHeld()==0&&energy(e,4096)==0);
  e.midi(0x90,60,100);assert(e.pianoHeld()==4&&energy(e,4096)>.002);
  q[rave93::PLow]=70;e.setParams(q);e.midi(0x80,60,0);assert(e.pianoHeld()==0);
  e.reset();q[rave93::PLow]=0;q[rave93::PChop]=100;
  q[rave93::MutStart+mutator::Gate]=100;for(unsigned i=0;i<16;++i)q[rave93::MutStart+mutator::Step1+i]=i==0?100:0;
  e.setParams(q,true);e.transport(120,true,true,0);e.midi(0x90,60,110);const double on=energy(e,4000);
  e.transport(120,true,true,.25);energy(e,2000);const double off=energy(e,4000);assert(on>off*8+.002);
  e.transport(120,false,false,0);assert(e.pianoHeld()==0);
  e.reset();q[rave93::PChop]=0;q[rave93::AOn]=q[rave93::BOn]=q[rave93::COn]=q[rave93::MOn]=1;
  e.setParams(q,true);e.midi(0x90,60,127);assert(e.pianoHeld()==4);assert(energy(e,24000)>.001);
  for(unsigned j=0;j<rave93::LayerCount;++j)q[rave93::onParam[j]]=0;e.setParams(q);energy(e,10000);assert(energy(e,4096)==0);
 }
 std::cout<<"PASS independent piano split, note-off after split, native chopper with MUTATOR disabled, transport stop, all five layers, mute\n";
 std::cout<<"ALL PIANO TESTS PASSED\n";
}
