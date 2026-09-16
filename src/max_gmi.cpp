// SPDX-License-Identifier: MIT
#include "ext.h"
#include "ext_obex.h"
#include "GmiReader.hpp"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <memory>
#include <stdexcept>
using namespace genmddj::soundchips;
static constexpr const char* objectName="genmddj.gmi" MAX_CLASS_SUFFIX;
struct External {t_object object;GmiReader* reader;void* data;void* metadata;};
static t_class* externalClass;
static std::string externalFolder(){
 char absolute[MAX_PATH_CHARS]={};
 if(path_toabsolutesystempath(class_getpath(externalClass),"",absolute))throw std::runtime_error("cannot locate genmddj.gmi's external folder");
 auto directory=std::filesystem::path(absolute);
 // Some hosts return the bundle directory; GMI files live beside the .mxo.
 for(auto p=directory;!p.empty();p=p.parent_path()){
  if(p.extension()==".mxo")return p.parent_path().string();
  if(p==p.parent_path())break;
 }
 return directory.string();
}
static void symbolMessage(void* outlet,const char* selector,const std::string& value){
 t_atom atom;atom_setsym(&atom,gensym(value.c_str()));outlet_anything(outlet,gensym(selector),1,&atom);
}
static void reportError(External* x,const std::exception& e){
 object_error((t_object*)x,"%s",e.what());symbolMessage(x->metadata,"error",e.what());symbolMessage(x->metadata,"status","error");
}
static void emit(External* x,const char* status){
 // Snapshot before invoking patch cords: downstream messages may read another file.
 auto parameters=x->reader->parameters();auto name=x->reader->instrument().name();auto path=x->reader->path();
 symbolMessage(x->metadata,"name",name);symbolMessage(x->metadata,"path",path);
 for(const auto& parameter:parameters){
  t_atom values[4];for(size_t j=0;j<parameter.values.size();++j)atom_setlong(values+j,parameter.values[j]);
  outlet_anything(x->data,gensym(parameter.name.c_str()),short(parameter.values.size()),values);
 }
 symbolMessage(x->metadata,"status",status);
}
static void readDeferred(External* x,t_symbol*,long argc,t_atom* argv){
 try{
  if(argc>1||(argc==1&&atom_gettype(argv)!=A_SYM))throw std::runtime_error("use read or read followed by one quoted file path");
  char name[MAX_PATH_CHARS]={},absolute[MAX_PATH_CHARS]={};short directory=0;t_fourcc type=0;
  std::string path;
  if(!argc){
   if(open_dialog(name,&directory,&type,nullptr,0)){symbolMessage(x->metadata,"status","cancelled");return;}
  }else{
   path=atom_getsym(argv)->s_name;
   if(path.empty()||path.size()>=MAX_PATH_CHARS)throw std::runtime_error("invalid GMI path");
   if(path[0]!='/'){
    std::snprintf(name,sizeof(name),"%s",path.c_str());
    if(locatefile_extended(name,&directory,&type,nullptr,0))throw std::runtime_error("GMI file not found in Max's search path: "+path);
   }
  }
  if(path.empty()||path[0]!='/'){
   if(path_toabsolutesystempath(directory,name,absolute))throw std::runtime_error("cannot resolve GMI path");path=absolute;
  }
  x->reader->read(path);emit(x,"loaded");
 }catch(const std::exception& e){reportError(x,e);}
}
static void repeatDeferred(External* x,t_symbol*,long,t_atom*){
 try{emit(x,"repeated");}catch(const std::exception& e){reportError(x,e);}
}
static void read(External* x,t_symbol* s,long argc,t_atom* argv){defer_low(x,(method)readDeferred,s,argc,argv);}
static void bang(External* x){defer_low(x,(method)repeatDeferred,nullptr,0,nullptr);}
static void bankDeferred(External* x,t_symbol* selector,long argc,t_atom* argv){
 try{
  std::string command=selector->s_name;
  if(command=="preset"){
   if(argc!=1||(atom_gettype(argv)!=A_LONG&&atom_gettype(argv)!=A_FLOAT))throw std::runtime_error("use preset followed by an index from 0 to 255");
   double index=atom_getfloat(argv);
   if(!std::isfinite(index)||index<0||index>255||index!=std::floor(index))throw std::runtime_error("preset index must be an integer from 0 to 255");
   x->reader->recall(int(index));emit(x,"loaded");return;
  }
  if(argc)throw std::runtime_error(command+" takes no arguments");
  if(command=="reloadbank")x->reader->loadBank(externalFolder());
  auto presets=x->reader->presets();
  t_atom count;atom_setlong(&count,presets.size());outlet_anything(x->metadata,gensym("count"),1,&count);
  if(command=="presetlist")for(const auto& preset:presets){
   t_atom values[3];atom_setlong(values,preset.slot);atom_setsym(values+1,gensym(preset.name.c_str()));atom_setsym(values+2,gensym(preset.path.c_str()));
   outlet_anything(x->metadata,gensym("preset"),3,values);
  }
  symbolMessage(x->metadata,"status",command=="reloadbank"?"bankloaded":"listed");
 }catch(const std::exception& e){reportError(x,e);}
}
static void bank(External* x,t_symbol* selector,long argc,t_atom* argv){defer_low(x,(method)bankDeferred,selector,argc,argv);}
static void assist(External*,void*,long direction,long index,char* text){
 std::snprintf(text,512,"%s",direction==1?"preset N, presetlist, reloadbank, read [path], bang":index==0?"Tagged integer parameters; operators in OP1..OP4 order; no pan":"name, path, status, count, preset list; error details on failure");
}
static void freeExternal(External* x){delete x->reader;}
static void* create(){
 try{
  auto reader=std::make_unique<GmiReader>();auto* x=static_cast<External*>(object_alloc(externalClass));if(!x)return nullptr;
  x->reader=reader.release();x->metadata=outlet_new(x,nullptr);x->data=outlet_new(x,nullptr);
  // Finish loading before Max delivers patch loadbang messages. Do not emit
  // during construction: the patch's outlet connections are not ready yet.
  try{x->reader->loadBank(externalFolder());object_post((t_object*)x,"Loaded %ld presets beside the external; use preset N (first index 0)",long(x->reader->presetCount()));}
  catch(const std::exception& e){object_error((t_object*)x,"autoload: %s; fix the folder and send reloadbank, or use read",e.what());}
  return x;
 }catch(const std::exception& e){error("%s: %s",objectName,e.what());return nullptr;}
}
extern "C" void C74_EXPORT ext_main(void*){
 auto* c=class_new(objectName,(method)create,(method)freeExternal,sizeof(External),nullptr,0);
 class_addmethod(c,(method)read,"read",A_GIMME,0);class_addmethod(c,(method)bang,"bang",0);
 for(const auto* name:{"preset","presetlist","reloadbank"})class_addmethod(c,(method)bank,name,A_GIMME,0);
 class_addmethod(c,(method)assist,"assist",A_CANT,0);class_register(CLASS_BOX,c);externalClass=c;
}
