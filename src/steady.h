// Keeps the menu whole. Its pictures are the game's and last one frame; its words are in ViceHook's window and stay
// until the next turn. The mod has no turn in about one frame in six, and none at all while the game is paused.
#pragma once
#include <cstdint>
#include <string>

namespace steady {
bool arm(std::string* why);
void disarm();
uint32_t drawn();            // how many pictures the game has for this frame
void took(uint32_t before);  // a picture was just drawn: remember it for the frames without a turn
void publish();              // once a turn, after all drawing
bool resumed();              // the game was paused since the last turn
}  // namespace steady
