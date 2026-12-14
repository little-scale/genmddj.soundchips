// SPDX-License-Identifier: MIT
#pragma once
#include "ChipEngine.hpp"
#include <map>

namespace genmddj::soundchips {
struct Instrument {
 // Split packed AM/SSG bytes at the file boundary. Embedded Max banks
 // retain the existing 64-byte AM-only record plus four independent nibbles.
 std::array<uint8_t,64> record{};
 std::array<uint8_t,4> ssg{}; // logical operator order
 static Instrument fromGmi(const std::vector<uint8_t>& bytes);
 std::vector<uint8_t> gmi() const;
 void validate() const;
 std::string name() const;
 std::string hex() const;
 static Instrument fromHex(const std::string& text);
 std::vector<Event> events(int channel) const; // 0 = all, 1..6 = direct
 Instrument capture(const Engine& settings,int channel) const;
};
class InstrumentBank {
public:
 static constexpr int MaxSlots=256;
 static constexpr int FirstSlot=0;
 InstrumentBank();
 static InstrumentBank fromFolder(const std::string& folder,std::vector<std::string>* sourcePaths=nullptr,bool allowEmpty=false);
 const Instrument& at(int slot) const;
 void put(int slot,const Instrument& instrument);
 std::vector<std::string> list() const;
 std::vector<std::string> serialize(const std::array<Instrument,6>& voices) const;
 static InstrumentBank restore(const std::vector<std::string>& words,std::array<Instrument,6>& voices);
 static Instrument piano();
 static Instrument empty();
private:
 std::map<int,Instrument> slots_;
};
}
