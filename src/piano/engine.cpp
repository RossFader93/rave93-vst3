// SPDX-License-Identifier: GPL-3.0-only
#include "engine.hpp"
namespace piano {
namespace {
constexpr double pi=3.141592653589793;
float dec(double seconds,double sr){return float(std::exp(-1./(std::max(.001,seconds)*sr)));}
float limit(float x){if(!std::isfinite(x))return 0;return std::abs(x)<.94f?x:std::copysign(.94f+.06f*std::tanh((std::abs(x)-.94f)/.06f),x);}
struct Profile{
 float force,rel,oct,width,threshold,ratio,saturation;
 float lowHz,lowDb,midHz,midDb,highHz,highDb,airHz,airDb;
 float room,quantRate,quantBits,quantMix;
};
constexpr Profile profiles[]={
 {0,.28,0,1,1,1,1,320,0,1450,0,3050,0,4800,0,0,44100,16,0},
 {108,.14,.055,.85,.20,2.2,1,320,-3.4,1450,4.8,3050,4.0,4800,0,.11,44100,16,0},
 {118,.17,.11,1.10,.18,2.5,1,300,-4.3,1250,5.0,2850,6.8,4800,2.3,.20,32000,14,.55},
 {124,.092,.045,.75,.145,3,1.8,260,-3.2,650,2.2,1800,5.5,4100,3.5,.12,44100,16,0},
 {0,.24,0,.92,.24,1.6,1,430,2,1400,0,3300,-3,4800,0,.18,44100,16,0},
 {115,.12,0,.55,.18,2.8,1.9,300,-2.6,1150,4.4,2900,3.3,4800,0,.08,22050,12,.85}
};
constexpr float velCenter[]={60,100,124};
inline Stereo readSample(const Sample* s,double p)noexcept{
 if(!s||p<0||p>=double(s->frames()-1))return {};
 const auto i=size_t(p);const float q=float(p-i);const auto& a=s->pcm;
 const float l=float(a[2*i]),r=float(a[2*i+1]);
 return {(l+(float(a[2*i+2])-l)*q)/32768.f,(r+(float(a[2*i+3])-r)*q)/32768.f};
}
inline float delta(const Params& p,unsigned id){return p[id]*.01f;}
unsigned rootIndex(int note,bool coarse) noexcept{
 int root=std::clamp(note,21,108);
 if(coarse)root=std::max(21,(root/6)*6);
 return unsigned(std::clamp(int(std::lround((root-21)/3.0)),0,29));
}
}
Stereo Engine::Filter::process(Stereo x)noexcept{
 const Stereo y{b0*x.left+s1.left,b0*x.right+s1.right};
 s1={b1*x.left-a1*y.left+s2.left,b1*x.right-a1*y.right+s2.right};
 s2={b2*x.left-a2*y.left,b2*x.right-a2*y.right};return y;
}
void Engine::Filter::peak(double hz,float db,float q,double sr)noexcept{
 const double w=2*pi*std::clamp(hz,10.,sr*.43)/sr,c=std::cos(w),a=std::pow(10.,db/40.),alpha=std::sin(w)/(2*q),d=1+alpha/a;
 b0=float((1+alpha*a)/d);b1=float(-2*c/d);b2=float((1-alpha*a)/d);a1=b1;a2=float((1-alpha/a)/d);
}
void Engine::Filter::pass(double hz,bool high,double sr)noexcept{
 const double w=2*pi*std::clamp(hz,10.,sr*.43)/sr,c=std::cos(w),alpha=std::sin(w)/std::sqrt(2.),d=1+alpha;
 const double z=high?1+c:1-c;
 b0=float(z*.5/d);b1=float((high?-z:z)/d);b2=b0;a1=float(-2*c/d);a2=float((1-alpha)/d);
}
float Engine::Line::read(float delay)const noexcept{
 if(data.size()<3)return 0;
 delay=std::clamp(delay,1.f,float(data.size()-2));auto n=data.size();const size_t k=size_t(delay);const float f=delay-float(k);
 const size_t i=(pos+n-k)%n,j=(i+n-1)%n;return data[i]+(data[j]-data[i])*f;
}
void Engine::prepare(double rate){
 sr=std::isfinite(rate)?std::clamp(rate,8000.,384000.):44100.;
 chorusL.resize(size_t(sr*.045)+4);chorusR.resize(size_t(sr*.045)+4);
 echoL.resize(size_t(sr*2.3)+4);echoR.resize(size_t(sr*2.3)+4);
 roomL.resize(size_t(sr*.076)+4);roomR.resize(size_t(sr*.076)+4);
 smooth=1-dec(.012,sr);tailDecay=dec(.003,sr);compAttack=1-dec(.008,sr);compRelease=1-dec(.060,sr);
 reset();setParams(p,true);
}
void Engine::reset() noexcept{
 voices={};sustain.fill(false);serial=0;lfo=0;quantClock=1;compEnv=0;heldPCM=dc={};filterClock=0;
 for(auto* f:{&hp,&low,&mid,&high,&air,&antiAlias,&reconstruct})f->reset();
 chorusL.clear();chorusR.clear();echoL.clear();echoR.clear();roomL.clear();roomR.clear();
}
void Engine::setParams(const Params& a,bool immediate) noexcept{
 for(unsigned i=0;i<Count;++i)p[i]=valid(i,a[i]);
 for(unsigned i=Hammer;i<=Feedback;++i)target[i-Hammer]=tone(p,i);
 if(immediate){current=target;updateFilters();}
 filterClock=0;
}
void Engine::setTempo(double bpm) noexcept{if(std::isfinite(bpm)&&bpm>=20&&bpm<=400)tempo=bpm;}
void Engine::updateFilters()noexcept{
 const unsigned idx=unsigned(p[Preset]);const auto& pr=profiles[idx];const auto& patch=patches[idx];
 const float bright=current[Brightness-Hammer]-patch.tone[Brightness-Hammer]*.01f;
 const float body=current[Body-Hammer]-patch.tone[Body-Hammer]*.01f;
 hp.pass(idx==0?12:idx==5?110:78,true,sr);
 low.peak(pr.lowHz,pr.lowDb+body*8,.85f,sr);
 mid.peak(pr.midHz,pr.midDb+bright*4,.85f,sr);
 high.peak(pr.highHz,pr.highDb+bright*10,.82f,sr);
 air.peak(pr.airHz,pr.airDb+bright*7,.85f,sr);
 const float extra=current[Crunch-Hammer]-patch.tone[Crunch-Hammer]*.01f;
 const float qrate=std::clamp(pr.quantRate-extra*26000.f,6500.f,float(sr));
 antiAlias.pass(qrate*.44,false,sr);reconstruct.pass(qrate*.44,false,sr);
}
void Engine::trigger(uint8_t ch,uint8_t key,uint8_t note,uint8_t vel,float chordGain)noexcept{
 if(!bank)return;
 unsigned index=0;bool found=false;
 for(unsigned i=0;i<voiceCount;++i)if(!voices[i].active){index=i;found=true;break;}
 if(!found)for(unsigned i=1;i<voiceCount;++i){const auto& a=voices[i];const auto& b=voices[index];const bool ar=!a.held&&!a.sustained,br=!b.held&&!b.sustained;
  if((ar&&!br)||(ar==br&&a.serial<b.serial))index=i;}
 auto& v=voices[index];const auto tail=v.last;v=Voice{};v.tail=tail;v.active=v.held=true;v.channel=ch;v.key=key;v.note=note;v.serial=++serial;
 const unsigned patch=unsigned(p[Preset]);const auto& pr=profiles[patch];
 const float hammer=delta(p,Hammer),rel=delta(p,Release),attack=target[Attack-Hammer],det=target[Detune-Hammer],body=target[Body-Hammer];
 const float effective=std::clamp(92.f+(vel-92.f)*p[Velocity]*.01f,1.f,127.f);
 const float force=std::clamp(pr.force+hammer*90,0.f,127.f);
 float layerVelocity=force>0?effective*.72f+force*.28f:effective;
 if(force>=100&&effective>=92)layerVelocity=std::max(layerVelocity,force);
 unsigned vi=0;for(unsigned j=1;j<3;++j)if(std::abs(layerVelocity-velCenter[j])<std::abs(layerVelocity-velCenter[vi]))vi=j;
 const unsigned ri=rootIndex(note,patch==5);v.source=&bank->data[vi][ri];
 v.rate=std::pow(2.,(note-v.source->root)/12.)*bankRate/sr;
 const float cents=det*15.f;v.detMix=det>.0001f?.13f:0;
 v.detRateL=v.rate*std::pow(2.,cents/1200.);v.detRateR=v.rate*std::pow(2.,-cents/1200.);
 if(pr.oct>0&&note<=96){const unsigned up=rootIndex(note+12,false);v.upper=&bank->data[vi][up];v.upperMix=pr.oct;v.upRate=std::pow(2.,(note+12-v.upper->root)/12.)*bankRate/sr;}
 v.velocity=.80f*std::pow(effective/velCenter[vi],.72f)*bank->gain[ri]*chordGain;
 v.attackStep=float(1./(sr*(.0015+attack*attack*.085)));v.release=dec(pr.rel*std::exp(rel*2.5f),sr);
 v.damping=dec(1./std::max(.0001,double((1-body)*2.1f)),sr);
}
void Engine::release(uint8_t ch,bool hard) noexcept{
 sustain[ch]=false;
 for(auto& v:voices)if(v.active&&v.channel==ch){if(hard){const auto last=v.last;v=Voice{};v.tail=last;}else v.held=v.sustained=false;}
 if(hard){chorusL.clear();chorusR.clear();echoL.clear();echoR.clear();roomL.clear();roomR.clear();
  for(auto* f:{&hp,&low,&mid,&high,&air,&antiAlias,&reconstruct})f->reset();compEnv=0;heldPCM=dc={};quantClock=1;}
}
void Engine::midi(uint8_t status,uint8_t d1,uint8_t d2) noexcept{
 const unsigned ch=status&15,type=status&0xf0;d1&=127;d2&=127;
 if(type==0x90&&d2){
  for(auto& v:voices)if(v.active&&v.channel==ch&&v.key==d1)v.held=v.sustained=false;
  const auto chord=voicing(d1,p);const float gain=1.f/std::sqrt(float(chord.count));
  for(unsigned i=0;i<chord.count;++i)trigger(uint8_t(ch),d1,uint8_t(chord.notes[i]),d2,gain);
 }else if(type==0x80||type==0x90){
  for(auto& v:voices)if(v.active&&v.channel==ch&&v.key==d1&&v.held){v.held=false;v.sustained=sustain[ch];}
 }else if(type==0xb0){
  if(d1==120||d1==123)release(uint8_t(ch),d1==120);
  else if(d1==64||d1==121){sustain[ch]=d1==64&&d2>=64;if(!sustain[ch])for(auto& v:voices)if(v.channel==ch)v.sustained=false;}
 }
}
Stereo Engine::renderVoice(Voice& v) noexcept{
 Stereo z=v.tail;v.tail.left*=tailDecay;v.tail.right*=tailDecay;
 if(std::abs(v.tail.left)+std::abs(v.tail.right)<1e-8f)v.tail={};
 if(!v.active)return z;
 if(v.held||v.sustained)v.env=std::min(1.f,v.env+v.attackStep);else v.env*=v.release;
 v.life*=v.damping;
 if(v.pos>=v.source->frames()-1||(v.env<.00003f&&!(v.held||v.sustained))){v.active=false;v.held=v.sustained=false;v.last={};return z;}
 auto s=readSample(v.source,v.pos);v.pos+=v.rate;
 if(v.detMix>0){const auto l=readSample(v.source,v.detL),r=readSample(v.source,v.detR);v.detL+=v.detRateL;v.detR+=v.detRateR;
  const float mix=v.detMix*std::min(1.f,v.age/.045f);s.left+=(l.left-s.left)*mix;s.right+=(r.right-s.right)*mix;}
 if(v.upper){const auto a=readSample(v.upper,v.upPos);s.left+=a.left*v.upperMix;s.right+=a.right*v.upperMix;v.upPos+=v.upRate;}
 v.age+=float(1/sr);const float g=v.env*v.life*v.velocity;
 v.last={s.left*g,s.right*g};z.left+=v.last.left;z.right+=v.last.right;return z;
}
Stereo Engine::next(float gate) noexcept{
 for(unsigned i=0;i<current.size();++i)current[i]+=(target[i]-current[i])*smooth;
 if(filterClock==0){updateFilters();filterClock=64;}--filterClock;
 Stereo z{};for(auto& v:voices){const auto t=renderVoice(v);z.left+=t.left;z.right+=t.right;}
 const unsigned idx=unsigned(p[Preset]);const auto& pr=profiles[idx];const auto& patch=patches[idx];
 const float m=.5f*(z.left+z.right);z={m+(z.left-m)*pr.width,m+(z.right-m)*pr.width};
 z=air.process(high.process(mid.process(low.process(hp.process(z)))));
 const float drive=current[Drive-Hammer],driveDelta=drive-patch.tone[Drive-Hammer]*.01f;
 const float threshold=std::max(.035f,pr.threshold*std::exp(-driveDelta*2));
 const float peak=std::max(std::abs(z.left),std::abs(z.right));compEnv+=(peak-compEnv)*(peak>compEnv?compAttack:compRelease);
 const float ratio=std::max(1.f,pr.ratio+driveDelta*3);
 const float compression=std::min(1.f,std::pow(threshold/std::max(compEnv,1e-5f),1-1/ratio));z.left*=compression;z.right*=compression;
 const float sat=std::max(1.f,pr.saturation+driveDelta*2.4f);
 if(sat>1.001f){z.left=std::tanh(z.left*sat)/sat;z.right=std::tanh(z.right*sat)/sat;}
 const float crunch=current[Crunch-Hammer],extra=crunch-patch.tone[Crunch-Hammer]*.01f;
 const float mix=std::clamp(pr.quantMix+extra*1.35f,0.f,1.f);
 if(mix>0){
  const float qrate=std::clamp(pr.quantRate-extra*26000.f,6500.f,float(sr));
  const float bits=std::clamp(pr.quantBits-extra*10,6.f,16.f);const float steps=std::exp2(bits-1)-1;
  const auto a=antiAlias.process(z);quantClock+=qrate/sr;
  if(quantClock>=1){quantClock-=std::floor(quantClock);heldPCM={std::round(a.left*steps)/steps,std::round(a.right*steps)/steps};}
  const auto wet=reconstruct.process(heldPCM);z.left+=(wet.left-z.left)*mix;z.right+=(wet.right-z.right)*mix;
 }
 gate=std::isfinite(gate)?std::clamp(gate,0.f,1.f):1.f;z.left*=gate;z.right*=gate;
 const float ch=current[Chorus-Hammer],space=current[Space-Hammer],echo=current[Echo-Hammer],fb=current[Feedback-Hammer];
 const float dL=float(sr*(.017+.003*std::sin(lfo))),dR=float(sr*(.021+.003*std::cos(lfo)));
 lfo+=2*pi*.47/sr;if(lfo>=2*pi)lfo-=2*pi;
 const float cL=chorusL.read(dL),cR=chorusR.read(dR);chorusL.push(z.left);chorusR.push(z.right);
 z.left=(1-.37f*ch)*z.left+.37f*ch*cR;z.right=(1-.37f*ch)*z.right+.37f*ch*cL;
 const float eL=echoL.read(float(sr*45./tempo)),eR=echoR.read(float(sr*45./tempo));
 echoL.push(limit(z.left+eR*fb*.73f));echoR.push(limit(z.right+eL*fb*.73f));z.left+=eL*echo*.55f;z.right+=eR*echo*.55f;
 const float room=std::max(0.f,pr.room+(space-patch.tone[Space-Hammer]*.01f)*.55f);
 const float rl=.45f*roomR.read(float(sr*.019))+.33f*roomL.read(float(sr*.037))+.22f*roomR.read(float(sr*.071));
 const float rr=.45f*roomL.read(float(sr*.019))+.33f*roomR.read(float(sr*.037))+.22f*roomL.read(float(sr*.071));
 roomL.push(z.left);roomR.push(z.right);z.left+=room*rl;z.right+=room*rr;
 return {limit(z.left),limit(z.right)};
}
unsigned Engine::activeVoices()const noexcept{unsigned n=0;for(const auto& v:voices)n+=v.active;return n;}
unsigned Engine::heldVoices()const noexcept{unsigned n=0;for(const auto& v:voices)n+=v.active&&(v.held||v.sustained);return n;}
}
