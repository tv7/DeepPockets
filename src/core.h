// Everything Deep Pockets decides without the game: what can be worn or carried together, what a search finds, how the
// cards are sorted and walked through, and how your settings are kept. No game calls here, so all of it is tested (tests/).
#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>
#include "keys.h"

namespace dp {

// ---- Clothes -------------------------------------------------------------------------------------------------
struct Piece { uint32_t item, slot; bool worn; };
struct Change {
    std::vector<uint32_t> off, on;
    bool empty() const { return off.empty() && on.empty(); }
};
bool keptSlot(uint32_t slot);    // hair, beard, the body: never touched
bool canGoBare(uint32_t slot);   // false for trousers
inline constexpr uint32_t kUnderTop = 0x3EDC3C10u, kLegs = 0x7B3AF719u, kUnderLegs = 0x75EB6957u;  // bras and bikini tops; trousers, skirts and dresses; bikini bottoms
int zoneOf(uint32_t slot);       // 1 the upper body, 2 the legs, 0 elsewhere: within a zone the game can refuse one piece over another
uint32_t layerOf(uint32_t slot); // pieces of one layer can't be worn together: it's one place on the body
// The same clothes with this piece at its place on the body, instead of what was there; 0: nothing there.
std::vector<uint32_t> withPiece(std::vector<uint32_t> clothes, const std::vector<Piece>& owned, uint32_t layer, uint32_t item);
uint32_t pieceAt(const std::vector<uint32_t>& clothes, const std::vector<Piece>& owned, uint32_t layer);  // 0: nothing
Change toggle(const std::vector<Piece>& owned, uint32_t item);  // worn comes off, unworn goes on (in place of what's there)
// The game won't put a hat or glasses over a full face mask: the same change with the mask off. Empty: not the reason.
Change withoutMask(const std::vector<Piece>& owned, uint32_t item);
Change withoutOther(const std::vector<Piece>& owned, uint32_t item);  // one that refuses the others of its zone: without those
Change changeTo(const std::vector<Piece>& owned, const std::vector<uint32_t>& want);  // from what you wear to exactly `want`
bool wearing(const std::vector<Piece>& owned, const std::vector<uint32_t>& want);
std::vector<uint32_t> worn(const std::vector<Piece>& owned);  // without hair and the like

// ---- Guns ----------------------------------------------------------------------------------------------------
enum class Kind { Other, Long, Short };  // Other (knives, grenades, tools) stays where it is
inline constexpr int kMostOfAKind = 2;   // the game's own limit on you
struct Gun { uint32_t item; Kind kind; bool carried; uint64_t guid[2]; };
struct Loadout {
    std::string name;
    std::vector<uint32_t> clothes;
    uint32_t gun = 0;            // what is in your hand; 0: nothing
    std::vector<uint32_t> guns;  // every gun on you, the one in your hand first
    bool setsGuns = true;        // false: it leaves your guns alone
    // The whole body, when it wore pieces the wardrobe doesn't list as worn (put on by Kerosene and the like):
    // then this is what comes back, 1:1. Empty: the clothes say it all.
    std::vector<uint32_t> look;
    bool empty() const { return clothes.empty() && guns.empty() && look.empty(); }
    bool operator==(const Loadout&) const = default;
};
struct GunChange {
    std::vector<Gun> put, take;  // off you, onto you
    uint32_t hand = 0;           // then this in your hand; 0: nothing
};
GunChange gunChange(const std::vector<Gun>& owned, const Loadout& want);
// A Loadout has room for two long guns and two handguns: the one at such a place (n: 0 or 1), and another one there
// (0: none). A gun that already has the other place trades with it.
uint32_t gunAt(const Loadout& l, const std::vector<Gun>& owned, Kind kind, int n);
Loadout withGunAt(Loadout l, const std::vector<Gun>& owned, Kind kind, int n, uint32_t item);
Loadout withInHand(Loadout l, uint32_t item);  // one of its guns, or 0: empty hands
Loadout carried(const std::vector<Gun>& owned, uint32_t hand);  // only the guns: what you have on you now
bool carrying(const std::vector<Gun>& owned, const Loadout& want);
// body: every piece on the body now; clothes: the worn ones the wardrobe knows. The body when it has more, else nothing.
std::vector<uint32_t> lookToKeep(const std::vector<uint32_t>& clothes, const std::vector<uint32_t>& body);
bool sameLook(std::vector<uint32_t> a, std::vector<uint32_t> b);

// ---- Cards ---------------------------------------------------------------------------------------------------
enum class Sort { Newest, Name, Kind, Power, Amount, kSorts };
const char* sortName(Sort s);
struct Card {
    uint32_t item = 0;
    std::string name, under, kind, find;  // find: every word a search looks in, small letters
    uint64_t groups = 1;                  // one bit for each filter it belongs to; bit 0: All
    int count = 0, theirs = 0;            // how many on this one, and on the other one
    bool on = false, held = false;        // worn or carried; in your hand
    bool first = false;                   // was on you when you opened the screen: in front, and it stays there
    int power = 0;
    int64_t since = 0;                    // when you got it; 0: before the mod was there
};
std::string small(std::string_view s);    // small letters, accents off
bool matches(const Card& c, std::string_view query);  // every word of it, in any order
std::vector<int> pick(const std::vector<Card>& all, int filter, std::string_view query, const std::set<uint32_t>* only, Sort sort);
// One step through a grid of n cards: the new place, or -1 to the left of it, -2 to the right of it.
int walk(int at, int n, int columns, int dx, int dy);
int scrollTo(int firstRow, int row, int rows);  // so that this row is in view
const char* colourOf(std::string_view variant);  // "Light Gray Heather Melange" -> "Grey"; "": not known

// ---- What is kept --------------------------------------------------------------------------------------------
struct Store {
    std::array<std::vector<Loadout>, 2> loadouts;  // [0 Jason, 1 Lucia]
    std::set<uint32_t> favourites;
    std::map<uint32_t, int64_t> since;             // everything seen so far, and when it came; 0: was there at the start
    std::set<uint32_t> fresh;                      // came since, and not looked at yet
    int size = 1, names = 1, hideGuns = 1, buttons = 0;  // cards small/medium/large; buttons 0 by itself, 1 keyboard, 2 pad
    keys::Binds binds;                             // the player's own keys and buttons
    bool operator==(const Store&) const = default;
};
std::string write(const Store& s);
Store read(std::string_view text);         // bad lines are skipped; what reads well is kept
Store fromOneWheel(std::string_view text);  // the Loadouts of the mod before this one
// What is new among these: true when something changed. The first look ever marks nothing as new.
bool notice(Store& s, const std::vector<uint32_t>& owned, int64_t now);

// ---- Pictures to be made -------------------------------------------------------------------------------------
// What to ask the picture maker for: each thing once, many at a time, never two runs at once.
class Wants {
public:
    void ask(uint32_t item) { if (asked_.insert(item).second) list_.push_back(item); }
    // For a picture that may still be on its way from the game itself: only counts when you still ask after two seconds.
    void maybe(uint32_t item, uint64_t now) { if (now - first_.emplace(item, now).first->second >= 2000) ask(item); }
    std::vector<uint32_t> take(uint64_t now, bool working);  // empty: nothing to start now
private:
    std::set<uint32_t> asked_;
    std::map<uint32_t, uint64_t> first_;
    std::vector<uint32_t> list_;
    uint64_t next_ = 0;
};
std::string wantList(const std::vector<uint32_t>& items);  // one code a line, as the picture maker reads them

}  // namespace dp
