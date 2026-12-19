// SPDX-License-Identifier: GPL-3.0-only
#include "../src/engine.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>
using rave93::Engine;
using rave93::MidiEvent;
using rave93::Stereo;
static double energy(const std::vector<float>& x){double sum=0;for(float s:x){assert(std::isfinite(s)&&std::abs(s)<=1.0f);sum+=double(s)*s;}return sum;}
static void render(int patch,double rate,unsigned block,std::vector<float>& L,std::vector<float>& R){
 Engine e;e.prepare(rate);e.setPreset(patch);
 const MidiEvent events[]={{17,0x90,48,90},{53,0x90,55,120},{111,0x91,60,65},{1500,0xb0,64,127},{2000,0x80,48,0},{2400,0x80,55,0},{5000,0xb0,64,0},{5600,0x81,60,0},{8100,0x90,67,100},{13000,0xb0,123,0}};
 unsigned j=0;
 for(unsigned i=0;i<L.size();){
  unsigned count=std::min<unsigned>(block,L.size()-i),n=0;MidiEvent local[10];
  while(j<10&&events[j].frame<i+count){local[n]=events[j++];local[n++].frame-=i;}
  e.process(L.data()+i,R.data()+i,count,local,n);i+=count;
 }
}
int main(){
 constexpr unsigned frames=44000;
 std::vector<float> L(frames),R(frames),a(frames),b(frames);
 for(int p=0;p<rave93::preset_count;p++){
  Engine e;e.prepare(44100);e.setPreset(p);e.midi(0x90,60,127);e.process(L.data(),R.data(),12000);
  double sum=0;for(unsigned i=0;i<12000;i++){assert(std::isfinite(L[i])&&std::isfinite(R[i]));assert(std::abs(L[i])<=1&&std::abs(R[i])<=1);sum+=std::abs(L[i])+std::abs(R[i]);}
  if(sum<=0.01){std::fprintf(stderr,"silent preset %d: %s\n",p,Engine::presetName(p));return 1;}
 }
 std::puts("PASS all 160 factory sounds produce finite, nonzero stereo audio");
 for(double rate:{44100.0,48000.0,96000.0})for(int p:{0,12,128,144}){
  render(p,rate,64,L,R);render(p,rate,4096,a,b);assert(L==a&&R==b);assert(energy(L)>0&&energy(R)>0);
 }
 std::puts("PASS bit-identical offline results across 64/4096-frame blocks at 44.1, 48 and 96 kHz");
 Engine first,second;first.prepare(48000);second.prepare(48000);first.setPreset(0);second.setPreset(128);first.midi(0x90,60,127);
 first.process(L.data(),R.data(),4096);second.process(a.data(),b.data(),4096);for(unsigned i=0;i<4096;i++)assert(a[i]==0&&b[i]==0);
 second.midi(0x90,67,100);second.process(a.data(),b.data(),4096);second.reset();
 second.process(a.data(),b.data(),4096);for(unsigned i=0;i<4096;i++)assert(a[i]==0&&b[i]==0);
 first.process(L.data(),R.data(),4096);double remaining=0;for(unsigned i=0;i<4096;i++)remaining+=std::abs(L[i]);assert(remaining>0);
 std::puts("PASS independent plugin instances and reset isolation");
 auto loudness=[](int vel){Engine e;e.prepare(44100);e.setPreset(0);e.midi(0x90,60,vel);double x=0;for(int i=0;i<22050;i++){auto s=e.next();x+=std::abs(s.left)+std::abs(s.right);}return x;};
 assert(loudness(127)>loudness(32)*2.0);
 Engine e;e.prepare(44100);e.setPreset(0);e.midi(0x90,60,127);e.midi(0xb0,64,127);e.midi(0x80,60,0);
 double held=0;for(int i=0;i<220500;i++){auto s=e.next();if(i>176400)held+=std::abs(s.left)+std::abs(s.right);}assert(held>1);
 e.midi(0xb0,64,0);for(int i=0;i<441000;i++)e.next();double after=0;for(int i=0;i<44100;i++){auto s=e.next();after+=std::abs(s.left)+std::abs(s.right);}
 assert(after<held/100.0);std::puts("PASS velocity, sustain pedal, release and delay-tail decay");
 return 0;
}
