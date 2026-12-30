#include "core.h"

#include "refill.h"
#include "gistub.h"

#include <windows.h>
#include <cstdio>
#include <cstring>
#include <memory>
using namespace dp;

static int g_bad = 0, g_all = 0;
#define CHECK(x) do { ++g_all; if (!(x)) { ++g_bad; printf("FAILED %s:%d  %s\n", __FILE__, __LINE__, #x); } } while (0)
using V = std::vector<uint32_t>;
constexpr uint32_t HAT = 0xA037E99F, PANTS = 0x7B3AF719, HAIR = 0x68146FBF, SHIRT = 0xF3C4B861;

static bool g_ok = true;
static bool fakePad(void*, gistub::State* s) {  // the layer's GetGamepadState: the d-pad up, A, sticks and triggers pushed
    if (!g_ok) return false;
    if (s) *s = {0x40 | 0x4, .5f, 1.f, -1.f, .25f, .75f, -.5f};
    return true;
}

int main() {
    {   // the GameInput stub, run for real
        gistub::Data* d = nullptr;
        void* code = gistub::make(reinterpret_cast<void*>(&fakePad), &d);
        CHECK(code && d && gistub::at(code) == d);
        CHECK(!gistub::at(reinterpret_cast<void*>(&fakePad)));
        auto pad = reinterpret_cast<gistub::PadFn>(code);
        gistub::State s{};
        CHECK(pad(nullptr, &s) && s.buttons == 0x44 && s.lt == .5f && s.rx == .75f && s.ry == -.5f);   // nothing kept yet
        d->keep = ~gistub::kGiDpad; d->until = ~0ull;
        CHECK(pad(nullptr, &s) && s.buttons == 0x4 && s.lx == -1.f);                                  // the d-pad only
        d->keep = 0; d->zeroUntil = ~0ull;
        CHECK(pad(nullptr, &s) && s.buttons == 0 && s.lt == 0 && s.rt == 0 && s.lx == 0 && s.ly == 0 && s.rx == 0 && s.ry == 0);
        d->until = d->zeroUntil = 1;                                                                    // lapsed: the real pad
        CHECK(pad(nullptr, &s) && s.buttons == 0x44 && s.rt == 1.f);
        CHECK(pad(nullptr, nullptr));                                                                   // no state asked for
        g_ok = false; s = {7, 1, 1, 1, 1, 1, 1}; d->until = d->zeroUntil = ~0ull; d->keep = 0;
        CHECK(!pad(nullptr, &s) && s.buttons == 7 && s.rx == 1);                                        // the layer said no: untouched
        g_ok = true;
        {  // one tap, read by ViceHook at 0-60 ms and by the game 80 ms later: one press; and a pad only the game sees counts
            gistub::OneReader r;
            int presses = 0;
            bool was = false;
            for (uint64_t t = 1000; t < 1300; t += 10) {
                const bool hook = t < 1060, own = t >= 1080 && t < 1140, is = r.pick(hook, own, t) ? own : hook;
                presses += is && !was;
                was = is;
            }
            CHECK(presses == 1);
            CHECK(r.pick(false, true, 2000) == 1 && r.pick(true, false, 2100) == 1 && r.pick(true, false, 2300) == 0);
        }
        {  // a native layer's pad object: A, LB and d-pad down, left stick and right trigger pushed
            alignas(8) uint8_t o[0x4B0] = {};
            const auto f = [&](size_t off, float v) { memcpy(o + off, &v, 4); };
            const auto u = [&](size_t off) { uint32_t v; memcpy(&v, o + off, 4); return v; };
            const uint32_t down = 1u << 6 | 1u << 2 | 1u << 14;
            gistub::State p{};
            CHECK(!gistub::padObject(o, &p));
            o[0x45C] = 1;
            memcpy(o + 0x30, &down, 4); memcpy(o + 0x4A8, &down, 4);
            for (const int n : {6, 2, 14}) f(0x48 + size_t(n) * 4, 1.f);
            f(0x3C, 0.9f); f(0x4C, 0.8f);
            CHECK(gistub::padObject(o, &p) && gistub::toXInput(p.buttons) == (0x1000u | 0x100u | 0x2u) && p.ly == 0.9f && p.rt == 0.8f);
            gistub::filterObject(o, ~gistub::kGiDpad, false);  // only the d-pad kept back
            CHECK(u(0x30) == (1u << 6 | 1u << 2) && u(0x4A8) == u(0x30) && u(0x48 + 14 * 4) == 0 && u(0x48 + 6 * 4) != 0 && u(0x3C) != 0);
            gistub::filterObject(o, 0, true);  // everything
            CHECK(u(0x30) == 0 && u(0x4A8) == 0 && u(0x48 + 6 * 4) == 0 && u(0x3C) == 0 && u(0x4C) == 0 && o[0x45C] == 1);
        }
        CHECK(gistub::toXInput(0x4 | 0x40 | 0x2 | 0x800 | 0x2000) == (0x1000 | 0x1 | 0x20 | 0x200 | 0x80));
    }
    {   // clothes
        const std::vector<Piece> own{{1, HAT, true}, {2, HAT, false}, {3, PANTS, true}, {4, PANTS, false}, {5, HAIR, true}, {6, SHIRT, false}, {7, 0x2D09B655, false}};
        Change c = toggle(own, 1); CHECK(c.off == V{1} && c.on.empty());
        c = toggle(own, 2); CHECK(c.off == V{1} && c.on == V{2});
        CHECK(toggle(own, 3).empty());                    // never without trousers
        c = toggle(own, 4); CHECK(c.off == V{3} && c.on == V{4});
        CHECK(toggle(own, 5).empty()); CHECK(toggle(own, 99).empty());
        const std::vector<Piece> tops = {{21, 0xF3C4B861u, true}, {22, 0x025DD593u, false}, {23, 0x022BD537u, true}, {24, 0x106D71BAu, false},
                                         {25, 0x85FC2386u, true}, {26, 0x74B680FBu, false}};
        c = toggle(tops, 22); CHECK(c.off == V{21} && c.on == V{22}); c = toggle(tops, 24); CHECK(c.off == V{23} && c.on == V{24});
        c = toggle(tops, 26); CHECK(c.off.empty() && c.on == V{26});  // socks in your shoes
        CHECK(withoutMask(own, 2).empty());               // no mask on: that's not why
        auto masked = own; masked.push_back({8, 0x31EF8D0C, true});
        c = withoutMask(masked, 2); CHECK((c.off == V{1, 8}) && c.on == V{2});
        CHECK(withoutMask(masked, 1).empty()); CHECK(withoutMask(masked, 4).empty()); CHECK(withoutMask(masked, 99).empty());
        c = changeTo(own, {2, 3, 99}); CHECK(c.off == V{1} && c.on == V{2});   // 99: sold since
        CHECK(wearing(own, {1, 3})); CHECK(!wearing(own, {1})); CHECK(!wearing(own, {}));
        CHECK(wearing(own, {1, 3, 99}));
        for (uint32_t s : {HAT, PANTS, SHIRT}) CHECK(!keptSlot(s));
        CHECK(keptSlot(HAIR));
    }
    {   // guns: two long, two short, knives never
        using K = Kind;
        const std::vector<Gun> own{{1, K::Long, false, {}}, {2, K::Long, true, {}}, {3, K::Long, false, {}}, {4, K::Short, true, {}}, {5, K::Short, false, {}}, {9, K::Other, true, {}}};
        const auto ids = [](const std::vector<Gun>& v) { V o; for (const Gun& g : v) o.push_back(g.item); return o; };
        Loadout l{"", {7}, 1, {1, 3, 4}, true};
        GunChange c = gunChange(own, l);
        CHECK(ids(c.put) == V{2}); CHECK((ids(c.take) == V{1, 3})); CHECK(c.hand == 1);
        l.setsGuns = false; c = gunChange(own, l); CHECK(c.put.empty() && c.take.empty() && !c.hand);
        c = gunChange(own, {"", {7}, 0, {}, true}); CHECK((ids(c.put) == V{2, 4})); CHECK(c.take.empty());
        c = gunChange(own, {"", {7}, 77, {77, 2, 9}, true}); CHECK(c.hand == 0 && ids(c.put) == V{4} && c.take.empty());  // 77: sold
        c = gunChange(own, {"", {7}, 3, {1, 2, 3}, true}); CHECK((ids(c.take) == V{3, 1})); CHECK((ids(c.put) == V{2, 4}));  // only two long ones fit
        // the places for guns
        const Loadout one{"", {7}, 2, {2, 4}, true}, two{"", {7}, 2, {2, 1, 4}, true}, pistol{"", {7}, 4, {4, 1, 2}, true}, none{"", {7}, 0, {}, true};
        CHECK(gunAt(one, own, K::Long, 0) == 2 && gunAt(one, own, K::Long, 1) == 0 && gunAt(one, own, K::Short, 0) == 4 && gunAt(none, own, K::Long, 0) == 0);
        CHECK(gunAt(pistol, own, K::Long, 1) == 2 && gunAt({"", {7}, 77, {77, 1}, true}, own, K::Long, 0) == 1);
        Loadout x = withGunAt(one, own, K::Long, 1, 3); CHECK(x.gun == 2); CHECK((x.guns == V{2, 3, 4})); CHECK((ids(gunChange(own, x).take) == V{3})); CHECK(gunChange(own, x).put.empty());
        CHECK((withGunAt(two, own, K::Long, 1, 3).guns == V{2, 3, 4})); CHECK((withGunAt(two, own, K::Long, 1, 0).guns == V{2, 4}));
        Loadout y = withGunAt(two, own, K::Long, 0, 3); CHECK(y.gun == 3); CHECK((y.guns == V{3, 1, 4}));  // it was in your hand: so is the new one
        y = withGunAt(two, own, K::Long, 0, 0); CHECK(y.gun == 0); CHECK((y.guns == V{1, 4}));
        y = withGunAt(two, own, K::Long, 0, 1); CHECK(y.gun == 2); CHECK((y.guns == V{2, 1, 4}));  // both stay, and so does your hand
        y = withGunAt(pistol, own, K::Long, 0, 3); CHECK(y.gun == 4); CHECK((y.guns == V{4, 3, 2}));
        y = withGunAt(pistol, own, K::Long, 0, 2); CHECK((y.guns == V{4, 2, 1}));  // they trade places
        y = withGunAt(none, own, K::Short, 1, 5); CHECK(y.gun == 0); CHECK((y.guns == V{5}));
        CHECK(withGunAt(one, own, K::Long, 1, 5) == one); CHECK(withGunAt(one, own, K::Long, 1, 77) == one); CHECK(withGunAt(one, own, K::Long, 1, 2) == one);
        CHECK(withInHand(two, 4).gun == 4); CHECK((withInHand(two, 4).guns == V{4, 2, 1})); CHECK(withInHand(two, 0).gun == 0); CHECK(withInHand(two, 3) == two);
        x.name = "Heist kit"; Store f; f.loadouts[0].push_back(x); CHECK(read(write(f)) == f);
    }
    {   // one piece of a Loadout
        const uint32_t hat = 0xA037E99Fu, shirt = 0xF3C4B861u, tee = 0x025DD593u, pants = 0x7B3AF719u;
        const std::vector<Piece> own{{1, hat, false}, {2, hat, true}, {3, shirt, true}, {4, tee, false}, {5, pants, true}};
        CHECK(layerOf(shirt) == layerOf(tee) && layerOf(hat) != layerOf(pants));
        CHECK(pieceAt({2, 3, 5}, own, layerOf(tee)) == 3); CHECK(pieceAt({3, 5}, own, hat) == 0);
        CHECK((withPiece({2, 3, 5}, own, layerOf(tee), 4) == V{2, 5, 4})); CHECK((withPiece({2, 3, 5}, own, hat, 0) == V{3, 5}));
        CHECK((withPiece({2, 3, 5}, own, hat, 2) == V{2, 3, 5})); CHECK((withPiece({3, 5, 99}, own, hat, 1) == V{3, 5, 99, 1}));
    }
    {   // searching, filtering, sorting
        const auto card = [](uint32_t item, const char* name, const char* kind, int64_t since, int power, int count, uint64_t groups) {
            Card c; c.item = item; c.name = name; c.kind = kind; c.since = since; c.power = power; c.count = count; c.groups = groups; c.find = small(name) + " " + small(kind); return c; };
        const std::vector<Card> all{card(1, "Duke 556", "Rifles", 0, 60, 1, 5), card(2, "AdB FRA", "Rifles", 9, 80, 4, 5), card(3, "Klose K17", "Handguns", 0, 30, 2, 3), card(4, "Donnie's Aviators", "Glasses", 5, 0, 9, 1)};
        using I = std::vector<int>;
        CHECK((pick(all, 0, "", nullptr, Sort::Name) == I{1, 3, 0, 2})); CHECK((pick(all, 0, "", nullptr, Sort::Newest) == I{1, 3, 2, 0}));
        CHECK((pick(all, 0, "", nullptr, Sort::Power) == I{1, 0, 2, 3})); CHECK((pick(all, 0, "", nullptr, Sort::Amount) == I{3, 1, 2, 0}));
        CHECK((pick(all, 0, "", nullptr, Sort::Kind) == I{3, 2, 1, 0})); CHECK((pick(all, 2, "", nullptr, Sort::Name) == I{1, 0})); CHECK(pick(all, 9, "", nullptr, Sort::Name).empty());
        CHECK((pick(all, 0, "DONNIES avi", nullptr, Sort::Name) == I{3})); CHECK((pick(all, 0, "donnie's", nullptr, Sort::Name) == I{3})); CHECK((pick(all, 0, "556 rifle", nullptr, Sort::Name) == I{0}));
        CHECK(pick(all, 0, "556 pistol", nullptr, Sort::Name).empty()); CHECK(pick(all, 0, "   ", nullptr, Sort::Name).size() == 4);
        const std::set<uint32_t> only{3, 4}; CHECK((pick(all, 0, "", &only, Sort::Name) == I{3, 2}));
        CHECK(small("Caf\xC3\xA9 \xC3\x89T\xC3\x89") == "cafe ete"); CHECK(small("F.R.A.") == "fra");
        for (int i = 0; i < int(Sort::kSorts); ++i) CHECK(sortName(Sort(i))[0] != 0);
    }
    {   // walking through the cards: 8 of them, 3 wide
        CHECK(walk(0, 8, 3, 1, 0) == 1); CHECK(walk(2, 8, 3, 1, 0) == -2); CHECK(walk(3, 8, 3, -1, 0) == -1); CHECK(walk(7, 8, 3, 1, 0) == -2);
        CHECK(walk(1, 8, 3, 0, 1) == 4); CHECK(walk(5, 8, 3, 0, 1) == 7); CHECK(walk(7, 8, 3, 0, 1) == 7); CHECK(walk(1, 8, 3, 0, -1) == 1); CHECK(walk(0, 0, 3, 0, 1) == -1); CHECK(walk(99, 8, 3, -1, 0) == 6);
        CHECK(scrollTo(0, 5, 5) == 1); CHECK(scrollTo(3, 1, 5) == 1); CHECK(scrollTo(2, 4, 5) == 2);
    }
    {   // a hoodie that refuses the jersey under it
        const std::vector<Piece> own = {{1, 0xF3C4B861u, true}, {2, 0x022BD537u, false}, {3, 0x7B3AF719u, true}};
        const Change c = withoutOther(own, 2);
        CHECK(c.off == std::vector<uint32_t>{1}); CHECK(c.on == std::vector<uint32_t>{2});
        CHECK(withoutOther(own, 1).empty()); CHECK(withoutOther(own, 3).empty()); CHECK(withoutOther(own, 99).empty());
        CHECK(withoutOther({{1, 0xF3C4B861u, false}, {2, 0x022BD537u, false}}, 2).empty());
    }
    {   // bikinis have layers of their own, and dresses are where trousers are
        const std::vector<Piece> own = {{1, 0x106D71BAu, true}, {2, kUnderTop, false}, {3, kLegs, true}, {4, kUnderLegs, false}, {5, 0xD1845892u, true}};
        Change c = withoutOther(own, 2); CHECK(c.off == V{1}); CHECK(c.on == V{2});
        c = withoutOther(own, 4); CHECK(c.off == V{3}); CHECK(c.on == V{4});
        CHECK(keptSlot(0xD1845892u)); CHECK(zoneOf(0xF3C4B861u) == 1); CHECK(zoneOf(0xA037E99Fu) == 0);
    }
    {   // colours by their names
        const auto is = [](const char* a, const char* b) { return std::string(colourOf(a)) == b; };
        CHECK(is("Light Gray Heather Melange", "Grey")); CHECK(is("Gold & Sapphire", "Gold")); CHECK(is("White/Navy", "White")); CHECK(is("Standard", "")); CHECK(is("", "")); CHECK(is("TAN", "Brown"));
    }
    {   // the file
        Store s; s.loadouts[0] = {{"Heist kit", {1, 0xB825F7B9}, 5, {5, 6}, true}, {"Beach", {7}, 0, {}, false}}; s.loadouts[1] = {{"Bare hands", {}, 0, {}, true}};
        s.favourites = {1, 0xFFFFFFFF}; s.since = {{1, 0}, {2, 1797494093}}; s.fresh = {2}; s.size = 2; s.hideGuns = 0; s.buttons = 2;
        CHECK(read(write(s)) == s); CHECK(read(write(Store{})) == Store{}); CHECK(read("") == Store{});
        CHECK(read("junk\nsize 9\nsize x\nfavourite zz\nhad 1\nloadout bob 00000000 - - X\nloadout jason 00000000 -\nloadout jason 00000000 1,, - X\n") == Store{});
        CHECK(read("size 2\r\nloadout lucia 00000000 any 00000001 Night out\r\n").loadouts[1].at(0).name == "Night out");
        const Store w = fromOneWheel("hide_guns=1\njason.1=298D4E30,00000005|B825F7B9,00000001\njason.3=00000000|00000001\nlucia.2=00000000,|00000001\nlucia.9=00000000|00000001\njason.on=1\n");
        CHECK(w.loadouts[0].size() == 2 && w.loadouts[1].empty()); CHECK((w.loadouts[0].at(0) == Loadout{"Loadout 1", {0xB825F7B9, 1}, 0x298D4E30, {0x298D4E30, 5}, true}));
        CHECK(!w.loadouts[0].at(1).setsGuns && w.loadouts[0].at(1).name == "Loadout 3");
    }
    {   // a whole-body loadout: pieces on the body the wardrobe doesn't list as worn (Kerosene outfits)
        CHECK(lookToKeep({1, 2}, {2, 1}).empty()); CHECK(lookToKeep({1}, {}).empty());
        CHECK((lookToKeep({1}, {1, 9}) == std::vector<uint32_t>{1, 9})); CHECK((lookToKeep({}, {9}) == std::vector<uint32_t>{9}));
        CHECK(sameLook({3, 1, 2}, {1, 2, 3})); CHECK(!sameLook({1, 2}, {1, 2, 3}));
        Loadout k{"Kerosene fit", {1}, 0, {}, false}; k.look = {1, 0xAABBCCDD, 0x12345678};
        Store s; s.loadouts[1] = {k, {"Plain", {7}, 0, {}, true}}; s.loadouts[0] = {k};
        const std::string text = write(s);
        CHECK(read(text) == s); CHECK(text.find("looks lucia 00000001,AABBCCDD,12345678") != std::string::npos);
        CHECK(read("looks jason 00000001\n") == Store{});  // no loadout before it: nothing
        CHECK(read("loadout jason 00000000 any 00000001 A\nlooks jason zz\n").loadouts[0].at(0).look.empty());
        Loadout e; e.look = {5}; CHECK(!e.empty());
    }
    {   // new things
        Store s; CHECK(notice(s, {1, 2}, 100)); CHECK(s.fresh.empty() && s.since[1] == 0); CHECK(!notice(s, {1, 2}, 200));
        CHECK(notice(s, {1, 2, 3}, 300)); CHECK(s.fresh == std::set<uint32_t>{3} && s.since[3] == 300); CHECK(!notice(s, {}, 400));
    }
    {   // the pictures of a frame the mod had no turn in: the real machine code, on lists of our own
        auto d = std::make_unique<refill::Data>();
        memset(d.get(), 0, sizeof *d);
        static uint8_t lists[2 * refill::kList];
        static uint32_t frame = 10, which = 1, went = 0;
        static const auto next = +[] { ++went; };
        const auto count = [](int i) -> uint32_t& { return *reinterpret_cast<uint32_t*>(lists + i * refill::kList + refill::kCountAt); };
        auto* code = static_cast<uint8_t*>(VirtualAlloc(nullptr, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
        refill::write(code, {uint64_t(d.get()), uint64_t(&frame), uint64_t(&which), uint64_t(lists), uint64_t(next)});
        const auto end = reinterpret_cast<void (*)()>(code);
        for (size_t i = 0; i < sizeof d->pictures; ++i) d->pictures[i] = uint8_t(i * 7 + 1);
        end(); CHECK(went == 1 && count(0) == 0 && count(1) == 0 && d->frame == 10);           // no menu: nothing
        d->count = 3; d->left = 2; d->fresh = 1; count(1) = 5; ++frame;
        end(); CHECK(count(1) == 5 && d->fresh == 0 && d->left == 2);                           // the mod drew it itself
        ++frame;
        end(); CHECK(count(1) == 8 && count(0) == 0 && d->left == 1);                           // it had no turn: put back, after the game's own
        CHECK(memcmp(lists + refill::kList + 5 * refill::kEach, d->pictures, 3 * refill::kEach) == 0);
        CHECK(lists[refill::kList + 5 * refill::kEach - 1] == 0 && lists[refill::kList + 8 * refill::kEach] == 0);
        which = 0;
        end(); CHECK(count(0) == 0 && d->still == 1 && d->paused == 0);                         // the same frame again
        end(); CHECK(count(0) == 0 && d->still == 2 && d->paused == 1 && d->left == 1);         // paused
        ++frame; count(0) = 398;
        end(); CHECK(count(0) == 398 && d->still == 0 && d->paused == 1 && d->left == 0);       // on again; no room: none
        ++frame; count(0) = 0;
        end(); CHECK(count(0) == 0);                                                            // not for ever
        d->count = refill::kMost; d->left = 1; ++frame;
        end(); CHECK(count(0) == 400 && count(1) == 8 && memcmp(lists, d->pictures, sizeof d->pictures) == 0);
        CHECK(went == 8);
        VirtualFree(code, 0, MEM_RELEASE);
    }
    {   // pictures to be made: each thing once, many at a time, never two runs at once
        Wants w;
        w.ask(1); w.ask(2); w.ask(1);
        CHECK(w.take(0, true).empty());                                   // one is running: wait
        CHECK((w.take(0, false) == std::vector<uint32_t>{1, 2}));
        w.ask(1); w.ask(3);
        CHECK(w.take(1000, false).empty());                               // not again so soon
        CHECK((w.take(6000, false) == std::vector<uint32_t>{3}));         // 1 was asked for already
        w.maybe(4, 10000); w.maybe(4, 11000);
        CHECK(w.take(20000, false).empty());                              // the game may still bring its own
        w.maybe(4, 12500);
        CHECK((w.take(20000, false) == std::vector<uint32_t>{4}));
        CHECK(wantList({0x4ACC38EEu, 7}) == "4ACC38EE\n00000007\n");
    }
    {  // keys: names, swaps, what a key means, the ini
        using namespace keys;
        Binds b;
        CHECK(b.key[Open] == 'N' && b.pad[PHold] == kRb && b.pad[POpen] == kDown);
        CHECK(keyName('N') == "N" && keyName(0x76) == "F7" && keyName(0x61) == "NUM1" && keyName(0xDB) == "[" && keyName(0x0D).empty());
        CHECK(keyOf("f7") == 0x76 && keyOf(" n ") == 'N' && keyOf("enter") == 0 && keyOf("") == 0 && keyOf("\\") == 0xDC);
        CHECK(!canBeKey(0x1B) && !canBeKey(0x25) && !canBeKey(0x20) && !canBeKey(0x10) && canBeKey('K'));
        CHECK(meaning(b, 'N') == 'N' && meaning(b, 0x25) == 0x25 && meaning(b, 'K') == 'K');
        set(b, Open, 0x76);  // F7: free
        CHECK(b.key[Open] == 0x76 && meaning(b, 0x76) == 'N' && meaning(b, 'N') == 0);  // N does nothing now
        set(b, Second, 'F');  // F was Favourite's: they swap
        CHECK(b.key[Second] == 'F' && b.key[Favourite] == 'X' && meaning(b, 'F') == 'X' && meaning(b, 'X') == 'F');
        set(b, Undo, 0x0D);  // Enter always works: refused
        CHECK(b.key[Undo] == 'U');
        CHECK(meaningPad(b, kA | kUp) == (kA | kUp));
        setPad(b, PDo, kY);  // swaps with Favourite
        CHECK(b.pad[PDo] == kY && b.pad[PFavourite] == kA && meaningPad(b, kY) == kA && meaningPad(b, kA) == kY);
        setPad(b, PUndo, kDown);  // the d-pad moves on the screen: refused
        CHECK(b.pad[PUndo] == kLs);
        setPad(b, PHold, kLb);  // the combo is its own group: LB stays Tab to the left too
        CHECK(b.pad[PHold] == kLb && b.pad[PTabPrev] == kLb && b.pad[PTabNext] == kRb);
        setPad(b, POpen, kUp);  // swaps with Quick
        CHECK(b.pad[POpen] == kUp && b.pad[PQuick] == kDown);
        Store st;
        st.binds = b;
        const Store back = read(write(st));
        CHECK(back.binds == b);
        Store hand = read("key open F8\nkey second q\npad hold LB\nkey undo nonsense\npad do\n");
        CHECK(hand.binds.key[Open] == 0x77 && hand.binds.key[Second] == 'Q' && hand.binds.key[TabPrev] == 'X' && hand.binds.key[Undo] == 'U');
        CHECK(hand.binds.pad[PHold] == kLb && hand.binds.pad[PDo] == kA);
        CHECK(read("size 2\n").binds == Binds{});
    }
    printf("%d checks, %d failed\n", g_all, g_bad);
    return g_bad != 0;
}
