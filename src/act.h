// Everything that changes something, each through the game's own commands. The worker script only: they wait.
// "" when it's done, else what stopped it, in words for the player.
#pragma once
#include <string>
#include "bag.h"

namespace dp::act {
std::string use(const Ped& p, const bag::Thing& t);
std::string spend(const Ped& p, const bag::Thing& t, int n);                       // gone, without using it
std::string give(const Ped& p, const bag::Thing& t, int n, const uint64_t to[2]);  // to the other one's pockets
std::string fit(const Ped& p, uint32_t gun, const uint64_t part[2], bool on);      // a look or attachment
std::string wear(const Ped& p, int who, const std::vector<uint32_t>& clothes);      // exactly these
std::string wearOne(const Ped& p, int who, uint32_t item);                         // on, or off when you wear it
std::vector<uint32_t> look(const Ped& p);                                           // all that is on them: a scene of the game may have dressed them in what they don't own
std::string dressAs(const Ped& p, int who, const std::vector<uint32_t>& look);      // that again
std::string guns(const Ped& p, int who, const Loadout& l);
}  // namespace dp::act
