// SPDX-License-Identifier: GPL-3.0-only
// RAVE 93 Native: desktop editor; sound generation remains in engine.cpp.
#include "DistrhoUI.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include "ross_fader_logo.inc"
#include "ui_fonts.inc"
#include "voicing.hpp"
#include "layers.hpp"

START_NAMESPACE_DISTRHO
namespace {
using rave93::Preset;using rave93::Gain;using rave93::Cutoff;using rave93::Attack;
using rave93::Release;using rave93::Space;using rave93::InputCount;using rave93::Count;
using rave93::Voice1;using rave93::LastTrigger;using rave93::DisplayVoice;using rave93::catalog;
constexpr int W=1024,H=760;
constexpr const char* pageNames[]={"LAYER A","LAYER B","LAYER C","MUTATOR","PIANO","MIXER"};
struct RGB { int r,g,b; };
constexpr RGB bg{10,13,26}, panel{19,25,43}, edge{43,59,79}, dark{9,15,29},
 aqua{68,250,220}, pink{255,91,172}, white{232,245,249}, muted{149,172,189}, purple{190,153,255}, yellow{249,221,126};
struct MutControl { unsigned p;float x,y;const char* text;RGB c; };
constexpr MutControl mutControls[]={
 {mutator::Morph,82,158,"MORPH",aqua},{mutator::Octave,204,158,"OCTAVE",aqua},{mutator::Detune,326,158,"DETUNE",aqua},{mutator::Sub,448,158,"SUB",aqua},
 {mutator::Width,82,252,"WIDTH",aqua},{mutator::PwmDepth,204,252,"PWM DEPTH",aqua},{mutator::PwmRate,326,252,"PWM RATE",aqua},{mutator::Noise,448,252,"NOISE",aqua},
 {mutator::PitchSweep,574,158,"SWEEP",pink},{mutator::Rebound,696,158,"REBOUND",pink},{mutator::PitchTime,818,158,"TIME",pink},{mutator::Cutoff,940,158,"CUTOFF",pink},
 {mutator::Resonance,574,252,"RES",pink},{mutator::Drive,696,252,"DRIVE",pink},{mutator::Attack,818,252,"ATTACK",pink},{mutator::Release,940,252,"RELEASE",pink},
 {mutator::Chorus,82,369,"CHORUS",aqua},{mutator::ChorusRate,204,369,"CHO RATE",aqua},{mutator::Delay,326,369,"ECHO",aqua},{mutator::Feedback,448,369,"FEEDBACK",aqua},
 {mutator::Chop,574,369,"CHOP",purple},{mutator::Division,696,369,"DIVISION",purple},{mutator::Swing,818,369,"SWING",purple},{mutator::Gate,940,369,"GATE",purple}
};
constexpr MutControl pianoControls[]={
 {piano::Hammer,402,160,"HAMMER",yellow},{piano::Brightness,510,160,"BRIGHT",yellow},{piano::Body,618,160,"BODY",yellow},
 {piano::Detune,726,160,"DETUNE",yellow},{piano::Attack,834,160,"ATTACK",yellow},{piano::Release,942,160,"RELEASE",yellow},
 {piano::Crunch,402,245,"CRUNCH",pink},{piano::Drive,510,245,"DRIVE",pink},{piano::Chorus,618,245,"CHORUS",aqua},
 {piano::Space,726,245,"SPACE",aqua},{piano::Echo,834,245,"ECHO",aqua},{piano::Feedback,942,245,"FEEDBACK",aqua}
};
constexpr MutControl pianoMini[]={
 {piano::Velocity,358,384,"VELOCITY",aqua},{piano::Inversion,519,384,"INVERSION",yellow},{piano::Spread,680,384,"SPREAD",yellow},{piano::Double,841,384,"SUB OCT",yellow},
 {piano::Interval1,358,427,"CUSTOM 1",purple},{piano::Interval2,519,427,"CUSTOM 2",purple},{piano::Interval3,680,427,"CUSTOM 3",purple},{piano::Interval4,841,427,"CUSTOM 4",purple}
};
constexpr float tabX=410,tabStep=98,tabWidth=95;
constexpr float mixTop=130,mixStride=84;
constexpr const char* mixNames[]={"LEVEL","PAN","LOW KEY","HIGH KEY","CHOP"};
constexpr float mixX[]={320,451,582,713,844};
// Keep the original eight shortcuts in their original row; the four
// dedicated Mentasm sounds occupy a full-width second row.
constexpr float factoryX(unsigned i){return i<8?20+i*123:20+(i-8)*246;}
constexpr float factoryY(unsigned i){return i<8?429:461;}
constexpr float factoryW(unsigned i){return i<8?120:243;}
constexpr unsigned mixIds(unsigned row,unsigned col){
 return col==0?rave93::levelParam[row]:col==1?rave93::panParam[row]:col==2?rave93::lowParam[row]:col==3?rave93::highParam[row]:rave93::chopParam[row];
}

constexpr int rows=15, listY=203, rowH=25;
constexpr RGB categoryColor[]={aqua,aqua,pink,purple,yellow};
constexpr const char* groups[]={"ALL","PADS","STABS","ANALOG","BASS"};
constexpr const char* groupNames[]={"","ATMOSPHERIC PAD","RAVE STAB","ANALOG CHORD","ANALOG BASS"};
constexpr const char* noteNames[]={"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
constexpr const char* names[]={"","","CUTOFF","ATTACK","RELEASE","SPACE"};
constexpr float centers[]={0,0,471,622,773,924};
constexpr int whiteSemis[]={0,2,4,5,7,9,11,12,14,16,17,19,21,23,24};
constexpr int blackSemis[]={1,3,6,8,10,13,15,18,20,22};
constexpr int blackAfter[]={0,1,3,4,5,7,8,10,11,12};
constexpr float keyX=26,keyY=646,keyH=88,keyW=972.0f/15;
bool inside(float x,float y,float l,float t,float w,float h){return x>=l&&x<l+w&&y>=t&&y<t+h;}
int intClamp(int x,int a,int b){return std::max(a,std::min(b,x));}
std::string upper(std::string s){for(char& c:s)if(c>='a'&&c<='z')c=char(c-'a'+'A');return s;}
std::string pitchName(int n){n=std::max(-24,n);return std::string(noteNames[rave93::pitch_class(n)])+std::to_string(rave93::pitch_octave(n));}
}
class Rave93UI final : public UI {
 rave93::LayerValues all=rave93::layerDefaults();
 std::array<float,InputCount> values{{0,100,0,0,0,0}};
 unsigned page=0;
 bool directDrag=false;
 std::array<int,160> filtered{};
 std::array<DisplayVoice,rave93::voice_count> live{};
 DisplayVoice lastTrigger{};
 int filterCount=0,first=0,group=0,drag=-1,octave=0,held=-1,example=60,pianoFirst=0;
 float dragY=0,dragValue=0;
 bool searchFocus=false;
 std::string query;
 DGL_NAMESPACE::NanoImage logo;
 int preset() const {return intClamp(int(std::lround(values[Preset])),0,159);}
 int maxFirst() const {return std::max(0,filterCount-rows);}
 int base(int param)const {const auto& p=catalog[preset()];switch(param){
 case Cutoff:return p.cutoff;case Attack:return p.attack;case Release:return p.release;case Space:return p.space;default:return 0;}}
 void rebuild(bool follow){
  filterCount=0;const auto q=upper(query);
  for(int i=0;i<160;++i)if((!group||catalog[i].group==group)&&
     (q.empty()||std::string(catalog[i].name).find(q)!=std::string::npos||
      upper(catalog[i].quality).find(q)!=std::string::npos))
      filtered[filterCount++]=i;
  first=intClamp(first,0,maxFirst());
  if(follow) reveal();
  repaint();
 }
 void reveal(){
  for(int i=0;i<filterCount;++i)if(filtered[i]==preset()){
    if(i<first)first=i;else if(i>=first+rows)first=i-rows+1;break;}
 }
 unsigned mapped(unsigned p)const {return rave93::legacyParam[page<3?page:0][p];}
 void syncLegacy(){
  if(page>=3){live={};lastTrigger={};return;}
  for(unsigned j=0;j<InputCount;++j)values[j]=all[mapped(j)];
  unsigned base=rave93::feedbackBase[page];
  for(unsigned j=0;j<rave93::voice_count;++j)live[j]=rave93::decode_voice(all[base+j]);
  lastTrigger=rave93::decode_voice(all[base+rave93::voice_count]);
 }
 void setRaw(unsigned p,float v) {
  if(p>=rave93::AllCount||rave93::isFeedback(p))return;
  v=rave93::validLayer(p,v);if(all[p]==v)return;
  all[p]=v;setParameterValue(p,v);
  if(page<3){syncLegacy();if(p==mapped(Preset))reveal();}
  if(p==rave93::PianoStart+piano::Preset)revealPiano();
  repaint();
 }
 void change(uint32_t p,float v){if(p<InputCount)setRaw(mapped(p),v);}
 void singleRaw(unsigned p,float v){editParameter(p,true);setRaw(p,v);editParameter(p,false);}
 void single(uint32_t p,float v){singleRaw(mapped(p),v);}
 void selectPage(unsigned p){
  if(p>=6||p==page)return;
  endNote();page=p;searchFocus=false;first=group=0;query.clear();syncLegacy();revealPiano();rebuild(true);
 }
 void startRaw(unsigned p,float y){directDrag=true;drag=int(p);dragY=y;dragValue=all[p];editParameter(p,true);}
 void startLegacy(unsigned p,float y){directDrag=false;drag=int(p);dragY=y;dragValue=values[p];editParameter(mapped(p),true);}
 void loadFactory(unsigned layer,int preset){
  endNote();
  rave93::selectFactorySound(layer,preset,[this](unsigned id,float value){
   if(all[id]!=value)singleRaw(id,value);
  });
 }
 void select(int n){loadFactory(page,n);}
 void stepPreset(int direction){
  if(!filterCount)return;
  int pos=-1;for(int i=0;i<filterCount;++i)if(filtered[i]==preset()){pos=i;break;}
  if(pos<0)pos=direction>0?-1:filterCount;
  select(filtered[intClamp(pos+direction,0,filterCount-1)]);
 }
 void scrollList(int n){first=intClamp(first+n,0,maxFirst());repaint();}
 void endNote(){if(held>=0){sendNote(15,uint8_t(held),0);held=-1;repaint();}}
 int hitKey(float x,float y) const {
  if(!inside(x,y,keyX,keyY,15*keyW,keyH))return -1;
  const int root=60+12*octave;
  if(y<keyY+55)for(int i=0;i<10;++i){
   float k=keyX+(blackAfter[i]+1)*keyW-keyW*.29f;
   if(x>=k&&x<k+keyW*.58f)return root+blackSemis[i];}
  return root+whiteSemis[intClamp(int((x-keyX)/keyW),0,14)];
 }
 void startNote(int n){
  if(n==held)return;
  endNote();
  if(n>=0&&n<=127){held=n;example=n;sendNote(15,uint8_t(n),96);repaint();}
 }
 // NanoVG drawing primitives
 void color(RGB c,int alpha=255){fillColor(c.r,c.g,c.b,alpha);}
 void box(float x,float y,float w,float h,RGB c,float radius=5){
  beginPath();roundedRect(x,y,w,h,radius);color(c);fill();}
 void outline(float x,float y,float w,float h,RGB c,float radius=5,float weight=1){
  beginPath();roundedRect(x,y,w,h,radius);strokeColor(c.r,c.g,c.b,255);strokeWidth(weight);stroke();}
 void line(float x,float y,float x2,float y2,RGB c,float weight=1){
  beginPath();moveTo(x,y);lineTo(x2,y2);strokeColor(c.r,c.g,c.b,255);strokeWidth(weight);stroke();}
 void disc(float x,float y,float r,RGB c){
  beginPath();circle(x,y,r);color(c);fill();}
 void ring(float x,float y,float r,RGB c,float w=1){
  beginPath();circle(x,y,r);strokeColor(c.r,c.g,c.b,255);strokeWidth(w);stroke();}
 void txt(float x,float y,float size,RGB c,const std::string& s,bool strong=false,int align=ALIGN_LEFT){
  fontFace(strong?"rave-display":"rave-regular");fontSize(size);textAlign(align|ALIGN_MIDDLE);color(c);text(x,y,s.c_str(),nullptr);
 }
 void button(float x,float y,float w,float h,const char* title,bool active=false,RGB c=aqua){
  box(x,y,w,h,active?c:dark,5);if(!active)outline(x,y,w,h,edge,5);
  txt(x+w*.5f,y+h*.5f,12,active?bg:c,title,true,ALIGN_CENTER);
 }
 void knob(int p) {
  const float x=centers[p],y=425;
  const RGB accent=p==Cutoff||p==Space?aqua:pink;
  // Bipolar markings: centre = original factory setting.
  for(int i=0;i<=28;++i){
    const float a=(-140.0f+10*i)*3.14159265f/180.0f;
    const bool lit=(i>=14&&i<=14+values[p]*.14f)||(i<=14&&i>=14+values[p]*.14f);
    float r=i%7==0?43.f:47.f;
    line(x+std::sin(a)*r,y-std::cos(a)*r,x+std::sin(a)*52,y-std::cos(a)*52,lit?accent:edge,i%7==0?2.2f:1.5f);
  }
  disc(x,y,37,dark);ring(x,y,37,edge,2);disc(x,y,31,panel);
  const float a=values[p]*1.4f*3.14159265f/180.0f;
  line(x+std::sin(a)*24,y-std::cos(a)*24,x+std::sin(a)*34,y-std::cos(a)*34,accent,4);
  char buf[32];std::snprintf(buf,sizeof(buf),"%+d",int(values[p]));
  txt(x,y+2,20,white,buf,true,ALIGN_CENTER);
  txt(x,494,13,accent,names[p],true,ALIGN_CENTER);
  std::snprintf(buf,sizeof(buf),"Value %d / %d",intClamp(base(p)+int(values[p]),0,100),base(p));
  txt(x,516,11,muted,buf,false,ALIGN_CENTER);
 }
 void drawBrowser(){
  box(20,102,352,502,panel,10);outline(20,102,352,502,edge,10);
  txt(34,121,14,white,"FACTORY LIBRARY",true);
  char buf[40];std::snprintf(buf,sizeof(buf),"%d / 160",filterCount);txt(356,121,11,muted,buf,false,ALIGN_RIGHT);
  box(32,136,328,29,dark,5);outline(32,136,328,29,searchFocus?aqua:edge,5);
  disc(44,150,4,muted);disc(44,150,2,dark);line(47,153,51,157,muted,1.5f);
  txt(59,150,12,query.empty()?muted:white,query.empty()?"Search name or chord":query);
  if(!query.empty())txt(347,150,13,aqua,"X",true,ALIGN_CENTER);
  for(int j=0;j<5;++j)button(32+j*66,172,62,25,groups[j],group==j,categoryColor[j]);
  box(32,listY,328,rows*rowH,dark,4);
  for(int r=0;r<rows;++r){
   const int j=first+r;if(j>=filterCount)break;
   const int id=filtered[j];const auto& p=catalog[id];const bool chosen=id==preset();const float y=listY+r*rowH;
   if(chosen){box(33,y+1,313,rowH-2,RGB{23,66,73},3);box(33,y+2,3,rowH-4,aqua,1);}
   else if(r%2)box(33,y+1,313,rowH-2,RGB{14,22,37},2);
   std::snprintf(buf,sizeof(buf),"%03d",id+1);
   txt(43,y+rowH*.5f,11,chosen?aqua:muted,buf);
   disc(78,y+rowH*.5f,3,categoryColor[p.group]);
   txt(90,y+rowH*.5f,12,chosen?white:muted,p.name,chosen);
   txt(338,y+rowH*.5f,10,categoryColor[p.group],groups[p.group],false,ALIGN_RIGHT);
  }
  if(!filterCount)txt(194,245,13,muted,"No matching presets",false,ALIGN_CENTER);
  box(351,listY+2,5,rows*rowH-4,edge,2);
  float th=filterCount<=rows?rows*rowH-4:std::max(16.0f,(rows*rowH-4)*float(rows)/filterCount);
  float sy=maxFirst()?float(first)/maxFirst()*(rows*rowH-4-th):0;
  box(351,listY+2+sy,5,th,aqua,2);
  txt(35,589,10,muted,"Scroll to browse  |  click to load");
  button(298,580,28,19,"^");button(331,580,28,19,"v");
 }
 void drawTone(){
  const auto& p=catalog[preset()];RGB c=categoryColor[p.group];char b[64];
  box(386,102,618,502,panel,10);outline(386,102,618,502,edge,10);
  txt(405,120,11,c,groupNames[p.group],true);
  std::snprintf(b,sizeof(b),"%03d / 160",preset()+1);txt(919,120,11,muted,b,false,ALIGN_RIGHT);
  button(931,110,29,25,"<");button(965,110,29,25,">");
  txt(405,151,27,white,p.name,true);
  // Actual processor voice feedback retains each voice's original preset.
  box(402,174,586,170,dark,6);outline(402,174,586,170,edge,6);
  int active=0;for(const auto& v:live)if(v.note>=0)++active;
  std::string heading=active?("LIVE VOICINGS  /  "+std::to_string(active)+" OF 4"):
     (held>=0?"AUDITION VOICING":lastTrigger.note>=0&&lastTrigger.preset==preset()?"LAST TRIGGER":"FACTORY VOICING");
  txt(414,188,12,active?aqua:c,heading,true);
  txt(976,188,10,muted,active?"Held / sustained":"Reference",false,ALIGN_RIGHT);
  auto drawVoice=[&](int row,DisplayVoice v){
   const auto& patch=catalog[v.preset];const auto pitches=rave93::voicing(v);
   const float y=204+row*32;
   if(row%2)box(406,y-8,578,31,RGB{14,24,39},3);
   txt(414,y,12,aqua,pitchName(v.note),true);
   std::string chord=std::string(noteNames[rave93::pitch_class(pitches.root)])+" "+patch.quality;
   txt(478,y,13,white,chord,true);
   txt(976,y,10,categoryColor[patch.group],patch.name,false,ALIGN_RIGHT);
   std::string notes;for(int i=0;i<pitches.count;++i){
     if(i)notes+="   ";
     notes+=pitchName(pitches.notes[i]);
   }
   txt(478,y+14,11,pink,notes);
   std::string detail="Tune "+std::string(patch.tune>=0?"+":"")+std::to_string(patch.tune)+" st";
   if(pitches.constrained)detail+=" / limited";
   txt(976,y+14,10,muted,detail,false,ALIGN_RIGHT);
  };
  if(active){int row=0;for(const auto& v:live)if(v.note>=0)drawVoice(row++,v);}
  else {
   DisplayVoice reference{example,preset()};
   if(held>=0)reference={held,preset()};
   else if(lastTrigger.note>=0&&lastTrigger.preset==preset())reference=lastTrigger;
   drawVoice(0,reference);
   txt(414,264,11,muted,"Play MIDI notes in Cubase or use the audition keys.");
   txt(414,282,11,muted,"Up to four simultaneous voicings can appear here.");
   txt(414,310,10,muted,"Nominal chord pitches, not audio pitch detection.");
  }
  txt(414,334,10,muted,active?"Nominal pitches; release tails are not highlighted.":held>=0?"Audition note; waiting for processor feedback.":lastTrigger.note>=0&&lastTrigger.preset==preset()?"Last trigger retained; no voices held.":"Factory voicing shown until a MIDI note arrives.");
  txt(404,363,12,white,"TONE OFFSETS",true);
  txt(988,363,10,muted,"Current / factory value",false,ALIGN_RIGHT);
  for(int j=Cutoff;j<=int(Space);++j)knob(j);
  line(404,534,986,534,edge);
  txt(404,560,13,white,"OUTPUT",true);
  box(484,550,305,20,dark,5);box(485,551,303*values[Gain]/100,18,aqua,4);
  std::snprintf(b,sizeof(b),"%d%%",int(values[Gain]));txt(813,560,13,aqua,b,true,ALIGN_CENTER);
  button(856,545,133,30,"RESET TONE",false,pink);
  txt(404,589,10,muted,"Drag or scroll to adjust  |  right-click to reset");
 }
 std::string valueText(unsigned p)const{
  if(p==rave93::MutStart+mutator::Division)return mutator::divisionNames[int(all[p])];
  if(p==rave93::MutStart+mutator::PwmRate||p==rave93::MutStart+mutator::ChorusRate){
   char b[24];std::snprintf(b,sizeof(b),"%.1f Hz",all[p]);return b;
  }
  if(p==rave93::PianoStart+piano::Double)return all[p]>0?"ON":"OFF";
  if(p==rave93::PianoStart+piano::Spread)return all[p]<.5f?"CLOSE":all[p]<1.5f?"WIDE":"OPEN";
  if(p>=rave93::PianoStart+piano::Hammer&&p<=rave93::PianoStart+piano::Feedback){char b[16];std::snprintf(b,sizeof(b),"%+.0f",all[p]);return b;}
  for(unsigned j=0;j<rave93::LayerCount;++j)if(p==rave93::lowParam[j]||p==rave93::highParam[j])return pitchName(int(all[p]));
  const auto d=rave93::descriptor(p);char b[32];std::snprintf(b,sizeof(b),"%.0f%s%s",all[p],d.unit[0]&&d.unit[0]!='%'?" ":"",d.unit);return b;
 }
 float normalized(unsigned p)const{const auto d=rave93::descriptor(p);return (all[p]-d.lo)/(d.hi-d.lo);}
 void drawRawKnob(const MutControl& c,unsigned base){
  unsigned p=base+c.p;float f=normalized(p),x=c.x,y=c.y;
  for(int i=0;i<=26;++i){float a=(-135+270.f*i/26)*.01745329f;
   line(x+std::sin(a)*30,y-std::cos(a)*30,x+std::sin(a)*35,y-std::cos(a)*35,i<=int(f*26)?c.c:edge,i%5==0?2:1);}
  disc(x,y,25,dark);ring(x,y,25,edge,1.5f);disc(x,y,20,panel);
  float a=(-135+270*f)*.01745329f;
  line(x+std::sin(a)*20,y-std::cos(a)*20,x+std::sin(a)*25,y-std::cos(a)*25,c.c,3);
  txt(x,y,11,white,valueText(p),true,ALIGN_CENTER);txt(x,y+38,11,c.c,c.text,true,ALIGN_CENTER);
 }
 void drawMutator(){
  box(20,102,490,200,panel,8);outline(20,102,490,200,edge,8);txt(32,115,12,aqua,"OSCILLATORS",true);
  const float morph=all[rave93::MutStart+mutator::Morph];
  txt(498,115,11,aqua,morph<=1?"ALPHA":morph>=99?"STACK":"HYBRID",true,ALIGN_RIGHT);
  box(520,102,484,200,panel,8);outline(520,102,484,200,edge,8);txt(532,115,12,pink,"PITCH / FILTER / AMP",true);
  box(20,312,490,105,panel,8);outline(20,312,490,105,edge,8);txt(32,325,12,aqua,"STEREO FX",true);
  box(520,312,484,105,panel,8);outline(520,312,484,105,edge,8);txt(532,325,12,purple,"RHYTHMIC MOTION",true);
  for(const auto& c:mutControls)drawRawKnob(c,rave93::MutStart);
  for(unsigned i=0;i<mutator::factoryCount;++i){
   const auto f=mutator::factory(i);bool match=true;
   for(unsigned j=0;j<mutator::Count;++j)if(std::abs(all[rave93::MutStart+j]-f[j])>.001f){match=false;break;}
   button(factoryX(i),factoryY(i),factoryW(i),28,mutator::factoryNames[i],match,i<2?aqua:(i<8?pink:purple));
  }
  drawChopper();
 }
 void drawChopper(){
  box(20,497,984,107,panel,8);outline(20,497,984,107,edge,8);
  txt(32,511,12,purple,"SHARED 16-STEP CHOPPER",true);
  txt(991,511,10,muted,page==4?"Division / swing / gate on MUTATOR  |  click or drag steps":"Click to toggle / drag or scroll for step level",false,ALIGN_RIGHT);
  for(unsigned i=0;i<16;++i){
   float x=26+61*i,v=all[rave93::MutStart+mutator::Step1+i]*.01f;
   box(x,525,56,45,dark,4);if(v>0)box(x+2,527+41*(1-v),52,41*v,i%4==0?pink:purple,3);
   outline(x,525,56,45,edge,4);
   char b[24];std::snprintf(b,sizeof(b),"%02u %.0f%%",i+1,v*100);txt(x+28,584,10,white,b,false,ALIGN_CENTER);
  }
 }
 int pianoPreset()const{return intClamp(int(all[rave93::PianoStart+piano::Preset]),0,int(piano::presetCount)-1);}
 piano::Params pianoParams()const{
  piano::Params p{};for(unsigned i=0;i<piano::Count;++i)p[i]=all[rave93::PianoStart+i];return p;
 }
 void revealPiano(){const int p=pianoPreset();if(p<pianoFirst)pianoFirst=p;else if(p>=pianoFirst+15)pianoFirst=p-14;pianoFirst=intClamp(pianoFirst,0,std::max(0,int(piano::presetCount)-15));}
 void selectPiano(int p){loadFactory(4,p);revealPiano();}
 void drawPiano(){
  box(20,102,318,385,panel,8);outline(20,102,318,385,edge,8);
  txt(32,118,12,yellow,"PIANO SYNDICATE",true);txt(326,118,10,muted,"6 / FACTORY",false,ALIGN_RIGHT);
  box(30,137,298,300,dark,4);
  for(int i=0;i<15;++i){
   const int id=pianoFirst+i;if(id>=int(piano::presetCount))break;
   const float y=137+i*20;const bool active=id==pianoPreset();
   if(active){box(31,y+1,294,18,RGB{60,49,63},3);box(31,y+2,3,16,yellow,1);}
   else if(i%2)box(31,y+1,294,18,RGB{14,22,37},2);
   char b[12];std::snprintf(b,sizeof(b),"%02d",id+1);txt(40,y+10,10,active?yellow:muted,b);
   txt(66,y+10,11,active?white:muted,piano::patches[id].name,active);
   if(active)txt(319,y+10,10,yellow,"*",true,ALIGN_RIGHT);
  }
  txt(42,283,11,all[rave93::PianoReady]>.5f?aqua:pink,all[rave93::PianoReady]>.5f?"PCM BANK READY":"PCM BANK NOT READY",true);
  txt(42,307,10,muted,"90 stereo samples / 3 velocity layers");
  txt(42,328,10,muted,"30 sampled notes across the keyboard");
  txt(42,451,10,muted,"Click to load factory settings");
  txt(31,476,10,purple,"CHOP DEPTH",true);
  box(133,469,138,13,dark,3);box(135,471,134*normalized(rave93::PChop),9,purple,2);
  txt(319,476,11,white,valueText(rave93::PChop),true,ALIGN_RIGHT);
  box(348,102,656,199,panel,8);outline(348,102,656,199,edge,8);
  txt(360,117,12,yellow,piano::patches[pianoPreset()].name,true);
  txt(681,117,10,muted,"TONE OFFSETS",false,ALIGN_CENTER);
  txt(992,117,10,muted,piano::familyNames[piano::patches[pianoPreset()].family],false,ALIGN_RIGHT);
  for(const auto& q:pianoControls)drawRawKnob(q,rave93::PianoStart);
  box(348,310,656,177,panel,8);outline(348,310,656,177,edge,8);
  txt(360,321,10,yellow,"CHORD MACHINE  /  SELECT MODE",true);
  const auto p=pianoParams();
  for(unsigned i=0;i<piano::ChordCount;++i)
   button(358+(i%7)*91,331+(i/7)*27,88,24,piano::chordNames[i],unsigned(p[piano::Chord])==i,i==0?aqua:yellow);
  for(const auto& q:pianoMini){
   const unsigned id=rave93::PianoStart+q.p;
   txt(q.x+75,q.y+6,10,q.c,q.text,true,ALIGN_CENTER);
   box(q.x+4,q.y+14,142,6,dark,2);box(q.x+5,q.y+15,140*normalized(id),4,q.c,2);
   txt(q.x+75,q.y+29,10,white,valueText(id),true,ALIGN_CENTER);
  }
  const int root=held>=0?held:example;
  const auto chord=piano::voicing(root,p);
  std::string notes;for(unsigned j=0;j<chord.count;++j){if(j)notes+="  ";notes+=pitchName(chord.notes[j]);}
  txt(360,477,10,muted,"AUDITION / REFERENCE",true);txt(538,477,11,white,notes,true);
  drawChopper();
 }
 bool rawHit(float x,float y,unsigned& p)const{
  if(page==3){
   for(const auto& c:mutControls)if(inside(x,y,c.x-50,c.y-36,100,83)){p=rave93::MutStart+c.p;return true;}
  }else if(page==4){
   for(const auto& c:pianoControls)if(inside(x,y,c.x-49,c.y-35,98,79)){p=rave93::PianoStart+c.p;return true;}
   for(const auto& c:pianoMini)if(inside(x,y,c.x,c.y,151,35)){p=rave93::PianoStart+c.p;return true;}
   if(inside(x,y,126,463,199,24)){p=rave93::PChop;return true;}
  }else if(page==5){
   for(unsigned r=0;r<rave93::LayerCount;++r)for(unsigned c=0;c<5;++c)if(inside(x,y,mixX[c],mixTop+12+r*mixStride,115,64)){p=mixIds(r,c);return true;}
   if(inside(x,y,335,566,570,32)){p=rave93::Master;return true;}
  }return false;
 }
 int stepHit(float x,float y)const{
  if((page==3||page==4)&&inside(x,y,26,525,976,65))return intClamp(int((x-26)/61),0,15);
  return -1;
 }
 void drawMixer(){
  txt(24,112,17,white,"LAYER MIXER",true);
  txt(1000,112,11,muted,"A/B/C/M: 4 voices each  |  PIANO: 32 pitches",false,ALIGN_RIGHT);
  for(unsigned r=0;r<rave93::LayerCount;++r){
   float y=mixTop+r*mixStride;
   box(20,y,984,78,panel,8);outline(20,y,984,78,edge,8);
   bool on=all[rave93::onParam[r]]>.5f;
   txt(34,y+12,12,r==4?yellow:r==3?pink:aqua,pageNames[r],true);
   button(220,y+5,80,25,on?"ON":"OFF",on,on?aqua:muted);
   std::string title=r<3?catalog[int(all[rave93::legacyParam[r][Preset]])].name:
     r==4?piano::patches[pianoPreset()].name:(all[rave93::MutStart+mutator::Morph]<=1?"ALPHA":all[rave93::MutStart+mutator::Morph]>=99?"STACK":"HYBRID");
   txt(34,y+35,14,white,title,true);
   button(34,y+51,105,22,"EDIT",false,r==4?yellow:r==3?pink:aqua);
   for(unsigned c=0;c<5;++c){
    unsigned p=mixIds(r,c);float x=mixX[c],v=normalized(p);
    txt(x+56,y+15,10,muted,mixNames[c],true,ALIGN_CENTER);
    box(x,y+26,112,13,dark,3);box(x+2,y+28,108*v,9,c==4?purple:aqua,2);
    txt(x+56,y+51,13,white,valueText(p),true,ALIGN_CENTER);
   }
  }
  box(20,555,984,49,dark,7);outline(20,555,984,49,edge,7);
  txt(36,580,13,white,"MASTER",true);
  txt(156,580,10,muted,"Drag or scroll to adjust");
  box(335,568,570,24,panel,5);box(337,570,566*normalized(rave93::Master),20,aqua,4);
  txt(975,580,14,aqua,valueText(rave93::Master),true,ALIGN_RIGHT);
 }
 void followNote(int note){
  if(note<0||held>=0)return;
  const int root=60+12*octave;
  if(note<root||note>root+24)octave=intClamp(note/12-5,-5,4);
 }
 void drawKeyboard(){
  txt(26,625,12,white,"MIDI / AUDITION KEYS",true);
  disc(212,625,4,aqua);txt(223,625,10,muted,page<3?"Input note":"Audition note");
  if(page<3||page==4){disc(299,625,4,pink);txt(310,625,10,muted,"Generated pitches");}
  button(774,613,34,25,"-");txt(855,625,12,aqua,"OCT "+std::to_string(octave),true,ALIGN_CENTER);
  button(900,613,34,25,"+");button(942,613,56,25,"RELEASE",false,pink);
  std::array<bool,128> roots{},generated{};
  auto mark=[&](DisplayVoice v){
   if(v.note<0||v.note>=128)return;
   roots[v.note]=true;
   const auto chord=rave93::voicing(v);
   for(int i=0;i<chord.count;++i)if(chord.notes[i]>=0&&chord.notes[i]<128)generated[chord.notes[i]]=true;
  };
  if(page<3){for(const auto& v:live)mark(v);if(held>=0)mark({held,preset()});}
  else if(held>=0&&held<128){roots[held]=true;if(page==4){const auto q=piano::voicing(held,pianoParams());for(unsigned i=0;i<q.count;++i)generated[q.notes[i]]=true;}}
  int root=60+12*octave;
  auto isRoot=[&](int n){return n>=0&&n<128&&roots[n];};
  auto isChord=[&](int n){return n>=0&&n<128&&generated[n];};
  for(int i=0;i<15;++i){
   float x=keyX+i*keyW;int n=root+whiteSemis[i];
   const bool r=isRoot(n),g=isChord(n);
   RGB key=n>127?edge:r?aqua:g?pink:RGB{211,227,232};
   box(x,keyY,keyW-2,keyH,key,4);
   box(x+3,keyY+keyH-9,keyW-8,5,g?pink:r?RGB{19,149,133}:RGB{156,175,191},2);
   if(n<=127&&(i%7==0||r||g))txt(x+(keyW-2)*.5f,keyY+keyH-19,12,bg,pitchName(n),true,ALIGN_CENTER);
  }
  for(int i=0;i<10;++i){
   const float x=keyX+(blackAfter[i]+1)*keyW-keyW*.29f;
   int n=root+blackSemis[i];bool r=isRoot(n),g=isChord(n);
   box(x-2,keyY-1,keyW*.58f+4,59,bg,3);
   RGB key=n>127?edge:r?aqua:g?pink:RGB{32,40,60};
   box(x,keyY,keyW*.58f,55,key,3);
   box(x+3,keyY+46,keyW*.58f-6,6,g?pink:r?aqua:edge,2);
   if(n<=127&&(r||g))txt(x+keyW*.29f,keyY+32,10,bg,pitchName(n),true,ALIGN_CENTER);
  }
  txt(26,747,10,muted,"Audition plays all enabled layers within their key ranges.");
  txt(998,747,10,muted,"RAVE 93 NATIVE  v0.5.1 DEV",true,ALIGN_RIGHT);
 }
public:
 Rave93UI():UI(W,H,true){
   createFontFromMemory("rave-regular",raveRegular,sizeof(raveRegular),false);
   createFontFromMemory("rave-display",raveDisplay,sizeof(raveDisplay),false);
   logo=createImageFromMemory(rossFaderLogo,sizeof(rossFaderLogo),static_cast<ImageFlags>(0));
   rebuild(true);
 }
 ~Rave93UI() override {if(held>=0)sendNote(15,uint8_t(held),0);}
protected:
 void parameterChanged(uint32_t index,float value) override{
  if(index>=rave93::AllCount||!std::isfinite(value))return;
  if(rave93::isFeedback(index)){
   all[index]=value;
   if(page<3&&index>=rave93::feedbackBase[page]&&index<=rave93::feedbackBase[page]+rave93::voice_count){
    const auto v=rave93::decode_voice(value);syncLegacy();
    if(v.note>=0){example=v.note;followNote(v.note);}
   }
  }else{
   all[index]=rave93::validLayer(index,value);
   if(index==rave93::PianoStart+piano::Preset)revealPiano();
   if(page<3){syncLegacy();if(index==mapped(Preset))reveal();}
  }
  repaint();
 }
 void onNanoDisplay() override {
  box(0,0,W,H,bg,0);
  box(0,0,W,89,RGB{14,22,39},0);
  if(logo.isValid()){
   beginPath();rect(19,7,75,75);fillPaint(imagePattern(19,7,75,75,0,logo,1));fill();
  }
  txt(113,32,38,pink,"RAVE 93",true);
  txt(110,29,38,aqua,"RAVE 93",true);
  txt(113,63,12,white,"ROSS FADER  //  JUNGLE TECHNOLOGY",true);
  for(unsigned i=0;i<6;++i)button(tabX+i*tabStep,13,tabWidth,29,pageNames[i],page==i,i==4?yellow:i==3?pink:aqua);
  if(page<5){bool on=all[rave93::onParam[page]]>.5f;button(tabX,49,tabWidth,26,on?"LAYER ON":"LAYER OFF",on,on?aqua:muted);
   txt(520,62,11,muted,page==4?"6 PCM piano patches / 32 sounding pitches":page==3?"Alpha / Stack / Hybrid":"160 factory sounds",false);}
  else txt(tabX,62,11,muted,"Select and balance any combination of layers");
  box(20,85,984,2,aqua,0);
  if(page<3){drawBrowser();drawTone();}else if(page==3)drawMutator();else if(page==4)drawPiano();else drawMixer();drawKeyboard();
 }
 bool onMouse(const MouseEvent& e) override{
  const float x=e.pos.getX(),y=e.pos.getY();
  if(!e.press){
   if(drag>=0){editParameter(directDrag?unsigned(drag):mapped(unsigned(drag)),false);drag=-1;return true;}
   if(held>=0){endNote();return true;}
   return false;
  }
  if(e.button==1){
   for(unsigned i=0;i<6;++i)if(inside(x,y,tabX+i*tabStep,13,tabWidth,29)){selectPage(i);return true;}
   if(page<5&&inside(x,y,tabX,49,tabWidth,26)){singleRaw(rave93::onParam[page],1-all[rave93::onParam[page]]);return true;}
   if(inside(x,y,774,613,34,25)){endNote();octave=intClamp(octave-1,-5,4);example=60+12*octave;repaint();return true;}
   if(inside(x,y,900,613,34,25)){endNote();octave=intClamp(octave+1,-5,4);example=60+12*octave;repaint();return true;}
   if(inside(x,y,942,613,56,25)){endNote();return true;}
   int k=hitKey(x,y);if(k>=0){startNote(k);return true;}
  }
  if(page>=3){
   unsigned p;
   if(rawHit(x,y,p)){
    if(e.button!=1){singleRaw(p,rave93::descriptor(p).def);return true;}
    if(p==rave93::PianoStart+piano::Double){singleRaw(p,1-all[p]);return true;}
    startRaw(p,y);return true;
   }
   int i=stepHit(x,y);
   if(i>=0){p=rave93::MutStart+mutator::Step1+unsigned(i);if(e.button!=1){singleRaw(p,rave93::descriptor(p).def);return true;}
    startRaw(p,y);dragValue=all[p]>0?0:100;setRaw(p,dragValue);return true;}
   if(e.button!=1)return false;
   if(page==3){
    for(unsigned j=0;j<mutator::factoryCount;++j)if(inside(x,y,factoryX(j),factoryY(j),factoryW(j),28)){
      endNote();const auto f=mutator::factory(j);for(unsigned q=0;q<mutator::Count;++q)singleRaw(rave93::MutStart+q,f[q]);
      repaint();return true;
    }
   }else if(page==4){
    if(inside(x,y,30,137,298,20*int(piano::presetCount))){selectPiano(pianoFirst+int((y-137)/20));return true;}
    if(inside(x,y,30,441,31,21)){pianoFirst=intClamp(pianoFirst-15,0,std::max(0,int(piano::presetCount)-15));repaint();return true;}
    if(inside(x,y,65,441,31,21)){pianoFirst=intClamp(pianoFirst+15,0,std::max(0,int(piano::presetCount)-15));repaint();return true;}
    for(unsigned i=0;i<piano::ChordCount;++i)if(inside(x,y,358+(i%7)*91,331+(i/7)*27,88,24)){singleRaw(rave93::PianoStart+piano::Chord,float(i));return true;}
   }else for(unsigned r=0;r<rave93::LayerCount;++r){
    const float top=mixTop+r*mixStride;
    if(inside(x,y,220,top+5,80,25)){singleRaw(rave93::onParam[r],1-all[rave93::onParam[r]]);return true;}
    if(inside(x,y,34,top+51,105,22)){selectPage(r);return true;}
   }
   return false;
  }
  if(e.button!=1){
   for(int i=Cutoff;i<=int(Space);++i)if(inside(x,y,centers[i]-59,376,118,154)){single(i,0);return true;}
   if(inside(x,y,480,542,350,36)){single(Gain,100);return true;}
   return false;
  }
  searchFocus=inside(x,y,32,136,328,29);
  if(searchFocus){
   if(x>332&&!query.empty()){query.clear();first=0;rebuild(true);}repaint();return true;
  }
  repaint();
  for(int i=0;i<5;++i)if(inside(x,y,32+i*66,172,62,25)){group=i;first=0;rebuild(true);return true;}
  if(inside(x,y,32,listY,315,rows*rowH)){
   int j=first+int((y-listY)/rowH);if(j<filterCount)select(filtered[j]);return true;}
  if(inside(x,y,347,listY,14,rows*rowH)){first=intClamp(int((y-listY)/float(rows*rowH)*maxFirst()+.5f),0,maxFirst());repaint();return true;}
  if(inside(x,y,298,580,28,19)){scrollList(-rows);return true;}
  if(inside(x,y,331,580,28,19)){scrollList(rows);return true;}
  if(inside(x,y,931,110,29,25)){stepPreset(-1);return true;}
  if(inside(x,y,965,110,29,25)){stepPreset(1);return true;}
  for(int i=Cutoff;i<=int(Space);++i)if(inside(x,y,centers[i]-59,376,118,154)){
   startLegacy(i,y);return true;}
  if(inside(x,y,480,542,350,36)){startLegacy(Gain,y);change(Gain,(x-484)/305*100);return true;}
  if(inside(x,y,856,545,133,30)){for(int i=Cutoff;i<=int(Space);++i)single(i,0);return true;}
  return false;
 }
 bool onMotion(const MotionEvent& e) override{
  const float x=e.pos.getX(),y=e.pos.getY();
  if(drag>=0){
   if(directDrag){const auto d=rave93::descriptor(unsigned(drag));setRaw(unsigned(drag),dragValue+(dragY-y)*(d.hi-d.lo)/120.f);}
   else change(uint32_t(drag),drag==Gain?(x-484)/305*100:dragValue+(dragY-y)*1.25f);
   return true;
  }
  if(held>=0){const int k=hitKey(x,y);if(k>=0)startNote(k);else endNote();return true;}return false;
 }
 bool onScroll(const ScrollEvent& e) override{
  const float x=e.pos.getX(),y=e.pos.getY(),dy=e.delta.getY();
  if(dy==0)return false;
  if(page>=3){
   unsigned p;const int dir=dy>0?1:-1;
   if(page==4&&inside(x,y,20,137,318,300)){pianoFirst=intClamp(pianoFirst-dir*3,0,std::max(0,int(piano::presetCount)-15));repaint();return true;}
   if(rawHit(x,y,p)){const auto d=rave93::descriptor(p);singleRaw(p,all[p]+dir*(d.integer?1.f:(d.hi-d.lo)/40.f));return true;}
   const int step=stepHit(x,y);if(step>=0){p=rave93::MutStart+mutator::Step1+unsigned(step);singleRaw(p,all[p]+dir*10);return true;}
   return false;
  }
  int d=dy>0?1:-1;
  if(inside(x,y,20,listY,352,rows*rowH)){scrollList(-d*3);return true;}
  for(int i=Cutoff;i<=int(Space);++i)if(inside(x,y,centers[i]-59,376,118,154)){single(i,values[i]+d*3);return true;}
  if(inside(x,y,480,542,350,36)){single(Gain,values[Gain]+d*3);return true;}
  return false;
 }
 bool onKeyboard(const KeyboardEvent& e) override{
  if(!searchFocus||!e.press)return false;
  const uint32_t k=e.key;
  if(k==27||k==13){searchFocus=false;repaint();return true;}
  if(k==8||k==127){if(!query.empty())query.pop_back();}
  else if(k>=32&&k<=126&&query.size()<28){query.push_back(char(k));}
  else return false;
  first=0;rebuild(true);return true;
 }
 DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Rave93UI)
};
UI* createUI(){return new Rave93UI();}
END_NAMESPACE_DISTRHO
