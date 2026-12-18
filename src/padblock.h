// While the screen is open the game sees a controller nobody touches: every button up, every stick at rest. Deep Pockets
// itself still reads the real one through ViceHook. Under larp the game reads controllers through SDL 3, and Xbox pads
// through XInput; ViceHook keeps only the d-pad, A and B from it.
#pragma once
#include <string>

namespace padblock {
bool arm(std::string* why);  // false, and nothing changed, unless the calls look as they are known to
void disarm();               // put everything back; safe to call twice, and from DllMain
void set(bool on);           // on: the game gets nothing from the controller
}  // namespace padblock
