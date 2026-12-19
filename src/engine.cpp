// SPDX-License-Identifier: GPL-3.0-only
// Native port of RAVE 93's PCM, sustain loops, oscillator, filter and delay DSP.
// No FM-1 emulator, wall-clock dependencies, or allocation in audio processing.
#include "engine.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
namespace rave93 {
namespace {
constexpr unsigned SAMPLE_RATE=44100u;
constexpr int NP=160, PCM_NP=128, SYNTH_NP=32, NVOICE=4, DL=8192;
static_assert(NVOICE==voice_count,"voice telemetry must match engine polyphony");
#include "sound_data.inc"
static int clamp(int x,int lo,int hi){return x<lo?lo:x>hi?hi:x;}
static int32_t sat16(int32_t x){return clamp(x,-32767,32767);}
static int isanalog(int p){return p>=PCM_NP&&p<NP;}
/* f * 2^32 / 44100 for MIDI 120..131 (C9..B9); lower octaves shift right */
static const uint32_t INC_C9[12] = {815363807u, 863847862u, 915214929u, 969636441u, 1027294024u, 1088380105u, 1153098554u, 1221665363u, 1294309365u, 1371273005u, 1452813141u, 1539201906u};

uint32_t note_inc(int note) {
  if (note < 0) {
    note = 0;
  }
  if (note > 127) {
    note = 127;
  }
  return INC_C9[note % 12] >> (10 - note / 12);
}

static void params(Voice *a,int at,int rel,int cut,int wet){a->astep=8388352/(180+at*at*8);a->rstep=8388352/(1100+rel*rel*15);a->coeff=clamp(140+cut*cut*3,140,31000);a->wet=wet*256/100;}
static int analog_band(uint32_t inc){uint32_t lim=23488102u;int b=0;while(b<6&&inc>lim){lim*=2;b++;}return b;}
static void analog_start(Voice *a,int note,int pn){
 int j=pn-PCM_NP;const AnalogPatch *p=&analog_patches[j];a->ana=p->a;
 static const int8_t ch[6][4]={{0,3,7,12},{0,4,7,12},{0,5,7,12},{0,7,12,19},{0,0,0,0},{0,3,7,10}};
 static const int8_t det[4]={-2,2,-1,1};
 for(int k=0;k<4;k++){
  int off=a->ana.chord?ch[a->ana.chord-1][k]:p->intervals[k];
  uint32_t inc=note_inc(clamp(note+off,0,119));
  int32_t correction=(int32_t)(inc>>12)*det[k]*a->ana.detune*6/5;
  inc=(uint32_t)((int32_t)inc+correction);a->oscinc[k]=inc;a->oscphase[k]=0x31415926u*k;
  a->wave[k]=p->waves[k];a->band[k]=analog_band(inc);a->ladder[k]=0;
 }
 a->filterenv=32767;
}
/* Exact odd symmetry: reconstruct the second half without changing any sample. */
static inline int32_t wave_point(const int16_t *t,unsigned ix){if(ix==128u)return 0;return ix<128u?t[ix]:-t[256u-ix];}
static int32_t osc_read(const int16_t *t,uint32_t ph){unsigned ix=ph>>24;int32_t l=wave_point(t,ix),r=wave_point(t,(ix+1)&255);return l+((r-l)*(int32_t)((ph>>16)&255)>>8);}
static int32_t analog_tick(Voice *a,int coeff,int tri){int32_t mix=0;for(int k=0;k<4;k++){uint32_t inc=a->oscinc[k];if(a->drift)inc=(uint32_t)((int32_t)inc+((int32_t)(inc>>12)*tri*a->drift)/220);uint32_t ph=a->oscphase[k]+=inc;const int16_t *t=analog_wave[a->wave[k]>=2][a->wave[k]==3?6:a->band[k]];int32_t z=osc_read(t,ph);if(a->wave[k]==1){uint32_t off=(uint32_t)a->ana.pwm*42949672u;z=(z-osc_read(t,ph+off))/2;}mix+=z;}mix/=4;int32_t driven=mix*(128+a->ana.drive*3)/128;int32_t sg=driven<0?-1:1;int32_t m=driven*sg;if(m>12000)m=12000+(m-12000)/4;driven=sg*clamp(m,0,22000);int32_t env=a->filterenv;int32_t floor=a->ana.sustain*327;int32_t d=env-floor;if(d>0){int32_t dec=1+(d>>(9+a->ana.decay/17));a->filterenv=env-dec;if(a->filterenv<floor)a->filterenv=floor;}int f=clamp((coeff/3)+((env>>7)*a->ana.sweep)/2,200,15000);int32_t x=clamp(driven-(a->ladder[3]*(int)a->ana.res*3)/128,-28000,28000);for(int k=0;k<4;k++){a->ladder[k]+=((x-a->ladder[k])*f)>>15;x=a->ladder[k];}return x;}
/* Lossless signed PCM: 128 samples/block, 55 little-endian offsets, then
 * packed blocks and two guard bytes. Width derives from offset difference.
 * No predictive state, no quantisation, no heap and no unaligned word loads. */
static inline unsigned stab_offset(const uint8_t *p,unsigned block){unsigned i=block*2u;return (unsigned)p[i]|((unsigned)p[i+1]<<8);}
static inline int32_t stab_read(const uint8_t *p,uint32_t ix){
 unsigned block=ix>>7,start=stab_offset(p,block),end=stab_offset(p,block+1u);
 unsigned bits=(end-start)>>4, bit=(ix&127u)*bits;
 const uint8_t *q=p+110u+start+(bit>>3);
 uint32_t raw=((uint32_t)q[0]|((uint32_t)q[1]<<8)|((uint32_t)q[2]<<16))>>(bit&7u);
 uint32_t sign=1u<<(bits-1u);raw&=(sign*2u-1u);
 return (int32_t)raw-(raw&sign?(int32_t)(sign*2u):0);
}
static void sample_at(Voice *a,const Patch *p,uint32_t ix,int32_t *l,int32_t *r){(void)a;if(!p->loop){*l=*r=stab_read(p->pcm,ix);return;}*l=pad_lut[p->pcm[ix*2]];*r=pad_lut[p->pcm[ix*2+1]];}
static int32_t interp(int32_t a,int32_t b,uint32_t frac){return a+(((b-a)*(int32_t)(frac>>1))>>15);}
/* Linear sample interpolation on both heads, then an energy-compensated overlap. */
static int32_t fade_at(uint32_t x){if(x>=65536u)return 32767;uint32_t j=x>>10;return fade_gain[j]+(((int32_t)(fade_gain[j+1]-fade_gain[j])*(int32_t)(x&1023u))>>10);}
static void sustain_mix(Voice *a,const Patch *p,int32_t *l,int32_t *r){
 const SustainLoop *q=a->sl;if(!q)return;uint32_t f=1u<<q->shift,start=(q->end-f)<<16;if(a->pos<start)return;
 uint32_t off=a->pos-start,head=((uint32_t)q->head[a->loop_choice]<<16)+off,ix=head>>16,frac=head&65535u;int32_t l0,r0,l1,r1;sample_at(a,p,ix,&l0,&r0);sample_at(a,p,ix+1,&l1,&r1);
 uint32_t x=off>>q->shift;int32_t in=fade_at(x),out=fade_at(65536u-x);*l=(*l*out+interp(l0,l1,frac)*in)>>15;*r=(*r*out+interp(r0,r1,frac)*in)>>15;
}
static void next_loop(Voice *a){uint32_t x=a->loop_rng;x^=x<<13;x^=x>>17;x^=x<<5;a->loop_rng=x;a->loop_choice=(uint8_t)((a->loop_choice+1u+(x&1u))%3u);}
static int32_t limit(int32_t x){int sign=x<0?-1:1;if(x<0)x=-x;if(x>22000)x=22000+(x-22000)/5;return sign*clamp(x,0,30000);}
} // namespace
struct Engine::Impl {
 Voice v[NVOICE]{};
 int16_t delayL[DL]{},delayR[DL]{};
 unsigned dp=0;
 uint32_t loop_serial=0;
 uint16_t sustain_mask=0;
 int pn=0, cut_offset=0, at_offset=0, rel_offset=0, wet_offset=0;
 float gain=1.0f;
 double rate=44100,phase=0;
 Stereo previous{},current{};
 void reset() noexcept {
  for (auto& voice:v) voice=Voice{};
  std::fill_n(delayL,DL,0);std::fill_n(delayR,DL,0);
  dp=0;loop_serial=0;sustain_mask=0;phase=0;previous=current={};
 }
 void update(Voice& a) noexcept {
  const Patch& p=patches[a.pn];
  params(&a,clamp(p.attack+at_offset,0,100),clamp(p.release+rel_offset,0,100),
          clamp(p.cutoff+cut_offset,0,100),clamp(p.space+wet_offset,0,100));
 }
 void trigger(int key,int note,int vel) noexcept {
  int slot=-1;
  for(int j=0;j<NVOICE;j++)if(v[j].active&&v[j].key==key){slot=j;break;}
  if(slot<0)for(int j=0;j<NVOICE;j++)if(!v[j].active){slot=j;break;}
  if(slot<0)for(int j=0;j<NVOICE;j++)if(slot<0||v[j].env<v[slot].env)slot=j;
  Voice* a=&v[slot];
  int32_t tailL=clamp(a->lastL+a->tailL,-32767,32767),tailR=clamp(a->lastR+a->tailR,-32767,32767);
  *a=Voice{};a->tailL=tailL;a->tailR=tailR;a->key=key;a->active=1;a->down=1;a->pn=pn;a->velocity=uint8_t(vel);
  const Extra& e=defaults[pn];const Motion& m=motions[pn];const Patch& p=patches[pn];
  a->linc=(429496729u/SAMPLE_RATE)*m.rate;a->drift=m.drift;a->trem=m.trem;a->fmod=m.filter;
  a->width_q=e.width*256;a->level_q=e.level*256;a->pan_q=e.pan*256;
  a->step=pitch_step[clamp(note+e.tune,0,127)];
  if(isanalog(pn))analog_start(a,note+e.tune,pn);
  a->loop_rng=0x9e3779b9u*(++loop_serial)|1u;a->loop_choice=uint8_t(a->loop_rng%3u);
  if(p.loop){for(int k=0;k<12;k++)if(p.pcm==sustain[k].pcm){a->sl=&sustain[k];break;}a->step=(a->step*9u+8u)/16u;}
  update(*a);
 }
 void releaseChannel(int ch,bool immediate) noexcept {
  sustain_mask&=uint16_t(~(1u<<ch));
  for(auto& a:v)if(a.active&&(a.key>>7)==ch){
   a.down=0;a.midi_released=1;
   if(immediate){a.tailL=clamp(a.tailL+a.lastL,-32767,32767);a.tailR=clamp(a.tailR+a.lastR,-32767,32767);a.lastL=a.lastR=0;a.active=0;}
  }
 }
 void midi(uint8_t status,uint8_t n,uint8_t vel) noexcept {
  int type=status&0xf0,ch=status&15,mask=1u<<ch,key=ch*128+(n&127);
  n&=127;vel&=127;
  if(type==0x90&&vel)trigger(key,n,vel);
  else if(type==0x80||type==0x90){
   for(auto& a:v)if(a.active&&a.key==key){a.midi_released=1;if(!(sustain_mask&mask))a.down=0;}
  }else if(type==0xb0){
   if(n==120||n==123)releaseChannel(ch,n==120);
   else if(n==64||n==121){
    if(n==64&&vel>=64)sustain_mask|=uint16_t(mask);
    else{sustain_mask&=uint16_t(~mask);for(auto& a:v)if(a.active&&(a.key>>7)==ch&&a.midi_released)a.down=0;}
   }
  }
 }
 Stereo internal() noexcept {
  const Extra& ex=defaults[pn];int target_width=ex.width*256,target_level=ex.level*256,target_pan=ex.pan*256;
  int32_t l=0,r=0,sendL=0,sendR=0;
  for(int j=0;j<NVOICE;j++){Voice *a=&v[j];l+=a->tailL;r+=a->tailR;a->tailL=a->tailL*125/128;a->tailR=a->tailR*125/128;if(!a->active)continue;const Patch *p=&patches[a->pn];
   if(a->remain&&!--a->remain)a->down=0;
   if(!a->down&&(p->loop||isanalog(a->pn)||a->age>1800)){a->env-=a->rstep;if(a->env<=0){a->active=0;a->lastL=a->lastR=0;continue;}}else if(a->env<8388352){a->env+=a->astep;if(a->env>8388352)a->env=8388352;}a->age++;
   int syn=isanalog(a->pn);uint32_t ix=a->pos>>16,frac=a->pos&65535u;int32_t sl=0,sr=0;
   if(!syn){if(ix>=p->length){a->active=0;a->lastL=a->lastR=0;continue;}uint32_t nx=ix+1;if(nx>=p->length)nx=p->loop?p->loop+256:ix;int32_t l0,r0,l1,r1;sample_at(a,p,ix,&l0,&r0);sample_at(a,p,nx,&l1,&r1);sl=interp(l0,l1,frac);sr=interp(r0,r1,frac);if(a->sl)sustain_mix(a,p,&sl,&sr);}
   int tri=0,coef=a->coeff;uint32_t pstep=a->step;if(a->drift||a->trem||a->fmod){a->lphase+=a->linc;unsigned x=a->lphase>>24;tri=x<128?(int)x*2-128:383-(int)x*2;coef=clamp(coef+tri*a->fmod*2,140,31000);pstep=(uint32_t)((int32_t)pstep+((int32_t)(pstep>>8)*tri*a->drift)/865);}
   if(syn){a->fl=a->fr=analog_tick(a,coef,tri)*3/2;}else{a->fl+=((sl-a->fl)*coef)>>15;a->fr+=((sr-a->fr)*coef)>>15;}
   int32_t gain=((a->env>>8)*(a->velocity+1))>>7;int32_t vl=(a->fl*gain)>>15,vr=(a->fr*gain)>>15;vl=p->loop?(vl*85)>>8:vl>>1;vr=p->loop?(vr*85)>>8:vr>>1;
   if(!syn&&!p->loop&&p->length-ix<128){vl=(vl*(int32_t)(p->length-ix))>>7;vr=(vr*(int32_t)(p->length-ix))>>7;}
   if(a->pn==pn){int dw=target_width-a->width_q,dl=target_level-a->level_q,dpn=target_pan-a->pan_q;a->width_q+=dw? (dw>0?(dw+63)/64:(dw-63)/64):0;a->level_q+=dl?(dl>0?(dl+63)/64:(dl-63)/64):0;a->pan_q+=dpn?(dpn>0?(dpn+63)/64:(dpn-63)/64):0;}
   if(a->width_q!=25600){int32_t mid=(vl+vr)/2,side=(vl-vr)/2;side=side*(a->width_q>>8)/100;vl=mid+side;vr=mid-side;}
   if(a->level_q!=25600){vl=vl*(a->level_q>>8)/100;vr=vr*(a->level_q>>8)/100;}
   if(a->pan_q>0)vl=vl*(100-(a->pan_q>>8))/100;else if(a->pan_q<0)vr=vr*(100+(a->pan_q/256))/100;
   if(a->trem){int tg=256-(a->trem*(128-tri))/100;vl=vl*tg/256;vr=vr*tg/256;}a->lastL=vl;a->lastR=vr;l+=vl;r+=vr;sendL+=(vl*a->wet)>>8;sendR+=(vr*a->wet)>>8;
   if(syn)continue;
   a->pos+=pstep;uint32_t end=(a->sl?(uint32_t)a->sl->end:p->length)<<16;if(a->pos>=end){if(a->sl){a->pos=((uint32_t)(a->sl->head[a->loop_choice]+(1u<<a->sl->shift))<<16)+(a->pos-end);next_loop(a);}else if(p->loop)a->pos=(p->loop+256u)*65536u+(a->pos-end);else{a->active=0;a->tailL+=vl;a->tailR+=vr;a->lastL=a->lastR=0;}}
  }
  int32_t el=delayL[(dp+DL-6011u)&(DL-1)],er=delayR[(dp+DL-7907u)&(DL-1)];
  delayL[dp]=(int16_t)sat16((sendL>>1)+er*3/8);delayR[dp]=(int16_t)sat16((sendR>>1)+el*3/8);
  dp=(dp+1)&(DL-1);
  return {float(limit(l+(el>>1)))/32768.0f,float(limit(r+(er>>1)))/32768.0f};
 }
 Stereo next() noexcept {
  if(rate==44100.0){current=internal();return {current.left*gain,current.right*gain};}
  // Causal linear interpolation around the firmware's fixed-rate DSP. One internal
  // sample of delay at non-native rates; no thread, wait, or external timing source.
  phase+=44100.0/rate;
  while(phase>=1.0){previous=current;current=internal();phase-=1.0;}
  const float f=float(phase);
  return {(previous.left+(current.left-previous.left)*f)*gain,(previous.right+(current.right-previous.right)*f)*gain};
 }
};
Engine::Engine():impl_(new Impl) {}
Engine::~Engine()=default;
void Engine::prepare(double rate) noexcept {impl_->rate=std::isfinite(rate)?std::max(8000.0,std::min(384000.0,rate)):44100.0;impl_->reset();}
void Engine::reset() noexcept {impl_->reset();}
void Engine::setPreset(int index) noexcept {impl_->pn=clamp(index,0,NP-1);}
void Engine::setGain(float g) noexcept {impl_->gain=std::isfinite(g)?std::max(0.0f,std::min(1.0f,g)):1.0f;}
void Engine::setOffsets(int cut,int at,int rel,int wet) noexcept {
 impl_->cut_offset=clamp(cut,-100,100);impl_->at_offset=clamp(at,-100,100);
 impl_->rel_offset=clamp(rel,-100,100);impl_->wet_offset=clamp(wet,-100,100);
 for(auto& a:impl_->v)if(a.active)impl_->update(a);
}
void Engine::midi(uint8_t st,uint8_t n,uint8_t val) noexcept {impl_->midi(st,n,val);}
Stereo Engine::next() noexcept {return impl_->next();}
void Engine::process(float* l,float* r,uint32_t frames,const MidiEvent* events,uint32_t count) noexcept {
 uint32_t e=0;
 for(uint32_t i=0;i<frames;i++){
  while(e<count&&events&&events[e].frame<=i){midi(events[e].status,events[e].data1,events[e].data2);++e;}
  Stereo v=next();l[i]=v.left;r[i]=v.right;
 }
}
VoiceFrame Engine::displayVoices() const noexcept {
 VoiceFrame out{};
 for(int j=0;j<NVOICE;++j){const auto& a=impl_->v[j];if(a.active&&a.down)out[j]=encode_voice(a.key&127,a.pn);}
 return out;
}
const char* Engine::presetName(int i) noexcept {return patches[clamp(i,0,NP-1)].name;}
} // namespace rave93
