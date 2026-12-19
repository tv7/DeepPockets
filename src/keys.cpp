#include "keys.h"

#include <cctype>
#include <cstdio>

namespace keys {
const ActInfo kAct[kActs] = {
    {"open", "Open and close; hold for the quick row", 'N'},
    {"tab_prev", "Tab to the left", 'Q'},
    {"tab_next", "Tab to the right", 'E'},
    {"filter_prev", "Filter to the left", 0xDB},
    {"filter_next", "Filter to the right", 0xDD},
    {"search", "Search", 0xBF},
    {"up", "Up", 'W'},
    {"left", "Left", 'A'},
    {"down", "Down", 'S'},
    {"right", "Right", 'D'},
    {"second", "Second action: put away, give", 'X'},
    {"third", "Third action: take from the other one", 'T'},
    {"favourite", "Favourite", 'F'},
    {"rename", "Rename a Loadout", 'R'},
    {"more", "More actions", 'M'},
    {"undo", "Undo", 'U'},
    {"switch", "Jason or Lucia", 'C'},
};
const PadInfo kPadAct[kPadActs] = {
    {"do", "Do it: carry, wear, use; hold for more", kA},
    {"back", "Back and close", kB},
    {"second", "Second action; hold for the third", kX},
    {"favourite", "Favourite, rename", kY},
    {"tab_prev", "Tab to the left", kLb},
    {"tab_next", "Tab to the right", kRb},
    {"filter_prev", "Filter to the left", kLt},
    {"filter_next", "Filter to the right", kRt},
    {"undo", "Undo", kLs},
    {"view", "View: search, sort, settings", kRs},
    {"switch", "Jason or Lucia", kView},
    {"hold", "Hold to open (with the two below)", kRb},
    {"open", "Then press to open", kDown},
    {"quick", "Then press for the quick row", kUp},
};

Binds::Binds() {
    for (int i = 0; i < kActs; ++i) key[size_t(i)] = kAct[i].def;
    for (int i = 0; i < kPadActs; ++i) pad[size_t(i)] = kPadAct[i].def;
}

namespace {
struct Named { uint8_t vk; const char* name; };
constexpr Named kNames[] = {
    {0xDB, "["}, {0xDD, "]"}, {0xBF, "/"}, {0xBA, ";"}, {0xBB, "="}, {0xBC, ","}, {0xBD, "-"}, {0xBE, "."}, {0xC0, "`"},
    {0xDC, "\\"}, {0xDE, "'"}, {0x2D, "INSERT"}, {0x2E, "DELETE"}, {0x24, "HOME"}, {0x23, "END"}, {0x13, "PAUSE"},
    {0x14, "CAPSLOCK"}, {0x6A, "NUM*"}, {0x6B, "NUM+"}, {0x6D, "NUM-"}, {0x6E, "NUM."}, {0x6F, "NUM/"},
};
struct PadNamed { uint32_t bit; const char* name; };
constexpr PadNamed kPadNames[] = {
    {kA, "A"}, {kB, "B"}, {kX, "X"}, {kY, "Y"}, {kLb, "LB"}, {kRb, "RB"}, {kLt, "LT"}, {kRt, "RT"}, {kLs, "LS"}, {kRs, "RS"},
    {kView, "VIEW"}, {kStart, "MENU"}, {kUp, "UP"}, {kDown, "DOWN"}, {kLeft, "LEFT"}, {kRight, "RIGHT"},
};
bool same(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (std::toupper(static_cast<unsigned char>(a[i])) != std::toupper(static_cast<unsigned char>(b[i]))) return false;
    return true;
}
std::string_view trim(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r')) s.remove_suffix(1);
    return s;
}
bool defaultOfSome(uint8_t vk) {
    for (const ActInfo& a : kAct) if (a.def == vk) return true;
    return false;
}
}  // namespace

std::string keyName(uint8_t vk) {
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return std::string(1, char(vk));
    if (vk >= 0x70 && vk <= 0x87) return "F" + std::to_string(vk - 0x6F);
    if (vk >= 0x60 && vk <= 0x69) return "NUM" + std::to_string(vk - 0x60);
    for (const Named& n : kNames) if (n.vk == vk) return n.name;
    return "";
}
bool canBeKey(uint8_t vk) { return !keyName(vk).empty(); }  // only keys with a name: none of the ones that always work
uint8_t keyOf(std::string_view name) {
    name = trim(name);
    if (name.empty()) return 0;
    for (int vk = 1; vk < 256; ++vk)
        if (const std::string n = keyName(uint8_t(vk)); !n.empty() && same(n, name)) return uint8_t(vk);
    return 0;
}

std::string padName(uint32_t bit) {
    for (const PadNamed& n : kPadNames) if (n.bit == bit) return n.name;
    return "";
}
uint32_t padOf(std::string_view name) {
    name = trim(name);
    for (const PadNamed& n : kPadNames) if (same(n.name, name)) return n.bit;
    return 0;
}
bool canBePad(PadAct a, uint32_t bit) {
    if (padName(bit).empty()) return false;
    return a >= kPadInScreen || !(bit & kDpad);
}

uint8_t meaning(const Binds& b, uint8_t vk) {
    for (int i = 0; i < kActs; ++i) if (b.key[size_t(i)] == vk) return kAct[i].def;
    return defaultOfSome(vk) ? 0 : vk;
}
uint32_t meaningPad(const Binds& b, uint32_t raw) {
    uint32_t out = raw & kDpad;
    for (int i = 0; i < kPadInScreen; ++i) if (raw & b.pad[size_t(i)]) out |= kPadAct[i].def;
    return out;
}

void set(Binds& b, Act a, uint8_t vk) {
    if (a < 0 || a >= kActs || !canBeKey(vk)) return;
    for (uint8_t& k : b.key) if (k == vk) k = b.key[size_t(a)];
    b.key[size_t(a)] = vk;
}
void setPad(Binds& b, PadAct a, uint32_t bit) {
    if (a < 0 || a >= kPadActs || !canBePad(a, bit)) return;
    const bool screen = a < kPadInScreen;
    for (int i = screen ? 0 : kPadInScreen; i < (screen ? kPadInScreen : kPadActs); ++i)
        if (b.pad[size_t(i)] == bit) b.pad[size_t(i)] = b.pad[size_t(a)];
    b.pad[size_t(a)] = bit;
}

std::string write(const Binds& b) {
    std::string s;
    for (int i = 0; i < kActs; ++i) s += std::string("key ") + kAct[i].id + ' ' + keyName(b.key[size_t(i)]) + '\n';
    for (int i = 0; i < kPadActs; ++i) s += std::string("pad ") + kPadAct[i].id + ' ' + padName(b.pad[size_t(i)]) + '\n';
    return s;
}
bool readLine(Binds& b, std::string_view what, std::string_view rest) {
    const bool pad = what == "pad";
    if (!pad && what != "key") return false;
    rest = trim(rest);
    const size_t sp = rest.find(' ');
    if (sp == std::string_view::npos) return true;
    const std::string_view id = rest.substr(0, sp), name = rest.substr(sp + 1);
    if (pad) {
        for (int i = 0; i < kPadActs; ++i) if (id == kPadAct[i].id) setPad(b, PadAct(i), padOf(name));
    } else {
        for (int i = 0; i < kActs; ++i) if (id == kAct[i].id) set(b, Act(i), keyOf(name));
    }
    return true;
}
}  // namespace keys
