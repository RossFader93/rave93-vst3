// SPDX-License-Identifier: GPL-3.0-only
#include "layers.hpp"
namespace rave93 {
namespace {
constexpr double pi=3.141592653589793;
inline float coeff(double hz,double sr){return float(1-std::exp(-2*pi*hz/sr));}
inline float ramp(float value,float goal,float k) noexcept {
 const float q=value+(goal-value)*k;return std::abs(q-goal)<1e-5f?goal:q;
}
inline Stereo panned(Stereo s,float pan) noexcept{
 // Balance, not mono pan: keep original stereo image at centre exactly.
 if(pan>0)s.left*=1-pan;
 else if(pan<0)s.right*=1+pan;
 return s;
}
inline float peakSafe(float x) noexcept{
 if(std::abs(x)<=.95f)return x;
 return std::copysign(.95f+.05f*std::tanh((std::abs(x)-.95f)/.05f),x);
}
}
void LayeredEngine::prepare(double sampleRate){
 sr=std::isfinite(sampleRate)?std::clamp(sampleRate,8000.,384000.):44100.;
 for(auto& e:native)e.prepare(sr);
 mut.prepare(sr);pianoEngine.prepare(sr);
 delayLen=sr==44100?0:unsigned(std::ceil(sr/44100.));
 coef=coeff(100,sr);gateCoef=coeff(115,sr);reset();
}
void LayeredEngine::reset() noexcept{
 for(auto& e:native)e.reset();
 mut.reset();pianoEngine.reset();last.fill(0);chopGain.fill(1);
 wasPlaying=false;tempo=140;beat=0;mutDelay.fill({});pianoDelay.fill({});delayPos=pianoDelayPos=0;
 for(unsigned j=0;j<LayerCount;++j){enabledGain[j]=p[onParam[j]];pan[j]=p[panParam[j]]*.01f;}
 master=p[Master]*.01f;pianoLevel=p[PGain]*.01f;
}
void LayeredEngine::releaseLayer(unsigned layer) noexcept{
 for(unsigned ch=0;ch<16;++ch){
  if(layer<3)native[layer].midi(uint8_t(0xb0|ch),123,0);
  else if(layer==3)mut.midi(uint8_t(0xb0|ch),123,0);
  else pianoEngine.midi(uint8_t(0xb0|ch),123,0);
 }
}
void LayeredEngine::clearLayer(unsigned layer) noexcept{
 if(layer<3)native[layer].reset();else if(layer==3){mut.reset();mutDelay.fill({});delayPos=0;}else{pianoEngine.reset();pianoDelay.fill({});pianoDelayPos=0;chopGain[3]=1;}
}
void LayeredEngine::setParams(const LayerValues& in,bool immediate) noexcept{
 auto old=p;
 for(unsigned i=0;i<AllCount;++i)if(!isFeedback(i))p[i]=validLayer(i,in[i]);
 for(unsigned j=0;j<3;++j){
  const auto* ids=legacyParam[j];auto& e=native[j];
  if(immediate||p[ids[Preset]]!=old[ids[Preset]])e.setPreset(int(p[ids[Preset]]));
  if(immediate||p[ids[Gain]]!=old[ids[Gain]])e.setGain(p[ids[Gain]]/100.f);
  if(immediate||p[ids[Cutoff]]!=old[ids[Cutoff]]||p[ids[Attack]]!=old[ids[Attack]]||
     p[ids[Release]]!=old[ids[Release]]||p[ids[Space]]!=old[ids[Space]])
     e.setOffsets(int(p[ids[Cutoff]]),int(p[ids[Attack]]),int(p[ids[Release]]),int(p[ids[Space]]));
 }
 mutator::Params mp{};for(unsigned j=0;j<mutator::Count;++j)mp[j]=p[MutStart+j];
 mut.setParams(mp,immediate);
 piano::Params pp{};for(unsigned j=0;j<piano::Count;++j)pp[j]=p[PianoStart+j];
 pianoEngine.setParams(pp,immediate);
 for(unsigned j=0;j<LayerCount;++j){
  if(old[onParam[j]]>0&&p[onParam[j]]==0)releaseLayer(j);
  if(immediate){enabledGain[j]=p[onParam[j]];pan[j]=p[panParam[j]]*.01f;}
 }
 if(immediate){master=p[Master]*.01f;pianoLevel=p[PGain]*.01f;}
}
void LayeredEngine::midi(uint8_t st,uint8_t d1,uint8_t d2) noexcept{
 const bool noteOn=(st&0xf0)==0x90&&(d2&127);
 const int n=d1&127;
 for(unsigned j=0;j<LayerCount;++j){
  // Release/CC messages reach all engines regardless of current split or mute.
  // Changing a split affects new notes, not note-offs for already held notes.
  if(noteOn&&(!p[onParam[j]]||n<p[lowParam[j]]||n>p[highParam[j]]))continue;
  if(j<3){
   native[j].midi(st,d1,d2);
   if(noteOn)last[j]=encode_voice(n,int(p[legacyParam[j][Preset]]));
  }else if(j==3)mut.midi(st,d1,d2);else pianoEngine.midi(st,d1,d2);
 }
}
void LayeredEngine::transport(double bpm,bool playing,bool validPosition,double quarterBeat) noexcept{
 if(std::isfinite(bpm)&&bpm>=20&&bpm<=400)tempo=bpm;
 if(wasPlaying&&!playing){for(unsigned j=0;j<3;++j)releaseLayer(j);releaseLayer(4);}
 if(playing&&validPosition&&std::isfinite(quarterBeat))beat=quarterBeat;
 wasPlaying=playing;
 // Always pass the common phase, including stopped transport, so enable/split
 // operations do not desynchronise the chopper from other layers.
 mut.transport(tempo,playing,true,beat);pianoEngine.setTempo(tempo);
}
float LayeredEngine::stepLevel()const noexcept{
 unsigned div=unsigned(p[MutStart+mutator::Division]);
 const double raw=beat*mutator::stepsPerBeat[div];
 const double pair=std::floor(raw*.5),within=raw-2*pair;
 const double first=1+p[MutStart+mutator::Swing]*.007;
 const bool second=within>=first;
 const double local=second?(within-first)/(2-first):within/first;
 int step=int(std::fmod(pair*2+(second?1:0),16.));if(step<0)step+=16;
 return local<p[MutStart+mutator::Gate]*.01f?p[MutStart+mutator::Step1+unsigned(step)]*.01f:0;
}
Stereo LayeredEngine::next() noexcept{
 // Truly unchanged default path: no extra mixing, multiplication, limiting,
 // or effects. Also avoids running silent additional engines.
 if(p[AOn]==1&&enabledGain[0]==1&&p[APan]==0&&pan[0]==0&&p[AChop]==0&&chopGain[0]==1&&p[Master]==100&&master==1&&
    p[BOn]==0&&p[COn]==0&&p[MOn]==0&&p[POn]==0&&enabledGain[1]==0&&enabledGain[2]==0&&enabledGain[3]==0&&enabledGain[4]==0){
  beat+=tempo/(60*sr);if(!wasPlaying&&std::abs(beat)>1000000)beat=std::fmod(beat,16.);
  return native[0].next();
 }
 const float step=stepLevel();Stereo sum{};float active=0;
 for(unsigned j=0;j<LayerCount;++j){
  const float prev=enabledGain[j];enabledGain[j]=ramp(prev,p[onParam[j]],coef);
  pan[j]=ramp(pan[j],p[panParam[j]]*.01f,coef);
  if(!enabledGain[j]&&!p[onParam[j]]){if(prev>0)clearLayer(j);continue;}
  Stereo s{};
  if(j<3){
   s=native[j].next();
   const float depth=p[chopParam[j]]*.01f;
   chopGain[j]=ramp(chopGain[j],1-depth+depth*step,gateCoef);
   s.left*=chopGain[j];s.right*=chopGain[j];
  }else if(j==3){
   const auto z=mut.next();s={z.left,z.right};
   if(delayLen){const auto old=mutDelay[delayPos];mutDelay[delayPos]=s;delayPos=(delayPos+1)%delayLen;s=old;}
  }else{
   const float depth=p[PChop]*.01f;chopGain[3]=ramp(chopGain[3],1-depth+depth*step,gateCoef);
   const auto z=pianoEngine.next(chopGain[3]);pianoLevel=ramp(pianoLevel,p[PGain]*.01f,coef);s={z.left*pianoLevel,z.right*pianoLevel};
   if(delayLen){const auto old=pianoDelay[pianoDelayPos];pianoDelay[pianoDelayPos]=s;pianoDelayPos=(pianoDelayPos+1)%delayLen;s=old;}
  }
  s=panned(s,pan[j]);sum.left+=s.left*enabledGain[j];sum.right+=s.right*enabledGain[j];active+=enabledGain[j];
 }
 beat+=tempo/(60*sr);if(!wasPlaying&&std::abs(beat)>1000000)beat=std::fmod(beat,16.);
 master=ramp(master,p[Master]*.01f,coef);
 // Legacy-only path is unchanged, including gain and original rate-conversion
 // latency. Multi-layer mixes receive continuous gain compensation.
 const float level=master/std::sqrt(std::max(1.f,active));
 sum.left*=level;sum.right*=level;
 if(active>1){sum.left=peakSafe(sum.left);sum.right=peakSafe(sum.right);}
 return sum;
}
}
