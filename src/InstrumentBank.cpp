// SPDX-License-Identifier: MIT
#include "InstrumentBank.hpp"
#include "StartupInstrument.hpp"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <stdexcept>
namespace genmddj::soundchips {
namespace {
constexpr int logical[]={0,2,1,3}; // GMI OP1,OP3,OP2,OP4 -> logical order
constexpr int amOffset(int slot){return 8+slot*10+5;} // relative to the 64-byte record
constexpr P fields[]={P::Multiple,P::Detune,P::TL,P::RateScale,P::Attack,P::AM,P::Decay,P::SustainRate,P::Release,P::SustainLevel};
constexpr int maxima[]={15,7,127,3,31,1,31,31,15,15};
constexpr P ssgFields[]={P::SSGHold,P::SSGAlternate,P::SSGInvert,P::SSGEnable};
constexpr const char* names[]={"multiple","detune","tl","ratescale","attack","amenable","decay","sustainrate","release","sustainlevel"};
constexpr const char* ssgNames[]={"ssg.hold","ssg.alternate","ssg.invert","ssg.enable"};
int number(const std::string& text,int low,int high){
 if(text.empty()||text.size()>3||text.find_first_not_of("0123456789")!=std::string::npos)throw std::runtime_error("invalid bank number");
 int n=std::stoi(text);if(n<low||n>high)throw std::runtime_error("bank number out of range");return n;
}
void channelCheck(int ch,int low=1){if(ch<low||ch>6)throw std::runtime_error("channel must be 1..6 (0 allowed for preset recall)");}
void slotCheck(int slot){if(slot<0||slot>=InstrumentBank::MaxSlots)throw std::runtime_error("preset slot must be 0..255");}
bool naturalLess(const std::string& a,const std::string& b){
 size_t i=0,j=0;auto digit=[](char c){return c>='0'&&c<='9';};
 while(i<a.size()&&j<b.size()){
  if(digit(a[i])&&digit(b[j])){
   size_t ae=i,be=j;while(ae<a.size()&&digit(a[ae]))++ae;while(be<b.size()&&digit(b[be]))++be;
   size_t az=i,bz=j;while(az<ae&&a[az]=='0')++az;while(bz<be&&b[bz]=='0')++bz;
   if(ae-az!=be-bz)return ae-az<be-bz;
   auto cmp=a.compare(az,ae-az,b,bz,be-bz);if(cmp)return cmp<0;i=ae;j=be;
  }else{
   auto ac=std::tolower(static_cast<unsigned char>(a[i])),bc=std::tolower(static_cast<unsigned char>(b[j]));
   if(ac!=bc)return ac<bc;++i;++j;
  }
 }
 if(i!=a.size()||j!=b.size())return i==a.size();return a<b;
}
}
void Instrument::validate() const {
 if(record[0]!=0)throw std::runtime_error("only FM-type GMI instruments are supported");
 const int limits[]={7,7,3,3,7};for(int i=0;i<5;++i)if(record[i+1]>limits[i])throw std::runtime_error("GMI channel field outside native range");
 for(int s=0;s<4;++s){for(int j=0;j<10;++j)if(record[8+s*10+j]>maxima[j])throw std::runtime_error("GMI operator field outside native range");if(ssg[s]>15)throw std::runtime_error("invalid bank SSG-EG flags");}
}
Instrument Instrument::fromGmi(const std::vector<uint8_t>& bytes){
 const std::string magic="GMDJINS1";if(bytes.size()!=72||!std::equal(magic.begin(),magic.end(),bytes.begin()))throw std::runtime_error("expected a 72-byte GMDJINS1 .gmi file");
 Instrument i;std::copy_n(bytes.begin()+8,64,i.record.begin());
 for(int slot=0;slot<4;++slot){
  auto& packed=i.record[amOffset(slot)];
  const int shape=packed>>4;
  if(shape!=0&&shape<8)throw std::runtime_error("invalid GMI SSG-EG shape (expected off or 8-F)");
  i.ssg[logical[slot]]=uint8_t(shape);
  packed&=0x0f; // validate() still rejects reserved bits 1..3 in the AM field.
 }
 i.validate();return i;
}
std::vector<uint8_t> Instrument::gmi() const {
 validate();
 std::vector<uint8_t> bytes={'G','M','D','J','I','N','S','1'};
 const auto header=bytes.size();
 bytes.insert(bytes.end(),record.begin(),record.end());
 for(int slot=0;slot<4;++slot){
  const auto shape=ssg[logical[slot]];
  if(shape!=0&&shape<8)throw std::runtime_error("GMI cannot retain disabled SSG-EG flags: enable SSG or clear hold/alternate/invert on OP"+std::to_string(logical[slot]+1));
  bytes[header+amOffset(slot)]|=uint8_t(shape<<4);
 }
 return bytes;
}
std::string Instrument::name() const {
 std::string s;for(int i=54;i<62;++i)s+=record[i]>=32&&record[i]<127?char(record[i]):' ';
 while(!s.empty()&&s.back()==' ')s.pop_back();return s.empty()?"UNTITLED":s;
}
std::string Instrument::hex() const {
 static const char* digits="0123456789abcdef";std::string s;
 auto add=[&](uint8_t v){s+=digits[v>>4];s+=digits[v&15];};for(auto b:record)add(b);for(auto b:ssg)add(b);return s;
}
Instrument Instrument::fromHex(const std::string& text){
 if(text.size()!=136)throw std::runtime_error("invalid embedded instrument size");
 auto nibble=[](char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;throw std::runtime_error("invalid embedded instrument encoding");};
 Instrument i;for(int b=0;b<68;++b){uint8_t v=uint8_t(nibble(text[2*b])*16+nibble(text[2*b+1]));if(b<64)i.record[b]=v;else i.ssg[b-64]=v;}i.validate();return i;
}
std::vector<Event> Instrument::events(int channel) const {
 validate();channelCheck(channel,0);std::vector<Event> result;
 auto add=[&](P p,int c,int o,int v){Event e;e.binding={p,c,o};e.value=v;result.push_back(e);};
 for(int c=channel?channel-1:0;c<(channel?channel:6);++c){
  const P header[]={P::Algorithm,P::Feedback,P::Pan,P::AMS,P::FMS};for(int j=0;j<5;++j)add(header[j],c,0,record[j+1]);
  for(int s=0;s<4;++s){int o=logical[s];for(int j=0;j<10;++j)add(fields[j],c,o,record[8+s*10+j]);for(int j=0;j<4;++j)add(ssgFields[j],c,o,(ssg[o]>>j)&1);}
 }return result;
}
Instrument Instrument::capture(const Engine& settings,int channel) const {
 channelCheck(channel);if(settings.chip()!=Chip::YM)throw std::runtime_error("instrument bank is YM only");
 Instrument i=*this;std::string prefix="ch"+std::to_string(channel)+".";
 const char* header[]={"algorithm","feedback","pan","ams","fms"};for(int j=0;j<5;++j)i.record[j+1]=uint8_t(settings.configuredValue(prefix+header[j]));
 for(int s=0;s<4;++s){int o=logical[s];auto op=prefix+"op"+std::to_string(o+1)+".";for(int j=0;j<10;++j)i.record[8+s*10+j]=uint8_t(settings.configuredValue(op+names[j]));
  i.ssg[o]=0;for(int j=0;j<4;++j)i.ssg[o]|=int(settings.configuredValue(op+ssgNames[j]))<<j;
 }i.validate();return i;
}
Instrument InstrumentBank::piano(){Instrument i;i.record=startupPiano;return i;}
Instrument InstrumentBank::empty(){Instrument i;i.record[6]=i.record[7]=15;i.record[48]=255;const std::string name="INIT    ";std::copy(name.begin(),name.end(),i.record.begin()+54);return i;}
InstrumentBank::InstrumentBank()=default;
InstrumentBank InstrumentBank::fromFolder(const std::string& folder,std::vector<std::string>* sourcePaths,bool allowEmpty){
 namespace fs=std::filesystem;
 if(!fs::is_directory(folder))throw std::runtime_error("bank folder does not exist: "+folder);
 std::vector<fs::path> files;
 for(const auto& entry:fs::directory_iterator(folder)){
  auto name=entry.path().filename().string();if(name.empty()||name[0]=='.'||!entry.is_regular_file())continue;
  auto extension=entry.path().extension().string();for(auto& ch:extension)ch=char(std::tolower(static_cast<unsigned char>(ch)));
  if(extension==".gmi")files.push_back(entry.path());
  if(files.size()>MaxSlots)throw std::runtime_error("bank folder contains more than 256 GMI files");
 }
 if(files.empty()&&!allowEmpty)throw std::runtime_error("bank folder contains no GMI files");
 std::sort(files.begin(),files.end(),[](const auto& a,const auto& b){return naturalLess(a.filename().string(),b.filename().string());});
 InstrumentBank bank;bank.slots_.clear();
 for(size_t j=0;j<files.size();++j){
  try{
   std::ifstream file(files[j],std::ios::binary);if(!file)throw std::runtime_error("cannot read instrument");
   std::vector<uint8_t> bytes(73);file.read(reinterpret_cast<char*>(bytes.data()),73);bytes.resize(size_t(file.gcount()));
   if(file.bad())throw std::runtime_error("instrument read failed");bank.put(FirstSlot+int(j),Instrument::fromGmi(bytes));
  }catch(const std::exception& e){throw std::runtime_error(files[j].filename().string()+": "+e.what());}
 }
 if(sourcePaths){std::vector<std::string> paths;for(const auto& file:files)paths.push_back(file.string());*sourcePaths=std::move(paths);}
 return bank;
}
const Instrument& InstrumentBank::at(int slot) const {slotCheck(slot);auto it=slots_.find(slot);if(it==slots_.end())throw std::runtime_error("preset slot is empty");return it->second;}
void InstrumentBank::put(int slot,const Instrument& i){slotCheck(slot);i.validate();slots_[slot]=i;}
std::vector<std::string> InstrumentBank::list() const {std::vector<std::string> rows;for(const auto& [slot,i]:slots_)rows.push_back(std::to_string(slot)+" "+i.name());return rows;}
std::vector<std::string> InstrumentBank::serialize(const std::array<Instrument,6>& voices) const {
 std::vector<std::string> words={"gmdj-bank-2",std::to_string(slots_.size())};for(const auto& [slot,i]:slots_){words.push_back(std::to_string(slot));words.push_back(i.hex());}for(const auto& i:voices)words.push_back(i.hex());return words;
}
InstrumentBank InstrumentBank::restore(const std::vector<std::string>& words,std::array<Instrument,6>& voices){
 if(words.size()<2||(words[0]!="gmdj-bank-1"&&words[0]!="gmdj-bank-2"))throw std::runtime_error("unsupported embedded bank version");
 bool legacy=words[0]=="gmdj-bank-1";
 int count=number(words[1],0,MaxSlots);if(words.size()!=size_t(2+2*count+6))throw std::runtime_error("invalid embedded bank length");
 InstrumentBank bank;for(int j=0;j<count;++j){int slot=number(words[2+j*2],legacy?1:0,legacy?MaxSlots:MaxSlots-1)-(legacy?1:0);if(bank.slots_.count(slot))throw std::runtime_error("duplicate embedded bank slot");bank.put(slot,Instrument::fromHex(words[3+j*2]));}
 std::array<Instrument,6> parsed;for(int c=0;c<6;++c)parsed[c]=Instrument::fromHex(words[2+2*count+c]);voices=parsed;return bank;
}
}
