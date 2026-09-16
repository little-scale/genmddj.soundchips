// SPDX-License-Identifier: MIT
// Only PIANO1 is retained as the silent startup fallback; the bank lives in presets/.
#pragma once
#include <array>
#include <cstdint>
namespace genmddj::soundchips {
inline constexpr std::array<uint8_t,64> startupPiano={{0,2,6,3,0,0,15,15,1,7,35,1,31,0,5,2,1,1,13,0,45,2,25,0,5,2,1,1,3,3,38,1,31,0,5,2,1,1,1,0,0,2,20,0,7,2,6,10,255,1,0,0,0,0,80,73,65,78,79,49,32,32,0,0}};
}
