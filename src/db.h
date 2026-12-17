// What the game itself knows about a thing: its names in your language, its words and its pictures.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace dp::db {
bool ready(std::string* why);      // the build it was made for
std::string words(uint32_t code);  // "" when there are none
struct Info {
    std::string name, variant;     // "Duke 556"; "Light Gray Heather Melange"
    std::string sort, calibre, maker, about;
    std::vector<std::string> pages;  // what is written on it
    uint64_t picture = 0, large = 0;
    bool own = false;                // a small picture of its own, as on the weapon wheel
};
const Info& of(uint32_t item);
// How you use it: which of the game's actions, and the thing in your hand while you do. action 0: there is nothing to do with it.
struct Use { uint32_t action = 0; uint64_t model = 0; };
Use use(uint32_t item);
}  // namespace dp::db
