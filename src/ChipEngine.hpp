// SPDX-License-Identifier: MIT
#pragma once
#include "gmdj/ym2612.h"
#include "gmdj/sn76489.h"
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace genmddj::soundchips {
enum class Chip { YM, PSG };
enum class P { Freq, Gate, Algorithm, Feedback, Pan, Left, Right, AMS, FMS,
 Multiple, Detune, TL, RateScale, Attack, Decay, SustainRate, SustainLevel,
 Release, AM, SSGEnable, SSGInvert, SSGAlternate, SSGHold, OpGate, OpFreq,
 EnvEnable, EnvAttack, EnvHold, EnvRelease,
 LFOEnable, LFORate, Mode, TimerA, TimerB, RunA, RunB, FlagA, FlagB,
 DACEnable, DACByte, Attenuation, NoiseType, NoiseClock, Count };
enum class Units { Native, Note, Level, SignedDetune, Ratio, Audio, Period, Milliseconds };
struct Binding { P p=P::Freq; int ch=-1,op=0; Units units=Units::Native; };
struct Spec { std::string name; Binding binding; double min=0,max=1; bool continuous=false; };
enum class Action { Set, Select, Inlet, Region, Mix, Reset, Init, Trigger, Raw,
 AllOff, NoiseReset, ClearA, ClearB, MidiNote };
struct Event { Action action=Action::Set; Binding binding{}; double value=0; int a=0,b=0,c=0; };
struct Pitch { int fnum=0,block=0; double hz=0; };
Pitch ymPitch(double hz,uint32_t master);
Pitch psgPitch(double hz,uint32_t master);

class Renderer {
public:
 void prepare(uint32_t rate);
 void reset(int count,bool ym);
 void region(uint32_t oldClock,uint32_t newClock);
 void sample(uint32_t clock,int period,void* context,void (*tick)(void*,int32_t*), double* out);
 void change(const int32_t* values); // levels changed at current host boundary (PSG writes)
 uint32_t rate() const {return rate_;}
private:
 uint32_t rate_=48000; int count_=0;
 uint64_t nativeRemaining_=0, internalRemaining_=0, position_=0, fraction_=0, outputIndex_=0;
 std::array<int32_t,14> previous_{};
 std::array<std::array<int64_t,64>,14> delta_{},history_{};
 std::array<int64_t,14> integrator_{};
 void deposit(const int32_t*,uint64_t position,unsigned phase);
 void internal();
};

class Engine {
public:
 explicit Engine(Chip chip);
 Chip chip() const {return chip_;}
 int outputs() const {return chip_==Chip::YM?14:5;}
 std::vector<Spec> specs;
 std::vector<Binding> inlets;
 std::vector<std::string> inletNames;
 Binding resolve(const std::string& name) const;
 std::vector<Event> parse(const std::vector<std::string>& words) const;
 void route(const std::vector<std::string>& names);
 bool enqueue(const std::vector<Event>& events);
 bool enqueue(const Event& event) {return enqueue(std::vector<Event>{event});}
 void prepare(double rate,const short* connected);
 void process(double** inputs,double** outputs,int frames);
 void flush(); // only before DSP or in standalone tests
 std::vector<std::string> preset() const;
 std::string info() const;
 uint64_t invalidSignals() const {return invalidSignals_.load();}
 uint64_t dropped() const {return dropped_.load();}
 // Audio-thread/standalone diagnostic access; never call concurrently with process.
 void ymState(gmdj_ym2612_state& s) const {gmdj_ym2612_get_state(ym_,&s);}
 void psgState(gmdj_sn76489_state& s) const {gmdj_sn76489_get_state(psg_,&s);}
 double achieved(int ch,int op=-1) const;
 double configuredValue(const std::string& name) const;
private:
 static constexpr int MaxSpecs=512,MaxInlets=96,QueueSize=4096;
 Chip chip_;
 std::vector<uint64_t> storage_;
 gmdj_ym2612* ym_=nullptr; gmdj_sn76489* psg_=nullptr;
 Renderer renderer_;
 std::array<std::array<std::array<int,4>,6>,static_cast<int>(P::Count)> ids_{};
 std::array<double,MaxSpecs> stored_{},live_{};
 std::array<bool,MaxSpecs> overridden_{},priorOverride_{};
 std::array<short,MaxInlets> connected_{};
 std::array<std::array<uint8_t,256>,2> regs_{};
 std::array<uint8_t,2> high_{}; uint8_t specialHigh_=0,psgLatch_=3;
 std::array<bool,6> hzOwned_{}; std::array<bool,4> opHzOwned_{};
 std::array<bool,4> opExplicit_{};
 std::array<int,3> storedPeriod_{{-1,-1,-1}};
 std::array<int,6> rawFnum_{},rawBlock_{};
 std::array<int,4> specialFnum_{},specialBlock_{};
 std::array<int,6> velocityTL_{};
 std::array<double,6> midiPitch_{{-1,-1,-1,-1,-1,-1}};
 enum class EnvStage {Idle,Attack,Hold,Release};
 struct Envelope {EnvStage stage=EnvStage::Idle;double level=0,elapsed=0,duration=0,start=0;};
 std::array<Envelope,4> envelopes_{};
 std::array<int,4> psgVolume_{{15,15,15,15}};
 int selected_=0; bool pal_=true,ladder_=true;
 uint32_t clock_=53203424;
 std::array<Event,QueueSize> queue_{}; std::atomic<uint64_t> read_{0},write_{0};
 std::mutex producers_;
 std::array<std::atomic<double>,MaxSpecs> published_{};
 std::array<std::atomic<double>,10> publishedPitch_{};
 std::atomic<uint64_t> revision_{0},invalidSignals_{0},dropped_{0};
 std::atomic<int> publishedSelected_{0},publishedRegion_{1},publishedMix_{1};
 std::array<std::atomic<bool>,10> publishedHzOwned_{};
 std::array<std::atomic<int>,10> publishedFnum_{},publishedBlock_{};
 void add(std::string name,P p,int ch,int op,double lo,double hi,bool continuous=false);
 int id(Binding b) const;
 double value(P p,int ch=0,int op=0) const;
 void initialize(bool patch);
 void dispatch(const Event& e);
 void set(Binding b,double input,bool signal=false,bool force=false);
 void apply(int index,double value,bool force=false);
 void writeYM(int port,int address,int value);
 void rawYM(int port,int address,int value);
 void writePSG(int value);
 void rawPSG(int value);
 void startEnvelope(int channel);
 void releaseEnvelope(int channel);
 void advanceEnvelope(int channel,double milliseconds);
 void writePSGLevel(int channel);
 void frequency(int ch,double hz,bool operatorFreq=false,int op=0);
 void key(int ch);
 void trigger(int ch);
 void writeTL(int ch,int op);
 void refreshTL(int ch);
 void clearVelocity(int ch);
 void manualGate(Binding binding,double value);
 void modeRegister(int clear=0);
 void publish();
 void syncRaw();
 void refreshPSG();
 static void tick(void*,int32_t*);
};
}
