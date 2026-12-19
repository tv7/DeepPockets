// The game's own pad input (GameInput), where every pad the layer reads ends up: an Xbox pad, a DualShock 4 or a
// DualSense, through XInput, SDL or the layer's own HID reader. Deep Pockets reads the real pad there (for a
// PlayStation pad ViceHook doesn't see) and, while the screen is open, hands the game a pad nobody touches.
// After Kerosene's src/pads.cpp (MIT). See gistub.h.
#pragma once
#include "gistub.h"

namespace gipad {
void tick();                     // script thread, every frame: puts the stub in once the layer has a pad reading
bool read(gistub::State* out);   // the real pad, as the layer hands it to the game; false: none (yet)
enum class Keep { Nothing, Some, All };
void keep(Keep what, uint32_t xinput = 0);  // every frame (Some: these XInput buttons); lapses by itself 0.4 s after the last call
void disarm();                   // gives the game the pad back (the stub stays: the game may still be calling it)
enum class Sony { None, DualShock4, DualSense };
Sony sony();                     // a PlayStation pad connected (Windows' list of HID devices, looked at every 3 s)
}  // namespace gipad
