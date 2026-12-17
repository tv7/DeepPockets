// Small changes to the game's code in memory, each one put back when the mod goes.
#pragma once
#include <cstddef>
#include <cstdint>

namespace patch {
uint64_t base();                         // of the game
uint8_t* reach(size_t size);              // memory for code within reach of the game's; nullptr: none free
bool write4(uint64_t at, int32_t v);     // one store: the game sees the old value or the new one
}  // namespace patch
