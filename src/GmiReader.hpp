// SPDX-License-Identifier: MIT
#pragma once
#include "InstrumentBank.hpp"

namespace genmddj::soundchips {
struct InstrumentParameter {
 std::string name;
 std::vector<int> values;
};
// Host-independent reader shared by the Max adapter and validation tests.
class GmiReader {
public:
 void read(const std::string& path);
 void loadBank(const std::string& folder);
 void reloadBank();
 void recall(int slot);
 struct Preset {int slot;std::string name,path;};
 std::vector<Preset> presets() const;
 size_t presetCount() const {return paths_.size();}
 std::vector<InstrumentParameter> parameters() const;
 const Instrument& instrument() const;
 const std::string& path() const {return path_;}
private:
 bool loaded_=false;
 Instrument instrument_;
 std::string path_;
 InstrumentBank bank_;
 std::vector<std::string> paths_;
 std::string folder_;
};
}
