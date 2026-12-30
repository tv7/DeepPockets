#include "ui.h"

#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>

#include "act.h"
#include "art.h"
#include "bag.h"
#include "cam.h"
#include "db.h"
#include "game.h"
#include "hide.h"
#include "main.h"
#include "mouse.h"
#include "natives.h"
#include "photos.h"
#include "gipad.h"
#include "padblock.h"
#include "steady.h"

using namespace dp;

namespace ui {
namespace {
constexpr uint32_t kWhite = 0xFFFFFFFF, kSoft = 0xC3CBD7FF, kInk = 0x141824FF, kPanel = 0x111520D0, kFoot = 0x111520D8, kTile = 0xB4BFCE84, kTileLit = 0xCBD4E0A8,
                   kTeal = 0x2FE0C0FF, kPink = 0xFF9ECBFF, kGold = 0xFFC24AFF, kBad = 0xFF8FA3FF, kRow = 0xFFFFFF1C, kDim = 0x0B0F1AC4;
#define LEFT "\xE2\x97\x80"
#define RIGHT "\xE2\x96\xB6"
namespace pic {  // the game's own white pictures
constexpr uint64_t gun = 0xE5ADBD2BBBC532C0ull, shirt = 0xC79DCD9C12993D2Eull, box = 0x22480BB6A7BDDBA3ull, set = 0x3020A27BD9EC60D5ull, cards = 0x1EBB166D4B02A5FBull, find = 0x5FEF1DFE37BD23DEull,
                   star = 0x4251C4699AF180FFull, me = 0x2592451A9FBC1095ull, lock = 0xEEF38A9E26B2C444ull, gear = 0x1A7D3AF6FCDBF61Aull, check = 0x152F41FC01740BA2ull, plus = 0x194D8B629DC211FAull,
                   undo = 0x01FA144034A2F8BDull, no = 0xEA4FC2CFF70D5CECull, heart = 0x180A9DC0F2F00BEBull, wallet = 0x79DC2A424B5EFEBFull, more = 0x2A8C01A30E4044E2ull, eye = 0x3C173AD5464C8269ull,
                   bin = 0x29417A025A924E90ull, two = 0x811FD0856939E7C1ull, longGun = 0xFC68D4ECF521634Full, book = 0x101C585E0968CE4Aull, food = 0x7B2600BEBA160184ull, deer = 0x77836A12EB40A3C2ull, gem = 0x90923EA1780D853Eull;
// For clothes without a picture of their own: what kind it is.
constexpr uint64_t mask = 0xB8059082FBB4E57Eull, hat = 0xB7762C8F7E4D72EAull, glasses = 0x8EF7631192C84999ull, jacket = 0x628D4D4DD2706CD4ull, trousers = 0x7A6D96310FC93EA6ull, shoes = 0x1C6E52805792F452ull,
                   jewels = 0x7C43CB312CAE7559ull, top = 0x5015564CEC66FD5Bull;
}  // namespace pic

enum Tab { Weapons, Clothes, Items, Loadouts, Collection, kTabs };
constexpr struct { const char* name; uint64_t icon; } kTabIs[kTabs] = {{"Weapons", pic::gun}, {"Clothes", pic::shirt}, {"Items", pic::box}, {"Loadouts", pic::set}, {"Collection", pic::cards}};
struct Filter { const char* name; int bit; };
const std::vector<Filter> kFilters[kTabs] = {
    {{"All", 0}, {"On you", 1}, {"Put away", 11}, {"Handguns", bag::kPistols}, {"SMGs", bag::kSmgs}, {"Rifles", bag::kRifles}, {"Shotguns", bag::kShotguns}, {"Snipers", bag::kSnipers},
     {"Heavy", bag::kHeavy}, {"Melee", bag::kMelee}, {"Thrown", bag::kThrown}, {"Gear", bag::kGear}},
    {{"All", 0}, {"Wearing", 1}, {"Hats", 2}, {"Face", 3}, {"Tops", 4}, {"Jackets", 5}, {"Legs", 6}, {"One-piece", 7}, {"Shoes", 8}, {"Jewellery", 9}, {"Hands", 10}, {"Armour and bags", 11}},
    {{"All", 0}, {"On you", 1}, {"Health", 2}, {"Food", 3}, {"Tools", 4}, {"Loot", 5}, {"Other", 6}},
    {},
    {{"All", 0}, {"STAKS cards", 2}, {"Treasures", 3}, {"Papers and books", 4}, {"Passes", 5}, {"Food and drink", 6}, {"Hunting", 7}}};
const std::vector<Sort> kSorts[kTabs] = {{Sort::Newest, Sort::Name, Sort::Kind, Sort::Power}, {Sort::Newest, Sort::Name, Sort::Kind}, {Sort::Newest, Sort::Name, Sort::Amount, Sort::Kind}, {}, {Sort::Newest, Sort::Name, Sort::Kind}};
constexpr const char* kPeople[2] = {"Jason", "Lucia"};

struct ClothKind { const char* kind; int bit; uint64_t picture; cam::On at; };
const ClothKind& clothKind(uint32_t item) {
    static const ClothKind kKinds[] = {
        {"Hats & Caps", 2, pic::hat, cam::On::Head}, {"Helmets", 2, pic::hat, cam::On::Head}, {"Masks", 3, pic::mask, cam::On::Head}, {"Glasses", 3, pic::glasses, cam::On::Head},
        {"Headphones & Earbuds", 3, pic::jewels, cam::On::Head}, {"Piercings & Earrings", 3, pic::jewels, cam::On::Head}, {"T-Shirts & Tops", 4, pic::top, cam::On::Chest}, {"Shirts", 4, pic::top, cam::On::Chest},
        {"Sweatshirts", 4, pic::top, cam::On::Chest}, {"Bras & Bikini Tops", 4, pic::top, cam::On::Chest}, {"Hoodies", 5, pic::jacket, cam::On::Chest}, {"Jackets & Coats", 5, pic::jacket, cam::On::Chest},
        {"Vests & Gilets", 5, pic::jacket, cam::On::Chest}, {"Pants", 6, pic::trousers, cam::On::Legs}, {"Shorts", 6, pic::trousers, cam::On::Legs}, {"Skirts", 6, pic::trousers, cam::On::Legs},
        {"Leggings", 6, pic::trousers, cam::On::Legs}, {"Bikini Bottoms & Leggings", 6, pic::trousers, cam::On::Legs}, {"Dresses & Jumpsuits", 7, pic::jacket, cam::On::Body}, {"Bodysuits & Swimsuits", 7, pic::top, cam::On::Body},
        {"Coveralls & Unitards", 7, pic::jacket, cam::On::Body}, {"Shoes", 8, pic::shoes, cam::On::Feet}, {"Socks", 8, pic::shoes, cam::On::Feet}, {"Necklaces & Chains", 9, pic::jewels, cam::On::Head},
        {"Watches", 9, pic::jewels, cam::On::Wrist}, {"Bracelets", 9, pic::jewels, cam::On::Wrist}, {"Rings", 9, pic::jewels, cam::On::Wrist}, {"Gloves", 10, pic::jewels, cam::On::Wrist},
        {"Body Armor", 11, pic::jacket, cam::On::Chest}, {"Bags", 11, pic::box, cam::On::Chest}};
    static const ClothKind kOther{"Other", 0, pic::shirt, cam::On::Body};
    const char* k = game_::kindName(item);
    for (const ClothKind& c : kKinds) if (!strcmp(c.kind, k)) return c;
    return kOther;
}

// Nobody stands there without trousers, nor Lucia without a top.
bool covered(int who, const std::vector<uint32_t>& clothes) {
    bool top = who == 0, legs = false;
    for (uint32_t c : clothes) {
        const int b = clothKind(c).bit;
        top |= b == 4 || b == 5 || b == 7;
        legs |= b == 6 || b == 7;
    }
    return top && legs;
}

// ---- What is on the screen ---------------------------------------------------------------------------------------
using Do = std::function<void()>;
enum Zone { kNowhere, kWho, kTabZ, kChip, kStar, kGridZ, kGridBack, kLeft, kLeftBack, kStage, kButton, kPlace, kDetails };
struct Hot { float x = 0, y = 0, w = 0, h = 0; Zone zone = kNowhere; int n = 0; uint32_t item = 0; Do go; };
struct Option {
    std::string text;
    uint64_t icon = 0;
    Do go;                                // Enter or a click
    std::function<void(int)> side;        // left and right
    std::function<std::string()> live;    // what it says after the text, when that changes
    uint32_t item = 0;                    // a tile with this thing's picture
    bool lit = false;
};
struct Dialog {
    std::string title, under;
    std::vector<Option> is;
    int at = 0, columns = 1, row = 0;
    bool stays = false;                   // open after a choice
    std::shared_ptr<std::string> text;    // being typed
    std::shared_ptr<bool> offer;          // it is only a suggestion: the first letter takes its place
    uint64_t picture = 0;                 // to look at
    std::vector<std::string> pages;
};
struct State {
    bool open = false, quick = false, quickPad = false, quickMoved = false, pad = false, restKeys = false, noRoom = false;
    int hp = 0;                           // your health when it opened: hurt, and it closes
    bool beside = false;                   // the other one is with you: you can dress them here
    int me = -1, who = -1, tab = Weapons, quickAt = 0;
    int filter[kTabs] = {}, sort[kTabs] = {}, row[kTabs] = {}, loAt = 0, leftAt = -1, detail = 0;
    uint32_t sel[kTabs] = {};
    std::string query, colour;
    bool typing = false, only = false;
    int bindKey = -1, bindPad = -1;       // Settings > Keys: waiting for the key or button for this action
    uint64_t bindSince = 0;
    bag::Bag bag;
    std::vector<bag::Found> found;
    std::vector<Card> cards[kTabs];
    std::vector<int> list;
    std::set<uint32_t> first;             // on you when this was opened
    uint32_t hand = 0;
    std::vector<uint32_t> body;  // every piece on you now, as the body shows it (also what Kerosene put on)
    uint64_t readAt = 0, openedAt = 0;
    float turn = 0;
    std::vector<Dialog> dialogs;
    std::vector<Do> undo;
    std::string say;
    bool bad = false, canUndo = false;
    uint64_t sayUntil = 0;
    int hits[kTabs] = {};                 // how many the search finds on each tab
    bool news[kTabs] = {};                // something you haven't looked at yet
} S;
const Host* H = nullptr;
std::vector<Hot> g_hots;
std::vector<uint32_t> g_left;  // what is in the left column, from top to bottom
mouse::Now M{};
struct Drag { bool pressed = false, on = false; Hot from; float x = 0, y = 0; } D;
struct { uint64_t at = 0; float x = 0, y = 0; uint32_t item = 0; } g_lastClick;

Store& store() { return *H->store; }
uint64_t now() { return GetTickCount64(); }
bool playing() { return S.who == S.me; }  // you are the one whose things these are
int other() { return 1 - S.who; }
const bag::Person& person() { return S.bag.who[S.who]; }
std::vector<Loadout>& loadouts() { return store().loadouts[size_t(S.who)]; }
void say(std::string s, bool bad = false, bool undo = false) {
    S.say = std::move(s);
    S.bad = bad;
    S.canUndo = undo;
    S.sayUntil = now() + (bad ? 3200 : 2600);
}
void undoable(Do back) {
    S.undo.push_back(std::move(back));
    if (S.undo.size() > 30) S.undo.erase(S.undo.begin());
}
const std::string& nameOf(uint32_t item) { return db::of(item).name; }

// ---- Reading -----------------------------------------------------------------------------------------------------
std::string searchIn(std::initializer_list<std::string_view> w) {
    std::string s;
    for (const auto& x : w) { s += small(x); s += ' '; }
    return s;
}
void buildCards() {
    for (auto& c : S.cards) c.clear();
    const bag::Person &p = person(), &o = S.bag.who[other()];
    const auto since = [&](uint32_t item) { const auto it = store().since.find(item); return it == store().since.end() ? int64_t(0) : it->second; };
    for (const bag::Weapon& w : p.weapons) {
        const db::Info& i = db::of(w.gun.item);
        Card c;
        c.item = w.gun.item;
        c.name = i.name;
        c.under = i.sort + (i.calibre.empty() ? "" : ", " + i.calibre);
        for (const Filter& f : kFilters[Weapons]) if (f.bit == w.group) c.kind = f.name;
        if (c.under.empty()) c.under = c.kind;
        c.on = w.gun.carried;
        c.held = playing() && w.gun.item == S.hand;
        c.groups = 1ull | 1ull << w.group | (c.on ? 2ull : 0ull) | (w.gun.kind != Kind::Other && !c.on && playing() ? 1ull << 11 : 0ull);
        c.since = since(c.item);
        if (bag::Numbers n; bag::numbers(c.item, &n)) c.power = n.is[1];
        c.find = searchIn({i.name, i.variant, i.sort, i.calibre, i.maker, c.kind});
        S.cards[Weapons].push_back(std::move(c));
    }
    for (const game_::Garment& g : p.clothes) {
        const db::Info& i = db::of(g.item);
        const ClothKind& k = clothKind(g.item);
        Card c;
        c.item = g.item;
        c.name = i.name;
        c.under = i.variant;
        c.kind = k.kind;
        c.on = g.worn;
        c.groups = 1ull | (k.bit ? 1ull << k.bit : 0ull) | (g.worn ? 2ull : 0ull);
        c.since = since(c.item);
        c.find = searchIn({i.name, i.variant, k.kind, colourOf(i.variant)});
        S.cards[Clothes].push_back(std::move(c));
    }
    const auto addThing = [&](const bag::Thing& t, bool mine) {
        const int g = bag::groupOf(t.item);
        if ((g >= 0 && g <= 5) || g == 7 || g == 12) return;  // those are in the Collection
        auto& v = S.cards[Items];
        auto it = std::find_if(v.begin(), v.end(), [&](const Card& c) { return c.item == t.item; });
        if (it == v.end()) {
            const db::Info& i = db::of(t.item);
            Card c;
            c.item = t.item;
            c.name = i.name;
            c.kind = c.under = bag::groupName(g);
            c.groups = 1ull | 1ull << (g == 9 ? 2 : g == 8 ? 3 : g == 10 ? 4 : g == 11 || g == 6 ? 5 : 6);
            c.since = since(c.item);
            c.find = searchIn({i.name, i.variant, c.kind, i.about});
            it = v.insert(v.end(), std::move(c));
        }
        (mine ? it->count : it->theirs) += t.count;
        if (mine) { it->on = true; it->groups |= 2; }
    };
    for (const bag::Thing& t : p.things) addThing(t, true);
    for (const bag::Thing& t : o.things) if (t.pocket) addThing(t, false);
    for (const bag::Found& f : S.found) {
        const db::Info& i = db::of(f.item);
        Card c;
        c.item = f.item;
        c.name = i.name;
        c.kind = c.under = bag::groupName(f.group);
        c.count = f.count;
        constexpr int kBit[] = {2, 3, 4, 4, 4, 5, 3, 4, 6, 0, 0, 0, 7};
        c.groups = 1ull | 1ull << kBit[f.group];
        c.since = since(c.item);
        c.find = searchIn({i.name, i.variant, c.kind, i.about});
        for (const std::string& t : i.pages) c.find += small(t) + ' ';
        S.cards[Collection].push_back(std::move(c));
    }
}
int filterBit(int tab) { return tab == Loadouts ? 0 : kFilters[tab][size_t(S.filter[tab])].bit; }
Sort sortOf(int tab) { return tab == Loadouts ? Sort::Name : kSorts[tab][size_t(S.sort[tab])]; }
std::vector<int> listOf(int tab, bool everything = false) {
    std::vector<int> v = pick(S.cards[tab], everything ? 0 : filterBit(tab), S.query, S.only && !everything ? &store().favourites : nullptr, sortOf(tab));
    if (tab == Clothes && !S.colour.empty() && !everything) std::erase_if(v, [&](int i) { return S.colour != colourOf(S.cards[tab][size_t(i)].under); });
    return v;
}
const Card* cardOf(int tab, uint32_t item) {
    for (const Card& c : S.cards[tab]) if (c.item == item) return &c;
    return nullptr;
}
const Card* current() { return S.tab == Loadouts ? nullptr : cardOf(S.tab, S.sel[S.tab]); }
const bag::Weapon* weapon(uint32_t item) {
    for (const bag::Weapon& w : person().weapons) if (w.gun.item == item) return &w;
    return nullptr;
}
const bag::Thing* thing(int who, uint32_t item) {
    const bag::Thing* best = nullptr;
    for (const bag::Thing& t : S.bag.who[who].things) if (t.item == item && (!best || t.count > best->count)) best = &t;
    return best;
}
void relist() {
    for (auto& v : S.cards) for (Card& c : v) c.first = S.first.count(c.item) != 0;
    for (int t = 0; t < kTabs; ++t) {
        S.hits[t] = S.query.empty() || t == Loadouts ? 0 : int(listOf(t, true).size());
        S.news[t] = std::any_of(S.cards[t].begin(), S.cards[t].end(), [](const Card& c) { return store().fresh.count(c.item) != 0; });
    }
    S.list = S.tab == Loadouts ? std::vector<int>() : listOf(S.tab);
    if (S.tab == Loadouts) { S.loAt = std::clamp(S.loAt, 0, std::max(0, int(loadouts().size()) - (playing() ? 0 : 1))); return; }
    uint32_t& sel = S.sel[S.tab];
    const auto shown = [&](uint32_t item) { return std::any_of(S.list.begin(), S.list.end(), [&](int i) { return S.cards[S.tab][size_t(i)].item == item; }); };
    if (!shown(sel) && !(S.leftAt >= 0 && cardOf(S.tab, sel))) sel = S.list.empty() ? 0 : S.cards[S.tab][size_t(S.list.front())].item;
}
void putFirst() {
    S.first.clear();
    for (const auto& v : S.cards) for (const Card& c : v) if (c.on) S.first.insert(c.item);
    relist();
}
void refresh(const Ped& me, bool everything) {
    bag::Bag b;
    S.readAt = now();
    if (!bag::read(me, S.me, &b)) return;
    S.bag = std::move(b);
    S.hand = game_::inHand(me);
    S.body = act::look(me);
    if (everything) {
        S.found = bag::collection(me);
        std::vector<uint32_t> all;
        for (const bag::Person& p : S.bag.who) {
            for (const bag::Weapon& w : p.weapons) all.push_back(w.gun.item);
            for (const game_::Garment& g : p.clothes) all.push_back(g.item);
            for (const bag::Thing& t : p.things) all.push_back(t.item);
        }
        for (const bag::Found& f : S.found) all.push_back(f.item);
        std::vector<uint32_t> bare;  // clothes, and things the game has no picture of
        for (const bag::Person& p : S.bag.who) for (const game_::Garment& g : p.clothes) bare.push_back(g.item);
        for (const bag::Person& p : S.bag.who) for (const bag::Thing& t : p.things) if (!db::of(t.item).own) bare.push_back(t.item);
        for (const bag::Found& f : S.found) if (!db::of(f.item).own) bare.push_back(f.item);
        photos::want(bare);
        if (notice(store(), all, int64_t(time(nullptr)))) H->save();
    }
    buildCards();
    relist();
}
void later(std::function<std::string()> job) {
    H->later([job] {
        std::string s = job();
        S.readAt = 0;
        return s;
    });
}

// ---- Doing things ------------------------------------------------------------------------------------------------
void ask(Dialog d) {
    D = {};
    S.typing = false;
    S.dialogs.push_back(std::move(d));
}
void shut() { if (!S.dialogs.empty()) S.dialogs.pop_back(); }
bool able() {  // only the one you are can change guns
    if (playing()) return true;
    say(std::string("Switch to ") + kPeople[S.who] + " in the game first", true);
    return false;
}
bool ableToDress() {  // you, or the other one when they are with you
    if (playing() || S.beside) return true;
    say(std::string(kPeople[S.who]) + " isn't with you: switch to " + (S.who ? "her" : "him") + " in the game first", true);
    return false;
}
Ped bodyOf(int who) {  // you, or the other one beside you
    const Ped m = game_::me();
    return game_::who(m) == who ? m : game_::other(who);
}
using Look = std::shared_ptr<std::vector<uint32_t>>;
void putOn(Loadout l, bool clothes, bool guns, Look keep = nullptr, int who = -1) {
    if (who < 0) who = S.me;
    if (who != S.me) guns = false;  // the other one's guns stay with them
    const auto on = worn(game_::pieces(S.bag.who[who].clothes));
    if (!l.clothes.empty() && covered(who, on))  // what it leaves bare stays as it is
        for (size_t i = 0; i < on.size() && !covered(who, l.clothes); ++i)
            if (const int b = clothKind(on[i]).bit; b >= 4 && b <= 7) l.clothes.push_back(on[i]);
    later([=] {
        const Ped p = bodyOf(who);
        if (!game_::there(p)) return std::string(kPeople[who]) + " isn't with you any more";
        if (!game_::fit(p)) return game_::whyNot(p);
        std::string e;
        if (keep) *keep = act::look(p);
        if (guns && l.setsGuns) e = act::guns(p, who, l);
        // The whole body, 1:1, when the loadout has pieces the wardrobe doesn't (Kerosene's), or the body wears such
        // pieces now: the wardrobe's own way would leave those on.
        const auto foreign = [&] { return !lookToKeep(worn(game_::pieces(game_::wardrobe(p, who))), act::look(p)).empty(); };
        if (clothes && !l.look.empty()) {
            if (std::string f = act::dressAs(p, who, l.look); !f.empty()) e = f;
        } else if (clothes && !l.clothes.empty()) {
            std::vector<uint32_t> have;  // sold since: left out, as the wardrobe's way does
            for (const Piece& x : game_::pieces(game_::wardrobe(p, who))) if (std::find(l.clothes.begin(), l.clothes.end(), x.item) != l.clothes.end()) have.push_back(x.item);
            if (std::string f = foreign() ? (have.empty() ? std::string() : act::dressAs(p, who, have)) : act::wear(p, who, l.clothes); !f.empty()) e = f;
        }
        return e;
    });
}
void putBack(const Loadout& was, bool guns, const Look& look, int who = -1) {
    if (who < 0) who = S.me;
    if (!was.clothes.empty() || look->empty()) return putOn(was, true, guns, nullptr, who);
    if (guns) putOn(was, false, true);  // nothing of their own was on: what the game had dressed them in
    later([=] {
        const Ped p = bodyOf(who);
        if (!game_::there(p)) return std::string(kPeople[who]) + " isn't with you any more";
        return game_::fit(p) ? act::dressAs(p, who, *look) : game_::whyNot(p);
    });
}
Loadout wornNow() {
    Loadout l = carried(bag::gunsOf(S.bag.who[S.me]), S.hand);
    l.clothes = worn(game_::pieces(S.bag.who[S.me].clothes));
    l.look = lookToKeep(l.clothes, S.body);
    return l;
}
void changeGunsTo(const Loadout& want, const std::string& words) {
    const Loadout before = carried(bag::gunsOf(person()), S.hand);
    undoable([before] { putOn(before, false, true); });
    putOn(want, false, true);
    say(words, false, true);
}
void putAway(uint32_t item) {
    if (!able()) return;
    Loadout l = carried(bag::gunsOf(person()), S.hand);
    std::erase(l.guns, item);
    if (l.gun == item) l.gun = 0;
    changeGunsTo(l, nameOf(item) + " is put away");
}
void carry(uint32_t item, uint32_t instead = 0) {
    if (!able()) return;
    const bag::Weapon* w = weapon(item);
    if (!w || w->gun.kind == Kind::Other || w->stored) return say("This one can't be moved from here", true);
    Loadout l = carried(bag::gunsOf(person()), S.hand);
    std::vector<uint32_t> same;
    for (const Gun& g : bag::gunsOf(person())) if (g.carried && g.kind == w->gun.kind) same.push_back(g.item);
    if (instead) std::erase(same, instead);
    if (int(same.size()) >= kMostOfAKind) {  // your hands are full: you say which one goes
        Dialog d;
        d.title = w->gun.kind == Kind::Long ? "You already carry two long guns" : "You already carry two handguns";
        d.under = "Pick the one to put away";
        d.columns = 2;
        for (uint32_t g : same) d.is.push_back({nameOf(g), 0, [=] { carry(item, g); }, {}, {}, g});
        return ask(std::move(d));
    }
    if (instead) {
        std::erase(l.guns, instead);
        if (l.gun == instead) l.gun = item;
    }
    l.guns.push_back(item);
    changeGunsTo(l, instead ? nameOf(instead) + " is put away" : nameOf(item) + " is on you");
}
void hold(uint32_t item) {  // in your hand, or out of it
    if (!able()) return;
    const uint32_t to = S.hand == item ? 0 : item, was = S.hand;
    const auto take = [](uint32_t g) {
        later([g] {
            const Ped p = game_::me();
            if (!game_::fit(p)) return game_::whyNot(p);
            game_::draw(p, g);
            WAIT(200);
            return std::string();
        });
    };
    undoable([=] { take(was); });
    take(to);
    say(to ? nameOf(to) + " in your hand" : "Your hands are empty", false, true);
}
void wearIt(uint32_t item) {
    if (!ableToDress()) return;
    const Card* c = cardOf(Clothes, item);
    const bool off = c && c->on;
    for (const game_::Garment& g : person().clothes)
        if (g.item == item && off && !canGoBare(g.slot)) return say("Pick another one to wear instead", true);
    if (off) {
        auto rest = worn(game_::pieces(person().clothes));
        const bool was = covered(S.who, rest);
        std::erase(rest, item);
        if (was && !covered(S.who, rest)) return say("Pick another one to wear instead", true);
    }
    Loadout before;
    before.clothes = worn(game_::pieces(person().clothes));
    before.setsGuns = false;
    const int who = S.who;
    const Look look = std::make_shared<std::vector<uint32_t>>();
    later([=] {
        const Ped p = bodyOf(who);
        if (!game_::there(p)) return std::string(kPeople[who]) + " isn't with you any more";
        if (!game_::fit(p)) return game_::whyNot(p);
        *look = act::look(p);
        const std::string e = act::wearOne(p, who, item);
        if (!e.empty() || !covered(who, before.clothes) || covered(who, worn(game_::pieces(game_::wardrobe(p, who))))) return e;
        act::wear(p, who, before.clothes);
        return std::string("That leaves you bare: pick the rest first");
    });
    undoable([=] { putBack(before, false, look, who); });
    say(off ? nameOf(item) + " is off" : (who == S.me ? "Wearing " : std::string(kPeople[who]) + " wears ") + nameOf(item), false, true);
}
void close();
void useIt(uint32_t item) {
    if (!able()) return;
    const bag::Thing* t = thing(S.who, item);
    if (!t) return say("You have none on you", true);
    if (!db::use(item).action) return say("There is nothing to do with it here", true);
    const bag::Thing copy = *t;
    S.undo.clear();  // used is used
    close();  // you want to see it
    later([copy] {
        const Ped p = game_::me();
        return game_::fit(p) ? act::use(p, copy) : game_::whyNot(p);
    });
}
void moveThings(uint32_t item, int from, int to, int n) {  // to -1: gone
    const bag::Thing* t = thing(from, item);
    if (!t) return;
    const bag::Thing copy = *t;
    const uint64_t a = to < 0 ? 0 : S.bag.who[to].node[0], b = to < 0 ? 0 : S.bag.who[to].node[1];
    later([=] {
        const uint64_t node[2] = {a, b};
        const Ped p = game_::me();
        return to < 0 ? act::spend(p, copy, n) : act::give(p, copy, n, node);
    });
    const std::string many = std::to_string(n) + " " + nameOf(item);
    if (to >= 0) undoable([=] { moveThings(item, to, from, n); });
    else S.undo.clear();  // gone is gone: Undo would undo something else
    say(to < 0 ? "Dropped " + many : to == S.me ? many + " on you" : many + " to " + kPeople[to], false, to >= 0);
}
void howMany(const std::string& title, int most, std::function<void(int)> then) {
    if (most < 1) return;
    if (most == 1) return then(1);
    const auto n = std::make_shared<int>(most);
    Dialog d;
    d.title = title;
    Option o;
    o.side = [=](int by) { *n = std::clamp(*n + by, 1, most); };
    o.live = [=] { return LEFT "   " + std::to_string(*n) + "   " RIGHT; };
    o.go = [=] { then(*n); };
    d.is.push_back(std::move(o));
    d.is.push_back({"OK", pic::check, [=] { then(*n); }});
    ask(std::move(d));
}
int fits(int who, uint32_t item, int n) {  // how many of these still go in their pockets
    const int most = bag::most(item);
    if (most <= 0) return n;
    int has = 0;
    for (const bag::Thing& t : S.bag.who[who].things) if (t.item == item && t.pocket) has += t.count;
    return std::clamp(most - has, 0, n);
}
void giveIt(uint32_t item) {
    const bag::Thing* t = thing(S.who, item);
    if (!t) return say(playing() ? "You have none on you" : "None left", true);
    if (!t->pocket) return say("Tools stay with you", true);
    const int from = S.who, to = other();
    const int n0 = fits(to, item, t->count);
    if (!n0) return say(std::string(to == S.me ? "You" : kPeople[to]) + " can't hold more of these", true);
    howMany(std::string("How many for ") + kPeople[to] + "?", n0, [=](int n) { moveThings(item, from, to, n); });
}
void takeIt(uint32_t item) {
    const bag::Thing* t = thing(other(), item);
    if (!t) return;
    const int from = other(), to = S.who;
    const int n0 = fits(to, item, t->count);
    if (!n0) return say(std::string(to == S.me ? "You" : kPeople[to]) + " can't hold more of these", true);
    howMany(std::string("How many from ") + kPeople[from] + "?", n0, [=](int n) { moveThings(item, from, to, n); });
}
void favourite(uint32_t item) {
    auto& f = store().favourites;
    if (!f.erase(item)) f.insert(item);
    H->save();
    relist();
}
void putPart(uint32_t gun, const bag::Part& p) {
    later([=] { return act::fit(game_::me(), gun, p.guid, true); });
}
void setPart(uint32_t gun, uint32_t slot, int by) {
    if (!able()) return;
    const bag::Weapon* w = weapon(gun);
    if (!w) return;
    std::vector<bag::Part> v;
    int at = -1;
    for (const bag::Part& p : w->parts)
        if (p.slot == slot) { if (p.on) at = int(v.size()); v.push_back(p); }
    if (v.size() < 2) return;
    const int n = int(v.size()), to = ((at < 0 ? (by > 0 ? 0 : n - 1) : at + by) % n + n) % n;
    if (at >= 0) undoable([=, was = v[size_t(at)]] { putPart(gun, was); });
    const bag::Part next = v[size_t(to)];
    putPart(gun, next);
    for (bag::Weapon& x : S.bag.who[S.who].weapons)  // shown at once; the next look at the save says how it really is
        if (x.gun.item == gun) for (bag::Part& p : x.parts) if (p.slot == slot) p.on = memcmp(p.guid, next.guid, 16) == 0;
    S.readAt = now() + 600;
}

// Loadouts
void keepStore(const Do& change) {
    const auto before = loadouts();
    const int who = S.who;
    change();
    H->save();
    undoable([=] { store().loadouts[size_t(who)] = before; H->save(); relist(); });
    relist();
}
bool isOn(const Loadout& l) {
    const bool dressed = !l.look.empty() ? sameLook(l.look, S.body) : l.clothes.empty() || wearing(game_::pieces(person().clothes), l.clothes);
    return playing() && dressed && (!l.setsGuns || carrying(bag::gunsOf(person()), l));
}
void typeText(const std::string& title, std::string start, std::function<void(std::string)> then) {
    const auto text = std::make_shared<std::string>(std::move(start));
    const auto offer = std::make_shared<bool>(!text->empty());
    Dialog d;
    d.title = title;
    d.text = text;
    d.offer = offer;
    if (S.pad) {  // letters to pick from
        d.columns = 10;
        d.stays = true;
        for (const char c : std::string("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"))
            d.is.push_back({std::string(1, c), 0, [=] { if (*offer) text->clear(); *offer = false; if (text->size() < 24) *text += text->empty() || text->back() == ' ' || c < 'A' ? c : char(c + 32); }});
        d.is.push_back({"_", 0, [=] { *offer = false; *text += ' '; }});
        d.is.push_back({LEFT, 0, [=] { if (*offer) text->clear(); else if (!text->empty()) text->pop_back(); *offer = false; }});
    }
    d.is.push_back({"OK", pic::check, [=] {
        if (S.dialogs.size() && S.dialogs.back().stays) shut();
        then(*text);
    }});
    ask(std::move(d));
}
void rename() {
    if (S.loAt >= int(loadouts().size())) return;
    const int at = S.loAt;
    typeText("Name", loadouts()[size_t(at)].name, [=](std::string s) {
        while (!s.empty() && s.back() == ' ') s.pop_back();
        if (!s.empty()) keepStore([&] { loadouts()[size_t(at)].name = s; });
    });
}
void newLoadout() {
    if (!able()) return;
    Loadout l = wornNow();
    for (int n = int(loadouts().size()) + 1;; ++n) {
        l.name = "Loadout " + std::to_string(n);
        if (std::none_of(loadouts().begin(), loadouts().end(), [&](const Loadout& x) { return x.name == l.name; })) break;
    }
    keepStore([&] { loadouts().push_back(l); });
    S.loAt = int(loadouts().size()) - 1;
    rename();
}
void wearLoadout(const Loadout& l) {
    if (!playing() && S.beside && (!l.clothes.empty() || !l.look.empty())) {  // the other one beside you: the clothes; the guns stay with them
        const int who = S.who;
        Loadout before;
        before.clothes = worn(game_::pieces(person().clothes));
        before.setsGuns = false;
        const Look look = std::make_shared<std::vector<uint32_t>>();
        undoable([=] { putBack(before, false, look, who); });
        putOn(l, true, false, look, who);
        return say(std::string(kPeople[who]) + " wears " + l.name, false, true);
    }
    if (!able()) return;
    if (isOn(l)) return say("You already have it on");
    const Loadout before = wornNow();
    const Look look = std::make_shared<std::vector<uint32_t>>();
    undoable([=] { putBack(before, true, look); });
    putOn(l, true, true, look);
    say(l.name, false, true);
}
// A whole-body loadout (look): the piece of this layer out of it, the new one (0: none) in.
void lookPiece(Loadout& l, const std::vector<Piece>& owned, uint32_t layer, uint32_t item) {
    if (l.look.empty()) return;
    std::erase_if(l.look, [&](uint32_t x) {
        return std::any_of(owned.begin(), owned.end(), [&](const Piece& o) { return o.item == x && layerOf(o.slot) == layer; });
    });
    if (item) l.look.push_back(item);
}
void addToLoadout(uint32_t item, int at) {
    Loadout l = loadouts()[size_t(at)];
    if (const bag::Weapon* w = weapon(item)) {
        if (w->gun.kind == Kind::Other) return say("Only guns and clothes go in a loadout", true);
        const auto guns = bag::gunsOf(person());
        l.setsGuns = true;
        l = withGunAt(l, guns, w->gun.kind, gunAt(l, guns, w->gun.kind, 0) ? 1 : 0, item);
        if (!l.gun) l = withInHand(l, item);
    } else {
        const auto owned = game_::pieces(person().clothes);
        for (const Piece& p : owned)
            if (p.item == item) {
                l.clothes = withPiece(l.clothes, owned, layerOf(p.slot), item);
                lookPiece(l, owned, layerOf(p.slot), item);
                break;
            }
    }
    keepStore([&] { loadouts()[size_t(at)] = l; });
    say("Added to " + l.name, false, true);
}
void addToWhich(uint32_t item) {
    if (loadouts().empty()) return say("Save a loadout first", true);
    Dialog d;
    d.title = "Add to which loadout?";
    d.under = nameOf(item);
    for (int i = 0; i < int(loadouts().size()); ++i) d.is.push_back({loadouts()[size_t(i)].name, pic::set, [=] { addToLoadout(item, i); }});
    ask(std::move(d));
}
struct LoPlace { const char* name; bool gun; Kind kind; int n; uint32_t layer; uint64_t icon; };
std::vector<LoPlace> placesOf() {  // the places you own something for
    std::vector<LoPlace> v = {{"Long gun", true, Kind::Long, 0, 0, pic::longGun}, {"Long gun", true, Kind::Long, 1, 0, pic::longGun}, {"Handgun", true, Kind::Short, 0, 0, pic::gun}, {"Handgun", true, Kind::Short, 1, 0, pic::gun}};
    constexpr LoPlace kClothes[] = {{"Hat", false, Kind::Other, 0, 0xA037E99Fu, pic::hat}, {"Mask", false, Kind::Other, 0, 0x31EF8D0Cu, pic::mask}, {"Glasses", false, Kind::Other, 0, 0x671DF70Du, pic::glasses},
        {"Necklace", false, Kind::Other, 0, 0xA94CDCC3u, pic::jewels}, {"Jacket", false, Kind::Other, 0, 0x106D71BAu, pic::jacket}, {"Top", false, Kind::Other, 0, 0x025DD593u, pic::top}, {"Legs", false, Kind::Other, 0, 0x7B3AF719u, pic::trousers},
        {"Socks", false, Kind::Other, 0, 0x74B680FBu, pic::shoes}, {"Shoes", false, Kind::Other, 0, 0x85FC2386u, pic::shoes}, {"Watch", false, Kind::Other, 0, 0x01ADD2EEu, pic::jewels}, {"Armour", false, Kind::Other, 0, 0x9FD13851u, pic::jacket},
        {"Bag", false, Kind::Other, 0, 0xA1577178u, pic::box}, {"Bikini top", false, Kind::Other, 0, kUnderTop, pic::top}, {"Bikini bottoms", false, Kind::Other, 0, kUnderLegs, pic::trousers},
        {"Bracelet", false, Kind::Other, 0, 0x0C065C44u, pic::jewels}, {"Earrings", false, Kind::Other, 0, 0x5F8D7725u, pic::jewels}};
    for (const LoPlace& p : kClothes)
        if (std::any_of(person().clothes.begin(), person().clothes.end(), [&](const auto& g) { return layerOf(g.slot) == p.layer; })) v.push_back(p);
    return v;
}
uint32_t atPlace(const Loadout& l, const LoPlace& p) { return p.gun ? gunAt(l, bag::gunsOf(person()), p.kind, p.n) : pieceAt(l.clothes, game_::pieces(person().clothes), p.layer); }
Loadout withPlace(Loadout l, const LoPlace& p, uint32_t item) {
    if (p.gun) return withGunAt(std::move(l), bag::gunsOf(person()), p.kind, p.n, item);
    const auto owned = game_::pieces(person().clothes);
    l.clothes = withPiece(l.clothes, owned, p.layer, item);
    lookPiece(l, owned, p.layer, item);
    const uint32_t not_ = p.layer == kUnderTop ? 0x025DD593u : p.layer == 0x025DD593u ? kUnderTop : p.layer == kUnderLegs ? kLegs : p.layer == kLegs ? kUnderLegs : 0;
    if (item && not_) { l.clothes = withPiece(l.clothes, owned, not_, 0); lookPiece(l, owned, not_, 0); }  // the one or the other
    return l;
}
void choosePlace(const LoPlace& p) {
    const int at = S.loAt;
    if (at >= int(loadouts().size())) return;
    const uint32_t is = atPlace(loadouts()[size_t(at)], p);
    Dialog d;
    d.title = p.name;
    d.columns = 5;
    const auto put = [=](uint32_t item) { keepStore([&] { loadouts()[size_t(at)] = withPlace(loadouts()[size_t(at)], p, item); }); };
    if (p.gun || canGoBare(p.layer)) d.is.push_back({"None", pic::no, [=] { put(0); }, {}, {}, 0, !is});
    std::vector<uint32_t> v;
    if (p.gun) {
        for (const Gun& g : bag::gunsOf(person())) if (g.kind == p.kind) v.push_back(g.item);
    } else {
        for (const auto& g : person().clothes) if (layerOf(g.slot) == p.layer) v.push_back(g.item);
    }
    std::sort(v.begin(), v.end(), [](uint32_t a, uint32_t b) { return nameOf(a) < nameOf(b); });
    for (uint32_t i : v) {
        if (i == is) d.at = int(d.is.size());
        d.is.push_back({nameOf(i), 0, [=] { put(i); }, {}, {}, i, i == is});
    }
    ask(std::move(d));
}

// ---- The main thing, the second thing, and everything else you can do with what is chosen -------------------------
void look(const Card& c) {
    const db::Info& i = db::of(c.item);
    Dialog d;
    d.title = i.name;
    d.under = c.kind;
    d.picture = i.large;
    d.pages = i.pages;
    if (d.pages.empty() && !i.about.empty()) d.pages.push_back(i.about);
    d.is.push_back({"Close", pic::check, [] {}});
    ask(std::move(d));
}
void seeMore();
// An item's actions in the order they're listed, and so their keys: Enter or A, X, then T or holding X.
std::vector<void (*)(uint32_t)> itemActions(const Card& c) {
    const bag::Thing* t = thing(S.who, c.item);
    std::vector<void (*)(uint32_t)> v;
    if (t && playing() && db::use(c.item).action) v.push_back(useIt);
    if (t && t->pocket) v.push_back(giveIt);
    if (c.theirs) v.push_back(takeIt);
    return v;
}
bool itemAction(size_t i) {
    const Card* c = S.tab == Items ? current() : nullptr;
    if (!c) return false;
    const auto v = itemActions(*c);
    if (i < v.size()) v[i](c->item);
    return true;
}
void mainThing() {
    if (S.tab == Loadouts) return S.loAt < int(loadouts().size()) ? wearLoadout(loadouts()[size_t(S.loAt)]) : newLoadout();
    const Card* c = current();
    if (!c) return seeMore();
    const uint32_t item = c->item;
    if (S.tab == Weapons) {
        if (!weapon(item) || !able()) return;
        return c->on ? hold(item) : carry(item);
    }
    if (S.tab == Clothes) return wearIt(item);
    if (S.tab == Collection) return look(*c);
    itemAction(0);
}
void changeWhat() {  // every place of the Loadout, to pick the one to change
    if (S.loAt >= int(loadouts().size())) return;
    Dialog e;
    e.title = "Change what?";
    e.under = "Pick a place";
    e.columns = 4;
    const Loadout l = loadouts()[size_t(S.loAt)];
    for (const LoPlace& p : placesOf()) {
        const uint32_t i = atPlace(l, p);
        e.is.push_back({i ? nameOf(i) : p.name, p.icon, [p] { choosePlace(p); }, {}, {}, i});
    }
    ask(std::move(e));
}
void saveOver() {
    const int at = S.loAt;
    if (at >= int(loadouts().size()) || !able()) return;
    Loadout l = wornNow();
    l.name = loadouts()[size_t(at)].name;
    keepStore([&] { loadouts()[size_t(at)] = l; });
    say(l.name + " is saved", false, true);
}
void secondThing() {
    if (S.tab == Loadouts) return changeWhat();
    const Card* c = current();
    if (!c) return;
    if (S.tab == Weapons && c->on) {
        const bag::Weapon* w = weapon(c->item);
        if (w && w->gun.kind != Kind::Other) putAway(c->item);
    } else {
        itemAction(1);
    }
}
void fourthThing() { itemAction(2); }  // T, or holding X: the third of an item's actions
void thirdThing() {
    if (S.tab == Loadouts) return rename();
    if (const Card* c = current()) favourite(c->item);
}
std::map<uint32_t, int> choicesOf(const bag::Weapon& w) {  // the places on a gun that you have more than one thing for
    std::map<uint32_t, int> v;
    for (const bag::Part& p : w.parts) if (bag::partName(p.slot)) ++v[p.slot];
    std::erase_if(v, [](const auto& x) { return x.second < 2; });
    return v;
}
std::string partNow(uint32_t gun, uint32_t slot) {
    const bag::Weapon* w = weapon(gun);
    if (w) for (const bag::Part& p : w->parts) if (p.slot == slot && p.on) return nameOf(p.item);
    return "None";
}
void moreThings() {
    Dialog d;
    if (S.tab == Loadouts) {
        const int at = S.loAt;
        if (at >= int(loadouts().size())) return;
        d.title = loadouts()[size_t(at)].name;
        d.is.push_back({"Change what's in it", pic::shirt, [] { changeWhat(); }});
        if (playing()) d.is.push_back({"Save what I have on into it", pic::set, [] { saveOver(); }});
        d.is.push_back({"Rename", pic::book, [] { rename(); }});
        d.is.push_back({"Make a copy", pic::plus, [=] {
            keepStore([&] {
                Loadout l = loadouts()[size_t(at)];
                l.name += " copy";
                loadouts().insert(loadouts().begin() + at + 1, l);
            });
        }});
        if (at) d.is.push_back({"Move it first", pic::undo, [=] {
            keepStore([&] { std::rotate(loadouts().begin(), loadouts().begin() + at, loadouts().begin() + at + 1); });
            S.loAt = 0;
        }});
        d.is.push_back({"Delete", pic::bin, [=] {
            const std::string n = loadouts()[size_t(at)].name;
            keepStore([&] { loadouts().erase(loadouts().begin() + at); });
            say(n + " is deleted", false, true);
        }});
        return ask(std::move(d));
    }
    const Card* c = current();
    if (!c) return;
    const uint32_t item = c->item;
    d.title = c->name;
    if (S.tab == Weapons) {
        const bag::Weapon* w = weapon(item);
        if (!w) return;
        if (playing())
            for (const auto& [place, n] : choicesOf(*w)) {
                const uint32_t slot = place;
                Option o;
                o.text = bag::partName(slot);
                o.live = [=] { return LEFT " " + partNow(item, slot) + " " RIGHT; };
                o.side = [=](int by) { setPart(item, slot, by); };
                d.is.push_back(std::move(o));
            }
        if (w->gun.kind != Kind::Other) d.is.push_back({"Add to a loadout", pic::set, [=] { addToWhich(item); }});
    } else if (S.tab == Clothes) {
        d.is.push_back({"Add to a loadout", pic::set, [=] { addToWhich(item); }});
        const int bit = clothKind(item).bit;
        for (size_t i = 0; i < kFilters[Clothes].size(); ++i)
            if (bit && kFilters[Clothes][i].bit == bit) d.is.push_back({std::string("Show only ") + small(kFilters[Clothes][i].name), pic::shirt, [=] { S.filter[Clothes] = int(i); S.row[Clothes] = 0; relist(); }});
    } else if (S.tab == Items) {
        const bag::Thing* t = thing(S.who, item);
        const int who = S.who;
        if (t && t->pocket) d.is.push_back({std::string("Give to ") + kPeople[other()], pic::two, [=] { giveIt(item); }});
        if (c->theirs) d.is.push_back({std::string("Take from ") + kPeople[other()], pic::me, [=] { takeIt(item); }});
        if (t && t->pocket) d.is.push_back({"Drop", pic::bin, [=] {
            if (const bag::Thing* x = thing(who, item)) howMany("Drop how many? They are gone then", x->count, [=](int n) { moveThings(item, who, -1, n); });
        }});
    }
    d.is.push_back({store().favourites.count(item) ? "Remove favourite" : "Favourite", pic::star, [=] { favourite(item); }});
    ask(std::move(d));
}
void undoLast() {
    if (S.undo.empty()) return say("Nothing to undo");
    const Do back = std::move(S.undo.back());
    S.undo.pop_back();
    const size_t had = S.undo.size();
    back();
    if (S.undo.size() > had) S.undo.resize(had);  // undoing isn't something to undo
    say("Undone");
}
void show(int who) {
    if (who == S.who || !S.bag.who[who].there) return;
    S.who = who;
    S.leftAt = -1;
    for (int& r : S.row) r = 0;
    S.loAt = S.detail = 0;
    buildCards();
    putFirst();
}
void goTab(int t) {
    S.tab = (t + kTabs) % kTabs;
    S.leftAt = -1;
    S.detail = 0;
    putFirst();
}
int elsewhere() {  // the search finds nothing here: the first tab where it does, -1 when none
    if (S.query.empty()) return -1;
    if (S.hits[S.tab]) return S.tab;  // a filter hides it
    for (int t = 0; t < kTabs; ++t) if (S.hits[t]) return t;
    return -1;
}
void seeMore() {  // from an empty list
    const int t = elsewhere();
    if (t >= 0) { S.filter[t] = 0; S.only = false; S.colour.clear(); relist(); return goTab(t); }
    S.query.clear();
    S.colour.clear();
    S.only = false;
    S.filter[S.tab] = 0;
    relist();
}
bool anyIn(int tab, int bit) { return std::any_of(S.cards[tab].begin(), S.cards[tab].end(), [&](const Card& c) { return c.groups >> bit & 1; }); }
void goFilter(int to, int by = 0) {  // by: the next one that has anything in it
    if (S.tab == Loadouts) return;
    const int n = int(kFilters[S.tab].size());
    int at = by ? S.filter[S.tab] : to;
    for (int i = 0; by && i < n; ++i) {
        at = (at + by + n) % n;
        if (!at || anyIn(S.tab, kFilters[S.tab][size_t(at)].bit)) break;
    }
    S.filter[S.tab] = at;
    S.row[S.tab] = 0;
    S.leftAt = -1;
    relist();
}
void sortBy() {
    if (S.tab == Loadouts) return;
    S.sort[S.tab] = (S.sort[S.tab] + 1) % int(kSorts[S.tab].size());
    S.row[S.tab] = 0;
    relist();
}
void search(const std::string& s) {
    S.query = s;
    S.row[S.tab] = 0;
    S.leftAt = -1;
    relist();
}
void chooseColour() {
    std::set<std::string> have;
    for (const Card& c : S.cards[Clothes]) if (const char* k = colourOf(c.under); *k) have.insert(k);
    Dialog d;
    d.title = "Colour";
    d.columns = 3;
    d.is.push_back({"Any colour", 0, [] { S.colour.clear(); relist(); }, {}, {}, 0, S.colour.empty()});
    for (const std::string& k : have) d.is.push_back({k, 0, [k] { S.colour = k; S.row[Clothes] = 0; relist(); }, {}, {}, 0, S.colour == k});
    ask(std::move(d));
}
// A controller's button by its Xbox name ("A", "LB", "View"), and by the name on the controller in hand: a PlayStation
// pad's when one is there ("hold A" too).
std::string padPlain(uint32_t bit) {
    const std::string n = keys::padName(bit);
    static const std::pair<const char*, const char*> kNice[] = {{"VIEW", "View"}, {"MENU", "Menu"}, {"UP", "Up"}, {"DOWN", "Down"}, {"LEFT", "Left"}, {"RIGHT", "Right"}};
    for (const auto& [a, b] : kNice) if (n == a) return b;
    return n;
}
std::string psName(const std::string& s) {
    const gipad::Sony sony = gipad::sony();
    if (sony == gipad::Sony::None) return s;
    if (s.starts_with("hold ")) return "hold " + psName(s.substr(5));
    static const std::pair<const char*, const char*> kPs[] = {{"A", "\u2715"}, {"B", "\u25EF"}, {"X", "\u2610"}, {"Y", "\u25B3"}, {"LB", "L1"}, {"RB", "R1"},
        {"LT", "L2"}, {"RT", "R2"}, {"LS", "L3"}, {"RS", "R3"}, {"Menu", "Options"}};
    if (s == "View") return sony == gipad::Sony::DualSense ? "Create" : "Share";
    for (const auto& [x, p] : kPs) if (s == x) return p;
    return s;
}
const keys::Binds& binds() { return store().binds; }
uint8_t openKey() { return binds().key[keys::Open]; }
uint32_t padBind(keys::PadAct a) { return binds().pad[size_t(a)]; }
std::string padShown(uint32_t bit) { return psName(padPlain(bit)); }
std::string lowerDpad(std::string s) {  // "Up" in the middle of a sentence
    if (s == "Up" || s == "Down" || s == "Left" || s == "Right") s[0] = char(s[0] + 32);
    return s;
}
// Settings > Keys and > Controller buttons: pick one, then press the new key or button (turn() takes it).
void keysPage(bool pad) {
    Dialog d;
    d.title = pad ? "Controller buttons" : "Keys";
    d.under = pad ? "Pick one, then press the new button. Taken? The two swap." : "Pick one, then press the new key. Taken? The two swap.";
    d.stays = true;
    const int n = pad ? keys::kPadActs : keys::kActs;
    for (int i = 0; i < n; ++i) {
        Option o;
        o.text = pad ? keys::kPadAct[i].name : keys::kAct[i].name;
        o.live = [=] {
            if ((pad ? S.bindPad : S.bindKey) == i) return std::string(pad ? "Press a button" : "Press a key");
            return pad ? padShown(store().binds.pad[size_t(i)]) : keys::keyName(store().binds.key[size_t(i)]);
        };
        o.go = [=] { S.bindKey = pad ? -1 : i; S.bindPad = pad ? i : -1; S.bindSince = now(); };
        d.is.push_back(std::move(o));
    }
    d.is.push_back({"Back to the usual ones", pic::undo, [pad] {
        const keys::Binds usual;
        if (pad) store().binds.pad = usual.pad;
        else store().binds.key = usual.key;
        H->save();
    }});
    d.is.push_back({"Done", pic::check, [] { shut(); }});
    ask(std::move(d));
}
void settings() {
    Dialog d;
    d.title = "Settings";
    d.stays = true;
    const auto add = [&](const char* name, int Store::*at, std::vector<const char*> words) {
        const int n = int(words.size());
        Option o;
        o.text = name;
        o.live = [=] { return std::string(LEFT " ") + words[size_t(store().*at)] + " " RIGHT; };
        o.side = [=](int by) { int& v = store().*at; v = (v + by + n) % n; H->save(); };
        d.is.push_back(std::move(o));
    };
    add("Size of the cards", &Store::size, {"Small", "Medium", "Large"});
    add("Names on the cards", &Store::names, {"Off", "On"});
    add("Keep guns on your back out of sight", &Store::hideGuns, {"Off", "On"});
    add("Button pictures", &Store::buttons, {"Automatic", "Keyboard", "Controller"});
    d.is.push_back({"Keys", 0, [] { keysPage(false); }});
    d.is.push_back({"Controller buttons", 0, [] { keysPage(true); }});
    d.is.push_back({"Done", pic::check, [] { shut(); }});
    ask(std::move(d));
}
void viewMenu() {  // with a controller: what the mouse has buttons for
    Dialog d;
    d.title = "View";
    if (S.bag.who[other()].there) d.is.push_back({std::string("Show what ") + kPeople[other()] + " has", pic::two, [] { show(other()); }});
    if (S.tab != Loadouts) {
        d.is.push_back({S.query.empty() ? "Search" : "Stop searching", pic::find, [] { if (S.query.empty()) typeText("Search", "", search); else search(""); }});
        Option o;
        o.text = "Sorted by";
        o.live = [] { return std::string(LEFT " ") + sortName(sortOf(S.tab)) + " " RIGHT; };
        o.side = [](int) { sortBy(); };
        d.is.push_back(std::move(o));
        d.is.push_back({S.only ? "Show everything" : "Only favourites", pic::star, [] { S.only = !S.only; relist(); }});
    }
    if (S.tab == Clothes) d.is.push_back({"Colour", pic::shirt, [] { chooseColour(); }});
    d.is.push_back({"Settings", pic::gear, [] { settings(); }});
    ask(std::move(d));
}

#include "ui_draw.inc"
#include "ui_input.inc"
}  // namespace

bool open() { return S.open || S.quick; }
void onKey(unsigned long key, unsigned short, unsigned char scan, int, int, int, int up) { keyEvent(key, scan, up != 0); }
void frame(const Host& h) {
    if (!H) { H = &h; tidy(); }
    turn();
}
}  // namespace ui
