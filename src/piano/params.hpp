// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
namespace piano {
enum Param : unsigned {
 Preset, Hammer, Brightness, Body, Detune, Attack, Release, Crunch, Drive,
 Chorus, Space, Echo, Feedback, Velocity, Chord, Inversion, Spread, Double,
 Interval1, Interval2, Interval3, Interval4, Count
};
enum ChordMode : unsigned {Single,Major,Minor,Major7,Minor7,Dom7,Major9,Minor9,Dom9,Minor11,Dom13,Sus4,Quartal,Custom,ChordCount};
inline constexpr const char* chordNames[]={"SINGLE","MAJOR","MINOR","MAJ 7","MIN 7","DOM 7","MAJ 9","MIN 9","DOM 9","MIN 11","DOM 13","SUS 4","QUARTAL","CUSTOM"};
struct Descriptor {const char* name; const char* symbol; const char* unit; float lo,hi,def; bool integer;};
inline constexpr unsigned presetCount=6;
inline constexpr std::array<Descriptor,Count> desc{{
 {"Preset","preset","",0,presetCount-1,0,true},
 {"Hammer offset","hammer","",-100,100,0,false},{"Brightness offset","brightness","",-100,100,0,false},
 {"Body offset","body","",-100,100,0,false},{"Detune offset","detune","",-100,100,0,false},
 {"Attack offset","attack","",-100,100,0,false},{"Release offset","release","",-100,100,0,false},
 {"Crunch offset","crunch","",-100,100,0,false},{"Drive offset","drive","",-100,100,0,false},
 {"Chorus offset","chorus","",-100,100,0,false},{"Space offset","space","",-100,100,0,false},
 {"Echo offset","echo","",-100,100,0,false},{"Feedback offset","feedback","",-100,100,0,false},
 {"Velocity response","velocity","%",0,100,100,false},
 {"Chord mode","chord","",0,ChordCount-1,0,true},{"Inversion","inversion","",0,3,0,true},
 {"Voicing spread","spread","",0,2,0,true},{"Sub octave double","double","",0,1,0,true},
 {"Custom interval 1","int1","st",-12,24,3,true},{"Custom interval 2","int2","st",-12,24,7,true},
 {"Custom interval 3","int3","st",-12,24,10,true},{"Custom interval 4","int4","st",-12,24,14,true}
}};
using Params=std::array<float,Count>;
inline Params defaults() noexcept {Params a{};for(unsigned i=0;i<Count;++i)a[i]=desc[i].def;return a;}
inline float valid(unsigned i,float v) noexcept {
 const auto& d=desc[i];if(!std::isfinite(v))return d.def;
 v=std::clamp(v,d.lo,d.hi);return d.integer?std::round(v):v;
}
enum Family : unsigned {Grand,House,Digital,Hardcore,Jazz,Sampler,FamilyCount};
inline constexpr const char* familyNames[]={"ACOUSTIC PCM","HOUSE PCM","DIGITAL PCM","HARDCORE PCM","JAZZ PCM","VINTAGE PCM"};
// Original six sound designs, relative knob controls. No hardware ROMs.
struct Patch {const char* name;Family family;std::array<float,12> tone;};
inline constexpr std::array<Patch,presetCount> patches{{
 {"REAL GRAND",Grand,{0,50,100,0,0,50,0,0,0,0,0,0}},
 {"WAREHOUSE 91",House,{85,72,86,20,0,35,0,18,0,24,0,20}},
 {"DIGITAL RUSH",Digital,{93,85,88,50,0,40,28,22,0,42,0,20}},
 {"HARDCORE PRESSURE",Hardcore,{98,78,68,15,0,22,0,44,0,26,0,18}},
 {"JAZZ CELLAR",Jazz,{0,40,94,8,0,45,0,8,0,38,0,20}},
 {"JUNGLE SAMPLER",Sampler,{90,72,75,20,0,30,58,43,0,18,0,18}}
}};
struct Voicing {std::array<int,8> notes{};unsigned count=0;};
inline Voicing voicing(int root,const Params& a) noexcept {
 const unsigned mode=unsigned(valid(Chord,a[Chord]));
 constexpr int ints[13][6]={{0,0,0,0,0,0},{0,4,7,0,0,0},{0,3,7,0,0,0},{0,4,7,11,0,0},{0,3,7,10,0,0},{0,4,7,10,0,0},{0,4,7,11,14,0},{0,3,7,10,14,0},{0,4,7,10,14,0},{0,3,7,10,14,17},{0,4,7,10,14,21},{0,5,7,0,0,0},{0,5,10,15,0,0}};
 constexpr unsigned sizes[]={1,3,3,4,4,4,5,5,5,6,6,3,4};
 std::array<int,8> v{};unsigned n=0;
 if(mode==Custom){v[n++]=root;for(unsigned i=Interval1;i<=Interval4;++i){const int x=root+int(valid(i,a[i]));bool dup=false;for(unsigned j=0;j<n;++j)dup|=v[j]==x;if(!dup)v[n++]=x;}}
 else for(unsigned i=0;i<sizes[mode];++i)v[n++]=root+ints[mode][i];
 std::sort(v.begin(),v.begin()+n);
 if(n>1)for(unsigned i=0;i<unsigned(valid(Inversion,a[Inversion]))%n;++i){
   int x=v[0]+12;while(x<=v[n-1])x+=12;for(unsigned j=0;j+1<n;++j)v[j]=v[j+1];v[n-1]=x;
 }
 if(n>1)for(unsigned i=1;i<n;i+=2)v[i]+=12*int(valid(Spread,a[Spread]));
 if(valid(Double,a[Double])>0&&n<v.size())v[n++]=root-12;
 Voicing out;std::sort(v.begin(),v.begin()+n);
 for(unsigned i=0;i<n;++i)if(v[i]>=0&&v[i]<=127&&(out.count==0||out.notes[out.count-1]!=v[i]))out.notes[out.count++]=v[i];
 if(!out.count)out.notes[out.count++]=std::clamp(root,0,127);
 return out;
}
inline float tone(const Params& p,unsigned param) noexcept {
 return std::clamp(patches[unsigned(valid(Preset,p[Preset]))].tone[param-Hammer]+p[param],0.f,100.f)*.01f;
}
}
