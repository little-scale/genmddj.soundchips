// SPDX-License-Identifier: MIT
#pragma once
#include "ChipEngine.hpp"
#include "InstrumentBank.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace genmddj::soundchips {
// The control mirror runs only on message threads and never advances chip time.
// Reusing the encoder keeps clamping, aliases, raw writes and reset behavior in
// one place. Audio signals never modify these configured attribute values.
// The audio callback touches only audio and never acquires this mutex.
class MaxControls {
public:
 explicit MaxControls(Chip chip):audio(chip),settings_(chip){voices_.fill(InstrumentBank::piano());}
 Engine audio;
 void route(const std::vector<std::string>& names){audio.route(names);settings_.route(names);}
 bool submit(const std::vector<Event>& events){
  std::lock_guard<std::mutex> lock(mutex_);
  return submitLocked(events);
 }
 double get(const std::string& name) const {
  std::lock_guard<std::mutex> lock(mutex_);return settings_.configuredValue(name);
 }
 std::vector<std::string> preset() const {
  std::lock_guard<std::mutex> lock(mutex_);return settings_.preset();
 }
 bool recall(int channel,int slot){
  std::lock_guard<std::mutex> lock(mutex_);requireYM();auto instrument=bank_.at(slot);
  auto events=instrument.events(channel);
  // Instrument changes preserve voice routing. Full Max state restoration still
  // restores saved pan through restoreBank's unfiltered instrument events.
  events.erase(std::remove_if(events.begin(),events.end(),[](const Event& e){return e.binding.p==P::Pan;}),events.end());
  if(!submitLocked(events))return false;
  for(int c=channel?channel-1:0;c<(channel?channel:6);++c)voices_[c]=instrument;return true;
 }
 void importInstrument(int slot,const std::vector<uint8_t>& bytes){
  auto instrument=Instrument::fromGmi(bytes);std::lock_guard<std::mutex> lock(mutex_);requireYM();bank_.put(slot,instrument);
 }
 std::vector<uint8_t> exportInstrument(int slot) const {
  std::lock_guard<std::mutex> lock(mutex_);requireYM();return bank_.at(slot).gmi();
 }
 void storeInstrument(int channel,int slot){
  std::lock_guard<std::mutex> lock(mutex_);requireYM();if(channel<1||channel>6)throw std::runtime_error("storepreset channel must be 1..6");
  bank_.put(slot,voices_[channel-1].capture(settings_,channel));
 }
 std::vector<std::string> instrumentList() const {std::lock_guard<std::mutex> lock(mutex_);requireYM();return bank_.list();}
 void readBank(const std::string& folder){
  requireYM();auto bank=InstrumentBank::fromFolder(folder);
  std::lock_guard<std::mutex> lock(mutex_);bank_=std::move(bank);bankFolder_=folder;
 }
 void reloadBank(){
  std::string folder;{std::lock_guard<std::mutex> lock(mutex_);requireYM();folder=bankFolder_;}
  if(folder.empty())throw std::runtime_error("no bank folder selected; use readbank first");readBank(folder);
 }
 std::string bankFolder() const {std::lock_guard<std::mutex> lock(mutex_);return bankFolder_;}
 std::vector<double> envelopeState() const {
  std::lock_guard<std::mutex> lock(mutex_);if(audio.chip()!=Chip::PSG)throw std::runtime_error("AHR envelopes are PSG only");
  std::vector<double> values;for(int c=1;c<=4;++c)for(const auto* name:{"enable","attack","hold","release"})values.push_back(settings_.configuredValue("ch"+std::to_string(c)+".env."+name));return values;
 }
 bool restoreEnvelopes(const std::vector<double>& values){
  if(audio.chip()!=Chip::PSG||values.size()!=16)throw std::runtime_error("invalid PSG envelope settings");
  const P fields[]={P::EnvEnable,P::EnvAttack,P::EnvHold,P::EnvRelease};std::vector<Event> events;
  for(int c=0;c<4;++c)for(int j=0;j<4;++j){double v=values[c*4+j];if(!std::isfinite(v))throw std::runtime_error("invalid envelope number");Event e;e.binding={fields[j],c,0};e.value=v;events.push_back(e);}
  return submit(events);
 }
 std::vector<std::string> bankState() const {
  std::lock_guard<std::mutex> lock(mutex_);requireYM();auto voices=voices_;
  for(int c=0;c<6;++c)voices[c]=voices[c].capture(settings_,c+1);
  auto words=bank_.serialize(voices);if(!bankFolder_.empty()){words.push_back("sourcefolder");words.push_back(bankFolder_);}return words;
 }
 bool restoreBank(const std::vector<std::string>& words){
  auto payload=words;std::string folder;
  if(payload.size()>=2&&payload[0]=="gmdj-bank-2"&&payload[payload.size()-2]=="sourcefolder"){
   folder=payload.back();payload.resize(payload.size()-2);
  }
  std::array<Instrument,6> voices;auto bank=InstrumentBank::restore(payload,voices);
  std::vector<Event> events;for(int c=0;c<6;++c){auto batch=voices[c].events(c+1);events.insert(events.end(),batch.begin(),batch.end());}
  std::lock_guard<std::mutex> lock(mutex_);requireYM();if(!submitLocked(events))return false;
  bank_=std::move(bank);voices_=voices;bankFolder_=folder;return true;
 }
private:
 void requireYM() const {if(audio.chip()!=Chip::YM)throw std::runtime_error("instrument bank is YM only");}
 bool submitLocked(const std::vector<Event>& events){
  if(!audio.enqueue(events))return false;
  // settings_ is fully drained on every call; audio admission guarantees size.
  if(!settings_.enqueue(events))throw std::logic_error("control mirror capacity invariant");
  settings_.flush();
  for(const auto& e:events){if(e.action==Action::Init)voices_.fill(InstrumentBank::piano());else if(e.action==Action::Reset)voices_.fill(InstrumentBank::empty());}
  return true;
 }
 mutable std::mutex mutex_;
 Engine settings_;
 InstrumentBank bank_;
 std::array<Instrument,6> voices_;
 std::string bankFolder_;
};
}
