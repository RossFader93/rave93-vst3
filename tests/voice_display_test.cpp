// SPDX-License-Identifier: GPL-3.0-only
#include "../src/engine.hpp"
#include "../src/voicing.hpp"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <limits>
#include <cstring>
using namespace rave93;
static int count(const Engine& e){auto f=e.displayVoices();return int(std::count_if(f.begin(),f.end(),[](int v){return v!=0;}));}
static int find(const Engine& e,int note,int preset){auto f=e.displayVoices();return int(std::count(f.begin(),f.end(),encode_voice(note,preset)));}
int main(){
 for(int preset=0;preset<160;++preset){
  assert(std::strcmp(catalog[preset].name,Engine::presetName(preset))==0);
  for(int n=0;n<128;++n){
   const int code=encode_voice(n,preset);const auto v=decode_voice(float(code));
   assert(v.note==n&&v.preset==preset);
   const auto c=voicing(v);assert(c.count==catalog[preset].count&&c.count>0&&c.count<=5);
   if(catalog[preset].group>=3)for(int i=0;i<c.count;++i)assert(c.notes[i]>=0&&c.notes[i]<=119);
  }
 }
 assert(decode_voice(0).note==-1);
 assert(decode_voice(-1).note==-1);
 assert(decode_voice(float(voice_display_max+1)).note==-1);
 assert(decode_voice(std::numeric_limits<float>::quiet_NaN()).note==-1);
 assert(encode_voice(-1,0)==0&&encode_voice(0,160)==0);
 auto c=voicing({60,0});assert(c.root==60&&(c.notes==std::array<int,5>{60,67,74,75,82}));
 auto g=voicing({67,0});assert(g.root==67&&(g.notes==std::array<int,5>{67,74,81,82,89}));
 auto transposed=voicing({60,21});assert(transposed.root==48);
 assert(pitch_class(-1)==11&&pitch_octave(-1)==-2);
 std::puts("PASS all 20,480 MIDI/preset combinations, voicing intervals, transposition and bounds");

 Engine a,b;a.prepare(44100);b.prepare(44100);
 assert(count(a)==0&&count(b)==0);
 a.midi(0x90,60,100);a.midi(0x90,67,90);
 assert(count(a)==2&&find(a,60,0)==1&&find(a,67,0)==1&&count(b)==0);
 // Change the patch while old voices remain held.
 a.setPreset(1);a.midi(0x91,64,100);
 assert(count(a)==3&&find(a,64,1)==1&&find(a,60,0)==1);
 // Sustain leaves the released C voice alive; note-off by velocity 0 is supported.
 a.midi(0xb0,64,127);a.midi(0x90,60,0);assert(find(a,60,0)==1);
 a.midi(0xb0,64,0);assert(find(a,60,0)==0&&count(a)==2);
 a.midi(0xb1,123,0);assert(find(a,64,1)==0&&find(a,67,0)==1);
 a.midi(0xb0,120,0);assert(count(a)==0);
 // Same MIDI pitch on independent channels and retrigger on same channel.
 a.reset();a.setPreset(0);a.midi(0x90,60,100);a.midi(0x91,60,100);
 assert(find(a,60,0)==2);a.midi(0x90,60,127);assert(count(a)==2);
 a.midi(0x80,60,0);assert(find(a,60,0)==1);
 a.midi(0x81,60,0);assert(count(a)==0);
 // Four real voice slots, no phantom fifth chord after stealing.
 a.reset();for(int n:{60,62,64,65,67})a.midi(0x90,uint8_t(n),100);
 assert(count(a)==4&&find(a,67,0)==1);a.reset();assert(count(a)==0);
 // A sampled stab naturally ends without note-off; remove live indication.
 a.setPreset(12);a.midi(0x90,60,110);assert(count(a)==1);
 for(int i=0;i<44100*3;++i)a.next();
 assert(count(a)==0);
 // Panic/reset controllers and isolated instance state.
 a.setPreset(0);a.midi(0xb0,64,127);a.midi(0x90,55,100);a.midi(0x80,55,0);
 assert(count(a)==1);a.midi(0xb0,121,0);assert(count(a)==0&&count(b)==0);
 std::puts("PASS overlap, preset retention, note-off, sustain, panic, repeat, channel isolation, voice stealing, sample expiry");
}
