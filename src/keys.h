// Which key and which controller button does what: the player's own choice, kept in DeepPockets.ini as
//   key open F7
//   pad hold LB
//   pad open DOWN
// Every action has its own key; taking one that another action has gives that one yours (they swap), so two never
// share one. The arrows, Enter, Space, Esc, Backspace and Tab always do what they do: nobody locks themselves out.
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace keys {
// Keyboard. The default key of each is also its code inside the mod: what the menu's switch looks for.
enum Act : int { Open, TabPrev, TabNext, FilterPrev, FilterNext, Search, Up, Left, Down, Right, Second, Third, Favourite, Rename, More, Undo, Switch, kActs };
struct ActInfo { const char* id; const char* name; uint8_t def; };
extern const ActInfo kAct[kActs];

// Controller. The in-screen ones are given by the button the mod knows them by (its default); Hold, Open and Quick
// are the combo that opens it while playing: hold one, press the other.
enum PadAct : int { PDo, PBack, PSecond, PFavourite, PTabPrev, PTabNext, PFilterPrev, PFilterNext, PUndo, PView, PSwitch, PHold, POpen, PQuick, kPadActs };
struct PadInfo { const char* id; const char* name; uint32_t def; };
extern const PadInfo kPadAct[kPadActs];
inline constexpr int kPadInScreen = PHold;  // PDo .. PSwitch
// XInput's bits, and the two triggers above them.
inline constexpr uint32_t kUp = 1, kDown = 2, kLeft = 4, kRight = 8, kStart = 0x10, kView = 0x20, kLs = 0x40, kRs = 0x80, kLb = 0x100, kRb = 0x200,
                          kA = 0x1000, kB = 0x2000, kX = 0x4000, kY = 0x8000, kLt = 0x10000, kRt = 0x20000, kDpad = 0xF;

struct Binds {
    std::array<uint8_t, kActs> key{};
    std::array<uint32_t, kPadActs> pad{};
    Binds();
    bool operator==(const Binds&) const = default;
};

std::string keyName(uint8_t vk);              // "N", "F7", "[", "Numpad 1"; "" for none
uint8_t keyOf(std::string_view name);         // 0: not a key name, or a key that can't be chosen
bool canBeKey(uint8_t vk);                    // not a mouse button, a modifier, or one of the keys that always work
std::string padName(uint32_t bit);            // "A", "LB", "DOWN" (Xbox names)
uint32_t padOf(std::string_view name);        // 0: not a button name
bool canBePad(PadAct a, uint32_t bit);        // one button; on the screen not the d-pad (it moves)

// A key as the mod reads it: the code of the action it's bound to; a key whose action went elsewhere does nothing (0);
// any other key is itself.
uint8_t meaning(const Binds& b, uint8_t vk);
// The buttons held, as the mod reads them on the screen: each in-screen action's own button, the d-pad as it is.
uint32_t meaningPad(const Binds& b, uint32_t raw);
void set(Binds& b, Act a, uint8_t vk);        // swaps with an action that had it
void setPad(Binds& b, PadAct a, uint32_t bit);  // swaps within its group (on the screen, or the combo)

std::string write(const Binds& b);            // the ini lines
bool readLine(Binds& b, std::string_view what, std::string_view rest);  // "key" or "pad"; false: not one of those
}  // namespace keys
