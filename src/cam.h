// The camera of the Clothes tab: the real you, seen from the front, at the left of the screen.
#pragma once
#include "kerosene.h"

namespace cam {
enum class On { Body, Head, Chest, Legs, Feet, Wrist };
bool start(const Ped& p);          // false: no room for it here (in a car, against a wall on every side)
void frame(const Ped& p, On what, float turn);  // glides there; turn: around you, in radians
void stop(const Ped& p);           // the game's own view again; safe at any time
bool running();
void off();                        // what an earlier copy of the mod left on
}  // namespace cam
