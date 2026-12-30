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

// The same pad is often read twice: by ViceHook (0.38 reads PlayStation pads itself) and as the game gets it, a little
// later. Put together, a quick tap was two presses: the late one began when the first had ended. So one reading counts at a
// time: the one that is pushed first, until it has been at rest for kEchoMs.
constexpr uint64_t kEchoMs = 250;
struct OneReader {
    int from = 0;         // 0: ViceHook, 1: the game's own pad
    uint64_t pushedAt = 0;
    int pick(bool hook, bool own, uint64_t now) {
        const bool mine = from ? own : hook, other = from ? hook : own;
        if (!mine && other && now - pushedAt > kEchoMs) from = !from;
        if (mine || (from ? own : hook)) pushedAt = now;
        return from;
    }
};

// The game's own pad object (1.0.2.1), which a native layer fills by itself, with no GameInput between (Kerosene's
// tests/pads/native_stub.c, MIT): +0x30 the buttons, a bit for each button number, +0x4A8 what they are made from,
// +0x38 the sticks (left x y, right x y), +0x48 the triggers and then each button as a float, +0x45C 1: a pad is there.
bool padObject(const uint8_t* pad, State* out);               // false: no pad there
void filterObject(uint8_t* pad, uint32_t keep, bool still);   // only the buttons in keep (GameInput's); still: sticks and triggers at rest
}  // namespace gistub
