#include "ChipEngine.hpp"
#include "MaxControls.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace genmddj::soundchips;
static void check(bool x,const char* m){if(!x)throw std::runtime_error(m);}
static void msg(Engine& e,const std::string& s){std::istringstream in(s);std::vector<std::string>w;std::string x;while(in>>x)w.push_back(x);check(e.enqueue(e.parse(w)),"enqueue");e.flush();}
static std::vector<std::vector<double>> render(Engine& e,int n,int block=64){
 std::vector<std::vector<double>> out(e.outputs(),std::vector<double>(n));double* ptr[14]{};
 for(int pos=0;pos<n;pos+=block){for(int c=0;c<e.outputs();++c)ptr[c]=out[c].data()+pos;e.process(nullptr,ptr,std::min(block,n-pos));}return out;
}
static double energy(const std::vector<double>& v){double s=0;for(auto x:v){check(std::isfinite(x),"nonfinite output");s+=x*x;}return s;}
int main(){try{
 // Broadcast edits share a patch across voices without disturbing MIDI routing.
 {
  MaxControls controls(Chip::YM);auto& e=controls.audio;
  auto submit=[&](std::initializer_list<std::string> words){check(controls.submit(e.parse(words)),"broadcast admission");e.flush();};
  submit({"ch","5"});
  for(int c=1;c<=6;++c)msg(e,"midinote "+std::to_string(c)+" "+std::to_string(59+c)+" "+std::to_string(c==1?64:127));
  auto events=e.parse({"ch","0","op","4","tl","20"});check(events.size()==6,"broadcast has six direct edits");
  check(controls.submit(events),"broadcast TL admission");e.flush();gmdj_ym2612_state state{};e.ymState(state);
  for(int c=0;c<6;++c){
   check(state.channels[c].operators[3].total_level==(c==0?28:20),"broadcast base TL retains per-voice velocity");
   check(state.channels[c].operators[0].key_on,"broadcast patch edit keeps notes held");
   check(std::abs(e.achieved(c)-440*std::exp2((60+c-69)/12.))<.2,"broadcast patch edit preserves independent pitch");
   check(controls.get("ch"+std::to_string(c+1)+".op4.tl")==20,"broadcast mirror updates every voice");
  }
  check(controls.get("channel")==5,"broadcast leaves selected channel unchanged");
  submit({"ch","0","algorithm","7"});submit({"ch","0","op","1","attack","19"});e.ymState(state);
  for(int c=0;c<6;++c)check(state.channels[c].algorithm==7&&state.channels[c].operators[0].attack_rate==19,"broadcast algorithm and nested operator");
  submit({"ch","2","op","1","attack","7"});e.ymState(state);check(state.channels[1].operators[0].attack_rate==7&&state.channels[0].operators[0].attack_rate==19,"direct nested operator remains scoped");
  submit({"ch","0","gate","0"});e.ymState(state);for(int c=0;c<6;++c)check(!state.channels[c].operators[3].key_on,"broadcast release");
  submit({"ch","0","trigger"});e.ymState(state);for(int c=0;c<6;++c)check(state.channels[c].operators[3].key_on&&state.channels[c].operators[3].total_level==20,"broadcast trigger restores unscaled patch");
  submit({"ch","0","keymask","5"});e.ymState(state);for(int c=0;c<6;++c)for(int o=0;o<4;++o)check(bool(state.channels[c].operators[o].key_on)==bool(5&(1<<o)),"broadcast keymask");
  auto preset=controls.preset();for(int c=1;c<=6;++c)check(std::find(preset.begin(),preset.end(),"ch"+std::to_string(c)+".op4.tl 20")!=preset.end(),"preset retains all broadcast edits");
  for(auto words:std::vector<std::vector<std::string>>{{"ch","0"},{"ch","0","op","1"},{"ch","0","op","1","freq","440"},{"ch","0","lfo.rate","3"},{"ch","0","midinote","60","100"},{"ch","0","op","5","tl","20"}}){
   bool bad=false;try{e.parse(words);}catch(...){bad=true;}check(bad,"unsupported broadcast rejected before submission");}
  Engine full(Chip::YM);std::vector<Event> fill(4093);check(full.enqueue(fill),"fill queue for broadcast admission");
  check(!full.enqueue(full.parse({"ch","0","algorithm","7"})),"broadcast rejected as whole when queue nearly full");full.flush();full.ymState(state);
  for(int c=0;c<6;++c)check(state.channels[c].algorithm==2,"rejected broadcast leaves every algorithm intact");
  Engine psg(Chip::PSG);msg(psg,"ch 4");msg(psg,"ch 0 attenuation 5");msg(psg,"ch 0 freq 330");gmdj_sn76489_state ps{};psg.psgState(ps);
  for(int c=0;c<4;++c)check(psg.configuredValue(c<3?"tone"+std::to_string(c+1)+".attenuation":"noise.attenuation")==5,"PSG broadcast includes noise attenuation");
  for(int c=0;c<3;++c)check(std::abs(psg.achieved(c)-330)<1,"PSG frequency broadcast addresses three tones");
  check(psg.configuredValue("channel")==4,"PSG broadcast leaves selected noise channel unchanged");
 }
 // MIDI velocity changes carriers only and never modifies the patch's base TL.
 {
  const int masks[]={8,8,8,8,10,14,14,15};
  for(int algorithm=0;algorithm<8;++algorithm){
   Engine e(Chip::YM);msg(e,"ch 5");msg(e,"ch 2 algorithm "+std::to_string(algorithm));
   for(int o=0;o<4;++o)msg(e,"op 2 "+std::to_string(o+1)+" tl "+std::to_string(11*(o+1)));
   auto events=e.parse({"midinote","2","69","64"});check(events.size()==1,"MIDI note is one queued transaction");
   check(e.enqueue(events),"MIDI enqueue");e.flush();gmdj_ym2612_state state{};e.ymState(state);
   check(e.configuredValue("channel")==5&&std::abs(e.achieved(1)-440)<.2,"MIDI direct channel and nearest frequency");
   for(int o=0;o<4;++o){int base=11*(o+1),expected=base+((masks[algorithm]&(1<<o))?8:0);
    check(state.channels[1].operators[o].total_level==expected,"carrier mask for all algorithms");
    check(state.channels[1].operators[o].key_on,"MIDI key-on");
    check(e.configuredValue("ch2.op"+std::to_string(o+1)+".tl")==base,"MIDI preserves base TL");}
   msg(e,"midinote 2 69 64");e.ymState(state);
   check(state.channels[1].operators[3].total_level==52,"repeated velocity does not accumulate");
   msg(e,"midinote 2 69 127");e.ymState(state);
   for(int o=0;o<4;++o)check(state.channels[1].operators[o].total_level==11*(o+1),"full velocity restores patch");
  }
  Engine e(Chip::YM);msg(e,"midinote 1 60 64");msg(e,"midinote 1 67 32");
  double pitch=e.achieved(0);msg(e,"midinote 1 60 0");gmdj_ym2612_state state{};e.ymState(state);
  check(state.channels[0].operators[3].key_on&&e.achieved(0)==pitch,"stale note-off does not release stolen voice or retune it");
  msg(e,"midinote 1 67 0");e.ymState(state);
  check(!state.channels[0].operators[3].key_on&&state.channels[0].operators[3].total_level==16&&e.achieved(0)==pitch,"note-off keeps velocity through release and does not retune");
  msg(e,"midinote 1 60 64");msg(e,"ch 1 algorithm 7");e.ymState(state);
  const int base[]={35,38,45,0};for(int o=0;o<4;++o)check(state.channels[0].operators[o].total_level==base[o]+8,"algorithm change remaps carrier velocity");
  msg(e,"ch 1 algorithm 2");msg(e,"op 1 4 tl 124");e.ymState(state);
  check(state.channels[0].operators[3].total_level==127&&e.configuredValue("ch1.op4.tl")==124,"live TL edits clamp effective velocity without changing baseline");
  msg(e,"op 1 4 tl 5");msg(e,"write 0 34 8");e.ymState(state);
  check(state.channels[0].operators[3].total_level==13&&e.configuredValue("ch1.op4.tl")==5,"unrelated raw write never bakes velocity into base TL");
  auto preset=e.preset();check(std::find(preset.begin(),preset.end(),"ch1.op4.tl 5")!=preset.end(),"preset excludes velocity attenuation");
  msg(e,"write 0 76 7");e.ymState(state);
  check(state.channels[0].operators[3].total_level==7&&e.configuredValue("ch1.op4.tl")==7,"raw TL is exact and relinquishes channel velocity");
  msg(e,"midinote 1 60 0");e.ymState(state);check(!state.channels[0].operators[3].key_on,"raw TL edit preserves pending MIDI note-off identity");
  msg(e,"midinote 1 60 64");msg(e,"ch 1 trigger");e.ymState(state);check(state.channels[0].operators[3].total_level==7,"manual trigger restores unscaled patch level");
  msg(e,"midinote 1 60 0");e.ymState(state);check(state.channels[0].operators[3].key_on,"stale MIDI off does not release later manual trigger");
  msg(e,"midinote 1 60.5 1");check(std::abs(e.achieved(0)-440*std::exp2((60.5-69)/12))<.2,"fractional MIDI pitch uses nearest chip frequency");
  msg(e,"init");msg(e,"ch 1 trigger");e.ymState(state);check(state.channels[0].operators[3].total_level==0,"init resets MIDI velocity state");
  Engine loud(Chip::YM),soft(Chip::YM);loud.prepare(48000,nullptr);soft.prepare(48000,nullptr);
  msg(loud,"midinote 1 69 127");msg(soft,"midinote 1 69 64");auto a=render(loud,12000),b=render(soft,12000);
  double ratio=std::sqrt(energy(b[2])/energy(a[2]));check(ratio>.4&&ratio<.6,"carrier velocity produces approximately proportional audio amplitude");
  for(auto words:std::vector<std::vector<std::string>>{{"midinote","0","60","100"},{"midinote","7","60","100"},{"midinote","1","128","100"},{"midinote","1","60","128"},{"midinote","1","60","0.5"},{"midinote","1","nan","1"},{"midinote","1","60"}}){
   bool bad=false;try{e.parse(words);}catch(...){bad=true;}check(bad,"invalid MIDI message rejected as a whole");}
  Engine psg(Chip::PSG);bool bad=false;try{psg.parse({"midinote","1","60","100"});}catch(...){bad=true;}check(bad,"YM MIDI helper not misapplied to PSG");
 }
 // MIDI observes connected signal ownership and keeps saved TL independent.
 {
  MaxControls controls(Chip::YM);controls.route({"ch1.freq","ch1.gate","ch1.op4.tl"});
  auto& e=controls.audio;short connected[]={1,1,1};e.prepare(48000,connected);
  double freq[64],gate[64],tl[64];std::fill_n(freq,64,330.);std::fill_n(gate,64,1.);std::fill_n(tl,64,10.);
  double* in[]={freq,gate,tl};double data[14][64],*out[14];for(int c=0;c<14;++c)out[c]=data[c];
  e.process(in,out,64);
  check(controls.submit(e.parse({"midinote","1","69","64"})),"MIDI control admission");e.process(in,out,64);
  gmdj_ym2612_state state{};e.ymState(state);
  check(state.channels[0].operators[3].key_on&&state.channels[0].operators[3].total_level==18&&std::abs(e.achieved(0)-330)<.2,"MIDI respects pitch and high gate signals, offsets signal TL");
  auto preset=controls.preset();check(std::find(preset.begin(),preset.end(),"ch1.op4.tl 0")!=preset.end(),"Max preset excludes velocity and signal TL");
  std::fill_n(gate,64,0.);e.process(in,out,64);
  check(controls.submit(e.parse({"midinote","1","72","32"})),"MIDI with low gate");e.process(in,out,64);e.ymState(state);
  check(!state.channels[0].operators[3].key_on&&state.channels[0].operators[3].total_level==26,"low signal gate retains priority over MIDI trigger");
  short disconnected[]={0,0,0};e.prepare(48000,disconnected);e.process(nullptr,out,64);e.ymState(state);
  check(state.channels[0].operators[3].key_on&&state.channels[0].operators[3].total_level==16&&std::abs(e.achieved(0)-523.251)<.3,"disconnect restores MIDI pitch gate and base TL with velocity");
 }
 // Attributes track accepted scalar configuration even before audio runs.
 {
  MaxControls controls(Chip::YM);
  auto submit=[&](std::initializer_list<std::string> words){check(controls.submit(controls.audio.parse(words)),"attribute control admission");};
  check(controls.get("region")==1&&controls.get("mixmodel")==1&&controls.get("ch")==1,"attribute defaults");
  submit({"region","ntsc"});submit({"lfo.rate","99"});submit({"lfo.enable","1"});submit({"ch","4"});
  check(controls.get("region")==0&&controls.get("lfo.rate")==7&&controls.get("ch")==4,"immediate configured attributes and clamping");
  submit({"channel","3"});submit({"ch","2","freq","330"});
  check(controls.get("channel")==3,"channel attribute shares selection while direct ch messages leave it unchanged");
  gmdj_ym2612_state state{};controls.audio.ymState(state);check(state.lfo==0,"attribute setter does not mutate active audio chip");
  controls.audio.flush();controls.audio.ymState(state);check(state.lfo==15,"queued attribute reaches audio chip");
  submit({"write","0","34","10"});check(controls.get("lfo.enable")==1&&controls.get("lfo.rate")==2,"raw writes update attribute mirror");
  submit({"timerA.period","1"});check(controls.get("timerA.value")==971,"timer alias uses configured NTSC clock");
  submit({"init"});check(controls.get("ch")==1&&controls.get("dac.byte")==128&&controls.get("lfo.rate")==0&&controls.get("region")==0,"init updates attribute mirror while preserving region");
  controls.audio.flush();controls.route({"lfo.rate"});short connected[]={1};controls.audio.prepare(48000,connected);
  double signal[64];std::fill_n(signal,64,5.0);double* ins[]={signal};double data[14][64],*out[14];for(int c=0;c<14;++c)out[c]=data[c];
  controls.audio.process(ins,out,64);controls.audio.ymState(state);check((state.lfo&7)==5&&controls.get("lfo.rate")==0,"signal override leaves configured attribute intact");
  auto patch=controls.preset();check(std::find(patch.begin(),patch.end(),"lfo.rate 0")!=patch.end(),"preset saves configured control rather than momentary signal");
  std::vector<Event> huge(4097);check(!controls.submit(huge)&&controls.get("lfo.rate")==0,"rejected batch leaves attribute mirror unchanged");
  MaxControls psg(Chip::PSG);check(psg.submit(psg.audio.parse({"noise","type","white"})),"noise attribute");
  check(psg.get("noise.type")==1&&psg.get("noise.clock")==0,"PSG noise attributes preserve neighboring controls");
 }
 for(Chip kind:{Chip::YM,Chip::PSG}){
  Engine a(kind),b(kind);check(a.outputs()==(kind==Chip::YM?14:5),"outlets");a.prepare(48000,nullptr);b.prepare(48000,nullptr);
  auto quiet=render(a,1024);for(auto& v:quiet)check(energy(v)==0,"startup silent");
  msg(a,"init");msg(b,"init");
  if(kind==Chip::YM){msg(a,"ch 2 freq 330");msg(b,"ch 2 freq 330");msg(a,"ch 2 gate 1");msg(b,"ch 2 gate 1");}
  else {msg(a,"tone 2 freq 330");msg(b,"tone 2 freq 330");msg(a,"tone 2 attenuation 3");msg(b,"tone 2 attenuation 3");}
  auto x=render(a,8192,1),y=render(b,8192,127);check(x==y,"split block invariant");check(energy(x[0])>0.01,"audible output");
  if(kind==Chip::YM){check(energy(x[4])>0,"channel2 stem");check(energy(x[2])==0,"other channel quiet");msg(a,"mixmodel digital");auto z=render(a,256);for(int i=0;i<256;++i){double l=0,r=0;for(int c=0;c<6;++c){l+=z[2+c*2][i];r+=z[3+c*2][i];}check(l==z[0][i]&&r==z[1][i],"digital sum");}}
  else for(int i=0;i<8192;++i)check(x[0][i]==x[1][i]+x[2][i]+x[3][i]+x[4][i],"PSG sum");
  double pal=a.achieved(1);msg(a,"region ntsc");check(std::abs(a.achieved(1)-330)<1,"region preserves target pitch");check(std::abs(pal-330)<1,"PAL pitch");
  auto preset=a.preset();Engine recalled(kind);for(size_t i=1;i<preset.size();++i)msg(recalled,preset[i]);check(std::abs(recalled.achieved(1)-a.achieved(1))<1e-9,"preset pitch");
 }
 Engine ym(Chip::YM);msg(ym,"op 1 2 attack 17");msg(ym,"op 1 2 ratescale 3");msg(ym,"op 1 2 attack 9");gmdj_ym2612_state s{};ym.ymState(s);check(s.channels[0].operators[1].attack_rate==9&&s.channels[0].operators[1].rate_scale==3,"shared operator fields/logical mapping");
 msg(ym,"ch 1 freq 220");msg(ym,"ch 2 freq 1000");msg(ym,"ch 1 freq 221");check(std::abs(ym.achieved(0)-221)<.1,"shared frequency latch");
 msg(ym,"ch 4");msg(ym,"freq 550");msg(ym,"ch 2 freq 660");msg(ym,"gate 1");ym.ymState(s);check(s.channels[3].operators[0].key_on&& !s.channels[1].operators[0].key_on,"explicit channel leaves selection");
 msg(ym,"ch3.mode special");msg(ym,"ch3.op1.freq 300");msg(ym,"ch3.op2.freq 400");msg(ym,"ch3.op3.freq 500");msg(ym,"ch3.op4.freq 600");for(int o=0;o<4;++o)check(std::abs(ym.achieved(2,o)-(300+100*o))<1,"special frequency");
 msg(ym,"timerA.value 900");msg(ym,"timerA.run 1");msg(ym,"timerA.clear");ym.ymState(s);check((s.mode&65)==65&&s.timer_a_value==900,"mode/timer bit preservation");
 Engine psg(Chip::PSG);msg(psg,"noise type white");msg(psg,"noise clock tone3");gmdj_sn76489_state p{};psg.psgState(p);check(p.noise_control==7,"noise components");
 msg(psg,"tone 1 period 100");double f=psg.achieved(0);msg(psg,"region ntsc");check(psg.achieved(0)>f,"raw period tracks clock");
 // Independent brute force pitch oracle checks every available code.
 for(uint32_t clock:{53203424u,53693175u})for(double hz:{0.1,16.3,55.0,109.0,220.0,440.1,997.3,2000.0,18000.0}){
  auto best=ymPitch(hz,clock);for(int b=0;b<8;++b)for(int fnum=0;fnum<2048;++fnum){double v=double(((fnum*2)<<b)>>2)*clock/(1008.0*1048576.0);check(std::abs(best.hz-hz)<=std::abs(v-hz)+1e-10,"YM nearest globally");}
  auto pb=psgPitch(hz,clock);for(int d=1;d<=1023;++d)check(std::abs(pb.hz-hz)<=std::abs(double(clock)/(480*d)-hz)+1e-10,"PSG nearest");
 }

 // Float fallback, live selection and dedicated DAC signal path.
 {
  Engine e(Chip::YM);msg(e,"ch 1 freq 220");short connected[3]={1,1,0};e.prepare(48000,connected);
  double f[64],g[64],d[64]{};std::fill_n(f,64,440.0);std::fill_n(g,64,1.0);double* ins[]={f,g,d};
  double samples[14][64]{};double* outs[14];for(int j=0;j<14;++j)outs[j]=samples[j];
  e.process(ins,outs,64);check(std::abs(e.achieved(0)-440)<.25,"signal pitch");
  for(int block=0;block<7500;++block)e.process(ins,outs,64);
  check(e.enqueue(e.parse({"ch","1","trigger"})),"trigger held signal");e.process(ins,outs,64);e.ymState(s);check(s.channels[0].operators[0].key_on,"explicit trigger with connected high gate");
  double retriggerEnergy=0;for(int block=0;block<64;++block){e.process(ins,outs,64);for(double x:samples[2])retriggerEnergy+=x*x;}
  check(retriggerEnergy>0.01,"explicit signal-held retrigger restores audible piano after decay");
  check(e.enqueue(e.parse({"gate","0"})),"restore gate fallback");
  check(e.enqueue(e.parse({"freq","330"})),"enqueue fallback");e.process(ins,outs,64);check(std::abs(e.achieved(0)-440)<.25,"connected signal wins");
  check(e.enqueue(e.parse({"ch","2"})),"select");e.process(ins,outs,64);e.ymState(s);
  check(!s.channels[0].operators[0].key_on&&s.channels[1].operators[0].key_on,"gate retarget releases signal-owned old gate");
  check(std::abs(e.achieved(0)-440)<.25&&std::abs(e.achieved(1)-440)<.25,"frequency retarget holds old pitch");
  short off[3]{};e.prepare(48000,off);e.process(nullptr,outs,64);msg(e,"ch 1");
  // Channel 1's scalar fallback remains stored; bind then disconnect to restore it.
  e.prepare(48000,connected);e.process(ins,outs,64);e.prepare(48000,off);e.process(nullptr,outs,64);
  check(std::abs(e.achieved(0)-330)<.1,"disconnect restores stored scalar");
  msg(e,"dac.enable 1");msg(e,"dac.input -1");e.ymState(s);check(s.dac_data==0&&s.dac_enabled,"DAC negative endpoint");msg(e,"dac.input 1");e.ymState(s);check(s.dac_data==255,"DAC positive endpoint");
 }
 {
  Engine a(Chip::PSG),b(Chip::PSG);a.route({"noise.type"});
  msg(a,"noise type white");msg(b,"noise type white");msg(a,"noise attenuation 0");msg(b,"noise attenuation 0");
  short one[]={1};a.prepare(48000,one);b.prepare(48000,nullptr);double ones[256];std::fill_n(ones,256,1.0);double* ins[]={ones};double data[5][256],*out[5];for(int c=0;c<5;++c)out[c]=data[c];
  a.process(ins,out,256);render(b,256);gmdj_sn76489_state sa{},sb{};a.psgState(sa);b.psgState(sb);
  check(sa.noise_lfsr==sb.noise_lfsr&&sa.noise_counter==sb.noise_counter,"constant noise control signal does not repeatedly reset");
 }
 {
  Engine e(Chip::YM);msg(e,"ch 3 freq 220");msg(e,"ch3.op2.freq 330");msg(e,"ch3.mode special");
  for(int o=0;o<4;++o)check(std::abs(e.achieved(2,o)-(o==1?330:220))<.2,"special mode inherits channel pitch with explicit override");
  msg(e,"ch 3");msg(e,"op 1 freq 550");check(std::abs(e.achieved(2,0)-550)<.2,"selected channel3 operator frequency");
  msg(e,"ch3.mode normal");check(std::abs(e.achieved(2)-220)<.2,"normal mode restores channel pitch");
 }
 // Raw shared-latch semantics coexist with semantic writes.
 {
  Engine e(Chip::YM);msg(e,"ch3.mode special");msg(e,"ch 1 freq 220");e.ymState(s);int hi=(s.channels[0].block<<3)|(s.channels[0].frequency_number>>8);
  msg(e,"ch3.op1.freq 1900");msg(e,"write 0 160 42");e.ymState(s);
  check(s.channels[0].frequency_number==((hi&7)<<8|42)&&s.channels[0].block==(hi>>3),"special latch does not corrupt normal raw latch shadow");
  msg(e,"op 1 1 ratescale 3");msg(e,"write 0 80 81");msg(e,"op 1 1 attack 9");e.ymState(s);check(s.channels[0].operators[0].rate_scale==1,"raw field shadow remains current");
 }
 {
  Engine e(Chip::PSG);e.route({"tone1.period"});msg(e,"tone 1 period 100");short on[]={1},off[]={0};e.prepare(48000,on);
  double v[64];std::fill_n(v,64,200.0);double* in[]={v};double data[5][64],*out[5];for(int c=0;c<5;++c)out[c]=data[c];
  e.process(in,out,64);e.prepare(48000,off);e.process(nullptr,out,64);e.psgState(p);check(p.tone_period[0]==100,"period signal disconnect restores exact scalar divider");
  msg(e,"region ntsc");e.psgState(p);check(p.tone_period[0]==100,"restored divider retains raw clock ownership");
 }
 // Bounded admission: overflow rejects an entire batch without partial writes.
 {
  Engine e(Chip::YM);std::vector<Event> batch(4097);check(!e.enqueue(batch)&&e.dropped()==1,"oversize batch rejected");e.flush();e.ymState(s);check(s.channels[0].algorithm==2,"overflow left patch unchanged");
 }
 for(int rate:{44100,48000,96000})for(Chip kind:{Chip::YM,Chip::PSG}){
  Engine a(kind),b(kind);a.prepare(rate,nullptr);b.prepare(rate,nullptr);
  msg(a,kind==Chip::YM?"ch 1 gate 1":"tone 1 attenuation 0");msg(b,kind==Chip::YM?"ch 1 gate 1":"tone 1 attenuation 0");
  check(render(a,513,1)==render(b,513,73),"rate split invariant");msg(a,"region ntsc");msg(b,"region ntsc");
  check(render(a,777,17)==render(b,777,128),"live region split invariant");
 }
 bool rejected=false;try{ym.parse({"ch","7"});}catch(...){rejected=true;}check(rejected,"invalid channel rejected");
 std::cout<<"engine tests passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
