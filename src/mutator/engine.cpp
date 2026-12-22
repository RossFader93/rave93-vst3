// SPDX-License-Identifier: GPL-3.0-only
#include "engine.hpp"
#include <limits>
namespace mutator {
namespace {
constexpr double pi=3.14159265358979323846;
inline double frac(double x) noexcept{return x-std::floor(x);}
inline float coefficient(double hz,double rate) noexcept {return float(1-std::exp(-2*pi*hz/rate));}
inline float blep(double t,double dt) noexcept {
 if(dt<=0)return 0;
 if(t<dt){t/=dt;return float(t+t-t*t-1);}
 if(t>1-dt){t=(t-1)/dt;return float(t*t+t+t+1);}
 return 0;
}
inline float randNoise(uint32_t& s) noexcept {s^=s<<13;s^=s>>17;s^=s<<5;return float(double(s)/2147483648.0-1);}
inline float bounded(float x) noexcept{return std::isfinite(x)?std::clamp(x,-1.f,1.f):0.f;}
}
float Engine::saturate(float x) noexcept {
 // Rational soft clipping; bounded, no transcendental per sample.
 x=std::clamp(x,-3.f,3.f);return x*(27+x*x)/(27+9*x*x);
}
float Engine::wavSaw(double z,double dt) noexcept {
 double t=frac(z);return float(2*t-1)-blep(t,dt);
}
float Engine::wavPulse(double z,double width,double dt) noexcept {
 const double t=frac(z);return (t<width?1.f:-1.f)+blep(t,dt)-blep(frac(t-width),dt);
}
float Engine::alphaWave(double z,double w,double dt) noexcept {
 const float a=wavSaw(z,dt);
 // Shared phase for both comb gate and companion pulse; not a copied ROM.
 const double d=dt*4;float gate=1.f;
 // Fade the high-rate comb at very high notes to avoid folded partials.
 if(d<.48){const float k=float(std::clamp((.48-d)/.12,0.,1.));
 gate=1.f-k*(1.f-(.5f+.5f*wavPulse(z*4,w,d)));}
 return .61f*a*gate+.39f*wavPulse(z,w,dt);
}
float Engine::triangle(double z) noexcept{return float(1-4*std::abs(frac(z)-.5));}
float Engine::pitchCurve(double t,double time,float rebound) noexcept {
 // Original six-point, smooth one-shot contour. A single independent
 // rebound macro controls the second peak; time scales all segments.
 const double u=t/std::max(.02,time);
 constexpr double knots[]={0,.045,.11,.24,.51,1,2.8};
 const float val[]={-.22f,1.f,.12f,rebound,.24f,.04f,0};
 if(u>=knots[6]) return 0;
 unsigned i=0;while(i<5&&u>knots[i+1])++i;
 double k=std::clamp((u-knots[i])/(knots[i+1]-knots[i]),0.,1.);
 k=k*k*(3-2*k);return val[i]+float(k)*(val[i+1]-val[i]);
}
void Engine::prepare(double rate){
 sr=std::isfinite(rate)?std::clamp(rate,8000.,384000.):44100.;
 chorusL.assign(size_t(sr*.060)+8,0);chorusR.assign(chorusL.size(),0);
 delayL.assign(size_t(sr*1.6)+8,0);delayR.assign(delayL.size(),0);
 smoothCoeff=coefficient(35,sr);gateCoeff=coefficient(115,sr);
 bassCoeff=coefficient(115,sr);tailCoeff=coefficient(150,sr);
 const double os=sr*oversampling;
 dcCoeff=coefficient(28,os);decCoeff=coefficient(sr*.38,os);
 noiseHC=coefficient(800,os);noiseLC=coefficient(std::min(8200.,sr*.38),os);
 reset();
}
void Engine::reset() noexcept {
 voices={};sustain.fill(false);bend.fill(0);serial=0;tempo=140;beat=0;chorusPhase=0;
 bassState=0;gateState=1;lastOut={};killTail={};hostPlaying=false;
 chorusPos=delayPos=0;echoSamples=float(sr*.32142857);
 std::fill(chorusL.begin(),chorusL.end(),0);std::fill(chorusR.begin(),chorusR.end(),0);
 std::fill(delayL.begin(),delayL.end(),0);std::fill(delayR.begin(),delayR.end(),0);
 p=target;currentStep=0;
}
void Engine::setParams(const Params& a,bool immediate) noexcept{
 for(unsigned i=0;i<Count;++i)target[i]=valid(i,a[i]);
 if(immediate)p=target;
}
void Engine::transport(double bpm,bool playing,bool validPos,double quarterBeat) noexcept{
 if(std::isfinite(bpm)&&bpm>=20&&bpm<=400)tempo=bpm;
 if(hostPlaying&&!playing)for(unsigned ch=0;ch<16;++ch)releaseAll(uint8_t(ch),false);
 hostPlaying=playing;
 if(validPos&&std::isfinite(quarterBeat))beat=quarterBeat;
}
void Engine::noteOn(uint8_t ch,uint8_t n,uint8_t vel) noexcept{
 if(!vel){noteOff(ch,n);return;}
 Voice* v=nullptr;
 for(auto& x:voices)if(x.active&&x.channel==ch&&x.note==n){v=&x;break;}
 if(!v)for(auto& x:voices)if(!x.active){v=&x;break;}
 if(!v){
  v=&voices[0];for(auto& x:voices)
   if((x.releasing&&!v->releasing)||(x.releasing==v->releasing&&x.age<v->age))v=&x;
 }
 Stereo old{v->last.left+v->tail.left,v->last.right+v->tail.right};
 *v=Voice{};v->active=v->held=true;v->note=n;v->channel=ch;
 v->age=++serial;v->velocity=std::sqrt(float(vel)/127.f);v->tail=old;v->rng=uint32_t((serial*2654435761u)^93u)|1u;
 v->detPhase[0]=.17;v->detPhase[1]=.61;v->detPhase[2]=.08;v->detPhase[3]=.36;
}
void Engine::noteOff(uint8_t ch,uint8_t n) noexcept{
 for(auto& v:voices)if(v.active&&v.held&&v.channel==ch&&v.note==n){
  v.held=false;v.sustained=sustain[ch];v.releasing=!v.sustained;
 }
}
void Engine::releaseAll(uint8_t ch,bool hard) noexcept{
 sustain[ch]=false;
 for(auto& v:voices)if(v.active&&v.channel==ch){
  v.held=v.sustained=false;v.releasing=true;
  if(hard){killTail.left+=v.last.left+v.tail.left;killTail.right+=v.last.right+v.tail.right;v=Voice{};}
 }
}
void Engine::midi(uint8_t status,uint8_t d1,uint8_t d2) noexcept{
 uint8_t ch=status&15;d1&=127;d2&=127;
 switch(status&0xf0){
 case 0x80:noteOff(ch,d1);break;
 case 0x90:noteOn(ch,d1,d2);break;
 case 0xe0:bend[ch]=2.f*float((int(d2)*128+int(d1))-8192)/8192.f;break;
 case 0xb0:
  if(d1==64){bool on=d2>=64;sustain[ch]=on;if(!on)for(auto& v:voices)if(v.active&&v.channel==ch&&v.sustained){v.sustained=false;v.releasing=true;}}
  else if(d1==120)releaseAll(ch,true);
  else if(d1==123)releaseAll(ch,false);
  else if(d1==121){bend[ch]=0;sustain[ch]=false;for(auto& v:voices)if(v.active&&v.channel==ch&&v.sustained){v.sustained=false;v.releasing=true;}}
  break;
 default:break;
 }
}
Stereo Engine::renderVoice(Voice& v,float attackStep,float releaseStep) noexcept{
 if(!v.active)return {};
 if(v.releasing)v.env=std::max(0.f,v.env-releaseStep);else v.env=std::min(1.f,v.env+attackStep);
 if(v.env<=0&&v.releasing){v=Voice{};return {};}
 const float mix=p[Morph]*.01f,oct=p[Octave]*.01f,sub=p[Sub]*.01f,noise=p[Noise]*.01f;
 const float drive=1.f+3.f*p[Drive]*.01f;
 const double os=sr*oversampling;
 const double semi=double(v.note)-69.+bend[v.channel]+p[PitchSweep]*pitchCurve(v.elapsed,p[PitchTime]*.001,p[Rebound]*.01f);
 const double dt=std::clamp(440.*std::exp2(semi/12.)/os,1e-8,.18);
 const double spread=std::exp2(p[Detune]/1200.);
 const double detdt[]={dt/spread,dt*spread,std::min(.45,dt*2/std::pow(spread,.85)),std::min(.45,dt*2*std::pow(spread,.85))};
 Stereo res{};
 for(unsigned i=0;i<oversampling;++i){
  // Phase-aligned alpha layer + independently detuned octave stack.
  const double width=std::clamp(double(p[Width]*.01f+p[PwmDepth]*.01f*triangle(v.elapsed*p[PwmRate])),.08,.92);
  const float alpha=.8f*alphaWave(v.phase,width,dt)+oct*.7f*alphaWave(v.phase*2,width,std::min(.45,dt*2));
  const float a=wavSaw(v.detPhase[0],detdt[0]),b=wavSaw(v.detPhase[1],detdt[1]);
  const float c=wavSaw(v.detPhase[2],detdt[2]),d=wavSaw(v.detPhase[3],detdt[3]);
  const float stackL=.52f*a+.28f*b+oct*(.48f*c+.24f*d);
  const float stackR=.28f*a+.52f*b+oct*(.24f*c+.48f*d);
  const float bass=sub*((1-mix)*wavPulse(v.phase*.25,.5,dt*.25)+mix*triangle(v.phase*.5));
  const float r=randNoise(v.rng);v.noiseHP+=noiseHC*(r-v.noiseHP);
  v.noiseLP+=noiseLC*((r-v.noiseHP)-v.noiseLP);
  float l=(1-mix)*alpha+mix*stackL+bass+noise*v.noiseLP;
  float rr=(1-mix)*alpha+mix*stackR+bass+noise*v.noiseLP;
  v.hpL+=dcCoeff*(l-v.hpL);v.hpR+=dcCoeff*(rr-v.hpR);
  l-=v.hpL;rr-=v.hpR;
  // Stable state-variable lowpass, oversampled with bounded Q.
  v.filterL+=filterF*v.bandL;v.bandL+=filterF*(l-v.filterL-filterQ*v.bandL);
  v.filterR+=filterF*v.bandR;v.bandR+=filterF*(rr-v.filterR-filterQ*v.bandR);
  l=saturate(drive*v.filterL);rr=saturate(drive*v.filterR);
  // Two-pole oversampling decimator. Not an exact match to offline SciPy.
  v.decL+=decCoeff*(l-v.decL);v.decR+=decCoeff*(rr-v.decR);
  v.dec2L+=decCoeff*(v.decL-v.dec2L);v.dec2R+=decCoeff*(v.decR-v.dec2R);
  res.left+=v.dec2L;res.right+=v.dec2R;
  v.phase+=dt;if(v.phase>=4.)v.phase-=4.;
  for(unsigned j=0;j<4;++j)v.detPhase[j]=frac(v.detPhase[j]+detdt[j]);
  v.elapsed+=1/os;
 }
 res.left*=v.env*v.velocity*.25f;res.right*=v.env*v.velocity*.25f;
 v.last=res;v.tail.left*=1-tailCoeff;v.tail.right*=1-tailCoeff;
 res.left+=v.tail.left;res.right+=v.tail.right;
 return res;
}
float Engine::tap(const std::vector<float>& a,size_t pos,float delay) const noexcept {
 if(a.size()<2)return 0;
 // Positive delay, fractional interpolation, ring buffer.
 double r=double(pos)-std::clamp(double(delay),1.,double(a.size()-2));
 if(r<0)r+=a.size();
 size_t i=size_t(r);float f=float(r-i);size_t j=(i+1)%a.size();
 return a[i]+f*(a[j]-a[i]);
}
Stereo Engine::next() noexcept{
 if(chorusL.empty())return {};
 // Smooth continuous controls, step switches immediate; no audio-thread allocation.
 for(unsigned i=0;i<Step1;++i) p[i]=desc[i].integer?target[i]:p[i]+smoothCoeff*(target[i]-p[i]);
 for(unsigned i=Step1;i<Count;++i)p[i]=target[i];
 cutoffHz=float(std::min(sr*.42,100.*std::pow(150.,p[Cutoff]*.01)));
 filterF=float(std::min(.65,2*std::sin(pi*cutoffHz/(sr*oversampling))));
 filterQ=1.9f-1.55f*p[Resonance]*.01f;
 const float attackStep=float(1./std::max(1.,sr*p[Attack]*.001));
 const float releaseStep=float(1./std::max(1.,sr*p[Release]*.001));
 Stereo s=killTail;killTail.left*=1-tailCoeff;killTail.right*=1-tailCoeff;
 for(auto& v:voices){auto z=renderVoice(v,attackStep,releaseStep);s.left+=z.left;s.right+=z.right;}
 // Stable 4-note headroom. Soft clip at the end for extreme settings.
 s.left*=.43f;s.right*=.43f;
 const unsigned div=unsigned(std::clamp(int(p[Division]),0,5));
 double raw=beat*stepsPerBeat[div];
 double pair=std::floor(raw*.5);double within=raw-pair*2;
 const double first=1.+p[Swing]*.007;
 bool second=within>=first;
 double local=second?(within-first)/(2-first):within/first;
 int st=int(std::fmod(pair*2+(second?1:0),16.));if(st<0)st+=16;currentStep=unsigned(st);
 const float depth=p[Chop]*.01f;
 const float wanted=(1-depth)+depth*(local<p[Gate]*.01f?p[Step1+currentStep]*.01f:0.f);
 gateState+=gateCoeff*(wanted-gateState);s.left*=gateState;s.right*=gateState;
 // Clock persists while transport is stopped; valid host BBT reanchors per block.
 beat+=tempo/(60*sr);if(!hostPlaying&&std::abs(beat)>1000000.)beat=std::fmod(beat,16.);
 bassState+=bassCoeff*((s.left+s.right)*.5f-bassState);
 const float l=s.left-bassState,r=s.right-bassState;
 chorusL[chorusPos]=l;chorusR[chorusPos]=r;
 const double ph=chorusPhase;
 const float a=tap(chorusL,chorusPos,float(sr*.001*(11.1+3.1*std::sin(ph))));
 const float b=tap(chorusR,chorusPos,float(sr*.001*(19.4+4.6*std::sin(ph*.69+2.1))));
 const float c=tap(chorusR,chorusPos,float(sr*.001*(13.5+3.7*std::sin(ph+3.2))));
 const float d=tap(chorusL,chorusPos,float(sr*.001*(22.2+4.9*std::sin(ph*.69+5.1))));
 // Two parallel chorus rates share a long-running phase; do not wrap at 2pi.
 chorusPhase+=2*pi*p[ChorusRate]/sr;if(chorusPhase>2*pi*100.)chorusPhase-=2*pi*100.;
 chorusPos=(chorusPos+1)%chorusL.size();
 const float cho=p[Chorus]*.01f;
 s.left=bassState+(1-cho)*l+cho*(.70f*a+.60f*b);
 s.right=bassState+(1-cho)*r+cho*(.70f*c+.60f*d);
 // Dotted-eighth tempo echo; feedback cross-channel (ping-pong).
 const float delayWanted=float(std::min(sr*1.5,sr*45./tempo));
 echoSamples+=.0006f*(delayWanted-echoSamples);
 const float el=tap(delayL,delayPos,echoSamples),er=tap(delayR,delayPos,echoSamples);
 const float wet=p[Delay]*.01f,fb=p[Feedback]*.01f;
 delayL[delayPos]=s.left+fb*er;delayR[delayPos]=s.right+fb*el;
 delayPos=(delayPos+1)%delayL.size();
 const float gain=p[Output]*.015f;
 lastOut={bounded(saturate((s.left+wet*el)*gain)*.95f),bounded(saturate((s.right+wet*er)*gain)*.95f)};
 return lastOut;
}
unsigned Engine::activeVoices() const noexcept{
 unsigned n=0;for(const auto& v:voices)if(v.active)++n;return n;
}
}
