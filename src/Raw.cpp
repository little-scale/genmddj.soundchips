// SPDX-License-Identifier: MIT
#include "ChipEngine.hpp"
namespace genmddj::soundchips {
void Engine::rawYM(int port,int a,int v){
 // Explicit raw TL/algorithm edits return this channel to exact register
 // levels. Preserve its MIDI note identity so its eventual note-off works.
 if(((a>=0x40&&a<=0x4e)||(a>=0xb0&&a<=0xb2))&&(a&3)<3)clearVelocity(port*3+(a&3));
 if(port==0&&a==0x28&&(v&3)<3){int c=(v&3)+((v&4)?3:0);midiPitch_[c]=-1;if(v&0xf0)clearVelocity(c);}
 writeYM(port,a,v);
 if(a>=0xa0&&a<=0xa6&&(a&3)<3){int c=port*3+(a&3);
  if(a&4)high_[port]=uint8_t(v&63);
  else {rawFnum_[c]=((high_[port]&7)<<8)|v;rawBlock_[c]=(high_[port]>>3)&7;hzOwned_[c]=false;
   if(c==2){specialFnum_[3]=rawFnum_[c];specialBlock_[3]=rawBlock_[c];opHzOwned_[3]=false;}}
 }
 if(port==0&&a>=0xa8&&a<=0xae&&(a&3)<3){const int map[]={2,0,1};int o=map[a&3];if(a&4)specialHigh_=uint8_t(v&63);else{specialFnum_[o]=((specialHigh_&7)<<8)|v;specialBlock_[o]=(specialHigh_>>3)&7;opHzOwned_[o]=false;}}
 syncRaw();
}
void Engine::rawPSG(int v){
 int latch=(v&128)?((v>>4)&7):psgLatch_;
 if(latch&1){int c=latch>>1;int i=id({P::EnvEnable,c,0});stored_[i]=live_[i]=0;envelopes_[c]={};}
 writePSG(v);int c=psgLatch_>>1;if(!(psgLatch_&1)&&c<3)hzOwned_[c]=false;syncRaw();
}
void Engine::syncRaw(){
 auto setLive=[&](P p,int c,int o,double v){int i=id({p,c,o});if(i>=0)live_[i]=stored_[i]=v;};
 if(ym_){gmdj_ym2612_state s{};gmdj_ym2612_get_state(ym_,&s);
  for(int c=0;c<6;++c){auto& ch=s.channels[c];setLive(P::Algorithm,c,0,ch.algorithm);setLive(P::Feedback,c,0,ch.feedback);
   setLive(P::Pan,c,0,(ch.pan_left<<1)|ch.pan_right);setLive(P::Left,c,0,ch.pan_left);setLive(P::Right,c,0,ch.pan_right);setLive(P::AMS,c,0,ch.ams);setLive(P::FMS,c,0,ch.fms);
   int mask=0;
   for(int o=0;o<4;++o){auto& op=ch.operators[o];
    setLive(P::Multiple,c,o,op.multiplier);setLive(P::Detune,c,o,op.detune);
    // The core contains effective TL; never bake a MIDI velocity offset into
    // the patch while decoding an unrelated raw register write.
    if(!velocityTL_[c])setLive(P::TL,c,o,op.total_level);
    setLive(P::RateScale,c,o,op.rate_scale);
    setLive(P::Attack,c,o,op.attack_rate);setLive(P::Decay,c,o,op.first_decay_rate);setLive(P::SustainRate,c,o,op.second_decay_rate);setLive(P::SustainLevel,c,o,op.sustain_level);setLive(P::Release,c,o,op.release_rate);setLive(P::AM,c,o,op.amplitude_modulation);
    setLive(P::SSGEnable,c,o,(op.ssg_eg>>3)&1);setLive(P::SSGInvert,c,o,(op.ssg_eg>>2)&1);setLive(P::SSGAlternate,c,o,(op.ssg_eg>>1)&1);setLive(P::SSGHold,c,o,op.ssg_eg&1);setLive(P::OpGate,c,o,op.key_on);mask|=op.key_on;
   }setLive(P::Gate,c,0,mask!=0);
   if(!hzOwned_[c])setLive(P::Freq,c,0,achieved(c));
  }
  for(int o=0;o<4;++o)if(!opHzOwned_[o])setLive(P::OpFreq,2,o,achieved(2,o));
  setLive(P::LFOEnable,0,0,(s.lfo>>3)&1);setLive(P::LFORate,0,0,s.lfo&7);setLive(P::Mode,0,0,(s.mode>>6)&3);
  setLive(P::TimerA,0,0,s.timer_a_value);setLive(P::TimerB,0,0,s.timer_b_value);
  setLive(P::RunA,0,0,s.mode&1);setLive(P::RunB,0,0,(s.mode>>1)&1);setLive(P::FlagA,0,0,(s.mode>>2)&1);setLive(P::FlagB,0,0,(s.mode>>3)&1);
  setLive(P::DACEnable,0,0,s.dac_enabled);setLive(P::DACByte,0,0,s.dac_data);
 }else {gmdj_sn76489_state s{};gmdj_sn76489_get_state(psg_,&s);
  for(int c=0;c<4;++c){if(value(P::EnvEnable,c)<=0){setLive(P::Attenuation,c,0,s.volume[c]);setLive(P::Gate,c,0,1);}if(c<3){rawFnum_[c]=s.tone_period[c];if(!hzOwned_[c])setLive(P::Freq,c,0,achieved(c));}}
  setLive(P::NoiseType,0,0,(s.noise_control>>2)&1);setLive(P::NoiseClock,0,0,s.noise_control&3);
 }
}
}
