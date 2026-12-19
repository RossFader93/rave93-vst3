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

START_NAMESPACE_DISTRHO
namespace {
using rave93::Preset;using rave93::Gain;using rave93::Cutoff;using rave93::Attack;
using rave93::Release;using rave93::Space;using rave93::InputCount;using rave93::Count;
using rave93::Voice1;using rave93::LastTrigger;using rave93::DisplayVoice;using rave93::catalog;
constexpr int W=1024,H=760;
constexpr int rows=15, listY=203, rowH=25;
struct RGB { int r,g,b; };
constexpr RGB bg{10,13,26}, panel{19,25,43}, edge{43,59,79}, dark{9,15,29},
 aqua{68,250,220}, pink{255,91,172}, white{232,245,249}, muted{149,172,189}, purple{190,153,255}, yellow{249,221,126};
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
 std::array<float,InputCount> values{{0,100,0,0,0,0}};
 std::array<int,160> filtered{};
 std::array<DisplayVoice,rave93::voice_count> live{};
 DisplayVoice lastTrigger{};
 int filterCount=0,first=0,group=0,drag=-1,octave=0,held=-1,example=60;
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
 void change(uint32_t p,float v){
  if(p>=InputCount)return;
  v=std::round(std::max(p==Gain||p==Preset?0.0f:-100.0f,std::min(p==Preset?159.0f:100.0f,v)));
  if(values[p]==v)return;
  values[p]=v;setParameterValue(p,v);
  if(p==Preset)reveal();
  repaint();
 }
 void single(uint32_t p,float v){editParameter(p,true);change(p,v);editParameter(p,false);}
 void select(int n){endNote();single(Preset,float(intClamp(n,0,159)));}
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
 void followNote(int note){
  if(note<0||held>=0)return;
  const int root=60+12*octave;
  if(note<root||note>root+24)octave=intClamp(note/12-5,-5,4);
 }
 void drawKeyboard(){
  txt(26,625,12,white,"MIDI / AUDITION KEYS",true);
  disc(212,625,4,aqua);txt(223,625,10,muted,"Input note");
  disc(299,625,4,pink);txt(310,625,10,muted,"Generated pitches");
  button(774,613,34,25,"-");txt(855,625,12,aqua,"OCT "+std::to_string(octave),true,ALIGN_CENTER);
  button(900,613,34,25,"+");button(942,613,56,25,"RELEASE",false,pink);
  std::array<bool,128> roots{},generated{};
  auto mark=[&](DisplayVoice v){
   if(v.note<0||v.note>=128)return;
   roots[v.note]=true;
   const auto chord=rave93::voicing(v);
   for(int i=0;i<chord.count;++i)if(chord.notes[i]>=0&&chord.notes[i]<128)generated[chord.notes[i]]=true;
  };
  for(const auto& v:live)mark(v);
  if(held>=0)mark({held,preset()});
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
  txt(26,747,10,muted,"Keyboard follows incoming MIDI outside the displayed octaves.");
  txt(998,747,10,muted,"RAVE 93 NATIVE  v0.3.0",true,ALIGN_RIGHT);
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
  if(index>=Count||!std::isfinite(value))return;
  if(index>=InputCount){
   const auto v=rave93::decode_voice(value);
   if(index==LastTrigger){
    lastTrigger=v;
    if(v.note>=0){example=v.note;followNote(v.note);}
   }else{
    const int slot=int(index-Voice1);
    if(slot>=0&&slot<rave93::voice_count){
     const auto old=live[slot];live[slot]=v;
     if(v.note>=0&&(old.note!=v.note||old.preset!=v.preset))followNote(v.note);
    }
   }
   repaint();return;
  }
  values[index]=std::max(index==Preset||index==Gain?0.0f:-100.0f,std::min(index==Preset?159.0f:100.0f,value));
  if(index==Preset)reveal();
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
  txt(996,31,13,pink,"NATIVE SYNTHESIZER",true,ALIGN_RIGHT);
  txt(996,56,11,muted,"160 patches  /  4 voices",false,ALIGN_RIGHT);
  box(20,85,984,2,aqua,0);
  drawBrowser();drawTone();drawKeyboard();
 }
 bool onMouse(const MouseEvent& e) override{
  const float x=e.pos.getX(),y=e.pos.getY();
  if(!e.press){
   if(drag>=0){editParameter(uint32_t(drag),false);drag=-1;return true;}
   if(held>=0){endNote();return true;}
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
   drag=i;dragY=y;dragValue=values[i];editParameter(i,true);return true;}
  if(inside(x,y,480,542,350,36)){drag=Gain;editParameter(Gain,true);change(Gain,(x-484)/305*100);return true;}
  if(inside(x,y,856,545,133,30)){for(int i=Cutoff;i<=int(Space);++i)single(i,0);return true;}
  if(inside(x,y,774,613,34,25)){endNote();octave=intClamp(octave-1,-5,4);example=60+12*octave;repaint();return true;}
  if(inside(x,y,900,613,34,25)){endNote();octave=intClamp(octave+1,-5,4);example=60+12*octave;repaint();return true;}
  if(inside(x,y,942,613,56,25)){endNote();return true;}
  const int k=hitKey(x,y);if(k>=0){startNote(k);return true;}return false;
 }
 bool onMotion(const MotionEvent& e) override{
  const float x=e.pos.getX(),y=e.pos.getY();
  if(drag>=0){change(uint32_t(drag),drag==Gain?(x-484)/305*100:dragValue+(dragY-y)*1.25f);return true;}
  if(held>=0){const int k=hitKey(x,y);if(k>=0)startNote(k);else endNote();return true;}return false;
 }
 bool onScroll(const ScrollEvent& e) override{
  const float x=e.pos.getX(),y=e.pos.getY(),dy=e.delta.getY();
  if(dy==0)return false;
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
