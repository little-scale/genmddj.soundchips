#include "MaxControls.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
using namespace genmddj::soundchips;
static void check(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
template<class F> static void rejects(F f,const char* what){bool bad=false;try{f();}catch(const std::exception&){bad=true;}check(bad,what);}
static void submit(MaxControls& c,std::initializer_list<std::string> w){check(c.submit(c.audio.parse(w)),"message rejected");c.audio.flush();}
static std::vector<double> renderCarrier(uint8_t shape,bool raw){
 MaxControls voice(Chip::YM);voice.audio.prepare(48000,nullptr);
 auto patch=InstrumentBank::empty();
 // Algorithm 0, OP4 is the only carrier. The same note should sound identical
 // through a packed GMI or an explicit channel 1 OP4 register write ($9C).
 patch.record[38]=1;patch.record[42]=31;patch.record[44]=22;patch.record[47]=7;
 auto bytes=patch.gmi();if(!raw)bytes[51]=uint8_t(shape<<4);
 voice.importInstrument(0,bytes);check(voice.recall(1,0),"carrier recall");
 if(raw)submit(voice,{"write","0","156",std::to_string(shape)});
 submit(voice,{"midinote","1","60","127"});
 std::vector<std::vector<double>> out(voice.audio.outputs(),std::vector<double>(8192));
 std::vector<double*> channels;for(auto& samples:out)channels.push_back(samples.data());
 voice.audio.process(nullptr,channels.data(),8192);
 return out[2]; // clean channel 1, left
}
static const std::string folder=std::string(BANK_SOURCE_DIR)+"/presets/ym2612/factory";
struct TestControls:MaxControls {explicit TestControls(Chip chip):MaxControls(chip){if(chip==Chip::YM)readBank(folder);}};
int main(){try{
 auto factory=InstrumentBank::fromFolder(folder);check(factory.list().size()==32,"32 factory instruments");check(factory.list()[0]=="0 PIANO1","PIANO1 slot 0");
 std::vector<std::filesystem::path> paths;for(const auto& p:std::filesystem::directory_iterator(std::string(BANK_SOURCE_DIR)+"/reference/genmddj/instrument-patches"))if(p.path().extension()==".gmi")paths.push_back(p.path());std::sort(paths.begin(),paths.end());check(paths.size()==32,"32 source files");
 for(int n=0;n<32;++n){
  std::ifstream file(paths[n],std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)),{});
  auto original=Instrument::fromGmi(bytes);check(original.gmi()==bytes,"lossless GMI round trip");
  auto i=factory.at(n);for(int b=0;b<64;++b)if(b<54||b>=62)check(original.record[b]==i.record[b],"compiled factory matches source sound and metadata bytes");
  bytes=i.gmi();
  TestControls c(Chip::YM);auto originalPan=c.get("ch2.pan");check(c.recall(2,n),"factory recall");c.audio.flush();gmdj_ym2612_state s{};c.audio.ymState(s);
  check(s.channels[1].algorithm==i.record[1]&&s.channels[1].feedback==i.record[2],"factory channel settings");
  const int order[]={0,2,1,3};for(int slot=0;slot<4;++slot){const auto& o=s.channels[1].operators[order[slot]];
   check(o.total_level==i.record[8+slot*10+2]&&o.attack_rate==i.record[8+slot*10+4],"GMI slot order maps to logical operators");}
  bytes[8+3]=uint8_t(originalPan);c.storeInstrument(2,32);check(c.exportInstrument(32)==bytes,"recall/store/export retains sound and metadata with current channel pan");
 }
 // Imported pan bits never change voice routing during instrument recall.
 {
  TestControls routed(Chip::YM);gmdj_ym2612_state state{};
  auto checkPan=[&](int ch,int pan){
   check(routed.get("ch"+std::to_string(ch)+".pan")==pan,"recall preserves configured pan");
   routed.audio.ymState(state);const auto& voice=state.channels[ch-1];
   check(voice.pan_left==((pan>>1)&1)&&voice.pan_right==(pan&1),"recall preserves native pan bits");
  };
  for(int filePan=0;filePan<4;++filePan){
   auto patch=factory.at(6);patch.record[3]=uint8_t(filePan);patch.record[4]=2;patch.record[5]=5;
   auto bytes=patch.gmi();routed.importInstrument(32,bytes);
   for(int pan=0;pan<4;++pan){
    submit(routed,{"ch","2","pan",std::to_string(pan)});
    check(routed.recall(2,32),"single-channel pan-preserving recall");routed.audio.flush();checkPan(2,pan);
    check(routed.get("ch2.ams")==2&&routed.get("ch2.fms")==5,"shared-register modulation fields still recalled");
   }
   for(int ch=1;ch<=6;++ch)submit(routed,{"ch",std::to_string(ch),"pan",std::to_string((ch-1)%4)});
   check(routed.recall(0,32),"broadcast pan-preserving recall");routed.audio.flush();
   for(int ch=1;ch<=6;++ch)checkPan(ch,(ch-1)%4);
   check(routed.exportInstrument(32)==bytes,"ignoring pan does not alter imported file data");
  }
  routed.storeInstrument(2,33);check(Instrument::fromGmi(routed.exportInstrument(33)).record[3]==1,"store captures current voice pan");
  MaxControls reopened(Chip::YM);check(reopened.restoreBank(routed.bankState()),"restore routed Max state");reopened.audio.flush();reopened.audio.ymState(state);
  for(int ch=0;ch<6;++ch){int pan=ch%4;check(reopened.get("ch"+std::to_string(ch+1)+".pan")==pan&&state.channels[ch].pan_left==((pan>>1)&1)&&state.channels[ch].pan_right==(pan&1),"saved Max patch restores each channel pan");}
 }
 TestControls c(Chip::YM);submit(c,{"channel","5"});submit(c,{"region","ntsc"});submit(c,{"lfo.rate","5"});submit(c,{"lfo.enable","1"});
 for(int ch=1;ch<=6;++ch)submit(c,{"midinote",std::to_string(ch),std::to_string(59+ch),"64"});
 check(c.recall(0,6),"all-channel preset recall");c.audio.flush();gmdj_ym2612_state s{};c.audio.ymState(s);
 for(int ch=0;ch<6;++ch){check(s.channels[ch].operators[3].key_on,"recall leaves sounding gate alone");check(std::abs(c.audio.achieved(ch)-440*std::exp2((60+ch-69)/12.))<.2,"recall preserves independent notes");
  check(s.channels[ch].operators[3].total_level==factory.at(6).record[40]+8,"recall reapplies velocity to new base TL");}
 check(c.get("channel")==5&&c.get("region")==0&&c.get("lfo.rate")==5&&c.get("lfo.enable")==1,"recall preserves selection region global LFO");
 submit(c,{"midinote","1","60","0"});c.audio.ymState(s);check(!s.channels[0].operators[3].key_on,"recall keeps matching note-off identity");
 c.storeInstrument(2,32);check(Instrument::fromGmi(c.exportInstrument(32)).record[40]==factory.at(6).record[40],"store excludes MIDI velocity");
 auto original=c.exportInstrument(32);auto meta=original;meta[8+48]=17;meta[8+49]=5;meta[8+53]=244;meta[8+62]=0x83;
 c.importInstrument(33,meta);check(c.exportInstrument(33)==meta,"unused tracker metadata round trips exactly");
 check(c.recall(3,33),"custom recall");submit(c,{"ch","3","op","2","attack","19"});c.storeInstrument(3,34);
 auto edited=c.exportInstrument(34);check(edited[8+32]==19&&edited[8+53]==244&&edited[8+62]==0x83,"edited patch preserves source metadata and OP2 record order");
 TestControls independent(Chip::YM);check(independent.instrumentList().size()==32,"banks independent between instances");
 c.importInstrument(0,meta);check(independent.exportInstrument(0)!=meta,"factory slot override local to object");
 submit(c,{"ch","3","op","2","ssg.enable","1"});c.storeInstrument(3,35);
 auto enabled=edited;enabled[41]|=0x80;
 check(c.exportInstrument(35)==enabled,"OP2 SSG enable packed without changing AM or tracker metadata");
 auto state=c.bankState();MaxControls restored(Chip::YM);check(restored.restoreBank(state),"embedded state restore");restored.audio.flush();
 check(restored.bankState()==state,"full bank and channel state round trip");check(restored.exportInstrument(33)==meta,"embedded import independent of disk");
 check(restored.exportInstrument(35)==enabled,"embedded SSG preset exports after reopen");
 check(restored.get("ch3.op2.ssg.enable")==1&&restored.get("ch3.op2.attack")==19,"edited channel and SSG restored");
 restored.audio.ymState(s);for(int ch=0;ch<6;++ch)check(!s.channels[ch].operators[3].key_on,"reopen starts with gates off");
 check(restored.recall(4,35),"stored SSG preset recall");restored.audio.flush();check(restored.get("ch4.op2.ssg.enable")==1,"bank retains SSG");
 check(restored.recall(4,2),"ordinary GMI recall");restored.audio.flush();check(restored.get("ch4.op2.ssg.enable")==0,"GMI recall clears stale SSG");
 // Exercise every native shape, both AM values, all four operators and both YM ports.
 {
  MaxControls voices(Chip::YM);
  const int offsets[]={21,41,31,51}; // logical OP1..4 in a 72-byte file
  for(int n=0;n<18;++n){
   auto bytes=meta;bytes[11]=3;
   for(int op=0;op<4;++op){
    int k=(n+5*op)%18;
    bytes[offsets[op]]=uint8_t((k<2?0:((7+k/2)<<4))|(k&1));
   }
   voices.importInstrument(0,bytes);check(voices.recall(0,0),"SSG broadcast");
   voices.audio.flush();voices.audio.ymState(s);
   for(const auto& ch:s.channels)for(int op=0;op<4;++op){
    auto value=bytes[offsets[op]];const auto& native=ch.operators[op];
    check(native.ssg_eg==(value>>4)&&native.amplitude_modulation==(value&1),"packed GMI reaches the correct YM operator");
   }
   voices.storeInstrument(5,1);check(voices.exportInstrument(1)==bytes,"SSG capture and file round trip");
  }
 }
 auto shaped=renderCarrier(10,false);
 check(shaped==renderCarrier(10,true),"SSG GMI audio matches direct register write");
 check(shaped!=renderCarrier(0,false),"SSG GMI audibly changes the carrier envelope");
 // Max can keep disabled shape bits, but the tracker has no such file state.
 auto dormant=InstrumentBank::piano();dormant.ssg[2]=3;
 check(Instrument::fromHex(dormant.hex()).ssg==dormant.ssg,"embedded dormant SSG flags preserved");
 rejects([&]{dormant.gmi();},"reject lossy export of dormant SSG flags");
 // Malformed input never damages an existing slot or a previously saved bank.
 for(int value:{0x02,0x84,0xf8,0x10,0x71}){
  auto bad=meta;bad[31]=uint8_t(value);
  rejects([&]{c.importInstrument(33,bad);},"reject reserved AM bits and invalid shapes");
 }
 for(int size:{0,8,71,73}){auto bad=meta;bad.resize(size);rejects([&]{c.importInstrument(33,bad);},"bad GMI length");}
 for(auto [offset,value]:std::vector<std::pair<int,int>>{{0,0},{8,1},{9,8},{8+10,128},{8+12,32}}){auto bad=meta;bad[offset]=uint8_t(value);rejects([&]{c.importInstrument(33,bad);},"GMI magic type and native ranges validated");}
 check(c.exportInstrument(33)==meta,"invalid imports leave existing slot intact");
 auto before=c.bankState();auto bad=before;bad[2+2*std::stoi(bad[1])+5]="bad";rejects([&]{c.restoreBank(bad);},"invalid channel payload rejected");check(c.bankState()==before,"bad state restore atomic");
 bad=before;bad[4]=bad[2];rejects([&]{c.restoreBank(bad);},"duplicate slots rejected");
 rejects([&]{c.recall(0,255);},"empty slot rejected");rejects([&]{c.storeInstrument(0,32);},"store requires one source voice");rejects([&]{c.recall(7,1);},"bad recall channel");rejects([&]{c.importInstrument(256,meta);},"bank slot bounds");
 TestControls full(Chip::YM);auto unchanged=full.bankState();std::vector<Event> fill(4093);check(full.submit(fill),"fill queue");
 check(!full.recall(0,6),"recall rejects full queue atomically");check(full.bankState()==unchanged,"failed recall leaves control and instrument metadata unchanged");
 check(!full.restoreBank(before),"bank restore rejects full queue");check(full.bankState()==unchanged,"failed restore leaves bank unchanged");
 MaxControls psg(Chip::PSG);rejects([&]{psg.recall(1,1);},"PSG rejects FM bank");
 // A connected TL signal is not captured, and its live value still gets velocity.
 TestControls signal(Chip::YM);signal.route({"ch1.op4.tl"});short connected[]={1};signal.audio.prepare(48000,connected);
 double input[64];std::fill_n(input,64,50.);double* in[]={input};double samples[14][64],*out[14];for(int j=0;j<14;++j)out[j]=samples[j];
 submit(signal,{"midinote","1","69","64"});signal.audio.process(in,out,64);check(signal.recall(1,6),"recall during signal override");signal.audio.process(in,out,64);signal.audio.ymState(s);
 check(s.channels[0].operators[3].total_level==58,"signal TL remains effective through recall");signal.storeInstrument(1,32);
 check(signal.exportInstrument(32)==factory.at(6).gmi(),"store saves configured patch not signal modulation");
 // Every bank slot survives the largest supported embedded-state payload.
 TestControls maximum(Chip::YM);for(int slot=32;slot<256;++slot)maximum.importInstrument(slot,meta);
 auto maxState=maximum.bankState();check(maxState.size()==522,"maximum embedded attribute size");MaxControls maxRestore(Chip::YM);check(maxRestore.restoreBank(maxState)&&maxRestore.bankState()==maxState,"maximum bank round trip");
 // Version 1 banks used 1..256; migrate their slots without altering their sound.
 auto legacy=maxState;legacy.resize(legacy.size()-2);legacy[0]="gmdj-bank-1";
 for(int j=0;j<256;++j)legacy[2+2*j]=std::to_string(std::stoi(legacy[2+2*j])+1);
 MaxControls migrated(Chip::YM);check(migrated.restoreBank(legacy),"legacy bank migration");
 check(migrated.exportInstrument(0)==maximum.exportInstrument(0)&&migrated.exportInstrument(255)==maximum.exportInstrument(255),"legacy first and last slots shifted down one");
 check(migrated.bankState()[0]=="gmdj-bank-2","legacy bank saved in new format");
 MaxControls empty(Chip::YM);MaxControls emptyRestore(Chip::YM);check(emptyRestore.restoreBank(empty.bankState()),"empty bank round trip");
 // Folder loads are deterministic, transactional and independent of playing voices.
 {
  namespace fs=std::filesystem;
  struct Scratch {fs::path path;Scratch(){path=fs::temp_directory_path()/("genmddj-bank-tests-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));check(fs::create_directory(path),"test directory creation");}~Scratch(){std::error_code ec;fs::remove_all(path,ec);}} scratch;
  auto write=[&](const std::string& name,const std::vector<uint8_t>& bytes){std::ofstream f(scratch.path/name,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());check(bool(f),"test fixture write");};
  write("10 lead.gmi",factory.at(10).gmi());write("2 brass.GMI",factory.at(6).gmi());write("1 piano.gmi",factory.at(0).gmi());write(".hidden.gmi",{});write("readme.txt",{});fs::create_directory(scratch.path/"nested");
  TestControls loaded(Chip::YM);submit(loaded,{"midinote","2","67","64"});auto pitch=loaded.audio.achieved(1);
  loaded.readBank(scratch.path.string());check(loaded.instrumentList().size()==3,"load only visible top-level GMI files");
  check(loaded.exportInstrument(0)==factory.at(0).gmi()&&loaded.exportInstrument(1)==factory.at(6).gmi()&&loaded.exportInstrument(2)==factory.at(10).gmi(),"numeric filename ordering 1,2,10");
  loaded.audio.ymState(s);check(s.channels[1].operators[3].key_on&&loaded.audio.achieved(1)==pitch,"folder load preserves active voice");
  write("2 brass.GMI",factory.at(16).gmi());loaded.reloadBank();check(loaded.exportInstrument(1)==factory.at(16).gmi(),"explicit reload picks up file edits");
  auto beforeLoad=loaded.bankState();write("broken.gmi",{});rejects([&]{loaded.reloadBank();},"one malformed file rejects entire folder");check(loaded.bankState()==beforeLoad,"failed folder load preserves bank and source path");
  fs::remove(scratch.path/"broken.gmi");
  rejects([&]{loaded.readBank((scratch.path/"missing").string());},"missing folder rejected");rejects([&]{loaded.readBank((scratch.path/"nested").string());},"empty folder rejected");
  auto saved=loaded.bankState();fs::rename(scratch.path/"2 brass.GMI",scratch.path/"2 brass.hidden");MaxControls offline(Chip::YM);
  check(offline.restoreBank(saved)&&offline.bankState()==saved,"embedded restore never rereads changed source folder");
  check(offline.bankFolder()==scratch.path.string(),"source folder retained for explicit reload after reopen");
  for(int j=0;j<255;++j)write("extra"+std::to_string(j)+".gmi",factory.at(0).gmi());
  rejects([&]{loaded.reloadBank();},"more than 256 files rejected as a whole");check(loaded.bankState()==saved,"oversized load preserves previous bank");
 }
 std::cout<<"Instrument bank tests passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
