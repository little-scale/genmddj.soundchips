#include "GmiReader.hpp"
#include "MaxControls.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace genmddj::soundchips;
static void check(bool condition,const char* text){if(!condition)throw std::runtime_error(text);}
template<class F>static void rejects(F f){bool failed=false;try{f();}catch(const std::exception&){failed=true;}check(failed,"invalid reader input accepted");}
int main(){try{
 namespace fs=std::filesystem;
 GmiReader reader;rejects([&]{reader.parameters();});
 struct Scratch {fs::path path;Scratch(){path=fs::temp_directory_path()/("genmddj-gmi-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));fs::create_directory(path);}~Scratch(){std::error_code ec;fs::remove_all(path,ec);}} scratch;
 const auto path=scratch.path/"instrument with spaces.gmi";
 auto write=[&](const std::vector<uint8_t>& bytes){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());};
 auto patch=InstrumentBank::piano();const int logical[]={0,2,1,3};
 for(int op=0;op<4;++op){patch.record[8+logical[op]*10]=op+1;patch.record[8+logical[op]*10+2]=30+op;}
 patch.record[3]=0;write(patch.gmi());reader.read(path.string());
 auto messages=reader.parameters();check(messages.size()==18,"expected 18 tagged parameters");
 auto find=[&](const std::string& name){for(auto& m:messages)if(m.name==name)return m.values;throw std::runtime_error("missing parameter");};
 check(find("multiple")==std::vector<int>({1,2,3,4}),"logical operator order");
 check(find("tl")==std::vector<int>({30,31,32,33}),"unscaled base TL values");
 check(find("algorithm")==std::vector<int>({2}),"scalar channel settings");
 for(const auto& m:messages){check(m.name!="pan","pan omitted");check(m.values.size()==1||m.values.size()==4,"tagged message shape");}
 check(find("ssg.enable")==std::vector<int>({0,0,0,0}),"legacy patch has SSG off");
 auto snapshot=reader.instrument().gmi();
 // Literal file offsets, independent of our encoder. File order: OP1, OP3, OP2, OP4.
 auto packed=snapshot;
 packed[21]=0x91;packed[31]=0xc1;packed[41]=0xa0;packed[51]=0;
 write(packed);reader.read(path.string());messages=reader.parameters();
 check(find("amenable")==std::vector<int>({1,0,1,0}),"AM independent of SSG");
 check(find("ssg.enable")==std::vector<int>({1,1,1,0}),"SSG enable in logical order");
 check(find("ssg.hold")==std::vector<int>({1,0,0,0}),"SSG hold");
 check(find("ssg.alternate")==std::vector<int>({0,1,0,0}),"SSG alternate on OP2");
 check(find("ssg.invert")==std::vector<int>({0,0,1,0}),"SSG invert on OP3");
 write(snapshot);reader.read(path.string());messages=reader.parameters();
 for(const auto& m:messages)if(m.name.find("ssg.")==0)check(m.values==std::vector<int>({0,0,0,0}),"legacy patch clears all SSG flags");
 for(int size:{0,71,73}){auto bytes=snapshot;bytes.resize(size);write(bytes);rejects([&]{reader.read(path.string());});check(reader.instrument().gmi()==snapshot,"failed load preserves data");}
 auto invalid=snapshot;invalid[18]=128;write(invalid);rejects([&]{reader.read(path.string());});
 rejects([&]{reader.read((scratch.path/"missing.gmi").string());});
 check(reader.path()==path.string()&&reader.instrument().gmi()==snapshot,"failed read preserves path and repeated output");
 // Startup bank uses the same natural order as YM folders and loads bytes now,
 // rather than relying on disk availability at later preset recall time.
 {
  auto directory=scratch.path/"externals";fs::create_directory(directory);
  auto save=[&](const std::string& name,const Instrument& patch){auto bytes=patch.gmi();std::ofstream file(directory/name,std::ios::binary);file.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());};
  auto first=patch,second=patch,last=patch;first.record[1]=1;second.record[1]=2;last.record[1]=3;
  save("10 lead.gmi",last);save("2 piano.GMI",second);save("1 bass.gmi",first);
  std::ofstream(directory/".hidden.gmi");std::ofstream(directory/"notes.txt");fs::create_directory(directory/"nested.gmi");
  GmiReader bank;bank.loadBank(directory.string());check(bank.presetCount()==3,"startup bank visible top-level GMI only");
  rejects([&]{bank.parameters();});
  auto entries=bank.presets();check(entries[0].slot==0&&fs::path(entries[0].path).filename()=="1 bass.gmi"&&fs::path(entries[1].path).filename()=="2 piano.GMI"&&fs::path(entries[2].path).filename()=="10 lead.gmi","natural filename order and zero-based listing");
  fs::remove(directory/"2 piano.GMI");bank.recall(1);check(bank.instrument().record[1]==2,"recall uses startup memory even if file removed");
  auto selected=bank.instrument().gmi();rejects([&]{bank.recall(-1);});rejects([&]{bank.recall(3);});rejects([&]{bank.recall(256);});check(bank.instrument().gmi()==selected,"invalid recall preserves selected instrument");
  bank.reloadBank();check(bank.presetCount()==2&&bank.instrument().gmi()==selected,"reload updates index without changing selected output");
  bank.recall(1);check(bank.instrument().record[1]==3,"reload compacts zero-based slots");
  save("1 bass.gmi",second);bank.recall(0);check(bank.instrument().record[1]==1,"disk edit waits for reload");bank.reloadBank();bank.recall(0);check(bank.instrument().record[1]==2,"reload reads changed bytes");
  selected=bank.instrument().gmi();std::ofstream(directory/"bad.gmi");rejects([&]{bank.reloadBank();});
  check(bank.presetCount()==2&&bank.instrument().gmi()==selected,"bad file preserves previous bank and selected instrument");bank.recall(1);check(bank.instrument().record[1]==3,"old bank still recallable after failed reload");
  fs::remove(directory/"bad.gmi");bank.read((std::string(BANK_SOURCE_DIR)+"/presets/ym2612/factory/000 PIANO1.gmi"));check(bank.presetCount()==2,"read does not replace autoload bank");bank.recall(1);check(bank.instrument().record[1]==3,"bank recall after manual read");
  rejects([&]{bank.loadBank((directory/"missing").string());});check(bank.presetCount()==2,"missing directory preserves bank");
  for(int n=0;n<255;++n)save("extra"+std::to_string(n)+".gmi",first);
  rejects([&]{bank.reloadBank();});check(bank.presetCount()==2,"oversized bank rejected atomically");
  auto empty=scratch.path/"empty";fs::create_directory(empty);bank.loadBank(empty.string());check(bank.presetCount()==0,"empty external folder creates usable reader");rejects([&]{bank.recall(0);});
  GmiReader factory;factory.loadBank(std::string(BANK_SOURCE_DIR)+"/presets/ym2612/factory");check(factory.presetCount()==32,"autoload all factory instruments");factory.recall(0);check(factory.instrument().name()=="PIANO1","factory zero is PIANO1");
 }
 // Applying every emitted control recreates the same sound as bank recall,
 // including all operator fields and SSG reset, with existing pan intact.
 int count=0;
 for(const auto& file:fs::directory_iterator(std::string(BANK_SOURCE_DIR)+"/presets/ym2612/factory")){
  if(file.path().extension()!=".gmi")continue;++count;reader.read(file.path().string());
  MaxControls expected(Chip::YM),actual(Chip::YM);
  for(auto* controls:{&expected,&actual}){
   check(controls->submit(controls->audio.parse({"ch","0","pan","left"})),"pan setup");
   check(controls->submit(controls->audio.parse({"ch","0","op","2","ssg.enable","1"})),"SSG setup");
  }
  expected.importInstrument(0,reader.instrument().gmi());check(expected.recall(0,0),"bank recall");
  for(auto& message:reader.parameters()){
   if(message.values.size()==1)check(actual.submit(actual.audio.parse({"ch","0",message.name,std::to_string(message.values[0])})),"apply channel setting");
   else for(int op=0;op<4;++op)check(actual.submit(actual.audio.parse({"ch","0","op",std::to_string(op+1),message.name,std::to_string(message.values[op])})),"apply operator setting");
  }
  check(actual.preset()==expected.preset(),"reader controls match full instrument recall");
 }
 check(count==32,"tested all factory instruments");
 std::cout<<"GMI reader tests passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
