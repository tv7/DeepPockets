// Everything the two of them own, read from the save the game is playing. Nothing that isn't there is ever listed.
#pragma once
#include <string>
#include <vector>
#include "core.h"
#include "game.h"

namespace dp::bag {
enum Group { kPistols = 2, kSmgs, kRifles, kShotguns, kSnipers, kHeavy, kMelee, kThrown, kGear };  // the filters of the Weapons tab
struct Part { uint32_t item, slot; bool on; uint64_t guid[2]; };
struct Weapon {
    Gun gun;
    int group = kGear;
    bool stored = false;      // not among the guns you can carry from here
    std::vector<Part> parts;  // every look and attachment you have for it, on it or not
};
struct Thing { uint32_t item; int count; uint64_t guid[2]; bool pocket; };  // pocket: yours to give; tools are not
struct Person {
    bool there = false;
    uint64_t node[2] = {};
    std::vector<Weapon> weapons;
    std::vector<game_::Garment> clothes;
    std::vector<Thing> things;
};
struct Bag { int inventory = -1; Person who[2]; int64_t cash = 0; };
bool read(const Ped& me, int who, Bag* out);
struct Found { uint32_t item; int group, count; };
std::vector<Found> collection(const Ped& me);  // what you have of the things there are to find; about 1,500 questions, so not every frame
int most(uint32_t item);                       // how many one of them can hold; 0: the game doesn't say
int groupOf(uint32_t item);                    // Kerosene's kinds of things (0 cards, 1 treasures ...); -1: none of them
const char* groupName(int group);
std::vector<Gun> gunsOf(const Person& p);
const char* partName(uint32_t slot);           // "Muzzle"; nullptr: not known
struct Numbers { const uint8_t* is; int clip, most; const char* fire; };
bool numbers(uint32_t gun, Numbers* out);      // accuracy, damage, handling, range
}  // namespace dp::bag
