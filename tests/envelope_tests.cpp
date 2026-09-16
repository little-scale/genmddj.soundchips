#include "ChipEngine.hpp"
#include "MaxControls.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace genmddj::soundchips;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static void msg(Engine& e,const std::string& text){std::istringstream s(text);std::vector<std::string> words;std::string w;while(s>>w)words.push_back(w);check(e.enqueue(e.parse(words)),"message queue");e.flush();}
static std::vector<std::vector<double>> render(Engine& e,int frames,int block=64){std::vector<std::vector<double>> data(5,std::vector<double>(frames));double* out[5];for(int pos=0;pos<frames;pos+=block){for(int c=0;c<5;++c)out[c]=data[c].data()+pos;e.process(nullptr,out,std::min(block,frames-pos));}return data;}
static int volume(Engine& e,int c=0){gmdj_sn76489_state state{};e.psgState(state);return state.volume[c];}
static void setup(Engine& e){e.prepare(8000,nullptr);msg(e,"ch 0 attenuation 4");msg(e,"ch 0 env.attack 10");msg(e,"ch 0 env.hold 20");msg(e,"ch 0 env.release 30");msg(e,"ch 0 env.enable 1");}
int main(){try{
 Engine e(Chip::PSG);e.prepare(8000,nullptr);
 for(int c=1;c<=4;++c)check(e.configuredValue("ch"+std::to_string(c)+".env.enable")==0,"envelopes default off");
 msg(e,"ch 1 attenuation 4");render(e,1000);check(volume(e)==4,"disabled envelope keeps steady PSG level");msg(e,"ch 1 gate 0");check(volume(e)==15,"disabled gate off mutes immediately");msg(e,"ch 1 trigger");check(volume(e)==4,"disabled trigger just opens gate");
 setup(e);for(int c=0;c<4;++c)check(volume(e,c)==15,"enabling waits silently for trigger");msg(e,"ch 0 trigger");check(volume(e)==15,"attack starts muted");
 render(e,40);for(int c=0;c<4;++c)check(volume(e,c)==7,"all four channels half attack adds 6 dB");
 render(e,40);for(int c=0;c<4;++c)check(volume(e,c)==4,"attack reaches configured peak");
 render(e,160);check(volume(e)==4,"hold maintains peak for specified time");
 render(e,120);check(volume(e)==7,"half release attenuates 6 dB");
 render(e,120);for(int c=0;c<4;++c)check(volume(e,c)==15,"one-shot finishes silently with gate still high");
 msg(e,"gate 1");render(e,40);check(volume(e)==15,"unchanged high gate does not retrigger");
 msg(e,"trigger");render(e,40);check(volume(e)==7,"explicit trigger restarts completed envelope");
 msg(e,"gate 0");render(e,120);check(volume(e)==10,"early release starts from current attack level");
 msg(e,"gate 0");render(e,120);check(volume(e)==15,"repeated gate-off does not restart release");
 msg(e,"gate 1");render(e,40);check(volume(e)==7,"rising gate triggers");msg(e,"trigger");check(volume(e)==15,"retrigger restarts attack from silence");
 msg(e,"ch 1 env.enable 0");check(volume(e)==4&&volume(e,1)==15,"bypass returns to steady level on one channel only");
 msg(e,"ch 1 env.enable 1");msg(e,"trigger");render(e,40);msg(e,"ch 1 attenuation 8");check(volume(e)==11&&e.configuredValue("ch1.attenuation")==8,"base attenuation edits combine with envelope without contamination");
 msg(e,"write 224");check(e.configuredValue("ch1.attenuation")==8&&volume(e)==11,"unrelated raw writes do not bake in envelope attenuation");
 msg(e,"write 147");check(e.configuredValue("ch1.env.enable")==0&&e.configuredValue("ch2.env.enable")==1&&volume(e)==3,"raw volume relinquishes only that channel envelope");
 msg(e,"init");check(e.configuredValue("ch1.env.enable")==0&&volume(e)==15,"init clears envelopes and restores disabled defaults");
 // Zero-length stages and millisecond timing independent of PAL/NTSC and sample rate.
 for(int rate:{8000,48000,96000}){
  Engine a(Chip::PSG);a.prepare(rate,nullptr);msg(a,"ch 1 attenuation 0");msg(a,"env.enable 1");msg(a,"env.attack 0");msg(a,"env.hold 0");msg(a,"env.release 0");msg(a,"trigger");check(volume(a)==15,"zero total duration stays silent");
  msg(a,"env.hold 10");msg(a,"trigger");check(volume(a)==0,"zero attack immediately reaches peak");render(a,rate/200);msg(a,"region ntsc");render(a,rate/200);check(volume(a)==15,"ten ms hold ends on both regions at any host rate");
 }
 Engine a(Chip::PSG),b(Chip::PSG);setup(a);setup(b);msg(a,"ch 0 trigger");msg(b,"ch 0 trigger");auto x=render(a,800,1),y=render(b,800,127);check(x==y,"envelope block-size invariant");
 for(size_t n=0;n<x[0].size();++n){check(std::isfinite(x[0][n]),"finite envelope audio");check(x[0][n]==x[1][n]+x[2][n]+x[3][n]+x[4][n],"envelope mix equals stems");}
 auto preset=a.preset();Engine recalled(Chip::PSG);for(size_t n=1;n<preset.size();++n)msg(recalled,preset[n]);check(recalled.configuredValue("noise.env.hold")==20&&recalled.configuredValue("noise.env.enable")==1,"sound presets retain envelope settings");check(volume(recalled,3)==15,"preset recall leaves envelope idle");
 // Connected gate signal controls triggering and early release; TL remains base level.
 Engine signal(Chip::PSG);signal.route({"ch1.gate"});setup(signal);short connected[]={1};signal.prepare(8000,connected);
 double gate[64]{};double* in[]={gate};double samples[5][64],*out[5];for(int c=0;c<5;++c)out[c]=samples[c];signal.process(in,out,1);
 msg(signal,"trigger");signal.process(in,out,1);check(volume(signal)==15,"connected low gate prevents trigger");
 std::fill_n(gate,64,1.);signal.process(in,out,40);check(volume(signal)==7,"signal gate edge starts attack");
 std::fill_n(gate,64,0.);signal.process(in,out,60);check(volume(signal)==8,"signal falling edge enters release");
 // stage times are sampled on entry; editing a running attack doesn't jump it.
 Engine timed(Chip::PSG);setup(timed);msg(timed,"trigger");render(timed,40);msg(timed,"env.attack 1000");render(timed,40);check(volume(timed)==4,"current stage duration remains stable");
 msg(timed,"env.hold 0");msg(timed,"env.release 0");render(timed,160);check(volume(timed)==15,"next release reads updated duration");
 MaxControls controls(Chip::PSG);auto saved=controls.envelopeState();check(saved.size()==16&&saved[0]==0&&saved[2]==100&&saved[3]==250,"configured default envelope snapshot");
 saved[0]=1;saved[1]=12.5;saved[14]=333;check(controls.restoreEnvelopes(saved)&&controls.envelopeState()==saved,"configured envelope snapshot round trip before DSP");
 MaxControls copy(Chip::PSG);check(copy.restoreEnvelopes(controls.envelopeState())&&copy.envelopeState()==saved,"independent envelope settings restore");
 std::cout<<"PSG envelope tests passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
