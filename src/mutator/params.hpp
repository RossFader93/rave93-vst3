// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
namespace mutator {
enum Param : unsigned {
 Morph,Octave,Detune,Width,PwmDepth,PwmRate,Sub,Noise,
 PitchSweep,Rebound,PitchTime,Cutoff,Resonance,Drive,Attack,Release,
 Chorus,ChorusRate,Delay,Feedback,Chop,Division,Swing,Gate,Output,Step1,
 Count=Step1+16
};
struct Descriptor { const char* name; const char* symbol; const char* unit; float lo,hi,def; bool integer; };
inline constexpr std::array<Descriptor,Count> desc{{
 {"Morph (Alpha - Stack)","morph","%",0,100,55,false},
 {"Upper octave","octave","%",0,150,100,false},
 {"Saw detune","detune","ct",0,50,19,false},
 {"Pulse width","width","%",10,90,59,false},
 {"PWM amount","pwm_depth","%",0,45,31,false},
 {"PWM rate","pwm_rate","Hz",.1f,12,4.6f,false},
 {"Sub level","sub","%",0,100,34,false},
 {"Noise","noise","%",0,25,5,false},
 {"Pitch sweep","pitch_sweep","st",-24,24,12,false},
 {"Pitch rebound","pitch_rebound","%",0,150,72,false},
 {"Pitch curve time","pitch_time","ms",100,2200,700,false},
 {"Cutoff","cutoff","%",0,100,91,false},
 {"Resonance","resonance","%",0,100,10,false},
 {"Drive","drive","%",0,100,27,false},
 {"Attack","attack","ms",1,200,12,false},
 {"Release","release","ms",10,1500,270,false},
 {"Chorus mix","chorus","%",0,100,64,false},
 {"Chorus rate","chorus_rate","Hz",.1f,4,.92f,false},
 {"Echo mix","delay","%",0,60,0,false},
 {"Echo feedback","feedback","%",0,80,24,false},
 {"Chopper depth","chop","%",0,100,0,false},
 {"Chopper division","division","",0,5,3,true},
 {"Swing","swing","%",0,70,0,false},
 {"Gate length","gate","%",5,100,95,false},
 {"Output","output","%",0,100,60,false},
 {"Step 01","step01","%",0,100,100,false},
 {"Step 02","step02","%",0,100,0,false},
 {"Step 03","step03","%",0,100,85,false},
 {"Step 04","step04","%",0,100,20,false},
 {"Step 05","step05","%",0,100,100,false},
 {"Step 06","step06","%",0,100,0,false},
 {"Step 07","step07","%",0,100,80,false},
 {"Step 08","step08","%",0,100,0,false},
 {"Step 09","step09","%",0,100,100,false},
 {"Step 10","step10","%",0,100,60,false},
 {"Step 11","step11","%",0,100,0,false},
 {"Step 12","step12","%",0,100,100,false},
 {"Step 13","step13","%",0,100,0,false},
 {"Step 14","step14","%",0,100,50,false},
 {"Step 15","step15","%",0,100,100,false},
 {"Step 16","step16","%",0,100,0,false}
}};
using Params=std::array<float,Count>;
inline Params defaults() noexcept {
 Params p{}; for(unsigned i=0;i<Count;++i)p[i]=desc[i].def;return p;
}
inline float valid(unsigned index,float v) noexcept {
 if(index>=Count)return 0;
 const auto& d=desc[index];
 if(!std::isfinite(v))return d.def;
 v=std::clamp(v,d.lo,d.hi);return d.integer?std::round(v):v;
}
inline constexpr const char* divisionNames[]={"1/4","1/8","1/8T","1/16","1/16T","1/32"};
inline constexpr double stepsPerBeat[]={1,2,3,4,6,8};
inline constexpr const char* factoryNames[]={"ALPHA CLASSIC","STACK HOOVER","HYBRID 93","RAVE SCREAM","DIVE BOMB","AMEN CHOP","DARK ROLLER","WIDE SIGNAL","MENTASM 91","DARK MENTASM","MUTATED MENTASM","MENTASM CHOP"};
inline constexpr unsigned factoryCount=sizeof(factoryNames)/sizeof(factoryNames[0]);
inline Params factory(unsigned i) noexcept {
 auto p=defaults();
 switch(i){
  case 0:p[Morph]=0;p[PitchSweep]=9;p[Octave]=78;p[Chorus]=55;p[Drive]=15;break;
  case 1:p[Morph]=100;p[Detune]=15;p[PitchSweep]=9;p[Chorus]=52;p[Drive]=15;p[Noise]=7;break;
  case 2:break;
  case 3:p[Morph]=40;p[PitchSweep]=22;p[Rebound]=125;p[Octave]=125;p[Drive]=72;p[Resonance]=38;p[Chorus]=70;break;
  case 4:p[Morph]=35;p[PitchSweep]=-18;p[PitchTime]=1250;p[Detune]=27;p[Drive]=53;p[Chorus]=67;break;
  case 5:p[Morph]=65;p[PitchSweep]=14;p[Octave]=110;p[Drive]=56;p[Chop]=100;p[Gate]=83;p[Swing]=22;p[Chorus]=62;break;
  case 6:p[Morph]=22;p[PitchSweep]=4;p[Cutoff]=62;p[Resonance]=38;p[Sub]=60;p[Chop]=64;p[Division]=1;p[Gate]=86;p[Delay]=18;break;
  case 7:p[Morph]=83;p[Detune]=33;p[PitchSweep]=6;p[Octave]=105;p[Chorus]=88;p[ChorusRate]=.62f;p[Delay]=22;p[Release]=640;break;
  // Dedicated original Mentasm-style variations, based on the phase-aligned
  // PWM saw/pulse oscillator, with a small controllable detuned stack.
  case 8:
   p[Morph]=6;p[Octave]=92;p[Detune]=13;p[Width]=56;p[PwmDepth]=39;p[PwmRate]=4.5f;
   p[Sub]=29;p[Noise]=2;p[PitchSweep]=16;p[Rebound]=92;p[PitchTime]=850;
   p[Cutoff]=93;p[Resonance]=24;p[Drive]=36;p[Attack]=6;p[Release]=360;
   p[Chorus]=70;p[ChorusRate]=.81f;break;
  case 9:
   p[Morph]=12;p[Octave]=77;p[Detune]=17;p[Width]=62;p[PwmDepth]=35;p[PwmRate]=3.2f;
   p[Sub]=52;p[Noise]=3;p[PitchSweep]=10;p[Rebound]=85;p[PitchTime]=980;
   p[Cutoff]=65;p[Resonance]=35;p[Drive]=54;p[Attack]=8;p[Release]=420;
   p[Chorus]=57;p[ChorusRate]=.68f;p[Delay]=10;break;
  case 10:
   p[Morph]=36;p[Octave]=125;p[Detune]=28;p[Width]=52;p[PwmDepth]=45;p[PwmRate]=8.7f;
   p[Sub]=21;p[Noise]=9;p[PitchSweep]=24;p[Rebound]=144;p[PitchTime]=520;
   p[Cutoff]=97;p[Resonance]=38;p[Drive]=77;p[Attack]=4;p[Release]=250;
   p[Chorus]=76;p[ChorusRate]=1.3f;p[Delay]=13;p[Feedback]=30;break;
  case 11:
   p[Morph]=15;p[Octave]=106;p[Detune]=18;p[Width]=57;p[PwmDepth]=40;p[PwmRate]=5.6f;
   p[Sub]=32;p[Noise]=3;p[PitchSweep]=14;p[Rebound]=102;p[PitchTime]=690;
   p[Cutoff]=89;p[Resonance]=28;p[Drive]=47;p[Attack]=5;p[Release]=290;
   p[Chorus]=65;p[ChorusRate]=.9f;p[Delay]=16;p[Feedback]=29;
   p[Chop]=100;p[Division]=3;p[Swing]=18;p[Gate]=82;
   { constexpr float pattern[]={100,0,75,0,100,45,0,85,100,0,70,35,100,0,80,0};
     for(unsigned j=0;j<16;++j)p[Step1+j]=pattern[j]; }
   break;
  default:break;
 }return p;
}
}
