// SPDX-License-Identifier: MIT
#include "GmiReader.hpp"
#include <fstream>
#include <stdexcept>

namespace genmddj::soundchips {
void GmiReader::loadBank(const std::string& folder){
 std::vector<std::string> paths;auto bank=InstrumentBank::fromFolder(folder,&paths,true);
 auto source=folder;bank_=std::move(bank);paths_=std::move(paths);folder_=std::move(source);
}
void GmiReader::reloadBank(){
 if(folder_.empty())throw std::runtime_error("preset folder is unavailable");loadBank(folder_);
}
void GmiReader::recall(int slot){
 auto instrument=bank_.at(slot);auto path=paths_.at(size_t(slot));
 path_=std::move(path);instrument_=instrument;loaded_=true;
}
std::vector<GmiReader::Preset> GmiReader::presets() const {
 std::vector<Preset> result;
 for(size_t slot=0;slot<paths_.size();++slot)result.push_back({int(slot),bank_.at(int(slot)).name(),paths_[slot]});
 return result;
}
void GmiReader::read(const std::string& path){
 std::ifstream file(path,std::ios::binary);
 if(!file)throw std::runtime_error("cannot read GMI file: "+path);
 std::vector<uint8_t> bytes(73);file.read(reinterpret_cast<char*>(bytes.data()),73);bytes.resize(size_t(file.gcount()));
 if(file.bad())throw std::runtime_error("GMI read failed: "+path);
 auto parsed=Instrument::fromGmi(bytes);
 // Validate before replacing the previous successfully loaded instrument.
 path_=path;instrument_=parsed;loaded_=true;
}
const Instrument& GmiReader::instrument() const {
 if(!loaded_)throw std::runtime_error("no instrument selected; send preset N or read first");return instrument_;
}
std::vector<InstrumentParameter> GmiReader::parameters() const {
 const auto& i=instrument();std::vector<InstrumentParameter> result;
 for(auto [name,offset]:std::vector<std::pair<const char*,int>>{{"algorithm",1},{"feedback",2},{"ams",4},{"fms",5}})
  result.push_back({name,{i.record[offset]}});
 constexpr int order[]={0,2,1,3}; // File slots for logical OP1, OP2, OP3, OP4.
 const char* fields[]={"multiple","detune","tl","ratescale","attack","amenable","decay","sustainrate","release","sustainlevel"};
 for(int field=0;field<10;++field){
  InstrumentParameter p{fields[field],{}};
  for(int op=0;op<4;++op)p.values.push_back(i.record[8+order[op]*10+field]);
  result.push_back(std::move(p));
 }
 // Always emit all flags, including zeros when a legacy patch replaces an SSG patch.
 const char* flags[]={"ssg.hold","ssg.alternate","ssg.invert","ssg.enable"};
 for(int bit=0;bit<4;++bit){
  InstrumentParameter p{flags[bit],{}};
  for(auto shape:i.ssg)p.values.push_back((shape>>bit)&1);
  result.push_back(std::move(p));
 }
 return result;
}
}
