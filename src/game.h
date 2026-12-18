// Deep Pockets' view of the game: who you are, what you carry, what you wear. Script fibers only.
#pragma once
#include <string>
#include <vector>
#include "core.h"
#include "kerosene.h"

namespace dp::game_ {
Ped me();
bool there(const Ped& p);
Ped other(int who);             // their body when they are with you (near, on their feet, not in a car); else none
int who(const Ped& p);          // 0 Jason, 1 Lucia, -1 someone else
bool fit(const Ped& p);         // alive, not falling over, not arrested: you could change now (in the water too)
std::string whyNot(const Ped& p);  // why not fit, in a few words
// Where holding your controller could kill you, in words; else nullptr. The screen: swimming, falling, climbing, a moving car.
// The quick row (a moment, then a Loadout): only falling and a moving car.
const char* danger(const Ped& p, bool quick);
bool busy(const Ped& p);        // a cutscene, an arrest, death, a black screen, a switch: the screen steps aside

bool carries(const Ped& p, uint32_t gun);
uint32_t stowedGun(const Ped& p);                 // one you carry (a long one if you have one); 0: none
uint32_t inHand(const Ped& p);                    // 0: nothing
void take(const Ped& p, uint32_t gun);            // 0: put it away
void draw(const Ped& p, uint32_t gun);            // the same, on your word: nothing puts another one back after it
Kind kindOf(uint32_t item);
bool isGun(uint32_t item);                        // long or short; knives, grenades and tools are not
void showStowed(const Ped& p, bool shown);        // the models at every stowed place

std::vector<Gun> arsenal(const Ped& p, int who);  // every gun of theirs, on them or put away in a car
// Guns off and on where you stand, as the trunk does it; then one in your hand. Waits: the dressing script only.
bool changeGuns(const Ped& p, int who, const Loadout& want, std::string* why);
void rightHand(const Ped& p);  // every frame: keeps the Loadout's gun in your hand when another one comes along

struct Garment { uint32_t item, slot; bool worn; uint64_t guid[2]; };
std::vector<Garment> wardrobe(const Ped& p, int who);
std::vector<Piece> pieces(const std::vector<Garment>& g);
const char* kindName(uint32_t item);  // "Gloves"; "Other" when it isn't known
// Off and on, then the game dresses you where you stand. Waits (about a second): the dressing script only.
bool change(const Ped& p, int who, const Change& c, std::string* why);
void remember(const Ped& p, int who);  // what they have on now is what the game brings back after a load
}
