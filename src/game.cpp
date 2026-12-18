#include "game.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "natives.h"

namespace util {
std::string fmt(const char* f, ...) {
    char b[1024];
    va_list v;
    va_start(v, f);
    vsnprintf(b, sizeof b, f, v);
    va_end(v);
    return b;
}
void log(const char* f, ...) {
    char b[1024];
    va_list v;
    va_start(v, f);
    vsnprintf(b, sizeof b, f, v);
    va_end(v);
    logLine((std::string("[DeepPockets] ") + b).c_str());
}
uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; ++s) {
        h += uint8_t(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    return h + (h << 15);
}
double now() { return double(GetTickCount64()) / 1000.0; }
}  // namespace util
namespace game {
bool exists(const Entity& e) { return e.valid() && ENTITY::DOES_ENTITY_EXIST(e); }
bool nativeOk(uint64_t id) { return nativeExists(id) != FALSE; }
}  // namespace game

namespace {
struct CatCategory { const char* name; int group; const char* male; const char* female; };
struct CatItem { uint32_t id; uint16_t cat; uint16_t name, variant; uint8_t gender, flags; uint16_t parts; };
#include "catalog.inc"
struct WeaponName { uint32_t hash; const char* name; };
#include "weapon_names.inc"

const CatItem* catalog(uint32_t item) {
    static std::vector<const CatItem*> sorted;
    if (sorted.empty()) {
        for (const CatItem& c : kItems) sorted.push_back(&c);
        std::sort(sorted.begin(), sorted.end(), [](auto a, auto b) { return a->id < b->id; });
    }
    const auto it = std::lower_bound(sorted.begin(), sorted.end(), item, [](auto a, uint32_t v) { return a->id < v; });
    return it != sorted.end() && (*it)->id == item ? *it : nullptr;
}

// The clothing categories each kind of garment occupies on the body (Kerosene's table).
struct CatParts { const char* cat; const char* parts; };
const CatParts kParts[] = {
    {"T-Shirts & Tops", "tshirts tanktops"}, {"Shirts", "shirts"}, {"Sweatshirts", "sweatshirts"}, {"Hoodies", "hoodies sweatshirts"},
    {"Jackets & Coats", "jackets coats"}, {"Vests & Gilets", "vests gilets"}, {"Bras & Bikini Tops", "bras"},
    {"Bodysuits & Swimsuits", "swimsuit lingerie"}, {"Dresses & Jumpsuits", "dress"}, {"Coveralls & Unitards", "costume cycling"},
    {"Pants", "pants"}, {"Shorts", "shorts cycling"}, {"Skirts", "skirts"}, {"Bikini Bottoms & Leggings", "undies"}, {"Leggings", "pants cycling"},
    {"Shoes", "shoes boots"}, {"Socks", "socks"}, {"Hats & Caps", "hats"}, {"Helmets", "helmets"}, {"Masks", "masks bandanas wraps"},
    {"Glasses", "shades goggles"}, {"Headphones & Earbuds", "headphones"}, {"Necklaces & Chains", "necklaces neckwear"},
    {"Watches", "watches"}, {"Bracelets", "bracelets"}, {"Rings", "rings"}, {"Gloves", "gloves"},
    {"Bags", "backpacks handbags dufflebags bagstraps slings"}, {"Body Armor", "armortorso armorarm armorleg"},
    {"Piercings & Earrings", "piercings"},
};
void partsOf(uint32_t item, std::vector<uint32_t>* out) {
    const CatItem* c = catalog(item);
    if (!c) return;
    for (const CatParts& k : kParts) {
        if (strcmp(k.cat, kCats[c->parts].name) != 0) continue;
        std::string w;
        for (const char* s = k.parts;; ++s) {
            if (*s && *s != ' ') { w += *s; continue; }
            for (const char* pre : {"", "alt", "proxy"}) out->push_back(util::joaat((pre + w).c_str()));
            w.clear();
            if (!*s) break;
        }
    }
}
constexpr uint32_t kUnarmed = 0x5595784Fu, kJason = 0x072B3FF4u, kLucia = 0xD058819Fu;
constexpr int kStowed[] = {2, 3, 7, 8, 9, 10};  // pistols, bow, long guns
}  // namespace

namespace dp::game_ {
Ped me() { return vh::invoke<Ped>(0x6471F11FF69D8A77ull); }
int who(const Ped& p) {
    for (int i = 0; i < 2; ++i) {
        const Entity c = PERSCHAR::VI_GET_PERSISTENT_CHARACTER(i ? kLucia : kJason);
        if (c.valid() && PERSCHAR::_GET_PERSCHAR_PED_INDEX(c) == p) return i;
    }
    return -1;
}
bool there(const Ped& p) { return ::game::exists(p); }
Ped other(int who) {
    if (who < 0) return {};
    const Entity c = PERSCHAR::VI_GET_PERSISTENT_CHARACTER(who ? kLucia : kJason);
    if (!c.valid()) return {};
    const Ped p = PERSCHAR::_GET_PERSCHAR_PED_INDEX(c), m = me();
    if (!::game::exists(p) || p == m || ENTITY::IS_ENTITY_DEAD(p) || PED::IS_PED_IN_ANY_VEHICLE(p, TRUE, FALSE, FALSE)) return {};
    const Vector3 a = ENTITY::GET_ENTITY_COORDS(p, TRUE), b = ENTITY::GET_ENTITY_COORDS(m, TRUE);
    const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz < 25.0f * 25.0f ? p : Ped{};
}
bool fit(const Ped& p) {
    return ::game::exists(p) && !ENTITY::IS_ENTITY_DEAD(p) && !PED::IS_PED_RAGDOLL(p) &&  // in the water too: the quick row
           !PLAYER::IS_PLAYER_BEING_ARRESTED_C7F3();
}

std::string whyNot(const Ped& p) {
    if (!::game::exists(p) || ENTITY::IS_ENTITY_DEAD(p)) return "Not now";
    if (PED::IS_PED_SWIMMING(p)) return "Not while swimming";
    if (PLAYER::IS_PLAYER_BEING_ARRESTED_C7F3()) return "Not while being arrested";
    if (PED::IS_PED_RAGDOLL(p)) return "Not while falling";
    return "Not possible right now";
}
const char* danger(const Ped& p, bool quick) {  // the world goes on while the screen holds your controller: never where that can kill you
    if (!::game::exists(p)) return nullptr;
    if (!quick && (PED::IS_PED_SWIMMING(p) || PED::IS_PED_SWIMMING_UNDER_WATER(p))) return "Not while swimming";
    if (PED::IS_PED_FALLING(p) || PED::IS_PED_IN_PARACHUTE_FREE_FALL(p) || PED::GET_PED_PARACHUTE_STATE(p) > 0 || PED::IS_PED_RAGDOLL(p))
        return "Not while falling";
    if (!quick && (PED::IS_PED_CLIMBING(p) || PED::_IS_PED_CLIMBING_LADDER(p))) return "Not while climbing";
    if (PED::IS_PED_IN_ANY_VEHICLE(p, FALSE, FALSE, FALSE) && ENTITY::GET_ENTITY_SPEED(p) > 2.0f) return "Not while moving: stop first";
    return nullptr;
}
bool busy(const Ped& p) {
    const int player = vh::invoke<int>(0xBE0F39BFDF49C015ull);
    return !::game::exists(p) || vh::invoke<BOOL>(0x7736AFC7CCE82124ull, p, TRUE)  // dead or dying
           || vh::invoke<BOOL>(0x5729033625EDA6F2ull)                              // a cutscene
           || PLAYER::IS_PLAYER_BEING_ARRESTED_C7F3() || vh::invoke<BOOL>(0x9C3A7C8B37E7C516ull, player, TRUE)
           || vh::invoke<BOOL>(0x20D007B80AB8D37Full)                              // the screen is black
           || vh::invoke<BOOL>(0x6F9A64F38E2B40A7ull)                              // a loading screen
           || vh::invoke<BOOL>(0xAD6886E212DF34E0ull);                             // switching to the other one
}

bool carries(const Ped& p, uint32_t gun) { return gun && WEAPON::IS_PED_CARRYING_WEAPON(p, gun); }
uint32_t stowedGun(const Ped& p) {
    static std::vector<uint32_t> all;  // long guns first, then handguns
    if (all.empty())
        for (const char* g : {"GROUP_RIFLE", "GROUP_REPEATER", "GROUP_SHOTGUN", "GROUP_SNIPER", "GROUP_MG", "GROUP_SMG", "GROUP_PISTOL", "GROUP_REVOLVER"})
            for (const WeaponName& w : kWeaponTable)
                if (WEAPON::IS_WEAPON_VALID(w.hash) && WEAPON::GET_WEAPONTYPE_GROUP(w.hash) == util::joaat(g)) all.push_back(w.hash);
    for (uint32_t h : all)
        if (carries(p, h)) return h;
    return 0;
}
uint32_t inHand(const Ped& p) {
    alignas(16) uint64_t o[2] = {};
    vh::invoke<uint64_t>(0x465FE2ABC5781BB4ull, p, o, 0, FALSE);
    return uint32_t(o[0]) == kUnarmed ? 0 : uint32_t(o[0]);
}
void take(const Ped& p, uint32_t gun) { vh::invoke<void>(0xAB6883F352096D4Dull, p, gun ? gun : kUnarmed, TRUE, 0, FALSE, FALSE, 0); }
void showStowed(const Ped& p, bool shown) {
    for (int i : kStowed) vh::invoke<void>(0xA3F368F3981DE533ull, p, i, shown ? TRUE : FALSE);
}

// Long and short as the game counts them for the places on your body. Knives, grenades and tools: neither.
Kind kindOf(uint32_t item) {
    static std::vector<std::pair<uint32_t, Kind>> known;
    for (const auto& k : known) if (k.first == item) return k.second;
    Kind is = Kind::Other;
    if (item != kUnarmed && WEAPON::IS_WEAPON_VALID(item)) {
        const uint32_t group = WEAPON::GET_WEAPONTYPE_GROUP(item);
        for (const char* g : {"GROUP_RIFLE", "GROUP_REPEATER", "GROUP_SHOTGUN", "GROUP_SNIPER", "GROUP_MG", "GROUP_SMG"}) if (group == util::joaat(g)) is = Kind::Long;
        for (const char* g : {"GROUP_PISTOL", "GROUP_REVOLVER"}) if (group == util::joaat(g)) is = Kind::Short;
    }
    known.push_back({item, is});
    return is;
}

// ---- Clothes -------------------------------------------------------------------------------------------------
static bool record(uint64_t native, int inv, const uint64_t* guid, int index, uint8_t* out) {
    alignas(16) uint64_t g[2] = {guid[0], guid[1]};
    memset(out, 0, 128);
    return native == 0x3B546F7668FF1710ull ? vh::invoke<BOOL>(native, inv, g, out, FALSE) != FALSE
                                           : vh::invoke<BOOL>(native, inv, g, index, out) != FALSE;
}
static uint32_t at(const uint8_t* b, int o) { uint32_t v; memcpy(&v, b + o, 4); return v; }

namespace {
constexpr uint64_t kGet = 0x3B546F7668FF1710ull, kChild = 0xD4C7C4BB3265B7A0ull, kFind = 0xE7A37576779202C1ull;
}
// What one of the two owns: the wardrobe, and (when asked for) the guns beside it.
static std::vector<Garment> belongings(const Ped& p, int who, std::vector<Gun>* guns) {
    constexpr uint32_t kCharacter = 0x4F31C2D3u, kWardrobe = 0x350BCC77u, kSlot = 0x3DABBFA7u, kMale = 0x28B9713Fu, kFemale = 0xF31883A7u,
                       kWeapons = 0x7A2BBA25u, kGunSlot = 0x7A78C04Du;
    std::vector<Garment> v;
    const int inv = vh::invoke<int>(0x5C09919CEC2DCB5Dull, p);
    if (inv == -1 || who < 0) return v;
    alignas(16) uint64_t zero[4] = {}, g[4] = {};
    alignas(16) uint8_t r[128], c[128], w[128], e[128];
    if (!vh::invoke<BOOL>(kFind, inv, zero, kWardrobe, kSlot, g)) return v;
    for (int up = 0; up < 8 && record(kGet, inv, g, 0, r) && (at(r, 0x14) | at(r, 0x18) | at(r, 0x1C) | at(r, 0x20)); ++up) memcpy(g, r + 0x14, 16);
    if (!record(kGet, inv, g, 0, r)) return v;
    for (uint32_t i = 0, n = std::min(at(r, 0x38), 64u); i < n; ++i) {
        if (!record(kChild, inv, g, int(i), c) || at(c, 0x10) != kCharacter) continue;
        uint64_t cg[2];
        memcpy(cg, c, 16);
        for (uint32_t j = 0, m = std::min(at(c, 0x38), 256u); j < m; ++j) {
            if (!record(kChild, inv, cg, int(j), w) || at(w, 0x10) != kWardrobe) continue;
            uint64_t wg[2];
            memcpy(wg, w, 16);
            std::vector<Garment> mine;
            int body = -1;
            for (uint32_t k = 0, t = std::min(at(w, 0x38), 8192u); k < t; ++k) {
                if (!record(kChild, inv, wg, int(k), e)) continue;
                Garment x{at(e, 0x10), at(e, 0x24), e[0x28] != 0, {}};
                memcpy(x.guid, e, 16);
                if (x.item == kMale) body = 0;
                else if (x.item == kFemale) body = 1;
                else mine.push_back(x);
            }
            if (body != who) continue;
            for (uint32_t k = 0; guns && k < m; ++k) {
                if (!record(kChild, inv, cg, int(k), w) || at(w, 0x10) != kWeapons) continue;
                memcpy(wg, w, 16);
                for (uint32_t q = 0, t = std::min(at(w, 0x38), 1024u); q < t; ++q) {
                    if (!record(kChild, inv, wg, int(q), e) || at(e, 0x24) != kGunSlot) continue;
                    Gun x{at(e, 0x10), kindOf(at(e, 0x10)), false, {}};
                    if (x.kind == Kind::Other) continue;
                    memcpy(x.guid, e, 16);
                    x.carried = carries(p, x.item);
                    guns->push_back(x);
                }
            }
            return mine;
        }
    }
    return v;
}
std::vector<Garment> wardrobe(const Ped& p, int who) { return belongings(p, who, nullptr); }
std::vector<Gun> arsenal(const Ped& p, int who) {
    std::vector<Gun> v;
    belongings(p, who, &v);
    return v;
}

// A gun that comes along for your back still jumps into your hand, up to a second and a half later, when the one before
// it has been drawn; with a handgun out, your hands end up empty instead. Then the right one goes back: once, so it
// never argues with you.
struct Late { std::vector<uint32_t> others; uint32_t hand = 0; uint64_t until = 0; bool had = false; } g_late;  // had: the right one was out
void rightHand(const Ped& p) {
    if (g_late.others.empty()) return;
    if (GetTickCount64() > g_late.until) { g_late = {}; return; }
    const uint32_t h = inHand(p);
    if (h == g_late.hand) g_late.had = true;
    const bool other = std::find(g_late.others.begin(), g_late.others.end(), h) != g_late.others.end();
    if (!other && !(g_late.hand && !h && g_late.had)) return;
    take(p, g_late.hand);
    g_late = {};
}
void draw(const Ped& p, uint32_t gun) { g_late = {}; take(p, gun); }
bool isGun(uint32_t item) { return item && kindOf(item) != Kind::Other; }
bool changeGuns(const Ped& p, int who, const Loadout& want, std::string* why) {
    g_late = {};
    if (!want.setsGuns) return true;
    const GunChange c = gunChange(arsenal(p, who), want);
    if (!c.put.empty() || !c.take.empty()) {
        // The list the trunk hands the game: what goes away, what comes out, and which of them into your hand.
        // The game reads it a little later too, so it stays: the last few lists are kept, each one used again in turn.
        struct Entry { uint64_t head; int32_t inventory; uint8_t guid[16]; int32_t way; uint8_t hand, rest[15]; };
        static_assert(sizeof(Entry) == 0x30 && offsetof(Entry, guid) == 0x0C && offsetof(Entry, way) == 0x1C && offsetof(Entry, hand) == 0x20);
        struct List { uint64_t head; uint32_t count, room, stride, one; uint64_t spare[2]; Entry* at[16]; Entry entries[16]; };
        static_assert(offsetof(List, count) == 8 && offsetof(List, stride) == 0x10 && offsetof(List, at) == 0x28);
        static List lists[8];
        static int turn = 0;
        List& l = lists[turn++ % 8];
        memset(&l, 0, sizeof l);
        l.stride = 8;
        l.one = 1;
        const int inv = vh::invoke<int>(0x5C09919CEC2DCB5Dull, p);
        const auto add = [&](const Gun& g, int way, bool hand) {
            if (l.count >= 16) return;
            Entry& e = l.entries[l.count];
            e.inventory = inv;
            memcpy(e.guid, g.guid, 16);
            e.way = way;
            e.hand = hand;
            l.at[l.count++] = &e;
        };
        for (const Gun& g : c.put) add(g, 1, false);
        for (const Gun& g : c.take) add(g, 2, g.item == c.hand);
        l.room = l.count;
        if (inv == -1 || !vh::invoke<BOOL>(0xFC28595CA0088AF6ull, p, Entity{}, reinterpret_cast<Any>(&l))) {
            *why = "the game didn't take the guns";
            return false;
        }
        bool settled = false;
        for (int i = 0; i < 40 && !settled; ++i) {
            WAIT(50);
            if (!::game::exists(p)) { *why = "you changed body"; return false; }
            settled = std::all_of(c.put.begin(), c.put.end(), [&](const Gun& g) { return !carries(p, g.item); }) &&
                      std::all_of(c.take.begin(), c.take.end(), [&](const Gun& g) { return carries(p, g.item); });
        }
        if (!settled) { *why = "not every gun came along"; return false; }
    }
    if (inHand(p) != c.hand) take(p, c.hand);
    for (const Gun& g : c.take) if (g.item != c.hand) g_late.others.push_back(g.item);
    g_late.hand = c.hand;
    g_late.until = GetTickCount64() + 3000;
    return true;
}
const char* kindName(uint32_t item) {
    const CatItem* c = catalog(item);
    return c ? kCats[c->cat].name : "Other";
}
std::vector<Piece> pieces(const std::vector<Garment>& g) {
    std::vector<Piece> v;
    for (const Garment& x : g) v.push_back({x.item, x.slot, x.worn});
    return v;
}

static bool changeOnce(const Ped& p, int who, const Change& c, std::string* why) {
    if (c.off.empty() && c.on.empty()) return true;
    if (!metaped::canDress(why)) return false;  // before anything changes: never a record that says one thing and a body that shows another
    const int inv = vh::invoke<int>(0x5C09919CEC2DCB5Dull, p);
    const auto flag = [&](const std::vector<uint32_t>& items, bool on) {
        const std::vector<Garment> now = wardrobe(p, who);
        for (uint32_t h : items)
            for (const Garment& g : now)
                if (g.item == h && g.worn != on) {
                    alignas(16) uint64_t id[4] = {g.guid[0], g.guid[1], 0, 0};
                    vh::invoke<int>(0x7AD89F2F8CBCEE1Dull, inv, id, on ? TRUE : FALSE, 0u);
                    break;
                }
    };
    // What comes off because a new piece takes its slot counts as off too.
    const std::vector<Garment> before = wardrobe(p, who);
    flag(c.off, false);
    if (!c.off.empty() && !c.on.empty()) WAIT(300);  // or the game still counts them when it judges the new ones
    flag(c.on, true);
    const uint64_t start = GetTickCount64();
    std::vector<Garment> after;
    bool settled = false;
    for (int i = 0; i < 30 && !settled; ++i) {
        WAIT(50);
        after = wardrobe(p, who);
        settled = std::all_of(after.begin(), after.end(), [&](const Garment& g) {
            const bool on = std::find(c.on.begin(), c.on.end(), g.item) != c.on.end();
            const bool off = std::find(c.off.begin(), c.off.end(), g.item) != c.off.end();
            return (!on || g.worn) && (!off || g.worn == false);
        });
    }
    std::vector<uint32_t> parts, here, gone, pieces;
    for (const Garment& b : before)
        for (const Garment& a : after)
            if (a.item == b.item && b.worn && !a.worn) partsOf(a.item, &parts);
    if (metaped::read(p, &here, why)) {
        for (uint32_t h : parts)
            if (std::find(here.begin(), here.end(), h) != here.end() && std::find(gone.begin(), gone.end(), h) == gone.end()) gone.push_back(h);
        if (!gone.empty() && !metaped::remove(p, gone, why)) return false;
        if (!gone.empty()) WAIT(0);
    }
    vh::invoke<void>(0x12E2F421D207632Dull, who ? kLucia : kJason, 0u);  // or the old outfit wins the next time the game dresses them
    for (const Garment& a : after) if (a.worn) pieces.push_back(a.item);
    if (pieces.empty() || (c.on.empty() && !gone.empty())) return settled;  // only something taken off: it's off
    std::vector<metaped::Component> was, now;
    metaped::look(p, &was, nullptr);
    if (!metaped::dress(p, pieces, why)) return false;
    for (int i = 0; i < 25; ++i) {
        WAIT(100);
        if (!::game::exists(p)) { *why = "you changed body"; return false; }
        if (metaped::look(p, &now, nullptr) && metaped::differs(was, now)) break;
        if (i == 24) { *why = "the game dressed nothing"; return false; }
    }
    if (c.on.empty()) return settled;
    while (GetTickCount64() - start < 1200) WAIT(50);  // a piece the game doesn't allow with the rest goes on for a moment, and off again
    for (const Garment& g : wardrobe(p, who))
        if (g.worn && std::find(c.on.begin(), c.on.end(), g.item) != c.on.end()) return settled;
    *why = "the game doesn't allow that with the rest you wear";
    return false;
}
// Pieces on and others off in one go: a moment later the game brings back all that came off. So first what goes on, with
// what it takes the place of (and a mask: some pieces can't go on over it), then off with the rest.
static bool changeAll(const Ped& p, int who, const Change& c, std::string* why) {
    if (c.on.empty() || c.off.empty()) return changeOnce(p, who, c, why);
    const std::vector<Garment> all = wardrobe(p, who);
    // A hoodie and the shirt of another outfit can refuse each other, a dress and trousers too: the whole body goes as one.
    const auto layer = [&](uint32_t item) {
        for (const Garment& g : all) if (g.item == item) return zoneOf(g.slot) ? 1u : layerOf(g.slot);
        return 0u;
    };
    Change first{{}, c.on};
    for (uint32_t x : c.off)
        if (layer(x) == 0x31EF8D0Cu || std::any_of(c.on.begin(), c.on.end(), [&](uint32_t y) { return layer(y) == layer(x); })) first.off.push_back(x);
    bool ok = changeOnce(p, who, first, why);
    for (int i = 0; i < 2; ++i) {
        if (!::game::exists(p)) return false;
        Change rest;
        for (const Garment& g : wardrobe(p, who))
            if (g.worn && std::find(c.off.begin(), c.off.end(), g.item) != c.off.end()) rest.off.push_back(g.item);
        if (rest.empty()) return ok;
        ok = changeOnce(p, who, rest, why) && ok;
        WAIT(300);  // long enough to see one come back
    }
    return ok;
}
// The game keeps the outfit of each of the two apart from the worn flags, and dresses them from it after a load. Its own
// wardrobe stores it like this, step by step (seen in game): the ped's outfit in a list, less what belongs to the moment.
void remember(const Ped& p, int who) {
    if (who < 0 || !::game::exists(p)) return;
    const uint32_t me = who ? kLucia : kJason;
    const uint32_t name = vh::invoke<uint32_t>(0x191BF9A5317725A0ull, me, 0);
    const int list = vh::invoke<int>(0xF3C87E2F9F2FF6B1ull);
    if (!list) return;
    bool ok = name && vh::invoke<BOOL>(0xB50C7619AE6B8700ull, p, list) != FALSE;
    if (ok) {
        for (uint32_t tag : {0xBCC9A791u, 0x25584DB6u}) vh::invoke<int>(0xE046A2B252AF148Full, list, tag);
        ok = vh::invoke<BOOL>(0xFE3B247C095DE5E5ull, me, list, name) != FALSE;
    }
    vh::invoke<void>(0x8D7FC24751107432ull, list);
    if (!ok) util::log("clothes: the game didn't store the outfit %08X", name);
}
bool change(const Ped& p, int who, const Change& c, std::string* why) {
    const bool ok = changeAll(p, who, c, why);
    remember(p, who);
    return ok;
}
}  // namespace dp::game_
