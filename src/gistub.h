// The stub that takes the place of the game's IGameInputReading::GetGamepadState (x64): every pad the layer reads, an
// Xbox pad, a DualShock 4 or a DualSense, through XInput, SDL or HID, reaches the game through that one call.
// It calls the layer's own function, then, until times Deep Pockets renews every frame, keeps buttons from the game
// (buttons &= keep) and centres the sticks and lets go of the triggers. It has no pointer into DeepPockets.asi and is
// never freed, so a game that goes on calling it after the mod is gone gets the real pad back within 0.4 s.
// After Kerosene's (src/pads.cpp, MIT): the same place, the same never-freed stub and the same renewed times.
#pragma once
#include <cstddef>
#include <cstdint>

namespace gistub {
struct Data {             // read by the stub: keep the offsets
    void* orig;           // +0x00 the layer's GetGamepadState (or whatever was in the slot before)
    uint64_t until;       // +0x08 buttons &= keep while GetTickCount64() < until
    void* now;            // +0x10 GetTickCount64
    uint32_t keep;        // +0x18
    uint32_t magic;       // +0x1C kMagic: a stub of Deep Pockets' (any copy's)
    uint64_t zeroUntil;   // +0x20 sticks and triggers read 0 while GetTickCount64() < zeroUntil
};
static_assert(offsetof(Data, until) == 0x08 && offsetof(Data, now) == 0x10 && offsetof(Data, keep) == 0x18 &&
              offsetof(Data, magic) == 0x1C && offsetof(Data, zeroUntil) == 0x20);
constexpr uint32_t kMagic = 0x49475044;  // "DPGI"

// GameInputGamepadState: buttons, then left and right trigger, left stick x y, right stick x y (up positive).
struct State { uint32_t buttons; float lt, rt, lx, ly, rx, ry; };
static_assert(sizeof(State) == 28);
using PadFn = bool (*)(void* self, State* out);

void* make(void* orig, Data** data);  // a new stub calling orig (nothing kept yet); null without memory
Data* at(void* code);                 // the data of a stub of ours already there (a hot reload), else null

// GameInput's buttons in XInput's layout (what the rest of Deep Pockets reads).
uint32_t toXInput(uint32_t gi);
uint32_t fromXInput(uint32_t x);  // the other way (the triggers have no bit)
constexpr uint32_t kGiDpad = 0x40 | 0x80 | 0x100 | 0x200;
}  // namespace gistub
