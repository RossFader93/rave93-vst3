// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "engine.hpp"
#include "mutator/engine.hpp"
#include "piano/engine.hpp"
#include <array>
#include <algorithm>
#include <cmath>
namespace rave93 {
// The existing 0..10 indices, including telemetry 6..10, remain unchanged.
enum LayerParam : unsigned {
 AOn=Count, APan, ALow, AHigh, AChop,
 BOn, BPreset, BGain, BCutoff, BAttack, BRelease, BSpace, BPan, BLow, BHigh, BChop,
 COn, CPreset, CGain, CCutoff, CAttack, CRelease, CSpace, CPan, CLow, CHigh, CChop,
 MOn, MPan, MLow, MHigh, Master,
 MutStart,
 ExtraFeedback=MutStart+mutator::Count,
 BVoice1=ExtraFeedback, BVoice2, BVoice3, BVoice4, BLastTrigger,
 CVoice1, CVoice2, CVoice3, CVoice4, CLastTrigger,
 LegacyCount,
 POn=LegacyCount, PGain, PPan, PLow, PHigh, PChop, PianoStart,
 PianoReady=PianoStart+piano::Count, AllCount=PianoReady+1
};
static_assert(Count==11,"Do not move original parameter IDs");
static_assert(MutStart==43,"Stable v0.4 parameter indices");
static_assert(LegacyCount==94,"All v0.4.1 automation and telemetry IDs must remain unchanged");
inline constexpr unsigned LayerCount=5;
struct LayerDescriptor {const char* name;const char* symbol;const char* unit;float lo,hi,def;bool integer;};
inline constexpr std::array<LayerDescriptor,MutStart-Count> layerDesc{{
 {"Layer A on","layer_a_on","",0,1,1,true},
 {"Layer A pan","layer_a_pan","%",-100,100,0,false},
 {"Layer A lowest note","layer_a_low","",0,127,0,true},
 {"Layer A highest note","layer_a_high","",0,127,127,true},
 {"Layer A chop depth","layer_a_chop","%",0,100,0,false},
 {"Layer B on","layer_b_on","",0,1,0,true},
 {"Layer B preset","layer_b_preset","",0,159,12,true},
 {"Layer B level","layer_b_gain","%",0,100,65,false},
 {"Layer B cutoff offset","layer_b_cutoff","",-100,100,0,true},
 {"Layer B attack offset","layer_b_attack","",-100,100,0,true},
 {"Layer B release offset","layer_b_release","",-100,100,0,true},
 {"Layer B space offset","layer_b_space","",-100,100,0,true},
 {"Layer B pan","layer_b_pan","%",-100,100,0,false},
 {"Layer B lowest note","layer_b_low","",0,127,0,true},
 {"Layer B highest note","layer_b_high","",0,127,127,true},
 {"Layer B chop depth","layer_b_chop","%",0,100,0,false},
 {"Layer C on","layer_c_on","",0,1,0,true},
 {"Layer C preset","layer_c_preset","",0,159,144,true},
 {"Layer C level","layer_c_gain","%",0,100,65,false},
 {"Layer C cutoff offset","layer_c_cutoff","",-100,100,0,true},
 {"Layer C attack offset","layer_c_attack","",-100,100,0,true},
 {"Layer C release offset","layer_c_release","",-100,100,0,true},
 {"Layer C space offset","layer_c_space","",-100,100,0,true},
 {"Layer C pan","layer_c_pan","%",-100,100,0,false},
 {"Layer C lowest note","layer_c_low","",0,127,0,true},
 {"Layer C highest note","layer_c_high","",0,127,127,true},
 {"Layer C chop depth","layer_c_chop","%",0,100,0,false},
 {"MUTATOR on","mutator_on","",0,1,0,true},
 {"MUTATOR pan","mutator_pan","%",-100,100,0,false},
 {"MUTATOR lowest note","mutator_low","",0,127,0,true},
 {"MUTATOR highest note","mutator_high","",0,127,127,true},
 {"Master level","master","%",0,100,100,false}
}};
inline constexpr unsigned legacyParam[3][6]={{Preset,Gain,Cutoff,Attack,Release,Space},
 {BPreset,BGain,BCutoff,BAttack,BRelease,BSpace},{CPreset,CGain,CCutoff,CAttack,CRelease,CSpace}};
inline constexpr unsigned onParam[LayerCount]={AOn,BOn,COn,MOn,POn};
inline constexpr unsigned panParam[LayerCount]={APan,BPan,CPan,MPan,PPan};
inline constexpr unsigned lowParam[LayerCount]={ALow,BLow,CLow,MLow,PLow};
inline constexpr unsigned highParam[LayerCount]={AHigh,BHigh,CHigh,MHigh,PHigh};
inline constexpr unsigned chopParam[LayerCount]={AChop,BChop,CChop,MutStart+mutator::Chop,PChop};
inline constexpr unsigned levelParam[LayerCount]={Gain,BGain,CGain,MutStart+mutator::Output,PGain};
inline constexpr unsigned feedbackBase[3]={Voice1,BVoice1,CVoice1};
inline bool isFeedback(unsigned p) noexcept {
 return (p>=InputCount&&p<Count)||(p>=ExtraFeedback&&p<LegacyCount)||p==PianoReady;
}
inline LayerDescriptor descriptor(unsigned p) noexcept{
 if(p==Preset)return {"Factory Preset","preset","",0,159,0,true};
 if(p==Gain)return {"Output","output","%",0,100,100,false};
 if(p>=Cutoff&&p<=Space)return {"Offset","offset","",-100,100,0,true};
 if(p>=Count&&p<MutStart)return layerDesc[p-Count];
 if(p>=PianoStart&&p<PianoReady){const auto& d=piano::desc[p-PianoStart];return {d.name,d.symbol,d.unit,d.lo,d.hi,d.def,d.integer};}
 if(p>=POn&&p<PianoStart){
  constexpr LayerDescriptor a[]={{"Piano on","piano_on","",0,1,0,true},{"Piano level","piano_level","%",0,100,65,false},{"Piano pan","piano_pan","%",-100,100,0,false},{"Piano lowest note","piano_low","",0,127,0,true},{"Piano highest note","piano_high","",0,127,127,true},{"Piano chop depth","piano_chop","%",0,100,0,false}};return a[p-POn];
 }
 if(p>=MutStart&&p<ExtraFeedback){const auto& d=mutator::desc[p-MutStart];return {d.name,d.symbol,d.unit,d.lo,d.hi,d.def,d.integer};}
 return {"","", "",0,0,0,true};
}
using LayerValues=std::array<float,AllCount>;
inline float validLayer(unsigned p,float v) noexcept{
 if(p>=AllCount||isFeedback(p))return 0;
 const auto d=descriptor(p);if(!std::isfinite(v))return d.def;
 v=std::clamp(v,d.lo,d.hi);return d.integer?std::round(v):v;
}
inline LayerValues layerDefaults() noexcept{
 LayerValues p{};for(unsigned i=0;i<AllCount;++i)if(!isFeedback(i))p[i]=descriptor(i).def;return p;
}
// Explicit factory selection from the editor only. Incoming host automation
// and project restoration must retain the exact parameter values they supply.
// Emit sound parameters, never mixer settings or the shared chopper pattern.
template<class Emit>
inline void selectFactorySound(unsigned layer,int index,Emit emit){
 if(layer<3){
  for(unsigned j=Cutoff;j<=Space;++j){
   const unsigned p=legacyParam[layer][j];
   emit(p,descriptor(p).def);
  }
  const unsigned p=legacyParam[layer][Preset];
  emit(p,validLayer(p,float(index)));
 }else if(layer==4){
  const auto factory=piano::defaults();
  for(unsigned j=piano::Hammer;j<piano::Count;++j)emit(PianoStart+j,factory[j]);
  emit(PianoStart+piano::Preset,piano::valid(piano::Preset,float(index)));
 }
}
class LayeredEngine {
 std::array<Engine,3> native;
 mutator::Engine mut;
 piano::Engine pianoEngine;
 LayerValues p=layerDefaults();
 std::array<float,LayerCount> enabledGain{{1,0,0,0,0}},pan{};
 std::array<float,4> chopGain{{1,1,1,1}};
 std::array<int,3> last{};
 std::array<Stereo,16> mutDelay{},pianoDelay{};
 unsigned delayPos=0,pianoDelayPos=0,delayLen=0;
 double sr=44100,tempo=140,beat=0;
 bool wasPlaying=false;
 float master=1,pianoLevel=.65f,coef=.01f,gateCoef=.01f;
 void releaseLayer(unsigned layer) noexcept;
 void clearLayer(unsigned layer) noexcept;
 float stepLevel()const noexcept;
public:
 void prepare(double sampleRate);
 void reset() noexcept;
 void setParams(const LayerValues& next,bool immediate=false) noexcept;
 void midi(uint8_t status,uint8_t note,uint8_t velocity) noexcept;
 void transport(double bpm,bool playing,bool validPosition,double quarterBeat) noexcept;
 Stereo next() noexcept;
 VoiceFrame live(unsigned layer)const noexcept{return layer<3?native[layer].displayVoices():VoiceFrame{};}
 bool loadPianoBank(const std::filesystem::path& path) noexcept{return pianoEngine.loadBank(path);}
 bool pianoBankReady()const noexcept{return pianoEngine.bankReady();}
 unsigned pianoHeld()const noexcept{return pianoEngine.heldVoices();}
 int lastTrigger(unsigned layer)const noexcept{return layer<3?last[layer]:0;}
};
}
