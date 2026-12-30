#include "core.h"

#include <algorithm>
#include <charconv>
#include <cstdio>
#include <numeric>

namespace dp {
namespace {
bool in(const std::vector<uint32_t>& v, uint32_t h) { return std::find(v.begin(), v.end(), h) != v.end(); }
void add(std::vector<uint32_t>& v, uint32_t h) { if (!in(v, h)) v.push_back(h); }
std::string_view line(std::string_view& text) {
    const size_t e = text.find('\n');
    std::string_view l = text.substr(0, e);
    text = e == std::string_view::npos ? std::string_view() : text.substr(e + 1);
    if (!l.empty() && l.back() == '\r') l.remove_suffix(1);
    return l;
}
bool hex(std::string_view t, uint32_t* v) {
    if (t.size() != 8) return false;
    const auto r = std::from_chars(t.data(), t.data() + t.size(), *v, 16);
    return r.ec == std::errc() && r.ptr == t.data() + t.size();
}
}  // namespace

bool keptSlot(uint32_t s) {
    switch (s) {
        case 0xC428C925u:  // hair colour
        case 0x68146FBFu:  // hair
        case 0x1EEEB258u:  // beard
        case 0x104DDB0Au:  // beard and brow colour
        case 0xDA736954u:  // chest hair
        case 0xD1845892u:  // make-up
        case 0x20F5CBCBu:  // the body itself
        case 0x6E6BA5FEu: return true;
        default: return false;
    }
}
// What can't be worn together: one of each kind, and the game refuses a shirt with a T-shirt.
uint32_t layerOf(uint32_t s) {
    switch (s) {
        case 0xF3C4B861u: return 0x025DD593u;  // shirt, T-shirt
        case 0x022BD537u: return 0x106D71BAu;  // jacket, hoodie
        default: return s;
    }
}
int zoneOf(uint32_t s) {
    switch (layerOf(s)) {
        case 0x106D71BAu: case 0x025DD593u: case kUnderTop: return 1;
        case kLegs: case kUnderLegs: return 2;  // dresses too
        default: return 0;
    }
}
bool canGoBare(uint32_t s) { return s != 0x7B3AF719u; }

Change toggle(const std::vector<Piece>& owned, uint32_t item) {
    Change c;
    const auto it = std::find_if(owned.begin(), owned.end(), [&](const Piece& p) { return p.item == item; });
    if (it == owned.end() || keptSlot(it->slot)) return c;
    if (it->worn) {
        if (canGoBare(it->slot)) c.off.push_back(item);
        return c;
    }
    for (const Piece& p : owned)
        if (p.worn && layerOf(p.slot) == layerOf(it->slot)) add(c.off, p.item);
    c.on.push_back(item);
    return c;
}
Change withoutMask(const std::vector<Piece>& owned, uint32_t item) {
    Change c = toggle(owned, item);
    const auto it = std::find_if(owned.begin(), owned.end(), [&](const Piece& p) { return p.item == item; });
    if (c.on.empty() || (it->slot != 0xA037E99Fu && it->slot != 0x671DF70Du)) return {};
    const size_t had = c.off.size();
    for (const Piece& p : owned)
        if (p.worn && p.slot == 0x31EF8D0Cu) add(c.off, p.item);
    return c.off.size() > had ? c : Change{};
}
Change withoutOther(const std::vector<Piece>& owned, uint32_t item) {
    Change c = toggle(owned, item);
    const auto it = std::find_if(owned.begin(), owned.end(), [&](const Piece& p) { return p.item == item; });
    if (c.on.empty()) return {};
    const size_t had = c.off.size();
    for (const Piece& p : owned)
        if (p.worn && zoneOf(it->slot) && zoneOf(p.slot) == zoneOf(it->slot)) add(c.off, p.item);
    return c.off.size() > had ? c : Change{};
}
Change changeTo(const std::vector<Piece>& owned, const std::vector<uint32_t>& want) {
    Change c;
    for (const Piece& p : owned) {
        if (keptSlot(p.slot)) continue;
        if (p.worn && !in(want, p.item)) add(c.off, p.item);
        if (!p.worn && in(want, p.item)) add(c.on, p.item);
    }
    return c;
}
bool wearing(const std::vector<Piece>& owned, const std::vector<uint32_t>& want) {
    return !want.empty() && changeTo(owned, want).empty();
}

uint32_t pieceAt(const std::vector<uint32_t>& clothes, const std::vector<Piece>& owned, uint32_t layer) {
    for (const Piece& p : owned)
        if (layerOf(p.slot) == layer && in(clothes, p.item)) return p.item;
    return 0;
}
std::vector<uint32_t> withPiece(std::vector<uint32_t> clothes, const std::vector<Piece>& owned, uint32_t layer, uint32_t item) {
    for (const Piece& p : owned)
        if (layerOf(p.slot) == layer && p.item != item) clothes.erase(std::remove(clothes.begin(), clothes.end(), p.item), clothes.end());
    if (item) add(clothes, item);
    return clothes;
}
std::vector<uint32_t> worn(const std::vector<Piece>& owned) {
    std::vector<uint32_t> v;
    for (const Piece& p : owned) if (p.worn && !keptSlot(p.slot)) v.push_back(p.item);
    return v;
}

static const Gun* gunOf(const std::vector<Gun>& owned, uint32_t item) {
    const Gun* found = nullptr;
    for (const Gun& g : owned)
        if (g.item == item && g.kind != Kind::Other && (!found || (g.carried && !found->carried))) found = &g;
    return found;
}
static std::vector<const Gun*> wanted(const std::vector<Gun>& owned, const Loadout& l) {
    std::vector<uint32_t> items;
    if (l.gun) items.push_back(l.gun);
    for (uint32_t g : l.guns) add(items, g);
    std::vector<const Gun*> v;
    int had[3] = {};
    for (uint32_t i : items)  // sold since: left out
        if (const Gun* g = gunOf(owned, i); g && had[int(g->kind)]++ < kMostOfAKind) v.push_back(g);
    return v;
}
GunChange gunChange(const std::vector<Gun>& owned, const Loadout& l) {
    GunChange c;
    if (!l.setsGuns) return c;
    const auto want = wanted(owned, l);
    for (const Gun& g : owned)
        if (g.carried && g.kind != Kind::Other && std::none_of(want.begin(), want.end(), [&](const Gun* w) { return w->item == g.item; })) c.put.push_back(g);
    for (const Gun* g : want) {
        if (!g->carried) c.take.push_back(*g);
        if (g->item == l.gun) c.hand = l.gun;
    }
    return c;
}

static std::vector<uint32_t> gunsOf(const Loadout& l, const std::vector<Gun>& owned, Kind kind) {
    std::vector<uint32_t> v;
    for (const Gun* g : wanted(owned, l)) if (g->kind == kind) v.push_back(g->item);
    return v;
}
uint32_t gunAt(const Loadout& l, const std::vector<Gun>& owned, Kind kind, int n) {
    const auto v = gunsOf(l, owned, kind);
    return size_t(n) < v.size() ? v[size_t(n)] : 0;
}
Loadout withInHand(Loadout l, uint32_t item) {
    if (item && !in(l.guns, item)) return l;
    l.gun = item;
    if (const auto it = std::find(l.guns.begin(), l.guns.end(), item); it != l.guns.end()) std::rotate(l.guns.begin(), it, it + 1);
    return l;
}
Loadout withGunAt(Loadout l, const std::vector<Gun>& owned, Kind kind, int n, uint32_t item) {
    const Gun* g = gunOf(owned, item);
    if (item && (!g || g->kind != kind)) return l;
    const auto was = gunsOf(l, owned, kind);
    auto v = was;
    const uint32_t old = size_t(n) < v.size() ? v[size_t(n)] : 0;
    if (const auto it = std::find(v.begin(), v.end(), item); item && it != v.end()) {
        if (old) std::swap(*it, v[size_t(n)]);
    } else if (old && item) v[size_t(n)] = item;
    else if (old) v.erase(v.begin() + n);
    else if (item) v.push_back(item);
    std::vector<uint32_t> guns;
    for (uint32_t x : l.guns) if (!in(was, x)) guns.push_back(x);
    guns.insert(guns.begin(), v.begin(), v.end());
    const bool lost = l.gun && !in(guns, l.gun);  // the one in your hand was swapped: the new one takes its place there
    l.guns = std::move(guns);
    l.setsGuns = true;
    return withInHand(std::move(l), lost ? item : l.gun);
}

Loadout carried(const std::vector<Gun>& owned, uint32_t hand) {
    Loadout l;
    for (const Gun& g : owned) {
        if (!g.carried || g.kind == Kind::Other || in(l.guns, g.item)) continue;
        if (g.item == hand) { l.gun = hand; l.guns.insert(l.guns.begin(), hand); }
        else l.guns.push_back(g.item);
    }
    return l;
}
bool carrying(const std::vector<Gun>& owned, const Loadout& want) {
    const GunChange c = gunChange(owned, want);
    return c.put.empty() && c.take.empty();
}

const char* sortName(Sort s) {
    static constexpr const char* kNames[] = {"Newest", "Name", "Kind", "Power", "Amount"};
    return kNames[int(s)];
}
std::string small(std::string_view s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        const uint8_t c = uint8_t(s[i]);
        if (c >= 'A' && c <= 'Z') o += char(c + 32);
        else if (c == 0xC3 && i + 1 < s.size()) {  // the accented letters of Western Europe
            static constexpr char kPlain[] = "aaaaaaaceeeeiiiidnooooo ouuuuypsaaaaaaaceeeeiiiidnooooo ouuuuypy";
            const uint8_t d = uint8_t(s[++i]);
            if (d >= 0x80 && d < 0xC0) o += kPlain[d - 0x80];
        } else if (c == 0xC2 && i + 1 < s.size()) { ++i; o += ' '; }
        else if (c == '\'' || c == '.') continue;  // "fra." and "fra", "donnies" and "donnie's"
        else o += char(c);
    }
    return o;
}
bool matches(const Card& c, std::string_view query) {
    const std::string q = small(query);
    for (size_t i = 0; i < q.size();) {
        const size_t e = std::min(q.find(' ', i), q.size());
        if (e > i && c.find.find(q.substr(i, e - i)) == std::string::npos) return false;
        i = e + 1;
    }
    return true;
}
std::vector<int> pick(const std::vector<Card>& all, int filter, std::string_view query, const std::set<uint32_t>* only, Sort sort) {
    std::vector<int> v;
    for (size_t i = 0; i < all.size(); ++i) {
        const Card& c = all[i];
        if (!(c.groups >> filter & 1) || (only && !only->count(c.item)) || !matches(c, query)) continue;
        v.push_back(int(i));
    }
    std::stable_sort(v.begin(), v.end(), [&](int x, int y) {
        const Card &a = all[size_t(x)], &b = all[size_t(y)];
        if (sort == Sort::Newest && a.since != b.since) return a.since > b.since;
        if (sort == Sort::Newest && a.first != b.first) return a.first;
        if (sort == Sort::Power && a.power != b.power) return a.power > b.power;
        if (sort == Sort::Amount && a.count + a.theirs != b.count + b.theirs) return a.count + a.theirs > b.count + b.theirs;
        if ((sort == Sort::Kind || sort == Sort::Newest) && a.kind != b.kind) return a.kind < b.kind;
        return a.name != b.name ? a.name < b.name : a.under < b.under;
    });
    return v;
}
int walk(int at, int n, int columns, int dx, int dy) {
    if (n <= 0) return dx > 0 ? -2 : -1;
    at = std::clamp(at, 0, n - 1);
    if (dx < 0) return at % columns ? at - 1 : -1;
    if (dx > 0) return at % columns == columns - 1 || at == n - 1 ? -2 : at + 1;
    const int to = at + dy * columns;
    if (to < 0) return at;
    if (to >= n) return at / columns < (n - 1) / columns ? n - 1 : at;  // the last row can be shorter
    return to;
}
int scrollTo(int firstRow, int row, int rows) {
    if (row < firstRow) return row;
    return row >= firstRow + rows ? row - rows + 1 : firstRow;
}
const char* colourOf(std::string_view variant) {
    static constexpr struct { const char *word, *is; } kWords[] = {  // the colour named first is the main one
        {"black", "Black"}, {"onyx", "Black"}, {"ebony", "Black"}, {"charcoal", "Grey"}, {"gray", "Grey"}, {"grey", "Grey"}, {"graphite", "Grey"}, {"slate", "Grey"}, {"silver", "Silver"},
        {"chrome", "Silver"}, {"steel", "Silver"}, {"platinum", "Silver"}, {"white", "White"}, {"cream", "White"}, {"ivory", "White"}, {"gold", "Gold"}, {"navy", "Blue"}, {"blue", "Blue"},
        {"teal", "Green"}, {"turquoise", "Blue"}, {"indigo", "Blue"}, {"denim", "Blue"}, {"green", "Green"}, {"olive", "Green"}, {"khaki", "Brown"}, {"camo", "Green"}, {"mint", "Green"}, {"lime", "Green"},
        {"red", "Red"}, {"burgundy", "Red"}, {"maroon", "Red"}, {"crimson", "Red"}, {"pink", "Pink"}, {"magenta", "Pink"}, {"rose", "Pink"}, {"purple", "Purple"}, {"violet", "Purple"}, {"lilac", "Purple"},
        {"lavender", "Purple"}, {"orange", "Orange"}, {"coral", "Orange"}, {"yellow", "Yellow"}, {"mustard", "Yellow"}, {"brown", "Brown"}, {"tan", "Brown"}, {"beige", "Brown"}, {"taupe", "Brown"},
        {"sand", "Brown"}, {"tortoise", "Brown"}};
    const std::string s = small(variant);
    size_t first = std::string::npos;
    const char* is = "";
    for (const auto& w : kWords) {
        const size_t len = std::string_view(w.word).size();
        for (size_t at = s.find(w.word); at != std::string::npos; at = s.find(w.word, at + 1)) {
            const auto letter = [&](size_t i) { return i < s.size() && s[i] >= 'a' && s[i] <= 'z'; };
            if ((at && letter(at - 1)) || letter(at + len)) continue;  // "tan" isn't in "standard"
            if (at < first) { first = at; is = w.is; }
            break;
        }
    }
    return is;
}

namespace {
std::string codes(const std::vector<uint32_t>& v) {
    std::string s;
    char b[16];
    for (uint32_t h : v) {
        snprintf(b, sizeof b, "%s%08X", s.empty() ? "" : ",", h);
        s += b;
    }
    return s.empty() ? "-" : s;
}
std::string_view word(std::string_view& l) {  // up to the next space
    const size_t e = std::min(l.find(' '), l.size());
    const std::string_view w = l.substr(0, e);
    l.remove_prefix(std::min(e + 1, l.size()));
    return w;
}
bool codes(std::string_view t, std::vector<uint32_t>* v) {
    if (t == "-") return true;
    while (!t.empty()) {
        const size_t e = std::min(t.find(','), t.size());
        uint32_t h = 0;
        if (!hex(t.substr(0, e), &h) || !h || v->size() >= 64) return false;
        add(*v, h);
        t.remove_prefix(std::min(e + 1, t.size()));
    }
    return !v->empty();
}
bool number(std::string_view t, int64_t* v) {
    const auto r = std::from_chars(t.data(), t.data() + t.size(), *v);
    return r.ec == std::errc() && r.ptr == t.data() + t.size();
}
struct Setting { const char* name; int Store::*at; int most; };
constexpr Setting kSettings[] = {{"size", &Store::size, 2}, {"names", &Store::names, 1}, {"hideguns", &Store::hideGuns, 1}, {"buttons", &Store::buttons, 2}};
}  // namespace

std::vector<uint32_t> lookToKeep(const std::vector<uint32_t>& clothes, const std::vector<uint32_t>& body) {
    for (uint32_t b : body)
        if (std::find(clothes.begin(), clothes.end(), b) == clothes.end()) return body;
    return {};
}
bool sameLook(std::vector<uint32_t> a, std::vector<uint32_t> b) {
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    return a == b;
}
std::string write(const Store& v) {
    std::string s = "# Deep Pockets. One thing a line; a line that makes no sense is skipped.\n";
    char b[64];
    for (const Setting& k : kSettings) s += std::string(k.name) + ' ' + std::to_string(v.*k.at) + '\n';
    s += "# Keys and controller buttons: change them here before the game starts, or in Settings > Keys. Key names: A to Z,\n"
         "# 0 to 9, F1 to F24, NUM0 to NUM9, [ ] / ; = , - . ` \\ ', INSERT, DELETE, HOME, END. Buttons: A B X Y LB RB LT RT LS RS\n"
         "# VIEW MENU UP DOWN LEFT RIGHT. A key another action has: the two swap.\n";
    s += keys::write(v.binds);
    for (size_t w = 0; w < 2; ++w)
        for (const Loadout& l : v.loadouts[w]) {  // loadout who hand guns clothes name
            snprintf(b, sizeof b, "loadout %s %08X ", w ? "lucia" : "jason", l.gun);
            s += b + (l.setsGuns ? codes(l.guns) : std::string("any")) + ' ' + codes(l.clothes) + ' ' + l.name + '\n';
            if (!l.look.empty()) s += std::string("looks ") + (w ? "lucia " : "jason ") + codes(l.look) + '\n';  // goes with the line above
        }
    for (uint32_t h : v.favourites) { snprintf(b, sizeof b, "favourite %08X\n", h); s += b; }
    for (const auto& [h, t] : v.since) { snprintf(b, sizeof b, "had %08X %lld%s\n", h, static_cast<long long>(t), v.fresh.count(h) ? " new" : ""); s += b; }
    return s;
}
Store read(std::string_view text) {
    Store v;
    while (!text.empty()) {
        std::string_view l = line(text);
        const std::string_view what = word(l);
        uint32_t h = 0;
        int64_t n = 0;
        for (const Setting& k : kSettings)
            if (what == k.name && number(l, &n) && n >= 0 && n <= k.most) v.*k.at = int(n);
        if (keys::readLine(v.binds, what, l)) continue;
        if (what == "favourite" && hex(l, &h)) v.favourites.insert(h);
        if (what == "had" && hex(word(l), &h) && number(word(l), &n)) {
            v.since[h] = n;
            if (l == "new") v.fresh.insert(h);
        }
        if (what == "loadout") {
            const std::string_view who = word(l), hand = word(l), guns = word(l), clothes = word(l);
            Loadout o;
            o.setsGuns = guns != "any";
            if ((who != "jason" && who != "lucia") || !hex(hand, &o.gun) || (o.setsGuns && !codes(guns, &o.guns)) || !codes(clothes, &o.clothes) || l.empty()) continue;
            if (o.gun && !in(o.guns, o.gun)) o.gun = 0;
            o.name = l.substr(0, 40);
            v.loadouts[who == "lucia"].push_back(std::move(o));
        }
        if (what == "looks") {
            const std::string_view who = word(l);
            auto& list = v.loadouts[who == "lucia"];
            std::vector<uint32_t> look;
            if ((who == "jason" || who == "lucia") && !list.empty() && list.back().look.empty() && codes(word(l), &look)) list.back().look = look;
        }
    }
    return v;
}
Store fromOneWheel(std::string_view text) {  // jason.3=hand,gun,gun|clothes,clothes
    Store v;
    while (!text.empty()) {
        const std::string_view l = line(text);
        const bool lucia = l.starts_with("lucia.");
        if ((!lucia && !l.starts_with("jason.")) || l.size() < 17 || l[6] < '1' || l[6] > '7' || l[7] != '=') continue;
        const size_t bar = l.find('|');
        if (bar == std::string_view::npos || bar < 16) continue;
        Loadout o;
        o.name = std::string("Loadout ") + l[6];
        if (!hex(l.substr(8, 8), &o.gun) || !codes(l.substr(bar + 1), &o.clothes)) continue;
        o.setsGuns = o.gun || bar > 16;
        if (o.gun) o.guns.push_back(o.gun);
        bool good = true;
        for (size_t i = 16; good && i < bar; i += 9) {
            uint32_t g = 0;
            good = l[i] == ',' && i + 9 <= bar && hex(l.substr(i + 1, 8), &g);
            if (good && g) add(o.guns, g);
        }
        if (good) v.loadouts[lucia].push_back(std::move(o));
    }
    return v;
}
bool notice(Store& s, const std::vector<uint32_t>& owned, int64_t now) {
    const bool first = s.since.empty();
    bool changed = false;
    for (uint32_t h : owned) {
        if (!s.since.emplace(h, first ? 0 : now).second) continue;
        changed = true;
        if (!first) s.fresh.insert(h);
    }
    return changed;
}

// ---- Pictures to be made -------------------------------------------------------------------------------------
std::vector<uint32_t> Wants::take(uint64_t now, bool working) {
    if (working || list_.empty() || now < next_) return {};
    next_ = now + 5000;
    return std::exchange(list_, {});
}
std::string wantList(const std::vector<uint32_t>& items) {
    std::string s;
    char b[12];
    for (const uint32_t i : items) { snprintf(b, sizeof b, "%08X\n", i); s += b; }
    return s;
}

}  // namespace dp
