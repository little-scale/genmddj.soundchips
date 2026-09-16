// SPDX-License-Identifier: MIT
#include "ChipEngine.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>
namespace genmddj::soundchips {
static double num(const std::string& s){size_t p=0;double n;try{n=std::stod(s,&p);}catch(...){throw std::runtime_error("expected numeric value: "+s);}if(p!=s.size()||!std::isfinite(n))throw std::runtime_error("expected finite number: "+s);return n;}
static int integer(const std::string& s,int lo,int hi){double n=num(s);if(n<lo||n>hi||n!=std::floor(n))throw std::runtime_error("integer out of range: "+s);return int(n);}
Binding Engine::resolve(const std::string& full) const {
 std::string n=full;int ch=-1,op=0;bool opScope=false;
 auto prefix=[&](const std::string& p,int max){if(n.rfind(p,0)!=0)return false;size_t dot=n.find('.');if(dot==std::string::npos)return false;std::string digits=n.substr(p.size(),dot-p.size());if(digits.empty()||digits.find_first_not_of("0123456789")!=std::string::npos)return false;ch=integer(digits,1,max)-1;n=n.substr(dot+1);return true;};
 // ch3.mode is a chip-global control despite its human-readable prefix.
 if(full=="ch3.mode"&&chip_==Chip::YM)return {P::Mode,0,0};
 bool explicitChannel=prefix("ch",chip_==Chip::YM?6:4);
 if(!explicitChannel&&chip_==Chip::PSG)explicitChannel=prefix("tone",3);
 if(n.rfind("op",0)==0){size_t dot=n.find('.');if(dot!=std::string::npos){op=integer(n.substr(2,dot-2),1,4)-1;n=n.substr(dot+1);opScope=true;}}
 if(chip_==Chip::PSG&&n.rfind("noise.",0)==0){ch=3;explicitChannel=true;if(n!="noise.type"&&n!="noise.clock")n=n.substr(6);}
 auto alias=[&](P p,Units u=Units::Native){Binding b{p,ch,op,u};
  if(p==P::OpFreq&&ch>=0&&ch!=2)throw std::runtime_error("independent operator frequency is available on channel 3 only");
  Binding test=b;if(test.ch<0)test.ch=p==P::OpFreq?2:0;
  if(id(test)<0)throw std::runtime_error("parameter unavailable on this chip/channel: "+full);return b;};
 if(n=="note")return alias(opScope?P::OpFreq:P::Freq,Units::Note);
 if(n=="freq")return alias(opScope?P::OpFreq:P::Freq);
 if(n=="level")return alias(opScope?P::TL:P::Attenuation,Units::Level);
 if(n=="period"&&chip_==Chip::PSG)return alias(P::Freq,Units::Period);
 if(n=="ratio"&&opScope)return alias(P::Multiple,Units::Ratio);
 if(n=="detunesigned"&&opScope)return alias(P::Detune,Units::SignedDetune);
 if(n=="dac.input")return alias(P::DACByte,Units::Audio);
 if(n=="timerA.period")return alias(P::TimerA,Units::Milliseconds);
 if(n=="timerB.period")return alias(P::TimerB,Units::Milliseconds);
 if(n=="gate")return alias(opScope?P::OpGate:P::Gate);
 for(const auto& s:specs){
  if(s.name==full)return s.binding;
  if(opScope){std::string suffix=".op"+std::to_string(op+1)+"."+n;if(s.name.size()>=suffix.size()&&s.name.compare(s.name.size()-suffix.size(),suffix.size(),suffix)==0)return alias(s.binding.p);}
  else if(s.binding.op==0 && s.name.find(".op")==std::string::npos){size_t dot=s.name.find('.');if(dot!=std::string::npos&&s.name.substr(dot+1)==n&&(s.name.rfind("ch",0)==0||s.name.rfind("tone",0)==0||s.name.rfind("noise",0)==0))return alias(s.binding.p);}
 }
 throw std::runtime_error("unknown parameter: "+full);
}
void Engine::route(const std::vector<std::string>& names){
 if(names.empty()||names.size()>MaxInlets)throw std::runtime_error("@signals requires 1..96 parameter names");
 std::vector<Binding> bs;for(auto& n:names){auto b=resolve(n);
  for(auto& a:bs){bool channel=a.ch==b.ch||a.ch<0||b.ch<0;
   bool clash=a.p==b.p&&a.op==b.op;
   if((a.p==P::Pan&&(b.p==P::Left||b.p==P::Right))||(b.p==P::Pan&&(a.p==P::Left||a.p==P::Right)))clash=true;
   if((a.p==P::Gate&&b.p==P::OpGate)||(b.p==P::Gate&&a.p==P::OpGate))clash=true;
   if((a.p==P::Freq&&b.p==P::OpFreq)||(b.p==P::Freq&&a.p==P::OpFreq))clash=true;
   if(channel&&clash)throw std::runtime_error("overlapping signal bindings: "+n);
  }bs.push_back(b);
 }inlets=std::move(bs);inletNames=names;
}
std::vector<Event> Engine::parse(const std::vector<std::string>& words) const {
 if(words.empty())throw std::runtime_error("empty message");auto w=words;std::string n=w[0];Event e;
 auto count=[&](size_t c){if(w.size()!=c)throw std::runtime_error("wrong argument count for "+n);};
 if(n=="midinote"){
  count(4);if(chip_!=Chip::YM)throw std::runtime_error("midinote is YM only");
  e.action=Action::MidiNote;e.a=integer(w[1],1,6)-1;e.value=num(w[2]);e.b=integer(w[3],0,127);
  if(e.value<0||e.value>127)throw std::runtime_error("MIDI pitch must be from 0 to 127");
  return {e};
 }
 if(n=="channel"){count(2);e.action=Action::Select;e.a=integer(w[1],1,chip_==Chip::YM?6:4)-1;return {e};}
 if(n=="ch"||n=="tone"){
  if(w.size()<2)throw std::runtime_error("use ch N or ch N parameter value");
  int max=n=="tone"?3:(chip_==Chip::YM?6:4);if(n=="tone"&&chip_!=Chip::PSG)throw std::runtime_error("tone is PSG only");
  int ch=integer(w[1],n=="ch"?0:1,max)-1;
  if(ch==-1){
   if(w.size()==2)throw std::runtime_error("use ch 0 followed by a channel command; selection remains 1.."+std::to_string(max));
   // Expand and validate the entire broadcast before admitting any writes.
   // Selected inputs keep their existing channel; only this message fans out.
   std::vector<Event> result;
   for(int c=1;c<=max;++c){
    auto direct=w;direct[1]=std::to_string(c);
    if(c==4&&chip_==Chip::PSG&&!result.empty()&&result.front().action==Action::Set&&result.front().binding.p==P::Freq)break;
    auto events=parse(direct);
    for(const auto& event:events){
     bool channelParameter=false;
     switch(event.binding.p){
     case P::Freq:case P::Gate:case P::Algorithm:case P::Feedback:case P::Pan:case P::Left:case P::Right:case P::AMS:case P::FMS:
     case P::Multiple:case P::Detune:case P::TL:case P::RateScale:case P::Attack:case P::Decay:case P::SustainRate:case P::SustainLevel:
     case P::Release:case P::AM:case P::SSGEnable:case P::SSGInvert:case P::SSGAlternate:case P::SSGHold:case P::OpGate:case P::Attenuation:
     case P::EnvEnable:case P::EnvAttack:case P::EnvHold:case P::EnvRelease:channelParameter=true;break;
     default:break;
     }
     if(event.action!=Action::Trigger&&(event.action!=Action::Set||!channelParameter||event.binding.ch!=c-1))throw std::runtime_error("ch 0 accepts channel/operator controls and trigger only");
    }
    result.insert(result.end(),events.begin(),events.end());
   }
   return result;
  }
  if(w.size()==2){e.action=Action::Select;e.a=ch;return {e};}
  if(w[2]=="trigger"){count(3);e.action=Action::Trigger;e.a=ch;return {e};}
  if(w[2]=="op"){
   count(6);return parse({"op",std::to_string(ch+1),w[3],w[4],w[5]});
  }
  n=(n=="tone"?"tone":"ch")+std::to_string(ch+1)+"."+w[2];w.erase(w.begin(),w.begin()+2);w[0]=n;
 }else if(n=="op"){
  if(chip_!=Chip::YM)throw std::runtime_error("op is YM only");
  if(w.size()==4){int op=integer(w[1],1,4);n="op"+std::to_string(op)+"."+w[2];w={n,w[3]};}
  else if(w.size()==5){int ch=integer(w[1],1,6),op=integer(w[2],1,4);n="ch"+std::to_string(ch)+".op"+std::to_string(op)+"."+w[3];w={n,w[4]};}
  else throw std::runtime_error("use op [channel] operator parameter value");
 }else if(n=="noise"){
  if(w.size()<2)throw std::runtime_error("use noise type/clock/reset ...");n="noise."+w[1];w.erase(w.begin());w[0]=n;
 }
 if(n=="region"){count(2);e.action=Action::Region;if(w[1]!="pal"&&w[1]!="ntsc")throw std::runtime_error("region must be pal or ntsc");e.a=w[1]=="pal";return {e};}
 if(n=="mixmodel"){count(2);if(chip_!=Chip::YM)throw std::runtime_error("mixmodel is YM only");if(w[1]!="ym2612"&&w[1]!="digital")throw std::runtime_error("mixmodel must be ym2612 or digital");e.action=Action::Mix;e.a=w[1]=="ym2612";return {e};}
 if(n=="reset"||n=="init"||n=="allnotesoff"||n=="trigger"||n=="noise.reset"||n=="timerA.clear"||n=="timerB.clear"){
  count(1);e.action=n=="reset"?Action::Reset:n=="init"?Action::Init:n=="allnotesoff"?Action::AllOff:n=="trigger"?Action::Trigger:n=="noise.reset"?Action::NoiseReset:n=="timerA.clear"?Action::ClearA:Action::ClearB;e.a=-1;
  if((e.action==Action::NoiseReset&&chip_!=Chip::PSG)||((e.action==Action::ClearA||e.action==Action::ClearB)&&chip_!=Chip::YM))throw std::runtime_error("action unavailable on this chip");return {e};
 }
 if(n=="write"){count(chip_==Chip::YM?4:2);e.action=Action::Raw;if(chip_==Chip::YM){e.a=integer(w[1],0,1);e.b=integer(w[2],0,255);e.c=integer(w[3],0,255);}else e.a=integer(w[1],0,255);return {e};}
 if(n=="keymask"||n.find(".keymask")!=std::string::npos){
  count(2);if(chip_!=Chip::YM)throw std::runtime_error("keymask is YM only");int c=-1;if(n!="keymask")c=integer(n.substr(2,n.find('.')-2),1,6)-1;
  int mask=integer(w[1],0,15);std::vector<Event> result;for(int o=0;o<4;++o){Event k;k.binding={P::OpGate,c,o};k.value=(mask>>o)&1;result.push_back(k);}return result;
 }
 count(2);e.binding=resolve(n);
 if(e.binding.p==P::Mode){if(w[1]=="normal")e.value=0;else if(w[1]=="special")e.value=1;else if(w[1]=="csm")e.value=2;else e.value=num(w[1]);}
 else if(e.binding.p==P::Pan){if(w[1]=="off")e.value=0;else if(w[1]=="right")e.value=1;else if(w[1]=="left")e.value=2;else if(w[1]=="both")e.value=3;else e.value=num(w[1]);}
 else if(e.binding.p==P::NoiseType){if(w[1]=="white")e.value=1;else if(w[1]=="periodic")e.value=0;else e.value=num(w[1]);}
 else if(e.binding.p==P::NoiseClock){if(w[1]=="tone3")e.value=3;else if(w[1]=="fixed0")e.value=0;else if(w[1]=="fixed1")e.value=1;else if(w[1]=="fixed2")e.value=2;else e.value=num(w[1]);}
 else e.value=num(w[1]);return {e};
}
std::string Engine::info() const {
 std::ostringstream s;s<<std::setprecision(10)<<(chip_==Chip::YM?"genmddj.ym2612~":"genmddj.sn76489~")<<" 0.1.8 | "<<(publishedRegion_.load()?"PAL":"NTSC")<<" | selected channel "<<publishedSelected_.load()+1<<" | "<<outputs()<<" audio outputs";
 for(int c=0;c<(chip_==Chip::YM?6:3);++c)s<<"\nchannel "<<c+1<<" requested "<<published_[id({P::Freq,c,0})].load()<<" Hz, achieved "<<publishedPitch_[c].load()<<" Hz";
 s<<"\ninvalid signal values: "<<invalidSignals()<<"; rejected queue batches: "<<dropped();return s.str();
}
std::vector<std::string> Engine::preset() const {
 std::array<double,MaxSpecs> values{};std::array<bool,10> hz{};std::array<int,10> fn{},block{};int pal=1,mix=1,ch=0;bool ok=false;
 for(int tries=0;tries<16;++tries){auto rev=revision_.load(std::memory_order_acquire);if(rev&1)continue;
  for(size_t i=0;i<specs.size();++i)values[i]=published_[i].load(std::memory_order_relaxed);
  pal=publishedRegion_.load();mix=publishedMix_.load();ch=publishedSelected_.load();
  for(int i=0;i<10;++i){hz[i]=publishedHzOwned_[i].load();fn[i]=publishedFnum_[i].load();block[i]=publishedBlock_[i].load();}
  if(revision_.load(std::memory_order_acquire)==rev){ok=true;break;}
 }if(!ok)throw std::runtime_error("audio state busy; retry saving preset");
 std::vector<std::string> lines={std::string("# genmddj-chip-preset 1 ")+(chip_==Chip::YM?"ym2612":"sn76489"),"init",pal?"region pal":"region ntsc"};
 if(chip_==Chip::YM)lines.push_back(mix?"mixmodel ym2612":"mixmodel digital");
 for(size_t i=0;i<specs.size();++i){auto& sp=specs[i];if(sp.binding.p==P::Gate||sp.binding.p==P::OpGate||sp.binding.p==P::RunA||sp.binding.p==P::RunB||sp.binding.p==P::Mode)continue;
  std::ostringstream l;l<<std::setprecision(17)<<sp.name<<" "<<values[i];lines.push_back(l.str());}
 if(chip_==Chip::YM)lines.push_back("ch3.mode "+std::to_string(int(values[id({P::Mode,0,0})])));
 for(int c=0;c<(chip_==Chip::YM?6:3);++c)if(!hz[c]){
  if(chip_==Chip::YM){lines.push_back("write "+std::to_string(c/3)+" "+std::to_string(0xa4+c%3)+" "+std::to_string((block[c]<<3)|(fn[c]>>8)));lines.push_back("write "+std::to_string(c/3)+" "+std::to_string(0xa0+c%3)+" "+std::to_string(fn[c]&255));}
  else lines.push_back("tone "+std::to_string(c+1)+" period "+std::to_string(fn[c]));
 }
 if(chip_==Chip::YM){const int lows[]={0xa9,0xaa,0xa8,0xa2};for(int o=0;o<4;++o)if(!hz[6+o]){lines.push_back("write 0 "+std::to_string(lows[o]+4)+" "+std::to_string((block[6+o]<<3)|(fn[6+o]>>8)));lines.push_back("write 0 "+std::to_string(lows[o])+" "+std::to_string(fn[6+o]&255));}}
 lines.push_back("ch "+std::to_string(ch+1));lines.push_back("allnotesoff");return lines;
}
}
