// SPDX-License-Identifier: GPL-3.0-only
// Original diagnostic notes/chords; build with src/piano/engine.cpp and bank.cpp.
#include "../src/piano/engine.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <vector>
struct Event{unsigned frame;int note,vel;};
int main(int argc,char** argv){
 if(argc!=3)return 1;
 constexpr unsigned rate=44100,frames=9*rate;
 std::vector<Event> events;
 auto note=[&](double t,int k,int v,double d){events.push_back({unsigned(std::lround(t*rate)),k,v});events.push_back({unsigned(std::lround((t+d)*rate)),k,0});};
 auto chord=[&](double t,std::initializer_list<int> keys,int v,double d){int i=0;for(auto k:keys){note(t+i*.002,k,v-i*2,d);++i;}};
 note(.15,48,95,.7);note(1.28,60,58,.65);note(2.36,60,114,.72);note(3.45,72,110,.60);
 chord(4.58,{48,55,60,63,67},108,.42);chord(5.33,{53,60,64,67,72},113,.28);
 chord(5.85,{53,60,64,67,72},102,.26);chord(6.44,{50,57,60,65,69},110,.62);
 chord(7.42,{48,55,58,62,65},105,.87);
 std::sort(events.begin(),events.end(),[](auto a,auto b){return a.frame<b.frame;});
 piano::Engine e;if(!e.loadBank(argv[1]))return 2;e.prepare(rate);
 std::ofstream out(argv[2],std::ios::binary);
 for(unsigned idx=0;idx<piano::presetCount;++idx){
  auto p=piano::defaults();p[piano::Preset]=float(idx);e.reset();e.setParams(p,true);
  std::vector<float> samples(frames*2);size_t j=0;double sum=0;float peak=0;
  for(unsigned i=0;i<frames;++i){
   while(j<events.size()&&events[j].frame==i){const auto& v=events[j++];e.midi(v.vel?0x90:0x80,uint8_t(v.note),uint8_t(v.vel));}
   auto s=e.next();if(!std::isfinite(s.left)||!std::isfinite(s.right))return 3;
   samples[i*2]=s.left;samples[i*2+1]=s.right;
   sum+=double(s.left)*s.left+double(s.right)*s.right;peak=std::max(peak,std::max(std::abs(s.left),std::abs(s.right)));
  }
  float rms=float(std::sqrt(sum/samples.size()));if(rms<.0001f)return 4;
  const float gain=std::min(.87f/peak,.10f/rms);
  for(unsigned i=0;i<frames;++i){const float g=gain*std::min(1.f,float(frames-1-i)/(rate*.08f));samples[i*2]*=g;samples[i*2+1]*=g;}
  out.write(reinterpret_cast<const char*>(samples.data()),std::streamsize(samples.size()*sizeof(float)));
  std::cout<<piano::patches[idx].name<<": raw peak "<<peak<<", RMS "<<rms<<", audition gain "<<gain<<"\n";
 }
 return out?0:5;
}
