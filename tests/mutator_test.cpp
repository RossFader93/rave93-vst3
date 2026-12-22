// SPDX-License-Identifier: GPL-3.0-only
#include "../src/mutator/engine.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>
#include <chrono>
using namespace mutator;
static double energy(Engine& e,unsigned n) {
 double sum=0;for(unsigned i=0;i<n;++i){
  auto s=e.next();assert(std::isfinite(s.left)&&std::isfinite(s.right));
  assert(std::abs(s.left)<=.951f&&std::abs(s.right)<=.951f);
  sum+=double(s.left)*s.left+double(s.right)*s.right;
 }return std::sqrt(sum/(n*2.));
}
static std::vector<Stereo> scenario(double rate,unsigned block){
 Engine e;e.prepare(rate);auto p=factory(5);p[Delay]=30;e.setParams(p,true);
 std::vector<Stereo> a(24000);for(unsigned b=0;b<a.size();b+=block){
  // No host BBT: use the continuous internal clock independent of block size.
  e.transport(140,false,false,0);
  for(unsigned i=b;i<std::min(unsigned(a.size()),b+block);++i){
   if(i==0)e.midi(0x90,55,117);
   if(i==3000)e.midi(0x90,62,80);
   if(i==6000){p[Morph]=100;e.setParams(p);}
   if(i==9000)e.midi(0x80,55,0);
   if(i==12000)e.midi(0xb0,64,127);
   if(i==14000)e.midi(0x90,62,0);
   if(i==16000)e.midi(0xb0,64,0);
   a[i]=e.next();
  }
 }return a;
}
int main(){
 auto start=std::chrono::steady_clock::now();
 static_assert(factoryCount==12,"All twelve original factory starting patches must be available");
 for(unsigned i=0;i<factoryCount;++i){
  const auto p=factory(i);
  for(unsigned j=0;j<Count;++j)assert(p[j]==valid(j,p[j]));
  for(unsigned j=0;j<i;++j)assert(p!=factory(j));
 }
 assert(factory(8)[Morph]<20&&factory(9)[Cutoff]<factory(8)[Cutoff]);
 assert(factory(10)[PitchSweep]>factory(8)[PitchSweep]&&factory(10)[PwmRate]>factory(8)[PwmRate]);
 assert(factory(11)[Chop]==100&&factory(11)[Division]==3);
 std::cout<<"PASS twelve distinct, valid factory starting patches, including four Mentasm variations\n";
 for(double sr:{44100.,48000.,96000.}){
  for(unsigned preset=0;preset<factoryCount;++preset){
   Engine e;e.prepare(sr);auto p=factory(preset);e.setParams(p,true);
   for(int note:{24,36,55,72,96,127}){
    e.reset();e.midi(0x90,uint8_t(note),100);assert(e.activeVoices()==1);
    const auto rms=energy(e,4096);if(rms<=.0001)std::cerr<<"Silent: "<<sr<<" preset "<<preset<<" note "<<note<<" rms "<<rms<<"\n";assert(rms>0.0001);
    e.midi(0x80,uint8_t(note),0);energy(e,unsigned(sr*1.6));assert(e.activeVoices()==0);
   }
  }
  // Different host blocks give exactly identical core output.
  auto a=scenario(sr,64),b=scenario(sr,4096);assert(a.size()==b.size());
  for(unsigned i=0;i<a.size();++i)assert(a[i].left==b[i].left&&a[i].right==b[i].right);
  std::cout<<sr<<" Hz: preset/note/finite/release and block invariance PASS\n";
 }
 {
  Engine e;e.prepare(44100);auto p=defaults();p[Chop]=0;p[Delay]=0;e.setParams(p,true);
  assert(energy(e,4096)==0);
  e.midi(0x90,55,120);e.midi(0xb0,64,127);e.midi(0x80,55,0);
  energy(e,40000);assert(e.activeVoices()==1);
  e.midi(0xb0,64,0);energy(e,40000);assert(e.activeVoices()==0);
  for(unsigned i=0;i<8;++i)e.midi(0x90,uint8_t(48+i),100);
  assert(e.activeVoices()==4);energy(e,4096);
  e.midi(0xb0,120,0);assert(e.activeVoices()==0);
  e.midi(0x91,55,100);e.midi(0x90,55,100);assert(e.activeVoices()==2);
  e.midi(0x81,55,0);energy(e,40000);assert(e.activeVoices()==1);
  e.midi(0xb0,123,0);energy(e,40000);assert(e.activeVoices()==0);
  e.midi(0x90,55,0);assert(e.activeVoices()==0);
  std::cout<<"Sustain, velocity-zero, channel independence, voice stealing and panic PASS\n";
 }
 {
  Engine e;e.prepare(48000);Params p=defaults();p[Chop]=100;p[Gate]=100;p[Division]=3;
  p[Chorus]=0;p[Delay]=0;for(unsigned i=0;i<16;++i)p[Step1+i]=0;p[Step1]=100;
  e.setParams(p,true);e.transport(120,true,true,0);
  e.midi(0x90,55,100);double on=energy(e,5000);assert(e.step()==0);
  double off=energy(e,5000);assert(e.step()==1); // transition takes a few milliseconds
  assert(on>off*1.4);
  e.transport(120,true,true,2.75);e.next();assert(e.step()==11);
  e.transport(120,false,false,0);energy(e,48000);assert(e.activeVoices()==0);
  std::cout<<"Transport sync, gate pattern and stop release PASS\n";
 }
 {
  Engine e;e.prepare(44100);Params p=defaults();
  for(unsigned i=0;i<Count;++i)p[i]=desc[i].hi;
  e.setParams(p,true);
  for(int n:{48,64,80,104})e.midi(0x90,uint8_t(n),127);
  assert(energy(e,44100)>.001);
  for(unsigned i=0;i<Count;++i)p[i]=desc[i].lo;
  e.setParams(p);
  energy(e,44100);
  for(unsigned i=0;i<Count;++i)p[i]=NAN;
  e.setParams(p);
  assert(energy(e,44100)>.001);
  std::cout<<"Extreme and nonfinite automation PASS\n";
 }
 {
  Engine a,b;a.prepare(44100);b.prepare(44100);
  a.midi(0x90,55,100);assert(energy(a,8192)>.001);assert(energy(b,8192)==0);
  b.midi(0x90,55,100);a.reset();assert(energy(a,8192)==0);assert(energy(b,8192)>.001);
  std::cout<<"Instance isolation and reset PASS\n";
 }
 std::cout<<"All MUTATOR core checks passed in "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" seconds.\n";
}
