// The inventory screen: five tabs over the game, and the quick row of Loadouts.
#pragma once
#include <functional>
#include <string>
#include "core.h"

namespace ui {
struct Host {
    dp::Store* store;
    void (*save)();
    void (*later)(std::function<std::string()> job);  // on the worker script: it may wait. What it returns is said
    bool (*busy)();
    std::string (*said)();                            // what went wrong in a job since the last look; "": nothing
    std::wstring dir;                                 // of the mod's own folder
};
void onKey(unsigned long key, unsigned short repeats, unsigned char scan, int extended, int alt, int before, int up);
void frame(const Host& h);  // once a turn, on the main script
bool open();
}  // namespace ui
