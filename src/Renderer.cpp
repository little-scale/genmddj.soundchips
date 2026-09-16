// SPDX-License-Identifier: MIT
#include "ChipEngine.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include "resampler_table.inc"
namespace genmddj::soundchips {
static int64_t floor15(int64_t x) {return x>=0 ? x/32768 : -((-x+32767)/32768);}
void Renderer::prepare(uint32_t r) {
 if(r==rate_)return;
 // DSP graph sample-rate changes preserve time within both running clocks.
 nativeRemaining_=nativeRemaining_*r/rate_;
 internalRemaining_=internalRemaining_*r/rate_;
 fraction_=fraction_*r/rate_; rate_=r;
}
void Renderer::reset(int count,bool ym) {
 count_=count; nativeRemaining_=internalRemaining_=position_=fraction_=outputIndex_=0;
 previous_.fill(0); integrator_.fill(0);
 for(auto& r:delta_)r.fill(0);for(auto& r:history_)r.fill(0);
 // Stationary ladder offset is the reset baseline, not an audible startup pulse.
 if(ym)previous_[0]=previous_[1]=6*128;
}
void Renderer::region(uint32_t, uint32_t) {
 // nativeRemaining_ is in fractional master cycles. Retain clock phase;
 // the new clock changes how quickly those remaining cycles elapse.
}
void Renderer::deposit(const int32_t* v,uint64_t position,unsigned phase) {
 for(int j=0;j<count_;++j){
  int32_t d=v[j]-previous_[j];previous_[j]=v[j];
  if(!d)continue;
  for(int k=0;k<15;++k)delta_[j][(position+k)&63]+=int64_t(d)*resampler_coefficients[phase][k];
 }
}
void Renderer::change(const int32_t* v) {deposit(v,position_,unsigned(fraction_*256/rate_));}
void Renderer::internal() {
 for(int j=0;j<count_;++j){
  int64_t s=floor15(integrator_[j]);
  integrator_[j]+=delta_[j][outputIndex_&63];delta_[j][outputIndex_&63]=0;
  integrator_[j]-=s*64; // original 511/512 DC removal at 44.1 kHz
  history_[j][outputIndex_&63]=s;
 }
 ++outputIndex_;
}
void Renderer::sample(uint32_t clock,int period,void* ctx,void (*tickfn)(void*,int32_t*),double* out) {
 int32_t native[14]{};
 // Native ticks and internal output samples are interleaved, including all ties.
 while(nativeRemaining_<clock || internalRemaining_<44100){
  if(nativeRemaining_<clock && (internalRemaining_>=44100 || nativeRemaining_*44100<=internalRemaining_*clock)){
   tickfn(ctx,native);
   uint64_t numerator=fraction_*clock+nativeRemaining_*44100;
   uint64_t denominator=uint64_t(rate_)*clock;
   deposit(native,position_+numerator/denominator,unsigned((numerator%denominator)*256/denominator));
   nativeRemaining_+=uint64_t(period)*rate_;
  }else{internal();internalRemaining_+=rate_;}
 }
 nativeRemaining_-=clock; internalRemaining_-=44100;
 fraction_+=44100;position_+=fraction_/rate_;fraction_%=rate_;
 // Causal rational delivery: two internal samples of delay, no future chip reads.
 for(int j=0;j<count_;++j){
  int64_t a=position_>=2?history_[j][(position_-2)&63]:0;
  int64_t b=position_>=1?history_[j][(position_-1)&63]:0;
  out[j]=(double(a)+(double(b)-double(a))*double(fraction_)/rate_)/32768.0;
 }
}
Pitch ymPitch(double hz,uint32_t clock) {
 hz=std::max(0.0,hz);Pitch best;double err=std::numeric_limits<double>::infinity();
 int preferred=hz>0?std::clamp(int(std::floor(std::log2(hz/16.351597831287414))),0,7):0;
 for(int b=0;b<8;++b){
  double ideal=hz*1008.0*2097152.0/(double(clock)*(1<<b));
  int base=int(std::clamp(std::floor(ideal),0.0,2047.0));
  for(int f=std::max(0,base-1);f<=std::min(2047,base+2);++f){
   unsigned inc=((unsigned(f)*2u<<b)>>2);
   double actual=double(inc)*clock/(1008.0*1048576.0);
   double e=std::abs(actual-hz);
   if(e<err || (e==err && std::abs(b-preferred)<std::abs(best.block-preferred))){err=e;best={f,b,actual};}
  }
 }
 return best;
}
Pitch psgPitch(double hz,uint32_t clock) {
 double ideal=hz>0?double(clock)/(480.0*hz):1023;
 int d=int(std::clamp(std::floor(ideal),1.0,1023.0));Pitch best;double err=std::numeric_limits<double>::infinity();
 for(int n=d;n<=std::min(1023,d+1);++n){double f=double(clock)/(480.0*n);double e=std::abs(f-hz);if(e<err){err=e;best={n,0,f};}}
 return best;
}
}
