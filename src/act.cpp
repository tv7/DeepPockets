#include "act.h"

#include <windows.h>
#include <algorithm>
#include <cstring>

#include "db.h"
#include "kerosene.h"
#include "main.h"
#include "natives.h"

namespace dp::act {
namespace {
// The game knows its own little requests by a number behind their first field. These are the two the pockets use.
struct Stamp { uint64_t zero[2]; uint64_t is; uint64_t more; };
Stamp g_useStamp{{0, 0}, 0x5C1D1191FBC36CF7ull, 0}, g_moveStamp{{0, 0}, 0x9D558BEDBAF47087ull, 0};
struct Spend { Stamp* stamp; uint32_t why, zero, how, item; uint8_t guid[16]; int32_t count; uint32_t rest[5]; };
static_assert(sizeof(Spend) == 0x40 && offsetof(Spend, item) == 0x14 && offsetof(Spend, guid) == 0x18 && offsetof(Spend, count) == 0x28);
struct Move { Stamp* stamp; uint32_t zero[3]; uint8_t guid[16], to[16]; uint32_t slot; int32_t count; uint32_t rest[9]; };
static_assert(offsetof(Move, guid) == 0x14 && offsetof(Move, to) == 0x24 && offsetof(Move, slot) == 0x34 && offsetof(Move, count) == 0x38);
constexpr uint64_t kCanStart = 0x09D93418D2E643B2ull, kStart = 0xABA16E88DDC31078ull, kSpend = 0x57630A15EAAA0AC4ull, kMove = 0x6B17F62D4AAF7658ull,
                   kFlag = 0x7AD89F2F8CBCEE1Dull, kGet = 0x3B546F7668FF1710ull;
constexpr uint32_t kPockets = 0xDFB35A06u;

int inventory(const Ped& p) { return vh::invoke<int>(0x5C09919CEC2DCB5Dull, p); }
int countOf(int inv, const uint64_t* guid) {  // in this stack; 0 when it's gone
    alignas(16) uint64_t g[2] = {guid[0], guid[1]};
    alignas(16) uint8_t b[256] = {};
    if (!vh::invoke<BOOL>(kGet, inv, g, b, FALSE)) return 0;
    int n;
    memcpy(&n, b + 0x30, 4);
    return n;
}
bool comesTo(int inv, const uint64_t* guid, int n) {
    for (int i = 0; i < 30; ++i) {
        if (countOf(inv, guid) == n) return true;
        WAIT(50);
    }
    return false;
}
}  // namespace

std::string spend(const Ped& p, const bag::Thing& t, int n) {
    const int inv = inventory(p), had = countOf(inv, t.guid);
    if (inv == -1 || had < n || n < 1) return "You have none left";
    alignas(16) Spend s{};
    s.stamp = &g_useStamp;
    s.why = 0x518E5C1Cu;
    s.how = 0xA20ABAC2u;
    s.item = t.item;
    memcpy(s.guid, t.guid, 16);
    s.count = n;
    vh::invoke<int>(kSpend, inv, &s);
    return comesTo(inv, t.guid, had - n) ? "" : "The game kept it";
}
std::string use(const Ped& p, const bag::Thing& t) {
    const db::Use u = db::use(t.item);
    if (!u.action) return "There is nothing to do with it here";
    struct alignas(16) Start { uint32_t item, zero, none, action, pad[2]; uint64_t model; uint32_t more[3]; float speed; uint32_t end[2]; uint32_t a, b, c; uint32_t rest[47]; } s{};
    static_assert(offsetof(Start, model) == 24 && offsetof(Start, speed) == 44 && offsetof(Start, a) == 56);
    s.item = t.item;
    s.none = 0xFFFFFFFFu;
    s.action = u.action;
    s.model = u.model;
    s.speed = -1;
    s.a = 0x01000000u;
    s.b = 0x00010001u;
    s.c = 1;
    if (!vh::invoke<BOOL>(kCanStart, p, &s)) return "Not possible right now";
    if (!vh::invoke<BOOL>(kStart, p, &s)) return "Not possible right now";
    return spend(p, t, 1);
}
std::string give(const Ped& p, const bag::Thing& t, int n, const uint64_t to[2]) {
    const int inv = inventory(p), had = countOf(inv, t.guid);
    if (inv == -1 || had < n || n < 1) return "There are none left";
    alignas(16) Move m{};
    m.stamp = &g_moveStamp;
    memcpy(m.guid, t.guid, 16);
    memcpy(m.to, to, 16);
    m.slot = kPockets;
    m.count = n;
    vh::invoke<int>(kMove, inv, &m);
    return comesTo(inv, t.guid, had - n) ? "" : "No room for more";
}
std::string fit(const Ped& p, uint32_t gun, const uint64_t part[2], bool on) {
    const int inv = inventory(p);
    alignas(16) uint64_t g[4] = {part[0], part[1], 0, 0};
    alignas(16) uint8_t b[256];
    vh::invoke<int>(kFlag, inv, g, on ? TRUE : FALSE, 0u);
    bool done = false;
    for (int i = 0; i < 20 && !done; ++i) {
        WAIT(50);
        memset(b, 0, sizeof b);
        done = vh::invoke<BOOL>(kGet, inv, g, b, FALSE) && (b[0x28] != 0) == on;
    }
    if (!done) return "It doesn't fit";
    if (game_::inHand(p) == gun) {  // put away and out again: the game builds a gun when you take it
        game_::draw(p, 0);
        WAIT(0);
        WAIT(0);
        game_::draw(p, gun);
    }
    return "";
}
std::string wear(const Ped& p, int who, const std::vector<uint32_t>& clothes) {
    std::string why;
    const uint32_t hand = game_::inHand(p);
    const auto owned = game_::pieces(game_::wardrobe(p, who));
    std::vector<uint32_t> want;  // sold since: left out
    for (uint32_t c : clothes)
        if (std::any_of(owned.begin(), owned.end(), [&](const Piece& x) { return x.item == c; })) want.push_back(c);
    if (want.empty()) return "";
    const bool ok = game_::change(p, who, changeTo(owned, want), &why);
    if (hand && !game_::inHand(p) && game_::carries(p, hand)) game_::take(p, hand);  // dressing can cost you your grip
    if (!ok) util::log("clothes: %s", why.c_str());
    if (ok) return "";
    std::string left;  // which ones it refused
    int n = 0;
    for (const auto& g : game_::wardrobe(p, who))
        if (!g.worn && std::find(want.begin(), want.end(), g.item) != want.end() && !n++) left = db::of(g.item).name;
    if (!n) return "";
    return n == 1 ? left + " doesn't go with the rest" : std::to_string(n) + " pieces don't go with the rest";
}
std::vector<uint32_t> look(const Ped& p) {
    std::vector<metaped::Worn> v;
    std::vector<uint32_t> is;
    if (metaped::worn(p, &v))
        for (const auto& w : v) if (w.item && metaped::listable(w.cat) && !metaped::hair(w.cat)) is.push_back(w.item);
    return is;
}
std::string dressAs(const Ped& p, int who, const std::vector<uint32_t>& look) {
    std::string why;
    std::vector<metaped::Component> was, now;
    Change off;
    for (const Piece& x : game_::pieces(game_::wardrobe(p, who))) if (x.worn) off.off.push_back(x.item);
    if (!off.empty() && !game_::change(p, who, off, &why)) util::log("clothes: %s", why.c_str());
    metaped::look(p, &was, nullptr);
    if (!metaped::dress(p, look, &why)) return "The game doesn't bring that outfit back";
    for (int i = 0; i < 25; ++i) {
        WAIT(100);
        if (metaped::look(p, &now, nullptr) && metaped::differs(was, now)) { game_::remember(p, who); return ""; }
    }
    return "The game doesn't bring that outfit back";
}
std::string wearOne(const Ped& p, int who, uint32_t item) {
    std::string why;
    const uint32_t hand = game_::inHand(p);
    const auto owned = game_::pieces(game_::wardrobe(p, who));
    bool ok = game_::change(p, who, toggle(owned, item), &why);
    if (!ok)
        if (const Change c = withoutMask(game_::pieces(game_::wardrobe(p, who)), item); !c.empty()) ok = game_::change(p, who, c, &why);
    if (!ok)
        if (const Change c = withoutOther(game_::pieces(game_::wardrobe(p, who)), item); !c.empty()) {
            std::vector<uint32_t> had;
            for (const Piece& x : owned) if (x.worn) had.push_back(x.item);
            ok = game_::change(p, who, c, &why);
            std::string none;
            if (!ok) game_::change(p, who, changeTo(game_::pieces(game_::wardrobe(p, who)), had), &none);
        }
    if (hand && !game_::inHand(p) && game_::carries(p, hand)) game_::take(p, hand);
    if (!ok) util::log("clothes: %s", why.c_str());
    return ok ? "" : "It doesn't go with the rest you wear";
}
std::string guns(const Ped& p, int who, const Loadout& l) {
    std::string why;
    if (game_::changeGuns(p, who, l, &why)) return "";
    util::log("guns: %s", why.c_str());
    return "Not every gun came along";
}
}  // namespace dp::act
