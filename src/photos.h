// Pictures of things the game has none for: made on this PC, from your own copy of the game, by DeepPocketsPictures.exe.
// The mod only starts that program and shows what it has made. If it's missing or fails, the plain icons stay.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace photos {
void start(const std::wstring& modFolder);
void want(const std::vector<uint32_t>& items);  // before you look: so that they are there when you do
int of(uint32_t item, bool sure);               // to draw; -1: not there (yet). sure: the game has no picture of it
void turn();                                    // once a turn: starts the program, looks whether it's done
}  // namespace photos
