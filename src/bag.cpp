#include "bag.h"

#include <windows.h>
#include <algorithm>
#include <cstring>

#include "main.h"
#include "natives.h"

namespace dp::bag {
namespace {
#include "data/guns.inc"
#include "data/items.inc"
#include "data/slots.inc"

constexpr uint64_t kGet = 0x3B546F7668FF1710ull, kChild = 0xD4C7C4BB3265B7A0ull, kFind = 0xE7A37576779202C1ull, kHowMany = 0x0368842118780FA2ull;
constexpr uint32_t kCharacter = 0x4F31C2D3u, kSlotOf[2] = {0xD07C7F8Du, 0xDEA71BFAu}, kWardrobe = 0x350BCC77u, kWardrobeSlot = 0x3DABBFA7u, kLocker = 0x7A2BBA25u,
                   kGuns = 0x7A78C04Du, kThrown_ = 0x1D2757A5u, kStored = 0xB0D77466u, kPockets = 0xDFB35A06u, kTools = 0xC4DE1C03u,
                   kMale = 0x28B9713Fu, kFemale = 0xF31883A7u, kCash = 0x7C407083u, kUnarmed = 0x5595784Fu, kThemes = 0x2D09B655u;

struct Record {
    alignas(16) uint8_t b[256] = {};
    uint32_t at(int o) const { uint32_t v; memcpy(&v, b + o, 4); return v; }
    uint32_t item() const { return at(0x10); }
    uint32_t slot() const { return at(0x24); }
    bool on() const { return b[0x28] != 0; }
    int count() const { return int(at(0x30)); }
    uint32_t kids() const { return std::min(at(0x38), 4096u); }
    bool parent() const { return at(0x14) | at(0x18) | at(0x1C) | at(0x20); }
    void guid(uint64_t* g) const { memcpy(g, b, 16); }
};
bool record(int inv, const uint64_t* guid, Record* r) {
    alignas(16) uint64_t g[2] = {guid[0], guid[1]};
    return vh::invoke<BOOL>(kGet, inv, g, r->b, FALSE) != FALSE;
}
bool child(int inv, const uint64_t* guid, uint32_t i, Record* r) {
    alignas(16) uint64_t g[2] = {guid[0], guid[1]};
    return vh::invoke<BOOL>(kChild, inv, g, int(i), r->b) != FALSE;
}
void parts(int inv, const Record& of, int depth, std::vector<Part>* out) {
    uint64_t g[2];
    of.guid(g);
    for (uint32_t i = 0, n = std::min(of.kids(), 128u); i < n && out->size() < 256; ++i) {
        Record k;
        if (!child(inv, g, i, &k)) continue;
        Part p{k.item(), k.slot(), k.on(), {}};
        k.guid(p.guid);
        out->push_back(p);
        if (depth < 2 && k.kids()) parts(inv, k, depth + 1, out);
    }
}
int weaponGroup(uint32_t item, uint32_t slot) {
    if (slot == kThrown_) return kThrown;
    if (!WEAPON::IS_WEAPON_VALID(item)) return kGear;
    const uint32_t g = WEAPON::GET_WEAPONTYPE_GROUP(item);
    static constexpr struct { const char* name; int is; } kNames[] = {
        {"GROUP_PISTOL", kPistols}, {"GROUP_REVOLVER", kPistols}, {"GROUP_SMG", kSmgs}, {"GROUP_RIFLE", kRifles}, {"GROUP_REPEATER", kRifles}, {"GROUP_SHOTGUN", kShotguns},
        {"GROUP_SNIPER", kSnipers}, {"GROUP_MG", kHeavy}, {"GROUP_HEAVY", kHeavy}, {"GROUP_LAUNCHER", kHeavy}, {"GROUP_RPG", kHeavy}, {"GROUP_GRENADELAUNCHER", kHeavy},
        {"GROUP_MELEE", kMelee}, {"GROUP_KNIFE", kMelee}, {"GROUP_THROWN", kThrown}, {"GROUP_BOW", kHeavy}};
    for (const auto& n : kNames) if (g == util::joaat(n.name)) return n.is;
    return kGear;
}
void readLocker(int inv, const Ped& me, bool mine, const uint64_t* locker, uint32_t n, Person* p) {
    for (uint32_t i = 0; i < std::min(n, 1024u); ++i) {
        Record r;
        if (!child(inv, locker, i, &r) || r.item() == kUnarmed) continue;
        const uint32_t slot = r.slot();
        if (slot != kGuns && slot != kThrown_ && slot != kStored) continue;
        Weapon w;
        w.gun.item = r.item();
        w.gun.kind = game_::kindOf(r.item());
        r.guid(w.gun.guid);
        w.group = weaponGroup(r.item(), slot);
        w.stored = slot == kStored;
        w.gun.carried = mine && !w.stored && game_::carries(me, r.item());
        parts(inv, r, 0, &w.parts);
        const auto same = std::find_if(p->weapons.begin(), p->weapons.end(), [&](const Weapon& x) { return x.gun.item == w.gun.item; });
        if (same == p->weapons.end()) p->weapons.push_back(std::move(w));
        else if (same->stored && !w.stored) *same = std::move(w);  // one card for a gun; the one within reach counts
    }
}
void readWardrobe(int inv, const uint64_t* wardrobe, uint32_t n, Person* p) {
    for (uint32_t i = 0; i < n; ++i) {
        Record r;
        if (!child(inv, wardrobe, i, &r)) continue;
        if (r.item() == kMale || r.item() == kFemale || r.slot() == kThemes || keptSlot(r.slot())) continue;
        game_::Garment g{r.item(), r.slot(), r.on(), {}};
        r.guid(g.guid);
        p->clothes.push_back(g);
    }
}
}  // namespace

bool read(const Ped& me, int who, Bag* out) {
    *out = {};
    const int inv = vh::invoke<int>(0x5C09919CEC2DCB5Dull, me);
    if (inv == -1 || who < 0) return false;
    alignas(16) uint64_t zero[4] = {}, g[4] = {};
    if (!vh::invoke<BOOL>(kFind, inv, zero, kWardrobe, kWardrobeSlot, g)) return false;
    Record r;
    for (int up = 0; up < 8 && record(inv, g, &r) && r.parent(); ++up) memcpy(g, r.b + 0x14, 16);
    if (!record(inv, g, &r)) return false;
    out->inventory = inv;
    for (uint32_t i = 0, n = std::min(r.kids(), 256u); i < n; ++i) {
        Record c;
        if (!child(inv, g, i, &c) || c.item() != kCharacter) continue;
        const int is = c.slot() == kSlotOf[0] ? 0 : c.slot() == kSlotOf[1] ? 1 : -1;
        if (is < 0) continue;
        Person& p = out->who[is];
        p.there = true;
        c.guid(p.node);
        for (uint32_t k = 0, m = std::min(c.kids(), 512u); k < m; ++k) {
            Record e;
            if (!child(inv, p.node, k, &e)) continue;
            uint64_t eg[2];
            e.guid(eg);
            if (e.item() == kWardrobe) readWardrobe(inv, eg, e.kids(), &p);
            else if (e.item() == kLocker) readLocker(inv, me, is == who, eg, e.kids(), &p);
            else if ((e.slot() == kPockets || e.slot() == kTools) && e.item() != kCash && e.count() > 0) {
                Thing t{e.item(), e.count(), {}, e.slot() == kPockets};
                e.guid(t.guid);
                p.things.push_back(t);
            }
        }
    }
    out->cash = vh::invoke<long long>(kHowMany, inv, kCash, FALSE);
    return out->who[who].there;
}
std::vector<Found> collection(const Ped& me) {
    std::vector<Found> v;
    const int inv = vh::invoke<int>(0x5C09919CEC2DCB5Dull, me);
    if (inv == -1) return v;
    for (const auto& c : kCatalog) {
        if (c.group > 8 && c.group != 12) continue;  // the rest is for using, not for collecting
        if (const long long n = vh::invoke<long long>(kHowMany, inv, c.item, FALSE); n > 0) v.push_back({c.item, c.group, int(n)});
    }
    return v;
}
int most(uint32_t item) { return vh::invoke<int>(0x1D895AB517F1AF41ull, int(item), int(kPockets), 0); }
int groupOf(uint32_t item) {
    const auto it = std::lower_bound(std::begin(kCatalog), std::end(kCatalog), item, [](const auto& a, uint32_t v) { return a.item < v; });
    return it != std::end(kCatalog) && it->item == item ? it->group : -1;
}
const char* groupName(int g) {
    static constexpr const char* kNames[] = {"STAKS card", "Treasure", "Magazine or comic", "Book or film", "Note, photo or letter", "Membership", "Valuable", "Story item",
                                             "Food and drink", "Health and boosts", "Tool", "Contraband", "Hunting", "Supplies"};
    return g >= 0 && g < int(std::size(kNames)) ? kNames[g] : "Item";
}
std::vector<Gun> gunsOf(const Person& p) {
    std::vector<Gun> v;
    for (const Weapon& w : p.weapons) if (!w.stored && w.gun.kind != Kind::Other) v.push_back(w.gun);
    return v;
}
const char* partName(uint32_t slot) {
    if (slot == 0x57D30765u) return "Look";
    for (const auto& s : kPartSlots) if (s.slot == slot) return s.name;
    return nullptr;
}
bool numbers(uint32_t gun, Numbers* out) {
    for (const auto& g : kGunNumbers)
        if (g.item == gun) { *out = {g.is, g.clip, g.most, g.fire}; return true; }
    return false;
}
}  // namespace dp::bag
