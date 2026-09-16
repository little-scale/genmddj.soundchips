// SPDX-License-Identifier: MIT
#include "ext.h"
#include "ext_obex.h"
#include "z_dsp.h"
#include "jpatcher_api.h"
#include "ChipEngine.hpp"
#include "MaxControls.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <stdexcept>
using namespace genmddj::soundchips;
#ifdef CHIP_YM
static constexpr Chip kind=Chip::YM;
#else
static constexpr Chip kind=Chip::PSG;
#endif
static constexpr const char* objectName="genmddj." CHIP_NAME MAX_CLASS_SUFFIX "~";
struct External {t_pxobject object;Engine* engine;MaxControls* controls;};
static t_class* externalClass;
struct Attribute {const char* name;const char* label;double max;const char* choices=nullptr;bool symbol=false;};
static const std::vector<Attribute>& attributes(){
 static const std::vector<Attribute> defs=[] {
  // Keep the multi-argument `ch N parameter value` message out of Max's
  // scalar attribute dispatcher; `channel` exposes selection as an attribute.
  std::vector<Attribute> a={{"region","Region",1,"pal ntsc",true},{"channel","Selected Channel",kind==Chip::YM?6.0:4.0}};
  if(kind==Chip::YM){
   const Attribute ym[]={
    {"mixmodel","Mixed Output Model",1,"ym2612 digital",true},
    {"lfo.enable","LFO Enable",1},{"lfo.rate","LFO Rate",7},
    {"ch3.mode","Channel 3 Mode",3,"normal special csm combined"},
    {"timerA.value","Timer A Reload",1023},{"timerB.value","Timer B Reload",255},
    {"timerA.run","Timer A Run",1},{"timerB.run","Timer B Run",1},
    {"timerA.flag","Timer A Status Enable",1},{"timerB.flag","Timer B Status Enable",1},
    {"dac.enable","DAC Enable",1},{"dac.byte","DAC Byte",255}};
   a.insert(a.end(),std::begin(ym),std::end(ym));
  }else{
   a.push_back({"noise.type","Noise Type",1,"periodic white"});
   a.push_back({"noise.clock","Noise Clock",3,"fixed0 fixed1 fixed2 tone3"});
  }return a;
 }();return defs;
}
static const Attribute& definition(const std::string& name){
 for(const auto& a:attributes())if(name==a.name)return a;
 throw std::runtime_error("unknown global attribute: "+name);
}
static std::string atomString(const t_atom& a){
 if(atom_gettype(&a)==A_SYM)return atom_getsym(&a)->s_name;
 if(atom_gettype(&a)==A_LONG||atom_gettype(&a)==A_FLOAT){std::ostringstream s;s<<std::setprecision(17)<<atom_getfloat(&a);return s.str();}
 throw std::runtime_error("expected a number or symbol");
}
static void send(External* x,const std::vector<Event>& es){if(!x->controls->submit(es))throw std::runtime_error("event queue full: entire message/preset rejected");}
static t_symbol* attributeName(void* attr){return static_cast<t_symbol*>(object_method(attr,gensym("getname")));}
static void attributeAtom(External* x,const std::string& name,t_atom* atom){
 const auto& def=definition(name);double v=x->controls->get(name);
 if(def.symbol)atom_setsym(atom,gensym(name=="region"?(v?"pal":"ntsc"):(v?"ym2612":"digital")));
 else atom_setlong(atom,t_atom_long(v));
}
static t_max_err getAttribute(External* x,void* attr,long* argc,t_atom** argv){
 try{
  t_atom value;attributeAtom(x,attributeName(attr)->s_name,&value);
  if(!*argv||*argc<1){*argv=reinterpret_cast<t_atom*>(getbytes(sizeof(t_atom)));if(!*argv){*argc=0;return MAX_ERR_OUT_OF_MEM;}}
  *argc=1;**argv=value;return MAX_ERR_NONE;
 }catch(const std::exception& e){object_error((t_object*)x,"attribute: %s",e.what());return MAX_ERR_GENERIC;}
}
static t_max_err setAttribute(External* x,void* attr,long argc,t_atom* argv){
 try{
  if(argc!=1)throw std::runtime_error("expected one attribute value");
  send(x,x->engine->parse({attributeName(attr)->s_name,atomString(*argv)}));return MAX_ERR_NONE;
 }catch(const std::exception& e){object_error((t_object*)x,"attribute: %s",e.what());return MAX_ERR_GENERIC;}
}
static void queryAttribute(External* x,t_symbol* selector,long argc,t_atom*){
 try{
  if(argc)throw std::runtime_error("attribute query takes no arguments");
  std::string name=selector->s_name;name.erase(0,3);t_atom value;attributeAtom(x,name,&value);
  object_post((t_object*)x,"%s %s",name.c_str(),atomString(value).c_str());
 }catch(const std::exception& e){object_error((t_object*)x,"%s",e.what());}
}
static void touchAttributes(External* x){
 for(const auto& a:attributes())object_attr_touch((t_object*)x,gensym(a.name));
}
static void dirtyPatcher(External* x){t_object* patcher=nullptr;if(!object_obex_lookup(x,gensym("#P"),&patcher)&&patcher)jpatcher_set_dirty(patcher,1);}
static int integerAtom(const t_atom& atom,int lo,int hi){
 if(atom_gettype(&atom)!=A_LONG&&atom_gettype(&atom)!=A_FLOAT)throw std::runtime_error("expected an integer");
 double v=atom_getfloat(&atom);if(!std::isfinite(v)||v<std::max(0,lo)||v>hi||std::floor(v)!=v)throw std::runtime_error("channel or preset number out of range");return int(v);
}
static t_max_err getBank(External* x,void*,long* argc,t_atom** argv){
 try{
  auto words=x->controls->bankState();long count=long(words.size());
  if(!*argv){*argv=reinterpret_cast<t_atom*>(getbytes(count*sizeof(t_atom)));if(!*argv)return MAX_ERR_OUT_OF_MEM;}
  else if(*argc<count)return MAX_ERR_GENERIC;
  *argc=count;for(long j=0;j<count;++j)atom_setsym(*argv+j,gensym(words[j].c_str()));return MAX_ERR_NONE;
 }catch(const std::exception& e){object_error((t_object*)x,"bank save: %s",e.what());return MAX_ERR_GENERIC;}
}
static t_max_err setBank(External* x,void*,long argc,t_atom* argv){
 try{
  if(argc<0||argc>522)throw std::runtime_error("invalid embedded bank size");
  std::vector<std::string> words;for(long i=0;i<argc;++i)words.push_back(atomString(argv[i]));
  if(!x->controls->restoreBank(words))throw std::runtime_error("queue full: bank restore rejected");return MAX_ERR_NONE;
 }catch(const std::exception& e){object_error((t_object*)x,"bank restore: %s",e.what());return MAX_ERR_GENERIC;}
}
static std::vector<double> envelopeValues(long argc,t_atom* argv){
 if(argc!=17||atom_gettype(argv)!=A_SYM||std::string(atom_getsym(argv)->s_name)!="gmdj-ahr-1")throw std::runtime_error("invalid saved envelope version or length");
 std::vector<double> values;for(long j=1;j<argc;++j){if(atom_gettype(argv+j)!=A_FLOAT&&atom_gettype(argv+j)!=A_LONG)throw std::runtime_error("invalid saved envelope number");values.push_back(atom_getfloat(argv+j));}return values;
}
static t_max_err getEnvelopes(External* x,void*,long* argc,t_atom** argv){
 try{
  auto values=x->controls->envelopeState();
  if(!*argv){*argv=reinterpret_cast<t_atom*>(getbytes(17*sizeof(t_atom)));if(!*argv)return MAX_ERR_OUT_OF_MEM;}else if(*argc<17)return MAX_ERR_GENERIC;
  *argc=17;atom_setsym(*argv,gensym("gmdj-ahr-1"));for(int j=0;j<16;++j)atom_setfloat(*argv+j+1,values[j]);return MAX_ERR_NONE;
 }catch(const std::exception& e){object_error((t_object*)x,"envelope save: %s",e.what());return MAX_ERR_GENERIC;}
}
static t_max_err setEnvelopes(External* x,void*,long argc,t_atom* argv){
 try{if(!x->controls->restoreEnvelopes(envelopeValues(argc,argv)))throw std::runtime_error("queue full: envelope restore rejected");return MAX_ERR_NONE;}
 catch(const std::exception& e){object_error((t_object*)x,"envelope restore: %s",e.what());return MAX_ERR_GENERIC;}
}
static std::string instrumentPath(const t_atom& atom,bool writing){
 if(atom_gettype(&atom)!=A_SYM)throw std::runtime_error("provide a file path; quote paths containing spaces");
 std::string name=atom_getsym(&atom)->s_name;if(name.empty()||name.size()>=MAX_PATH_CHARS)throw std::runtime_error("invalid file path");
 if(name[0]=='/')return name;
 char filename[MAX_PATH_CHARS],absolute[MAX_PATH_CHARS];short path=0;t_fourcc type=0;
 if(writing){if(path_frompotentialpathname(name.c_str(),&path,filename))throw std::runtime_error("cannot resolve export path; use a full path");}
 else {std::snprintf(filename,sizeof(filename),"%s",name.c_str());if(locatefile_extended(filename,&path,&type,nullptr,0))throw std::runtime_error("instrument file not found in the Max search path");}
 if(path_toabsolutesystempath(path,filename,absolute))throw std::runtime_error("cannot resolve instrument path");return absolute;
}
static std::string factoryFolder(){
 char absolute[MAX_PATH_CHARS];
 if(path_toabsolutesystempath(class_getpath(externalClass),"",absolute))throw std::runtime_error("cannot locate external folder");
 auto directory=std::filesystem::path(absolute);
 // Package layout and local build/externals layout; no compiled-in user path.
 for(int depth=0;depth<6&&!directory.empty();++depth){
  auto folder=directory/"presets/ym2612/factory";if(std::filesystem::is_directory(folder))return folder.string();
  auto parent=directory.parent_path();if(parent==directory)break;directory=parent;
 }
 throw std::runtime_error("factory GMI folder missing; install the complete package or use readbank with a full folder path");
}
static std::string bankFolderPath(const t_atom& atom){
 if(atom_gettype(&atom)==A_SYM&&std::string(atom_getsym(&atom)->s_name)=="factory")return factoryFolder();
 return instrumentPath(atom,false);
}
static void bankMessage(External* x,t_symbol* selector,short argc,t_atom* argv){
 try{
  if(kind!=Chip::YM)throw std::runtime_error("instrument bank is YM only");
  std::string name=selector->s_name;
  if(name=="presetlist"){
   if(argc)throw std::runtime_error("presetlist takes no arguments");for(const auto& row:x->controls->instrumentList())object_post((t_object*)x,"%s",row.c_str());return;
  }
  if(name=="readbank"||name=="reloadbank"){
   if(argc!=(name=="readbank"?1:0))throw std::runtime_error("use readbank folder, readbank factory, or reloadbank");
   if(name=="readbank")x->controls->readBank(bankFolderPath(argv[0]));else x->controls->reloadBank();
   object_post((t_object*)x,"Loaded %ld presets from %s; first slot 0",long(x->controls->instrumentList().size()),x->controls->bankFolder().c_str());
  }else if(argc!=2)throw std::runtime_error("use preset/storepreset channel slot, or importpreset/exportpreset slot path");
  else if(name=="preset"){
   if(!x->controls->recall(integerAtom(argv[0],0,6),integerAtom(argv[1],0,255)))throw std::runtime_error("queue full: preset recall rejected");
  }else if(name=="storepreset")x->controls->storeInstrument(integerAtom(argv[0],1,6),integerAtom(argv[1],0,255));
  else {
   int slot=integerAtom(argv[0],0,255);bool writing=name=="exportpreset";auto path=instrumentPath(argv[1],writing);
   if(writing){
    auto bytes=x->controls->exportInstrument(slot);std::ofstream file(path,std::ios::binary);if(!file)throw std::runtime_error("cannot open instrument file for writing");
    file.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));file.close();if(!file)throw std::runtime_error("instrument write failed");
   }else{
    std::ifstream file(path,std::ios::binary);if(!file)throw std::runtime_error("cannot open instrument file");
    std::vector<uint8_t> bytes(73);file.read(reinterpret_cast<char*>(bytes.data()),73);bytes.resize(size_t(file.gcount()));if(file.bad())throw std::runtime_error("instrument read failed");
    x->controls->importInstrument(slot,bytes);
   }
   object_post((t_object*)x,"%s slot %d: %s",writing?"Exported":"Imported",slot,path.c_str());
  }
  object_attr_touch((t_object*)x,gensym("bankdata"));touchAttributes(x);
  if(name!="exportpreset")dirtyPatcher(x);
 }catch(const std::exception& e){object_error((t_object*)x,"%s: %s",selector->s_name,e.what());}
}
static void message(External* x,t_symbol* selector,long argc,t_atom* argv){
 try{
  std::string name=selector->s_name;
  if(name=="preset"||name=="storepreset"||name=="importpreset"||name=="exportpreset"||name=="presetlist"||name=="readbank"||name=="reloadbank"){
   if(argc>2)throw std::runtime_error("too many bank message arguments");
   // Bank/file work stays off the scheduler thread; its deferred messages use FIFO order.
   if(isr())defer_low(x,(method)bankMessage,selector,short(argc),argv);
   else bankMessage(x,selector,short(argc),argv);return;
  }
  if(name=="info"&&argc==0){object_post((t_object*)x,"%s",x->engine->info().c_str());return;}
  if(name=="writepreset"||name=="readpreset"){
   if(argc!=1||atom_gettype(argv)!=A_SYM)throw std::runtime_error("provide one full file path (quote paths containing spaces)");
   std::string path=atom_getsym(argv)->s_name;
   if(name=="writepreset"){
    auto lines=x->controls->preset();std::ofstream file(path);if(!file)throw std::runtime_error("cannot open preset file for writing");
    for(auto& line:lines)file<<line<<'\n';if(!file)throw std::runtime_error("preset write failed");object_post((t_object*)x,"Saved preset: %s",path.c_str());
   }else{
    std::ifstream file(path);if(!file)throw std::runtime_error("cannot read preset file");std::string line;std::getline(file,line);
    if(line!=std::string("# genmddj-chip-preset 1 ")+CHIP_NAME)throw std::runtime_error("preset chip/version does not match this object");
    std::vector<Event> batch;while(std::getline(file,line)){if(line.empty()||line[0]=='#')continue;std::istringstream stream(line);std::vector<std::string> words;std::string word;while(stream>>word)words.push_back(word);auto es=x->engine->parse(words);batch.insert(batch.end(),es.begin(),es.end());if(batch.size()>4000)throw std::runtime_error("preset is too large");}send(x,batch);touchAttributes(x);
   }return;
  }
  std::vector<std::string> words{name};for(long i=0;i<argc;++i)words.push_back(atomString(argv[i]));auto events=x->engine->parse(words);send(x,events);touchAttributes(x);
  if(kind==Chip::PSG&&std::any_of(events.begin(),events.end(),[](const Event& e){return e.action==Action::Set&&e.binding.p>=P::EnvEnable&&e.binding.p<=P::EnvRelease;})){
   object_attr_touch((t_object*)x,gensym("envelopedata"));dirtyPatcher(x);
  }
 }catch(const std::exception& e){object_error((t_object*)x,"%s: %s",selector->s_name,e.what());}
}
static void floating(External* x,double v){try{if(!std::isfinite(v))throw std::runtime_error("expected finite number");Event e;e.action=Action::Inlet;e.a=int(proxy_getinlet((t_object*)x));e.value=v;send(x,{e});touchAttributes(x);}catch(const std::exception& e){object_error((t_object*)x,"%s",e.what());}}
static void integral(External* x,t_atom_long n){floating(x,double(n));}
static void perform(External* x,t_object*,double** in,long,double** out,long nout,long frames,long,void*){
 if(x->object.z_disabled){for(int i=0;i<nout;++i)std::fill_n(out[i],frames,0.0);return;}x->engine->process(in,out,int(frames));
}
static void dsp(External* x,t_object* chain,short* count,double sr,long,long){try{x->engine->prepare(sr,count);object_method(chain,gensym("dsp_add64"),x,perform,0,nullptr);}catch(const std::exception& e){object_error((t_object*)x,"%s",e.what());}}
static void assist(External* x,void*,long dir,long i,char* text){
 if(dir==ASSIST_INLET)std::snprintf(text,512,"(signal/int/float) %s; named messages in left inlet",x->engine->inletNames.at(size_t(i)).c_str());
 else if(kind==Chip::YM){if(i<2)std::snprintf(text,512,"(signal) Mixed %s; YM ladder by default",i?"right":"left");else std::snprintf(text,512,"(signal) Channel %ld %s (clean)%s",(i-2)/2+1,(i%2)?"right":"left",i>=12?" / DAC":"");}
 else std::snprintf(text,512,"(signal) %s",i==0?"Mono mix":i==1?"Tone 1":i==2?"Tone 2":i==3?"Tone 3":"Noise");
}
static void freeExternal(External* x){dsp_free(&x->object);delete x->controls;}
static void* create(t_symbol*,long argc,t_atom* argv){try{
 auto p=std::make_unique<MaxControls>(kind);
 if(kind==Chip::YM){try{p->readBank(factoryFolder());}catch(const std::exception& e){post("%s: %s. Startup PIANO1 remains available.",objectName,e.what());}}
 for(long i=0;i<argc;++i){std::string a=atomString(argv[i]);if(a=="@signals"){
   std::vector<std::string> names;while(i+1<argc){auto next=atomString(argv[i+1]);if(!next.empty()&&next[0]=='@')break;names.push_back(next);++i;}p->route(names);
  }else if(a=="@envelopedata"){
   if(i+17>=argc)throw std::runtime_error("incomplete saved envelope settings");
   if(!p->restoreEnvelopes(envelopeValues(17,argv+i+1)))throw std::runtime_error("too many creation settings");i+=17;
  }else if(a=="@bankfolder"){
   if(++i>=argc)throw std::runtime_error("@bankfolder requires a folder path");p->readBank(bankFolderPath(argv[i]));
  }else if(a=="@bankdata"){
   std::vector<std::string> words;while(i+1<argc){auto next=atomString(argv[i+1]);if(!next.empty()&&next[0]=='@')break;words.push_back(next);++i;}
   if(!p->restoreBank(words))throw std::runtime_error("too many creation settings");
  }else {if(a.empty()||a[0]!='@'||i+1>=argc)throw std::runtime_error("use @region pal/ntsc, @ch N, @mixmodel ym2612/digital, @signals names, or @parameter value");
   if(!p->submit(p->audio.parse({a.substr(1),atomString(argv[++i])})))throw std::runtime_error("too many creation settings");}
 }p->audio.flush();auto* x=static_cast<External*>(object_alloc(externalClass));if(!x)return nullptr;x->controls=p.release();x->engine=&x->controls->audio;
 dsp_setup(&x->object,long(x->engine->inlets.size()));x->object.z_misc|=Z_NO_INPLACE;
 for(int i=x->engine->outputs()-1;i>=0;--i)outlet_new((t_object*)x,"signal");return x;
 }catch(const std::exception& e){error("%s: %s",objectName,e.what());return nullptr;}}
extern "C" void C74_EXPORT ext_main(void*){
 auto* c=class_new(objectName,(method)create,(method)freeExternal,sizeof(External),nullptr,A_GIMME,0);
 class_addmethod(c,(method)dsp,"dsp64",A_CANT,0);class_addmethod(c,(method)floating,"float",A_FLOAT,0);class_addmethod(c,(method)integral,"int",A_LONG,0);
 class_addmethod(c,(method)message,"anything",A_GIMME,0);class_addmethod(c,(method)assist,"assist",A_CANT,0);
 class_dspinit(c);
 if(kind==Chip::YM){
  class_addattr(c,attribute_new("bankdata",gensym("atom"),0,(method)getBank,(method)setBank));
  CLASS_ATTR_SAVE(c,"bankdata",0);CLASS_ATTR_INVISIBLE(c,"bankdata",0);
 }else{
  class_addattr(c,attribute_new("envelopedata",gensym("atom"),0,(method)getEnvelopes,(method)setEnvelopes));
  CLASS_ATTR_SAVE(c,"envelopedata",0);CLASS_ATTR_INVISIBLE(c,"envelopedata",0);
 }
 for(const auto& a:attributes()){
  class_addattr(c,attribute_new(a.name,gensym(a.symbol?"symbol":"long"),0,(method)getAttribute,(method)setAttribute));
  CLASS_ATTR_LABEL(c,a.name,0,a.label);
  CLASS_ATTR_CATEGORY(c,a.name,0,"Sound Chip");
  CLASS_ATTR_SAVE(c,a.name,0);
  if(a.choices){if(a.symbol){CLASS_ATTR_ENUM(c,a.name,0,a.choices);}else{CLASS_ATTR_ENUMINDEX(c,a.name,0,a.choices);}}
  else if(a.max==1){CLASS_ATTR_STYLE(c,a.name,0,"onoff");}
  else {CLASS_ATTR_STYLE(c,a.name,0,"number");}
  // Query messages use the console, keeping the 14/5 audio outlet contract.
  class_addmethod(c,(method)queryAttribute,(std::string("get")+a.name).c_str(),A_GIMME,0);
 }
 class_register(CLASS_BOX,c);externalClass=c;
}
