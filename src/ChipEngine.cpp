// SPDX-License-Identifier: MIT
#include "ChipEngine.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iomanip>
#include <sstream>
#include <stdexcept>
namespace genmddj::soundchips {
static constexpr int pi(P p){return static_cast<int>(p);}
static bool global(P p){return p>=P::LFOEnable && p!=P::Attenuation;}
static constexpr int offsets[4]={0,8,4,12};
Engine::Engine(Chip chip):chip_(chip) {
 for(auto& a:ids_)for(auto& b:a)b.fill(-1);
 size_t n=chip==Chip::YM?gmdj_ym2612_size():gmdj_sn76489_size();storage_.resize((n+7)/8);
 if(chip==Chip::YM)ym_=gmdj_ym2612_init(storage_.data(),storage_.size()*8);
 else psg_=gmdj_sn76489_init(storage_.data(),storage_.size()*8);
 if(chip==Chip::YM){
  for(int ch=0;ch<6;++ch){
   std::string c="ch"+std::to_string(ch+1)+".";
   add(c+"freq",P::Freq,ch,0,0,1e8,true);add(c+"gate",P::Gate,ch,0,0,1);
   add(c+"algorithm",P::Algorithm,ch,0,0,7);add(c+"feedback",P::Feedback,ch,0,0,7);
   add(c+"pan",P::Pan,ch,0,0,3);add(c+"panleft",P::Left,ch,0,0,1);add(c+"panright",P::Right,ch,0,0,1);
   add(c+"ams",P::AMS,ch,0,0,3);add(c+"fms",P::FMS,ch,0,0,7);
   struct O {const char* name;P p;int max;};
   const O os[]={{"multiple",P::Multiple,15},{"detune",P::Detune,7},{"tl",P::TL,127},{"ratescale",P::RateScale,3},{"attack",P::Attack,31},{"decay",P::Decay,31},{"sustainrate",P::SustainRate,31},{"sustainlevel",P::SustainLevel,15},{"release",P::Release,15},{"amenable",P::AM,1},{"ssg.enable",P::SSGEnable,1},{"ssg.invert",P::SSGInvert,1},{"ssg.alternate",P::SSGAlternate,1},{"ssg.hold",P::SSGHold,1},{"gate",P::OpGate,1}};
   for(int op=0;op<4;++op){for(auto& o:os)add(c+"op"+std::to_string(op+1)+"."+o.name,o.p,ch,op,0,o.max);
    if(ch==2)add(c+"op"+std::to_string(op+1)+".freq",P::OpFreq,ch,op,0,1e8,true);}
  }
  add("lfo.enable",P::LFOEnable,0,0,0,1);add("lfo.rate",P::LFORate,0,0,0,7);
  add("ch3.mode",P::Mode,0,0,0,3);add("timerA.value",P::TimerA,0,0,0,1023);add("timerB.value",P::TimerB,0,0,0,255);
  add("timerA.run",P::RunA,0,0,0,1);add("timerB.run",P::RunB,0,0,0,1);
  add("timerA.flag",P::FlagA,0,0,0,1);add("timerB.flag",P::FlagB,0,0,0,1);
  add("dac.enable",P::DACEnable,0,0,0,1);add("dac.byte",P::DACByte,0,0,0,255);
  inlets={{P::Freq,-1,0},{P::Gate,-1,0},{P::DACByte,0,0,Units::Audio}};
  inletNames={"selected channel frequency (Hz) / messages","selected channel gate","DAC audio (-1..1)"};
 }else{
  for(int ch=0;ch<4;++ch){std::string c=ch<3?"tone"+std::to_string(ch+1):"noise";
   if(ch<3)add(c+".freq",P::Freq,ch,0,0,1e8,true);
   add(c+".attenuation",P::Attenuation,ch,0,0,15);add(c+".gate",P::Gate,ch,0,0,1);
   add(c+".env.enable",P::EnvEnable,ch,0,0,1);
   add(c+".env.attack",P::EnvAttack,ch,0,0,60000,true);add(c+".env.hold",P::EnvHold,ch,0,0,60000,true);add(c+".env.release",P::EnvRelease,ch,0,0,60000,true);}
  add("noise.type",P::NoiseType,0,0,0,1);add("noise.clock",P::NoiseClock,0,0,0,3);
  inlets={{P::Freq,-1,0},{P::Attenuation,-1,0}};
  inletNames={"selected tone frequency (Hz) / messages","selected channel attenuation (0..15)"};
 }
 if(specs.size()>MaxSpecs)throw std::runtime_error("parameter capacity exceeded");
 initialize(true);publish();
}
void Engine::add(std::string name,P p,int ch,int op,double lo,double hi,bool continuous){
 ids_[pi(p)][ch][op]=int(specs.size());specs.push_back({std::move(name),{p,ch,op},lo,hi,continuous});
}
int Engine::id(Binding b) const {
 int ch=global(b.p)?0:(b.ch<0?selected_:b.ch);
 if(b.p==P::OpFreq&&ch!=2)return -1;
 if(ch<0||ch>=6||b.op<0||b.op>=4)return -1;
 return ids_[pi(b.p)][ch][b.op];
}
double Engine::value(P p,int ch,int op) const {int i=id({p,ch,op});return i>=0?live_[i]:0;}
double Engine::configuredValue(const std::string& name) const {
 if(name=="region")return pal_;
 if(name=="mixmodel")return ladder_;
 if(name=="ch"||name=="channel")return selected_+1;
 int i=id(resolve(name));if(i<0)throw std::runtime_error("parameter has no configured value: "+name);
 return stored_[i];
}
void Engine::initialize(bool patch){
 if(ym_)gmdj_ym2612_reset(ym_);else gmdj_sn76489_reset(psg_);
 regs_={};high_={};specialHigh_=0;psgLatch_=3;rawFnum_={};rawBlock_={};specialFnum_={};specialBlock_={};
 velocityTL_.fill(0);midiPitch_.fill(-1);
 envelopes_={};psgVolume_.fill(15);
 live_.fill(0);stored_.fill(0);overridden_.fill(false);priorOverride_.fill(false);hzOwned_.fill(false);opHzOwned_.fill(false);
 selected_=0;opExplicit_.fill(false);storedPeriod_.fill(-1);renderer_.reset(chip_==Chip::YM?14:4,chip_==Chip::YM);
 if(ym_){
  live_[id({P::DACByte,0,0})]=stored_[id({P::DACByte,0,0})]=128;writeYM(0,0x2a,128);
  if(patch){
   // GENMDDJ factory PIANO1, logical operator order 1,2,3,4.
   const int piano[4][10]={{1,7,35,1,31,0,5,2,1,1},{3,3,38,1,31,0,5,2,1,1},{13,0,45,2,25,0,5,2,1,1},{1,0,0,2,20,0,7,2,6,10}};
   const P ps[]={P::Multiple,P::Detune,P::TL,P::RateScale,P::Attack,P::AM,P::Decay,P::SustainRate,P::Release,P::SustainLevel};
   for(int c=0;c<6;++c){set({P::Algorithm,c,0},2,false,true);set({P::Feedback,c,0},6,false,true);set({P::Pan,c,0},3,false,true);
    for(int o=0;o<4;++o)for(int j=0;j<10;++j)set({ps[j],c,o},piano[o][j],false,true);
    set({P::Freq,c,0},440,false,true);}
   for(int o=0;o<4;++o)set({P::OpFreq,2,o},440,false,true);
   opExplicit_.fill(false);
  }
 }else{
  for(int c=0;c<4;++c){set({P::Attenuation,c,0},15,false,true);set({P::Gate,c,0},1,false,true);
   set({P::EnvHold,c,0},100,false,true);set({P::EnvRelease,c,0},250,false,true);
   writePSG(0x9f|(c<<5)); // Preserve the startup raw latch as the noise volume register.
   if(c<3&&patch)set({P::Freq,c,0},440,false,true);}
 }
}
void Engine::writeYM(int p,int a,int v){regs_[p][a]=uint8_t(v);gmdj_ym2612_write(ym_,uint8_t(p),uint8_t(a),uint8_t(v));}
void Engine::writePSG(int v){gmdj_sn76489_write(psg_,uint8_t(v));if(v&128)psgLatch_=uint8_t((v>>4)&7);if(psgLatch_&1)psgVolume_[psgLatch_>>1]=v&15;}
void Engine::writePSGLevel(int c){
 int attenuation=int(value(P::Attenuation,c));
 if(value(P::EnvEnable,c)>0){
  double level=envelopes_[c].level;
  attenuation=level>0?std::min(15,attenuation+int(std::round(-20*std::log10(level)/2))):15;
 }else if(value(P::Gate,c)<=0)attenuation=15;
 if(psgVolume_[c]!=attenuation)writePSG(0x90|(c<<5)|attenuation);
}
void Engine::startEnvelope(int c){
 auto& e=envelopes_[c];e={};e.stage=EnvStage::Attack;e.duration=value(P::EnvAttack,c);advanceEnvelope(c,0);
}
void Engine::releaseEnvelope(int c){
 auto& e=envelopes_[c];if(e.stage==EnvStage::Idle||e.stage==EnvStage::Release)return;
 e.stage=EnvStage::Release;e.elapsed=0;e.duration=value(P::EnvRelease,c);e.start=e.level;advanceEnvelope(c,0);
}
void Engine::advanceEnvelope(int c,double milliseconds){
 auto& e=envelopes_[c];
 // At most attack -> hold -> release -> idle, even when every time is zero.
 for(int transitions=0;transitions<4&&e.stage!=EnvStage::Idle;++transitions){
  double remaining=std::max(0.0,e.duration-e.elapsed);
  if(milliseconds+1e-10<remaining){
   e.elapsed+=milliseconds;
   if(e.stage==EnvStage::Attack)e.level=e.elapsed/e.duration;
   else if(e.stage==EnvStage::Release)e.level=e.start*(1-e.elapsed/e.duration);
   break;
  }
  milliseconds=std::max(0.0,milliseconds-remaining);e.elapsed=0;
  if(e.stage==EnvStage::Attack){e.level=1;e.stage=EnvStage::Hold;e.duration=value(P::EnvHold,c);}
  else if(e.stage==EnvStage::Hold){e.stage=EnvStage::Release;e.start=e.level;e.duration=value(P::EnvRelease,c);}
  else {e={};break;}
 }
 writePSGLevel(c);
}
void Engine::key(int c){int mask=0;for(int o=0;o<4;++o)if(value(P::OpGate,c,o)>0)mask|=1<<o;writeYM(0,0x28,(mask<<4)|(c<3?c:c+1));}
void Engine::trigger(int c){
 writeYM(0,0x28,c<3?c:c+1);int i=id({P::Gate,c,0});stored_[i]=1;apply(i,overridden_[i]?live_[i]:1,true);
}
void Engine::writeTL(int c,int o){
 // Logical operators, matching the pinned core's carrier table.
 static constexpr int carriers[]={8,8,8,8,10,14,14,15};
 int offset=(carriers[int(value(P::Algorithm,c))]&(1<<o))?velocityTL_[c]:0;
 int tl=std::min(127,int(value(P::TL,c,o))+offset);
 writeYM(c/3,0x40+c%3+offsets[o],tl);
}
void Engine::refreshTL(int c){for(int o=0;o<4;++o)writeTL(c,o);}
void Engine::clearVelocity(int c){if(velocityTL_[c]){velocityTL_[c]=0;refreshTL(c);}}
void Engine::manualGate(Binding b,double v){
 if(!ym_||(b.p!=P::Gate&&b.p!=P::OpGate))return;
 int c=b.ch<0?selected_:b.ch;midiPitch_[c]=-1;
 if(v>0)clearVelocity(c);
}
void Engine::modeRegister(int clear){writeYM(0,0x27,int(value(P::Mode))*64+int(value(P::RunA))+2*int(value(P::RunB))+4*int(value(P::FlagA))+8*int(value(P::FlagB))+clear);}
void Engine::frequency(int ch,double hz,bool opfreq,int op){
 if(ym_){Pitch p=ymPitch(hz,clock_);int port=ch/3,lo=0xa0+ch%3,hi=lo+4;
  if(opfreq){specialFnum_[op]=p.fnum;specialBlock_[op]=p.block;opHzOwned_[op]=true;
   if(value(P::Mode)==0)return;
   const int lows[4]={0xa9,0xaa,0xa8,0xa2};lo=lows[op];hi=lo+4;port=0;
  }else {rawFnum_[ch]=p.fnum;rawBlock_[ch]=p.block;hzOwned_[ch]=true;}
  writeYM(port,hi,(p.block<<3)|(p.fnum>>8));
  if(lo>=0xa8)specialHigh_=uint8_t((p.block<<3)|(p.fnum>>8));
  else high_[port]=uint8_t((p.block<<3)|(p.fnum>>8));
  writeYM(port,lo,p.fnum&255);
 }else {Pitch p=psgPitch(hz,clock_);rawFnum_[ch]=p.fnum;hzOwned_[ch]=true;writePSG(0x80|(ch<<5)|(p.fnum&15));writePSG(p.fnum>>4);}
}
void Engine::set(Binding b,double input,bool signal,bool force){
 if(!std::isfinite(input)){if(signal)++invalidSignals_;return;}
 if(b.ch<0)b.ch=selected_;
 int i=id(b);if(i<0)return;
 double v=input;
 switch(b.units){
 case Units::Note:v=440*std::exp2(std::clamp(input,-128.0,256.0)/12-69.0/12);break;
 case Units::Audio:v=std::round(std::clamp(input,-1.0,1.0)*128+128);break;
 case Units::Level:v=input<=0?specs[i].max:std::round(-20*std::log10(std::clamp(input,1e-12,1.0))/(b.p==P::TL?.75:2));break;
 case Units::SignedDetune:{int n=int(std::round(std::clamp(input,-3.0,3.0)));v=n<0?4-n:n;break;}
 case Units::Ratio:v=input<.75?0:std::round(input);break;
 case Units::Milliseconds:v=b.p==P::TimerA?1024-input*clock_/1008000.0:256-input*clock_/16128000.0;break;
 case Units::Period:{int period=int(std::round(std::clamp(input,0.0,1023.0)));v=double(clock_)/(480*std::max(period,1));
  if(!signal){stored_[i]=v;storedPeriod_[b.ch]=period;}
  if(!overridden_[i]||signal){if(force||hzOwned_[b.ch]||rawFnum_[b.ch]!=period){writePSG(0x80|(b.ch<<5)|(period&15));writePSG(period>>4);}live_[i]=v;hzOwned_[b.ch]=false;rawFnum_[b.ch]=period;}return;}
 default:break;
 }
 v=std::clamp(v,specs[i].min,specs[i].max);
 if(!specs[i].continuous)v=specs[i].max==1?(v>0?1:0):std::round(v);
 if(!signal){stored_[i]=v;if(!ym_&&b.p==P::Freq)storedPeriod_[b.ch]=-1;}
 if(signal||!overridden_[i]){if(b.p==P::OpFreq)opExplicit_[b.op]=true;apply(i,v,force);}
}
void Engine::apply(int i,double v,bool force){
 auto b=specs[i].binding;P p=b.p;int c=b.ch,o=b.op,port=c/3,ch=c%3,slot=ch+offsets[o];
 if(!force && live_[i]==v && !((p==P::Freq&&!hzOwned_[c])||(p==P::OpFreq&&!opHzOwned_[o])))return;
 double previous=live_[i];live_[i]=v;int n=int(v);
 auto writefield=[&](int a,int mask,int bits){writeYM(port,a,(regs_[port][a]&~mask)|bits);};
 if(p==P::Freq){frequency(c,v);if(ym_&&c==2&&value(P::Mode)>0)for(int k=0;k<4;++k){int j=id({P::OpFreq,2,k});stored_[j]=v;if(!overridden_[j])apply(j,v,true);}return;}
 if(!ym_){
  if(p==P::EnvEnable){if(previous!=v)envelopes_[c]={};writePSGLevel(c);}
  else if(p==P::Gate){
   if(value(P::EnvEnable,c)>0){if(previous<=0&&v>0)startEnvelope(c);else if(previous>0&&v<=0)releaseEnvelope(c);}
   writePSGLevel(c);
  }else if(p==P::Attenuation)writePSGLevel(c);
  else if(p==P::NoiseType||p==P::NoiseClock)writePSG(0xe0|(int(value(P::NoiseType))<<2)|int(value(P::NoiseClock)));
  return;
 }
 switch(p){
 case P::OpFreq:frequency(2,v,true,o);break;
 case P::Gate:for(int k=0;k<4;++k){int j=id({P::OpGate,c,k});stored_[j]=v;if(!overridden_[j])live_[j]=v;}key(c);break;
 case P::OpGate:key(c);break;
 case P::Algorithm:writefield(0xb0+ch,7,n);if(velocityTL_[c])refreshTL(c);break;
 case P::Feedback:writefield(0xb0+ch,56,n<<3);break;
 case P::Pan:{int l=id({P::Left,c,0}),r=id({P::Right,c,0});live_[l]=stored_[l]=(n>>1)&1;live_[r]=stored_[r]=n&1;writefield(0xb4+ch,192,n<<6);break;}
 case P::Left:case P::Right:{int pan=(int(value(P::Left,c))<<1)|int(value(P::Right,c));live_[id({P::Pan,c,0})]=stored_[id({P::Pan,c,0})]=pan;writefield(0xb4+ch,192,pan<<6);break;}
 case P::AMS:writefield(0xb4+ch,48,n<<4);break;
 case P::FMS:writefield(0xb4+ch,7,n);break;
 case P::Multiple:writefield(0x30+slot,15,n);break;
 case P::Detune:writefield(0x30+slot,112,n<<4);break;
 case P::TL:writeTL(c,o);break;
 case P::RateScale:writefield(0x50+slot,192,n<<6);break;
 case P::Attack:writefield(0x50+slot,31,n);break;
 case P::AM:writefield(0x60+slot,128,n<<7);break;
 case P::Decay:writefield(0x60+slot,31,n);break;
 case P::SustainRate:writefield(0x70+slot,31,n);break;
 case P::SustainLevel:writefield(0x80+slot,240,n<<4);break;
 case P::Release:writefield(0x80+slot,15,n);break;
 case P::SSGEnable:writefield(0x90+slot,8,n<<3);break;
 case P::SSGInvert:writefield(0x90+slot,4,n<<2);break;
 case P::SSGAlternate:writefield(0x90+slot,2,n<<1);break;
 case P::SSGHold:writefield(0x90+slot,1,n);break;
 case P::LFOEnable:case P::LFORate:writeYM(0,0x22,int(value(P::LFOEnable))*8+int(value(P::LFORate)));break;
 case P::Mode:modeRegister();if(n)for(int k=0;k<4;++k){
   int j=id({P::OpFreq,2,k});
   if(!opExplicit_[k])stored_[j]=live_[j]=value(P::Freq,2);
   frequency(2,value(P::OpFreq,2,k),true,k);
  }else frequency(2,value(P::Freq,2));break;
 case P::TimerA:writeYM(0,0x24,n>>2);writeYM(0,0x25,n&3);break;
 case P::TimerB:writeYM(0,0x26,n);break;
 case P::RunA:case P::RunB:case P::FlagA:case P::FlagB:modeRegister();break;
 case P::DACEnable:writeYM(0,0x2b,n<<7);break;
 case P::DACByte:writeYM(0,0x2a,n);break;
 default:break;
 }
}
void Engine::refreshPSG(){if(psg_){int32_t v[4];gmdj_sn76489_output(psg_,v);renderer_.change(v);}}
void Engine::tick(void* p,int32_t* out){auto& e=*static_cast<Engine*>(p);
 if(e.ym_){int32_t ch[6];gmdj_ym2612_step(e.ym_,ch,&out[0],&out[1]);for(int c=0;c<6;++c){out[2+c*2]=(e.regs_[c/3][0xb4+c%3]&128)?ch[c]:0;out[3+c*2]=(e.regs_[c/3][0xb4+c%3]&64)?ch[c]:0;}}
 else gmdj_sn76489_step(e.psg_,out);
}
void Engine::dispatch(const Event& e){
 switch(e.action){
 case Action::Select:selected_=e.a;break;
 case Action::Set:manualGate(e.binding,e.value);set(e.binding,e.value);break;
 case Action::Inlet:if(e.a>=0&&e.a<int(inlets.size())){manualGate(inlets[e.a],e.value);set(inlets[e.a],e.value);}break;
 case Action::Region:{uint32_t old=clock_;pal_=e.a!=0;clock_=pal_?53203424:53693175;if(old==clock_)break;renderer_.region(old,clock_);
  for(int c=0;c<(ym_?6:3);++c)if(hzOwned_[c])frequency(c,value(P::Freq,c));
  if(ym_)for(int o=0;o<4;++o)if(opHzOwned_[o])frequency(2,value(P::OpFreq,2,o),true,o);break;}
 case Action::Mix:ladder_=e.a!=0;break;
 case Action::Reset:initialize(false);break;
 case Action::Init:initialize(true);break;
 case Action::AllOff:midiPitch_.fill(-1);for(int c=0;c<(ym_?6:4);++c)set({P::Gate,c,0},0,false,true);break;
 case Action::Trigger:{int c=e.a<0?selected_:e.a;
  if(ym_){midiPitch_[c]=-1;clearVelocity(c);trigger(c);}
  else {set({P::Gate,c,0},1,false,true);if(value(P::EnvEnable,c)>0&&value(P::Gate,c)>0)startEnvelope(c);}
  break;}
 case Action::MidiNote:{
  int c=e.a;
  if(e.b==0){
   // A late note-off must not release a different note that stole this voice.
   if(midiPitch_[c]==e.value){midiPitch_[c]=-1;set({P::Gate,c,0},0,false,true);}
   break;
  }
  midiPitch_[c]=e.value;
  set({P::Freq,c,0,Units::Note},e.value,false,true);
  // TL is logarithmic attenuation: add the same dB offset to every carrier.
  velocityTL_[c]=int(std::round(-20*std::log10(double(e.b)/127.0)/.75));
  refreshTL(c);trigger(c);break;
 }
 case Action::Raw:if(ym_)rawYM(e.a,e.b,e.c);else rawPSG(e.a);break;
 case Action::NoiseReset:writePSG(0xe0|int(value(P::NoiseClock))|(int(value(P::NoiseType))<<2));break;
 case Action::ClearA:modeRegister(16);break;
 case Action::ClearB:modeRegister(32);break;
 }
}
bool Engine::enqueue(const std::vector<Event>& es){
 std::lock_guard<std::mutex> lock(producers_);uint64_t w=write_.load(std::memory_order_relaxed),r=read_.load(std::memory_order_acquire);
 if(es.size()>QueueSize-(w-r)){++dropped_;return false;}
 for(const auto& e:es)queue_[w++%QueueSize]=e;
 write_.store(w,std::memory_order_release);return true;
}
void Engine::flush(){uint64_t r=read_.load(),w=write_.load(std::memory_order_acquire);while(r<w)dispatch(queue_[r++%QueueSize]);read_.store(r,std::memory_order_release);refreshPSG();publish();}
void Engine::prepare(double sr,const short* connected){
 if(!std::isfinite(sr)||sr<8000||sr>192000||sr!=std::round(sr))throw std::runtime_error("sample rate must be an integer from 8000 to 192000 Hz");
 renderer_.prepare(uint32_t(sr));connected_.fill(0);for(size_t i=0;i<inlets.size();++i)connected_[i]=connected?connected[i]:0;
}
void Engine::process(double** in,double** out,int frames){
 // Queue snapshot: concurrent producers publish only for the next vector.
 uint64_t r=read_.load(),w=write_.load(std::memory_order_acquire);
 while(r<w)dispatch(queue_[r++%QueueSize]);read_.store(r,std::memory_order_release);
 overridden_.fill(false);
 for(size_t j=0;j<inlets.size();++j)if(connected_[j]){int i=id(inlets[j]);if(i>=0)overridden_[i]=true;}
 for(size_t i=0;i<specs.size();++i)if(priorOverride_[i]&&!overridden_[i]){
  bool sameRouting=false;for(size_t j=0;j<inlets.size();++j)if(connected_[j]&&inlets[j].ch<0&&inlets[j].p==specs[i].binding.p)sameRouting=true;
  if(!sameRouting||specs[i].binding.p==P::Gate||specs[i].binding.p==P::OpGate){
   auto b=specs[i].binding;
   if(!ym_&&b.p==P::Freq&&storedPeriod_[b.ch]>=0){b.units=Units::Period;set(b,storedPeriod_[b.ch],false,true);}
   else apply(int(i),stored_[i],true);
  }
 }
 priorOverride_=overridden_;
 for(int f=0;f<frames;++f){
  // Gates run last, independent of the user-selected inlet order.
  for(int pass=0;pass<2;++pass)for(size_t j=0;j<inlets.size();++j)if(connected_[j]){
   bool gate=inlets[j].p==P::Gate||inlets[j].p==P::OpGate;if(gate!=(pass==1))continue;set(inlets[j],in[j][f],true);}
  if(!ym_)for(int c=0;c<4;++c)if(value(P::EnvEnable,c)>0)advanceEnvelope(c,1000.0/renderer_.rate());
  refreshPSG();double v[14]{};renderer_.sample(clock_,ym_?1008:240,this,tick,v);
  if(ym_){if(!ladder_){v[0]=v[1]=0;for(int c=0;c<6;++c){v[0]+=v[2+c*2];v[1]+=v[3+c*2];}}for(int j=0;j<14;++j)out[j][f]=v[j];}
  else {double sum=0;for(int j=0;j<4;++j){out[j+1][f]=v[j];sum+=v[j];}out[0][f]=sum;}
 }
 publish();
}
double Engine::achieved(int ch,int op) const {
 if(ym_){int f=op<0?rawFnum_[ch]:specialFnum_[op],b=op<0?rawBlock_[ch]:specialBlock_[op];return double((unsigned(f)*2<<b)>>2)*clock_/(1008.0*1048576.0);}
 return double(clock_)/(480*std::max(rawFnum_[ch],1));
}
void Engine::publish(){
 revision_.fetch_add(1,std::memory_order_acq_rel);
 for(size_t i=0;i<specs.size();++i)published_[i].store(live_[i],std::memory_order_relaxed);
 publishedSelected_.store(selected_,std::memory_order_relaxed);publishedRegion_.store(pal_,std::memory_order_relaxed);publishedMix_.store(ladder_,std::memory_order_relaxed);
 for(int c=0;c<(ym_?6:3);++c){publishedPitch_[c].store(achieved(c),std::memory_order_relaxed);publishedHzOwned_[c].store(hzOwned_[c]);publishedFnum_[c].store(rawFnum_[c]);publishedBlock_[c].store(rawBlock_[c]);}
 if(ym_)for(int o=0;o<4;++o){publishedPitch_[6+o].store(achieved(2,o));publishedHzOwned_[6+o].store(opHzOwned_[o]);publishedFnum_[6+o].store(specialFnum_[o]);publishedBlock_[6+o].store(specialBlock_[o]);}
 revision_.fetch_add(1,std::memory_order_release);
}
}
