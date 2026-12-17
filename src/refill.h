// A small piece of machine code that runs at the end of each of the game's frames, just before its two lists of
// pictures change places. Free of the game, so it can be tested without it.
#pragma once
#include <cstddef>
#include <cstdint>

namespace refill {
inline constexpr uint32_t kMost = 400, kEach = 80, kCountAt = 0x7D00, kList = 0x7D08;  // the game's list: 400 pictures of 80 bytes, how many, the next list

struct Data {
    volatile uint32_t frame;   // the game's frame it last saw
    volatile uint32_t still;   // how often in a row the game's frame stood still while the screen went on: paused
    volatile uint32_t fresh;   // drawn in this frame by the mod itself: nothing to add
    volatile uint32_t count;   // pictures to put back in a frame the mod had no turn in
    volatile uint32_t left;    // for so many frames more
    volatile uint32_t paused;  // it stood still since the mod last looked
    uint32_t spare[10];
    uint8_t pictures[kMost * kEach];
};
static_assert(offsetof(Data, pictures) == 64);

struct Places { uint64_t data, frame, which, lists, next; };  // next: where the game would have gone
inline constexpr size_t kSize = 186;
void write(uint8_t* out, const Places& p);  // kSize bytes, the same wherever they are
}  // namespace refill
