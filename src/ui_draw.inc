// Part of ui.cpp: what the screen looks like. Drawn anew every turn; what can be clicked is noted down on the way.

void hot(float x, float y, float w, float h, Zone z, int n, uint32_t item, Do go) { g_hots.push_back({x, y, w, h, z, n, item, std::move(go)}); }
bool over(float x, float y, float w, float h) { return !S.pad && !D.on && M.x >= x && M.x < x + w && M.y >= y && M.y < y + h; }
bool keyboard() { return store().buttons == 1 || (store().buttons == 0 && !S.pad); }
// The text of a key or button that is drawn: kept here, so that it lasts while the screen is drawn.
const char* kept(std::map<std::string, std::string>& m, const char* was, std::string now) {
    std::string& v = m[was];
    if (v != now) v = std::move(now);
    return v.c_str();
}
// A key by its usual name ("Q"): the one the player gave that action.
const char* keyLabel(const char* usual) {
    static std::map<std::string, std::string> m;
    for (int i = 0; i < keys::kActs; ++i)
        if (keys::keyName(keys::kAct[i].def) == usual) return kept(m, usual, keys::keyName(store().binds.key[size_t(i)]));
    return usual;
}
// A button by its usual name ("LB", "hold A"): the one the player gave that action, by its Xbox name.
const char* btnLabel(const char* usual) {
    static std::map<std::string, std::string> m;
    if (!strncmp(usual, "hold ", 5)) return kept(m, usual, std::string("hold ") + btnLabel(usual + 5));
    for (int i = 0; i < keys::kPadInScreen; ++i)
        if (padPlain(keys::kPadAct[i].def) == usual) return kept(m, usual, padPlain(store().binds.pad[size_t(i)]));
    return usual;
}
const char* cap(const char* key, const char* pad) { return keyboard() ? keyLabel(key) : btnLabel(pad); }
// A controller's buttons by the names on it: Xbox's, or a PlayStation pad's when one is there.
const char* padName(const char* s) {
    if (keyboard()) return s;
    static std::map<std::string, std::string> m;
    return kept(m, s, psName(s));
}
float drawCap(float x, float cy, const char* s, bool dark = false) {  // a key or a button
    s = padName(s);
    const float w = std::max(22.0f, art::width(s, 12) + 12);
    art::box(x, cy - 11, w, 22, dark ? kInk : kWhite);
    art::text(s, x + w / 2, cy, 12, dark ? kWhite : kInk, 1, false);
    return w;
}
uint64_t kindPicture(uint32_t item) {  // what stands for a thing the game has no picture of
    if (cardOf(Clothes, item)) return clothKind(item).picture;
    if (weapon(item)) return pic::gun;
    constexpr uint64_t kIs[] = {pic::cards, pic::gem, pic::book, pic::book, pic::book, pic::me, pic::gem, pic::book, pic::food, pic::heart, pic::gear, pic::box, pic::deer, pic::box};
    const int g = bag::groupOf(item);
    return g >= 0 && g < int(std::size(kIs)) ? kIs[g] : pic::box;
}
void drawThing(uint32_t item, float x, float y, float w, float h, float strength = 1, bool large = false) {
    const db::Info& i = db::of(item);
    const bool cloth = cardOf(Clothes, item) != nullptr;
    if (cloth || !i.own || !art::has(i.picture))  // the game has one cap for every cap
        if (const int p = photos::of(item, cloth || !i.own); p >= 0) return art::photo(p, x, y, w, h);
    if (large && i.large && art::has(i.large)) return art::icon(i.large, x, y, w, h, strength);
    if (i.picture && art::has(i.picture)) return art::icon(i.picture, x, y, w, h, strength);
    const float k = cloth ? .1f : .26f;
    art::icon(kindPicture(item), x + w * k, y + h * k, w * (1 - 2 * k), h * (1 - 2 * k), strength * .8f);
}

// ---- The top ---------------------------------------------------------------------------------------------------------
std::string money(int64_t n) {
    std::string s = std::to_string(n);
    for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ",");
    return "$" + s;
}
void bar(float x, float y, float w, float h, float part, uint32_t c) {
    art::box(x, y, w, h, 0x0B0F1AB0);
    art::box(x, y, w * std::clamp(part, 0.0f, 1.0f), h, c);
}
void drawTop(const Ped& me) {
    // Whose things these are: Jason and Lucia at the top left, one press apart. The teal line is the one you play.
    constexpr float kChip = 78;
    float x = 24;
    for (int p = 0; p < 2; ++p) {
        if (!S.bag.who[p].there) continue;
        const bool is = p == S.who;
        art::box(x, 17, kChip, 32, is ? kWhite : over(x, 17, kChip, 32) ? 0x2A3145E0 : kPanel);
        art::tinted(pic::me, x + 8, 24, 18, 18, is ? kInk : kWhite);
        art::text(kPeople[p], x + 30, 33, 15, is ? kInk : kWhite, 0, !is);
        if (p == S.me) art::box(x, 49, kChip, 3, kTeal);
        hot(x, 17, kChip, 32, kWho, p, 0, [p] { show(p); });
        x += kChip + 4;
    }
    if (S.bag.who[0].there && S.bag.who[1].there) {
        const float k = drawCap(x + 2, 33, cap("C", "View"));
        hot(x + 2, 22, k, 22, kButton, 0, 0, [] { show(other()); });
        x += k + 2;
    }
    const float health = float(vh::invoke<int>(0x158C3F087DC97878ull, me)), most = float(vh::invoke<int>(0x92E8F3C3EA28A89Full, me, FALSE));
    const float breath = vh::invoke<float>(0x76C5574A88A5E358ull, me), full = vh::invoke<float>(0x49EC11AA34BD501Dull, me);
    bar(x + 8, 24, 92, 7, most > 0 ? health / most : 0, kPink);
    bar(x + 8, 35, 92, 7, full > 0 ? breath / full : 0, kTeal);

    float total = 0, w[kTabs];
    for (int t = 0; t < kTabs; ++t) total += w[t] = art::width(kTabIs[t].name, 15) + 48;
    x = 640 - total / 2;
    drawCap(x - 30, 33, cap("Q", "LB"));
    for (int t = 0; t < kTabs; ++t) {
        const bool is = t == S.tab;
        art::box(x, 17, w[t] - 2, 32, is ? kWhite : over(x, 17, w[t] - 2, 32) ? 0x2A3145E0 : kPanel);
        art::tinted(kTabIs[t].icon, x + 10, 24, 18, 18, is ? kInk : kWhite);
        art::text(kTabIs[t].name, x + 34, 33, 15, is ? kInk : kWhite, 0, !is);
        if (!S.query.empty() && t != Loadouts) {  // how much of the search is on the other tabs
            const std::string n = std::to_string(S.hits[t]);
            const float nw = std::max(16.0f, art::width(n, 10) + 8);
            art::box(x + w[t] - nw + 2, 9, nw, 14, S.hits[t] ? kTeal : 0x4A5266FF);
            art::text(n, x + w[t] - nw / 2 + 2, 16, 10, S.hits[t] ? kInk : kSoft, 1, false);
        } else if (S.news[t]) {
            art::box(x + w[t] - 13, 14, 8, 8, kPink);
        }
        hot(x, 17, w[t] - 2, 32, kTabZ, t, 0, [t] { goTab(t); });
        x += w[t];
    }
    drawCap(x + 6, 33, cap("E", "RB"));

    art::box(1224, 17, 32, 32, over(1224, 17, 32, 32) ? 0x2A3145E0 : kPanel);
    art::icon(pic::gear, 1231, 24, 18, 18);
    hot(1224, 17, 32, 32, kButton, 0, 0, [] { settings(); });
    const std::string cash = money(S.bag.cash);
    art::text(cash, 1212, 33, 16, kWhite, 2);
    art::icon(pic::wallet, 1212 - art::width(cash, 16) - 26, 24, 18, 18);
}

// ---- Filters, search, sorting ----------------------------------------------------------------------------------------
void chip(float& x, const std::string& s, bool is, Zone z, int n, Do go) {
    const float w = art::width(s, 13) + 20;
    art::box(x, 60, w, 28, is ? kWhite : over(x, 60, w, 28) ? 0x2A3145E0 : kPanel);
    art::text(s, x + 10, 74, 13, is ? kInk : kWhite, 0, !is);
    hot(x, 60, w, 28, z, n, 0, std::move(go));
    x += w + 4;
}
void drawFilters() {
    if (S.tab == Loadouts) return;
    float x = 24;
    if (!keyboard()) x += drawCap(x, 74, btnLabel("LT")) + 6;
    for (size_t i = 0; i < kFilters[S.tab].size(); ++i) {
        const Filter& f = kFilters[S.tab][i];
        if (i && !anyIn(S.tab, f.bit)) continue;  // nothing of yours in it
        chip(x, f.name, int(i) == S.filter[S.tab], kChip, int(i), [i] { goFilter(int(i)); });
    }
    if (!keyboard()) drawCap(x + 2, 74, btnLabel("RT"));

    const std::string by = sortName(sortOf(S.tab));
    const float sw = art::width(by, 13) + 20;
    x = 1256 - sw;
    chip(x, by, false, kButton, 0, [] { sortBy(); });
    x = 1256 - sw - 4 - 190;  // the search
    art::box(x, 60, 190, 28, S.typing ? 0x1B2236F0 : kPanel);
    if (S.typing) art::box(x, 86, 190, 2, kTeal);
    art::icon(pic::find, x + 8, 67, 14, 14);
    const bool blink = S.typing && now() / 500 % 2 == 0;
    if (S.query.empty() && !S.typing) art::text("Search", x + 30, 74, 13, kSoft);
    else art::text(art::fitted(S.query, 13, 128) + (blink ? "|" : ""), x + 30, 74, 13, kWhite);
    hot(x, 60, 190, 28, kButton, 0, 0, [] { S.typing = true; });
    if (!S.query.empty()) {
        art::icon(pic::no, x + 168, 67, 14, 14);
        hot(x + 162, 60, 28, 28, kButton, 0, 0, [] { search(""); S.typing = false; });
    } else if (keyboard() && !S.typing) {
        drawCap(x + 163, 74, keyLabel("/"));
    }
    x -= 32;
    art::box(x, 60, 28, 28, S.only ? kGold : over(x, 60, 28, 28) ? 0x2A3145E0 : kPanel);
    art::tinted(pic::star, x + 6, 66, 16, 16, S.only ? kInk : kWhite);
    hot(x, 60, 28, 28, kStar, 0, 0, [] { S.only = !S.only; S.row[S.tab] = 0; relist(); });
    if (S.tab == Clothes) {
        const std::string c = S.colour.empty() ? "Colour" : S.colour;
        x -= art::width(c, 13) + 24;
        chip(x, c, !S.colour.empty(), kButton, 0, [] { chooseColour(); });
    }
}

// ---- What you have on ------------------------------------------------------------------------------------------------
void select(uint32_t item) {
    S.sel[S.tab] = item;
    S.detail = 0;
    if (store().fresh.erase(item)) { H->save(); relist(); }
}
void pickLeft(int tab, uint32_t item, int at) {
    if (S.tab != tab) goTab(tab);
    if (!S.query.empty() || S.filter[tab]) { S.query.clear(); S.filter[tab] = 0; relist(); }
    select(item);
    S.leftAt = at;
}
void place(float x, float y, float w, float h, uint32_t item, int tab, uint64_t icon, const char* empty, int count = 0) {
    const bool mine = item && tab == S.tab;
    const int at = mine ? int(g_left.size()) : -1;
    if (mine) g_left.push_back(item);
    const bool lit = item && over(x, y, w, h), named = h >= 60;
    art::box(x, y, w, h, !item ? 0x11152070 : lit ? kTileLit : kTile);
    if (item) drawThing(item, x + 4, y + 3, w - 8, h - (named ? 22 : 6));
    else art::icon(icon, x + w / 2 - 16, y + h / 2 - (named ? 26 : 16), 32, 32, .4f);
    if (named) {
        art::box(x, y + h - 18, w, 18, kFoot);
        art::text(art::fitted(item ? nameOf(item) : empty, 11, w - 10), x + 5, y + h - 9, 11, item ? kWhite : kSoft);
    }
    if (count > 1) {
        const std::string n = std::to_string(count);
        const float nw = art::width(n, 11) + 8;
        art::box(x + w - nw, y + h - 16, nw, 16, kInk);
        art::text(n, x + w - nw / 2, y + h - 8, 11, kWhite, 1, false);
    }
    if (item && item == S.hand && playing()) art::box(x, y, w, 3, kTeal);
    if (mine && S.leftAt == at) art::frame(x - 2, y - 2, w + 4, h + 4, 2, kWhite);
    hot(x, y, w, h, kLeft, at, item, item ? Do([=] { pickLeft(tab, item, at); }) : Do());
}
void drawOnYou() {
    g_left.clear();
    hot(24, 98, 236, 566, kLeftBack, 0, 0, {});
    float y = 98;
    if (playing()) {
        art::text("On you", 24, y + 9, 15, kWhite);
        y += 24;
        uint32_t guns[2][2] = {};
        std::vector<uint32_t> rest;
        int n[2] = {};
        for (const bag::Weapon& w : person().weapons) {
            if (!w.gun.carried) continue;
            if (w.gun.kind == Kind::Other) { rest.push_back(w.gun.item); continue; }
            int& k = n[w.gun.kind == Kind::Short];
            if (k < 2) guns[w.gun.kind == Kind::Short][k++] = w.gun.item;
        }
        for (uint32_t g : guns[0]) { place(24, y, 236, 70, g, Weapons, pic::longGun, "Long gun"); y += 74; }
        place(24, y, 116, 64, guns[1][0], Weapons, pic::gun, "Handgun");
        place(144, y, 116, 64, guns[1][1], Weapons, pic::gun, "Handgun");
        y += 68;
        for (size_t i = 0; i < std::min<size_t>(rest.size(), 6); ++i) place(24 + float(i % 3) * 79.3f, y + float(i / 3) * 64, 76, 60, rest[i], Weapons, 0, "");
        y += float((std::min<size_t>(rest.size(), 6) + 2) / 3) * 64 + 4;
    }
    bool any = false;
    int i = 0;
    for (const Card& c : S.cards[Items]) {
        if (!c.count) continue;
        if (!any) {
            art::text(playing() ? "Pockets" : std::string("On ") + kPeople[S.who], 24, y + 9, 15, kWhite);
            y += 24;
            any = true;
        }
        const float py = y + float(i / 4) * 54;
        if (py + 50 > 664) break;
        place(24 + float(i % 4) * 59.3f, py, 56, 50, c.item, Items, 0, "", c.count);
        ++i;
    }
}
// ---- The cards -------------------------------------------------------------------------------------------------------
struct Grid { float x, y, w, cw, ch; int columns, rows; };
constexpr float kGap = 6;
Grid gridOf(int tab) {
    Grid g{};
    // Smaller cards take less of the screen: the cards keep to the right, and you can be seen at the left.
    const int size = std::clamp(store().size, 0, 2);
    constexpr float kCard[2][3] = {{93, 118, 159}, {86, 122, 154}};  // Clothes, the rest
    g.y = 98;
    if (tab == Loadouts) {
        g.columns = 2;
        g.rows = 3;
        g.w = 644;
        g.cw = (g.w - 10 - kGap) / 2;
    } else {
        g.columns = (tab == Clothes ? "\3\3\3" : "\4\4\4")[size];
        g.rows = "\6\5\4"[size];
        g.cw = kCard[tab == Clothes ? 0 : 1][size];
        g.w = 10 + float(g.columns) * g.cw + float(g.columns - 1) * kGap;
    }
    g.x = 920 - g.w;
    g.ch = (566 - float(g.rows - 1) * kGap) / float(g.rows);
    return g;
}
void drawStage() {  // the real you stands here: the camera sees to that
    g_left.clear();
    hot(24, 98, gridOf(Clothes).x - 32, 566, kStage, 0, 0, {});
    int i = 0;
    for (const Card& c : S.cards[Clothes]) {
        if (!c.on || i > 10) continue;
        place(24, 98 + float(i) * 51, 46, 47, c.item, Clothes, 0, "");
        ++i;
    }
    if (cam::running()) {
        art::text(LEFT, 200, 652, 15, kWhite, 1);
        art::text(RIGHT, 260, 652, 15, kWhite, 1);
    } else if (!playing()) {
        art::text(std::string("You are ") + kPeople[S.me] + " now", 240, 380, 14, kSoft, 1);
    }
}

int countOf(int tab) { return tab == Loadouts ? int(loadouts().size()) + (playing() ? 1 : 0) : int(S.list.size()); }
int selectedAt() {
    if (S.tab == Loadouts) return S.loAt;
    for (size_t i = 0; i < S.list.size(); ++i) if (S.cards[S.tab][size_t(S.list[i])].item == S.sel[S.tab]) return int(i);
    return -1;
}
void badge(float x, float y, uint64_t icon, uint32_t c) {
    art::box(x, y, 20, 20, c);
    art::icon(icon, x + 3, y + 3, 14, 14);
}
void drawCard(const Card& c, float x, float y, float w, float h) {
    const bool is = c.item == S.sel[S.tab], lit = over(x, y, w, h), named = store().names != 0;
    const float foot = named ? 22.0f : 0.0f;
    const bool gone = D.on && D.from.item == c.item && D.from.zone == kGridZ;
    art::box(x, y, w, h - foot, is || lit ? kTileLit : kTile);
    drawThing(c.item, x + 6, y + 6, w - 12, h - foot - 12, gone ? .25f : 1);
    if (named) {
        art::box(x, y + h - foot, w, foot, kFoot);
        art::text(art::fitted(c.name, 12, w - 12), x + 6, y + h - foot / 2, 12, c.on && S.tab != Items ? kTeal : kWhite);
    }
    float bx = x;
    if (store().fresh.count(c.item)) {
        const float nw = art::width("New", 11) + 10;
        art::box(bx, y, nw, 18, kPink);
        art::text("New", bx + nw / 2, y + 9, 11, kInk, 1, false);
        bx += nw + 2;
    }
    if (store().favourites.count(c.item)) badge(bx, y, pic::star, 0xC98A1EFF);
    if (c.held) badge(x + w - 20, y, pic::gun, 0x14967FFF);
    else if (c.on && S.tab == Weapons) badge(x + w - 20, y, pic::me, 0x14967FFF);
    else if (c.on && S.tab == Clothes) badge(x + w - 20, y, pic::check, 0x14967FFF);
    if (S.tab == Items || (S.tab == Collection && c.count > 1)) {
        const auto n = [&](int k, bool theirs, float right) {
            const std::string s = theirs ? std::string(1, kPeople[other()][0]) + " " + std::to_string(k) : std::to_string(k);
            const float nw = art::width(s, 12) + 10;
            art::box(right - nw, y + h - foot - 19, nw, 19, theirs ? 0x3B435AF0 : kInk);
            art::text(s, right - nw / 2, y + h - foot - 9.5f, 12, kWhite, 1, false);
            return right - nw - 2;
        };
        float r = x + w;
        if (c.count) r = n(c.count, false, r);
        if (c.theirs) n(c.theirs, true, r);
    }
    if (is && S.leftAt < 0) art::frame(x - 2, y - 2, w + 4, h + 4, 2, kWhite);
}
void drawLoadoutCard(int at, float x, float y, float w, float h) {
    const bool is = at == S.loAt, lit = over(x, y, w, h);
    if (at >= int(loadouts().size())) {
        art::box(x, y, w, h, lit || is ? 0x2A3145D0 : 0x111520A0);
        art::icon(pic::plus, x + w / 2 - 16, y + h / 2 - 30, 32, 32, .9f);
        art::text("Save what I have on", x + w / 2, y + h / 2 + 22, 14, kWhite, 1);
    } else {
        const Loadout& l = loadouts()[size_t(at)];
        art::box(x, y, w, h - 28, is || lit ? kTileLit : kTile);
        art::box(x, y + h - 28, w, 28, kFoot);
        const bool on = isOn(l);
        art::text(art::fitted(l.name, 15, w - 44), x + 10, y + h - 14, 15, on ? kTeal : kWhite);
        if (on) badge(x + w - 26, y + h - 24, pic::check, 0x14967FFF);
        std::vector<uint32_t> clothes;  // the ones you'd notice first
        const auto owned = game_::pieces(person().clothes);
        for (uint32_t layer : {0xA037E99Fu, 0x31EF8D0Cu, 0x671DF70Du, 0x106D71BAu, 0x025DD593u, kUnderTop, kLegs, kUnderLegs, 0x85FC2386u, 0x9FD13851u, 0x01ADD2EEu, 0xA94CDCC3u})
            if (const uint32_t i = pieceAt(l.clothes, owned, layer); i && clothes.size() < 6) clothes.push_back(i);
        const float half = w * .56f, cell = (half - 16) / 3, ch = (h - 28 - 14) / 2;
        for (size_t i = 0; i < clothes.size(); ++i) drawThing(clothes[i], x + 8 + float(i % 3) * cell, y + 7 + float(i / 3) * ch, cell - 4, ch - 4);
        const size_t guns = std::min<size_t>(l.guns.size(), 4);
        for (size_t i = 0; i < guns; ++i) drawThing(l.guns[i], x + half + 6, y + 7 + float(i) * (h - 42) / 4, w - half - 16, (h - 42) / 4 - 4);
        if (!l.setsGuns) art::text("Your guns stay", x + half + (w - half) / 2, y + (h - 28) / 2, 12, kSoft, 1);
    }
    if (is && S.leftAt < 0) art::frame(x - 2, y - 2, w + 4, h + 4, 2, kWhite);
}
void drawGrid() {
    const Grid g = gridOf(S.tab);
    const int n = countOf(S.tab), rows = (n + g.columns - 1) / g.columns;
    int& first = S.row[S.tab];
    first = std::clamp(first, 0, std::max(0, rows - g.rows));
    hot(g.x, g.y, g.w, 566, kGridBack, 0, 0, {});
    if (!n) {
        const std::string what = elsewhere() >= 0 ? "Not in this list" : !S.query.empty() ? "Nothing of yours is called that" : S.only ? "No favourites here yet" : "Nothing here yet";
        art::text(what, g.x + g.w / 2, 330, 16, kWhite, 1);
        if (!S.query.empty() || S.only || S.filter[S.tab] || !S.colour.empty()) {
            const int t = elsewhere();
            const std::string all = t >= 0 ? std::to_string(S.hits[t]) + " in " + kTabIs[t].name : "Show everything";
            const float w = art::width(all, 14) + 28, x = g.x + g.w / 2 - w / 2;
            art::box(x, 350, w, 32, kWhite);
            art::text(all, g.x + g.w / 2, 366, 14, kInk, 1, false);
            hot(x, 350, w, 32, kButton, 0, 0, seeMore);
        }
        return;
    }
    for (int i = first * g.columns; i < std::min(n, (first + g.rows) * g.columns); ++i) {
        const float x = g.x + float(i % g.columns) * (g.cw + kGap), y = g.y + float(i / g.columns - first) * (g.ch + kGap);
        if (S.tab == Loadouts) {
            hot(x, y, g.cw, g.ch, kGridZ, i, 0, [i] { S.loAt = i; S.leftAt = -1; if (i >= int(loadouts().size())) newLoadout(); });
            drawLoadoutCard(i, x, y, g.cw, g.ch);
        } else {
            const Card& c = S.cards[S.tab][size_t(S.list[size_t(i)])];
            const uint32_t item = c.item;
            hot(x, y, g.cw, g.ch, kGridZ, i, item, [item] { S.leftAt = -1; select(item); });
            drawCard(c, x, y, g.cw, g.ch);
        }
    }
    if (rows > g.rows) {
        const float h = 566 * float(g.rows) / float(rows);
        art::box(g.x + g.w - 5, g.y, 4, 566, 0x0B0F1A90);
        art::box(g.x + g.w - 5, g.y + (566 - h) * float(first) / float(rows - g.rows), 4, h, kWhite);
    }
}

// ---- The details -----------------------------------------------------------------------------------------------------
struct Action { std::string text; uint64_t icon; const char *key, *pad; Do go; };
std::vector<Action> actions() {
    std::vector<Action> v;
    const auto add = [&](std::string t, uint64_t i, const char* k, const char* p, Do go) { v.push_back({std::move(t), i, k, p, std::move(go)}); };
    if (S.tab == Loadouts) {
        if (S.loAt >= int(loadouts().size())) {
            if (playing()) add("Save what I have on", pic::plus, "Enter", "A", mainThing);
            return v;
        }
        if (playing()) add("Put it all on", pic::shirt, "Enter", "A", mainThing);
        else if (S.beside && !loadouts()[size_t(S.loAt)].clothes.empty()) add(S.who ? "Dress her in it" : "Dress him in it", pic::shirt, "Enter", "A", mainThing);
        add("Change what's in it", pic::set, "X", "X", secondThing);
        add("Rename", pic::book, "R", "Y", rename);
        add("More", pic::more, "M", "hold A", moreThings);
        return v;
    }
    const Card* c = current();
    if (!c) return v;
    const uint32_t item = c->item;
    if (S.tab == Weapons && playing()) {
        const bag::Weapon* w = weapon(item);
        const bool moves = w && w->gun.kind != Kind::Other && !w->stored;
        if (c->on) add(c->held ? "Out of your hand" : "Take it in hand", pic::gun, "Enter", "A", mainThing);
        else if (moves) add("Carry it", pic::me, "Enter", "A", mainThing);
        if (c->on && moves) add("Put it away", pic::lock, "X", "X", secondThing);
    } else if (S.tab == Clothes && (playing() || S.beside)) {
        add(c->on ? "Take it off" : "Wear it", pic::shirt, "Enter", "A", mainThing);
    } else if (S.tab == Items) {
        static constexpr const char* kKey[] = {"Enter", "X", "T"};
        static constexpr const char* kPad[] = {"A", "X", "hold X"};
        size_t n = 0;  // the same order as itemActions: the keys go with it
        for (const auto f : itemActions(*c)) {
            const std::string name = f == useIt ? "Use it" : std::string(f == giveIt ? "Give to " : "Take from ") + kPeople[other()];
            add(name, f == useIt ? pic::heart : f == giveIt ? pic::two : pic::me, kKey[n], kPad[n], [f, item] { f(item); });
            ++n;
        }
    } else if (S.tab == Collection) {
        add("Look closer", pic::eye, "Enter", "A", mainThing);
    }
    add(store().favourites.count(item) ? "Remove favourite" : "Favourite", pic::star, "F", "Y", thirdThing);
    add("More", pic::more, "M", "hold A", moreThings);
    return v;
}
void drawDetails() {
    constexpr float kX = 932, kW = 324, kIn = kX + 14, kInW = kW - 28;
    art::box(kX, 98, kW, 566, kPanel);
    hot(kX, 98, kW, 566, kDetails, 0, 0, {});
    const Card* c = current();
    const bool lo = S.tab == Loadouts;
    float y = 98;
    if (!c && !lo) return;
    if (c) {
        const float ph = S.tab == Clothes || S.tab == Collection ? 190.0f : 130.0f;
        art::box(kX, y, kW, ph, 0x9AA6BA50);
        drawThing(c->item, kX + 20, y + 8, kW - 40, ph - 16, 1, S.tab == Collection || S.tab == Items);
        y += ph + 22;
        const db::Info& i = db::of(c->item);
        for (const std::string& l : art::lines(i.name, 19, kInW)) { art::text(l, kIn, y, 19, kWhite); y += 24; }
        if (!c->under.empty()) { art::text(art::fitted(c->under, 13, kInW), kIn, y - 2, 13, kSoft); y += 20; }
        std::string state;
        if (S.tab == Weapons && c->held) state = "In your hand";
        else if (S.tab == Weapons && c->on) state = "On you";
        else if (S.tab == Clothes && c->on) state = playing() ? "You are wearing it" : "Wearing it";
        else if (S.tab == Items) {
            const int most = bag::most(c->item);
            const auto part = [&](int n, int who) { return std::to_string(n) + (most > 1 ? " of " + std::to_string(most) : "") + " on " + (who == S.me ? "you" : kPeople[who]); };
            if (c->count) state = part(c->count, S.who);
            if (c->theirs) state += (state.empty() ? "" : ", ") + part(c->theirs, other());
        }
        if (!state.empty()) { art::text(state, kIn, y, 13, kTeal); y += 20; }
        y -= 4;
    } else {
        y += 24;
        art::text(art::fitted(S.loAt < int(loadouts().size()) ? loadouts()[size_t(S.loAt)].name : "New loadout", 19, kInW), kIn, y, 19, kWhite);
        y += 22;
    }
    bool first = true;
    for (const Action& a : actions()) {
        const bool lit = over(kIn, y, kInW, 32);
        const bool white = first && a.text != "Favourite" && a.text != "Remove favourite" && a.text != "Rename";
        art::box(kIn, y, kInW, 32, white ? kWhite : lit ? 0xFFFFFF38 : kRow);
        art::tinted(a.icon, kIn + 8, y + 8, 16, 16, white ? kInk : kWhite);
        art::text(a.text, kIn + 40, y + 16, 14, white ? kInk : kWhite, 0, !white);
        if (const char* k = cap(a.key, a.pad); *k) {
            const float w = std::max(22.0f, art::width(k, 12) + 12);
            drawCap(kIn + kInW - w - 6, y + 16, k, white);
        }
        hot(kIn, y, kInW, 32, kButton, 0, 0, a.go);
        y += 36;
        first = false;
    }
    y += 10;
    if (c && S.tab == Weapons) {
        bag::Numbers n{}, h{};
        if (bag::numbers(c->item, &n)) {
            const bool compare = playing() && S.hand != c->item && bag::numbers(S.hand, &h);
            constexpr const char* kIs[] = {"Accuracy", "Damage", "Handling", "Range"};
            for (int k = 0; k < 4; ++k) {
                art::text(kIs[k], kIn, y + 7, 13, kWhite);
                const float bx = kIn + 78, bw = 150, v = float(n.is[k]) / 100;
                bar(bx, y + 3, bw, 8, v, kWhite);
                if (compare) {  // what the gun in your hand does: the part it's better or worse by
                    const float o = float(h.is[k]) / 100;
                    if (v > o) art::box(bx + bw * o, y + 3, bw * (v - o), 8, kTeal);
                    if (v < o) art::box(bx + bw * v, y + 3, bw * (o - v), 8, kBad);
                }
                art::text(std::to_string(n.is[k]), kIn + kInW, y + 7, 13, kWhite, 2);
                y += 20;
            }
            if (n.clip > 1) { art::text("Magazine", kIn, y + 7, 13, kSoft); art::text(std::to_string(n.clip), kIn + kInW, y + 7, 13, kWhite, 2); y += 20; }
            if (*n.fire) { art::text("Fires", kIn, y + 7, 13, kSoft); art::text(n.fire, kIn + kInW, y + 7, 13, kWhite, 2); y += 20; }
        }
        if (const bag::Weapon* w = weapon(c->item))
            for (const bag::Part& p : w->parts) {
                const char* name = p.on ? bag::partName(p.slot) : nullptr;
                if (!name || y > 640) continue;
                art::text(name, kIn, y + 7, 13, kSoft);
                art::text(art::fitted(nameOf(p.item), 13, kInW - 110), kIn + kInW, y + 7, 13, kWhite, 2);
                y += 20;
            }
    }
    if (c && S.tab == Clothes && !c->on)
        for (const game_::Garment& g : person().clothes)
            if (g.item == c->item) {
                const uint32_t was = pieceAt(worn(game_::pieces(person().clothes)), game_::pieces(person().clothes), layerOf(g.slot));
                if (was) for (const std::string& l : art::lines((playing() ? "Instead of your " : S.who ? "Instead of her " : "Instead of his ") + nameOf(was), 13, kInW)) { art::text(l, kIn, y + 7, 13, kSoft); y += 19; }
                break;
            }
    if (lo && S.loAt < int(loadouts().size())) {
        const Loadout& l = loadouts()[size_t(S.loAt)];
        art::text("What's in it: pick a place to change it", kIn, y + 9, 13, kSoft);
        y += 24;
        int i = 0;
        const float w = (kInW - 18) / 4;
        for (const LoPlace& p : placesOf()) {
            const float x = kIn + float(i % 4) * (w + 6), py = y + float(i / 4) * 62;
            if (py + 58 > 660) break;
            const uint32_t is = atPlace(l, p);
            const bool lit = over(x, py, w, 56);
            art::box(x, py, w, 56, lit ? kTileLit : is ? kTile : 0x0B0F1A90);
            if (is) drawThing(is, x + 4, py + 4, w - 8, 36);
            else art::icon(p.icon, x + w / 2 - 9, py + 10, 18, 18, .4f);
            art::text(art::fitted(is ? nameOf(is) : p.name, 10, w - 6), x + w / 2, py + 48, 10, is ? kWhite : kSoft, 1);
            if (is && is == l.gun) art::box(x, py, w, 3, kTeal);
            hot(x, py, w, 56, kPlace, i, is, [p] { choosePlace(p); });
            ++i;
        }
        return;
    }
    if (c && y < 630) {  // what the game says about it
        const db::Info& i = db::of(c->item);
        const auto all = art::lines(i.about, 13, kInW);
        const int room = int((656 - y) / 18), over_ = std::max(0, int(all.size()) - room);
        S.detail = std::clamp(S.detail, 0, i.about.empty() ? 0 : over_);
        for (int k = 0; k < room && !i.about.empty() && k + S.detail < int(all.size()); ++k) art::text(all[size_t(k + S.detail)], kIn, y + 7 + float(k) * 18, 13, kSoft);
    }
}

// ---- Drag and drop: what would be taken where -------------------------------------------------------------------------
const Hot* hotAt(float x, float y) {
    for (size_t i = g_hots.size(); i-- > 0;) {
        const Hot& h = g_hots[i];
        if (x >= h.x && x < h.x + h.w && y >= h.y && y < h.y + h.h) return &h;
    }
    return nullptr;
}
bool takes(const Hot& from, const Hot& to) {
    const uint32_t item = from.item;
    const bool left = to.zone == kLeft || to.zone == kLeftBack || to.zone == kStage, grid = to.zone == kGridZ || to.zone == kGridBack;
    if (!item) return left || (to.zone == kGridZ && to.n != from.n && to.n < int(loadouts().size()));
    if (to.zone == kStar) return !store().favourites.count(item);
    if (S.tab == Loadouts) return to.zone == kGridZ && to.n < int(loadouts().size());
    const bag::Weapon* w = weapon(item);
    const bool mine = cardOf(Clothes, item) || (w && w->gun.kind != Kind::Other);  // what a loadout is made of
    if (to.zone == kTabZ) return mine && to.n == Loadouts;
    if (w) return playing() && (from.zone == kGridZ ? left && (w->gun.carried || (mine && !w->stored)) : grid && mine);
    if (const Card* c = cardOf(Clothes, item)) return (playing() || S.beside) && (c->on ? grid && from.zone == kLeft : left);
    if (const Card* c = cardOf(Items, item)) return to.zone == kWho ? to.n != S.who && c->count : from.zone == kGridZ && left && c->theirs;
    return false;
}

// ---- The bottom, messages, dialogs -----------------------------------------------------------------------------------
void drawFoot() {
    float x = 24;
    const auto hint = [&](const char* k, const char* t, bool can, Do go) {
        k = padName(k);
        const float from = x;
        art::text(t, x + drawCap(x, 692, k) + 8, 692, 13, can ? kWhite : 0xC3CBD780);
        x += std::max(22.0f, art::width(k, 12) + 12) + 8 + art::width(t, 13) + 18;
        hot(from, 680, x - from - 14, 24, kButton, 0, 0, std::move(go));
    };
    for (const Action& a : actions()) if (const char* k = cap(a.key, a.pad); *k && x < 820) hint(k, a.text.c_str(), true, a.go);
    if (x < 900) hint(cap("U", "LS"), "Undo", !S.undo.empty(), undoLast);
    if (!keyboard() && x < 960) hint(btnLabel("RS"), "View", true, viewMenu);
    if (x < 1010) hint(cap("Esc", "B"), "Close", true, close);
    if (S.tab != Loadouts) art::text(std::to_string(S.list.size()) + (S.list.size() == 1 ? " thing" : " things"), 1256, 692, 13, kSoft, 2);
    else art::text(keyboard() ? "Anywhere in the game: hold " + keys::keyName(openKey()) + " to pick one"
                              : "Anywhere in the game: " + padShown(padBind(keys::PHold)) + " and " + lowerDpad(padShown(padBind(keys::PQuick))) + " to pick one",
                   1256, 692, 13, kSoft, 2);
}
struct Rect { float x, y, w, h; };
Rect toastRect() {
    const float w = art::width(S.say, 14) + 44 + (S.canUndo ? 84 : 0);
    return {640 - w / 2, 606, w, 42};
}
void drawToast() {
    const Rect r = toastRect();
    art::sheet(r.x, r.y, r.w, r.h, kWhite);
    art::sheet(r.x, r.y, 4, r.h, S.bad ? 0xE0405AFF : 0x14967FFF);
    art::text(S.say, r.x + 22, r.y + 21, 14, kInk, 0, false);
    if (S.canUndo) {
        const char* key = padName(cap("U", "LS"));
        const float k = std::max(22.0f, art::width(key, 12) + 12), x = r.x + r.w - 62 - k;
        art::sheet(x, r.y + 10, k, 22, kInk);
        art::text(key, x + k / 2, r.y + 21, 12, kWhite, 1, false);
        art::text("Undo", r.x + r.w - 54, r.y + 21, 14, kInk, 0, false);
        hot(r.x + r.w - 90, r.y, 90, r.h, kButton, 0, 0, [] { S.sayUntil = 0; undoLast(); });
    }
}
struct Shape { Rect r; float cw, ch, top; int rows; bool tiles, look; };
Shape shapeOf(const Dialog& d) {
    Shape s{};
    s.look = d.picture || !d.pages.empty();
    s.tiles = std::any_of(d.is.begin(), d.is.end(), [](const Option& o) { return o.item != 0; });
    s.r.w = s.look ? 820.0f : d.columns == 1 ? 440.0f : d.columns <= 3 ? 460.0f : d.columns == 10 ? 520.0f : 700.0f;
    s.ch = s.tiles ? 96.0f : 36.0f;
    const int all = (int(d.is.size()) + d.columns - 1) / d.columns;
    s.rows = std::min(all, s.tiles ? 4 : 11);
    s.cw = (s.r.w - 36 - float(d.columns - 1) * 6) / float(d.columns);
    s.top = 52 + (d.under.empty() ? 0.0f : 22.0f) + (d.text ? 44.0f : 0.0f) + (s.look ? 400.0f : 0.0f);
    s.r.h = s.top + float(s.rows) * (s.ch + 6) + 12;
    s.r.x = 640 - s.r.w / 2;
    s.r.y = 360 - s.r.h / 2;
    return s;
}
void choose(int at) {
    if (S.dialogs.empty()) return;
    Dialog& d = S.dialogs.back();
    if (at < 0 || at >= int(d.is.size())) return;
    d.at = at;
    const Option o = d.is[size_t(at)];
    if (!o.go) { if (o.side) o.side(1); return; }
    if (!d.stays) S.dialogs.pop_back();
    o.go();
}
void drawDialog() {
    Dialog& d = S.dialogs.back();
    const Shape s = shapeOf(d);
    g_hots.clear();
    hot(0, 0, 1280, 720, kNowhere, 0, 0, shut);
    hot(s.r.x, s.r.y, s.r.w, s.r.h, kNowhere, 0, 0, {});
    art::box(s.r.x, s.r.y, s.r.w, s.r.h, 0x151A28FC);
    art::box(s.r.x, s.r.y, s.r.w, 3, kTeal);
    const float x0 = s.r.x + 18;
    float y = s.r.y + 28;
    art::text(art::fitted(d.title, 18, s.r.w - 36), x0, y, 18, kWhite);
    y += 24;
    if (!d.under.empty()) { art::text(art::fitted(d.under, 13, s.r.w - 36), x0, y, 13, kSoft); y += 22; }
    if (d.text) {
        art::box(x0, y - 4, s.r.w - 36, 34, 0x0B0F1AFF);
        art::box(x0, y + 28, s.r.w - 36, 2, kTeal);
        if (*d.offer) art::box(x0 + 7, y + 2, art::width(*d.text, 16) + 6, 22, 0x2F6E66FF);
        art::text(*d.text + (!*d.offer && now() / 500 % 2 ? "|" : ""), x0 + 10, y + 13, 16, kWhite);
    }
    if (s.look) {
        const float pw = d.pages.empty() ? s.r.w - 36 : 400.0f;
        if (d.picture) art::icon(d.picture, x0, y, pw, 386);
        const float tx = d.picture ? x0 + pw + 18 : x0, tw = s.r.x + s.r.w - 18 - tx;
        std::vector<std::string> all;
        for (const std::string& p : d.pages) {
            for (std::string& l : art::lines(p, 14, tw)) all.push_back(std::move(l));
            all.emplace_back();
        }
        d.row = std::clamp(d.row, 0, std::max(0, int(all.size()) - 20));
        for (int i = 0; i < 20 && i + d.row < int(all.size()); ++i) art::text(all[size_t(i + d.row)], tx, y + 9 + float(i) * 19, 14, kWhite);
    }
    const int first = s.look ? 0 : d.row;
    y = s.r.y + s.top;
    for (int i = first * d.columns; i < std::min(int(d.is.size()), (first + s.rows) * d.columns); ++i) {
        const Option& o = d.is[size_t(i)];
        const float x = x0 + float(i % d.columns) * (s.cw + 6), oy = y + float(i / d.columns - first) * (s.ch + 6);
        const bool is = i == d.at, lit = over(x, oy, s.cw, s.ch);
        if (s.tiles) {
            art::box(x, oy, s.cw, s.ch, is || lit ? kTileLit : kTile);
            if (o.item) drawThing(o.item, x + 6, oy + 5, s.cw - 12, s.ch - 30);
            else if (o.icon) art::icon(o.icon, x + s.cw / 2 - 14, oy + 22, 28, 28, .7f);
            art::box(x, oy + s.ch - 22, s.cw, 22, kFoot);
            art::text(art::fitted(o.text, 12, s.cw - 10), x + s.cw / 2, oy + s.ch - 11, 12, o.lit ? kTeal : kWhite, 1);
            if (is) art::frame(x - 2, oy - 2, s.cw + 4, s.ch + 4, 2, kWhite);
        } else {
            art::box(x, oy, s.cw, s.ch, is ? kWhite : lit ? 0xFFFFFF38 : kRow);
            const uint32_t ink = is ? kInk : o.lit ? kTeal : kWhite;
            const std::string live = o.live ? o.live() : "";
            if (d.columns > 1 || o.text.empty()) {
                art::text(o.text.empty() ? live : o.text, x + s.cw / 2, oy + s.ch / 2, 14, ink, 1, !is);
            } else {
                if (o.icon) art::tinted(o.icon, x + 10, oy + s.ch / 2 - 8, 16, 16, is ? kInk : kWhite);
                const float lw = live.empty() ? 0 : std::min(art::width(live, 14), s.cw * .62f);
                art::text(art::fitted(o.text, 14, s.cw - 60 - lw), x + (o.icon ? 44.0f : 14.0f), oy + s.ch / 2, 14, ink, 0, !is);
                if (lw > 0) art::text(art::fitted(live, 14, s.cw * .62f), x + s.cw - 12, oy + s.ch / 2, 14, ink, 2, !is);
            }
        }
        hot(x, oy, s.cw, s.ch, kButton, i, 0, [i, x, w = s.cw] {
            Dialog& e = S.dialogs.back();
            e.at = i;
            if (e.is[size_t(i)].side) return e.is[size_t(i)].side(M.x < x + w * .72f ? -1 : 1);
            choose(i);
        });
    }
}

// ---- The quick row ---------------------------------------------------------------------------------------------------
bool unseen() {  // another program covers the game: ViceHook can't show the words, so nothing is drawn at all
    using InView = BOOL (*)();
    static const auto inView = reinterpret_cast<InView>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "gameInView")));
    return inView && !inView();
}
void drawQuick() {
    if (unseen()) return;
    const auto& v = store().loadouts[size_t(S.me)];
    const int n = std::min(int(v.size()), 8);
    constexpr float kW = 128, kH = 84;
    float x = 640 - (float(n) * (kW + 6) - 6) / 2;
    if (!n) return art::text("No loadouts yet", 640, 610, 15, kWhite, 1);
    if (S.quickPad) {
        const float at = 640 - (art::width("Put it on", 13) + art::width("Close", 13) + 80) / 2;
        const float a = at + drawCap(at, 548, btnLabel("A")) + 6, b = a + art::width("Put it on", 13) + 16;
        art::text("Put it on", a, 548, 13, kWhite);
        art::text("Close", b + drawCap(b, 548, btnLabel("B")) + 6, 548, 13, kWhite);
    } else {  // with the keyboard: N is held down
        const std::string letGo = "Let go of " + keys::keyName(openKey()) + " to put it on";
        float at = 640 - (art::width("Pick", 13) + art::width(letGo, 13) + 22 * 2 + 46) / 2;
        at += drawCap(at, 548, LEFT) + 4;
        at += drawCap(at, 548, RIGHT) + 6;
        art::text("Pick", at, 548, 13, kWhite);
        art::text(letGo, at + art::width("Pick", 13) + 24, 548, 13, kWhite);
    }
    for (int i = 0; i < n; ++i, x += kW + 6) {
        const Loadout& l = v[size_t(i)];
        art::box(x, 570, kW, kH - 22, i == S.quickAt ? kTileLit : kTile);
        art::box(x, 570 + kH - 22, kW, 22, kFoot);
        if (!l.guns.empty()) drawThing(l.guns.front(), x + 46, 576, kW - 52, 50);
        const auto owned = game_::pieces(S.bag.who[S.me].clothes);
        for (uint32_t layer : {0x106D71BAu, 0x025DD593u, kUnderTop, kLegs})
            if (const uint32_t c = pieceAt(l.clothes, owned, layer)) { drawThing(c, x + 4, 576, l.guns.empty() ? kW - 8 : 42.0f, 50); break; }
        art::text(art::fitted(l.name, 12, kW - 10), x + kW / 2, 570 + kH - 11, 12, isOn(l) ? kTeal : kWhite, 1);
        if (i == S.quickAt) art::frame(x - 2, 568, kW + 4, kH + 4, 2, kWhite);
    }
}

void drawAll(const Ped& me) {
    g_hots.clear();
    art::uncover();
    const bool toast = now() < S.sayUntil;
    if (!S.dialogs.empty()) {
        const Rect r = shapeOf(S.dialogs.back()).r;
        art::cover(r.x, r.y, r.w, r.h);
        art::fade(.35f);
    }
    if (D.on) art::cover(M.x - 46, M.y - 36, 92, 72);
    art::box(0, 0, 1280, 720, S.tab == Clothes && cam::running() ? 0x0B0F1A50 : 0x0B0F1AA0);
    art::box(0, 0, 1280, 54, 0x0B0F1AF4);  // the game's own ammo counter lies under here
    drawTop(me);
    drawFilters();
    if (S.tab == Clothes) drawStage();
    else drawOnYou();
    drawGrid();
    drawDetails();
    drawFoot();
    art::uncover();
    art::fade(1);
    if (!S.dialogs.empty()) {
        art::box(0, 0, 1280, 720, kDim);
        drawDialog();
    }
    if (toast) drawToast();
    if (H->busy()) {  // a dot goes round while the game is at it
        const float a = float(now() % 900) / 900 * 6.2832f;
        for (int i = 0; i < 4; ++i) art::box(1236 + cosf(a - float(i) * .5f) * 9, 676 + sinf(a - float(i) * .5f) * 9, 4, 4, 0xFFFFFF00u | uint32_t(255 - i * 60));
    }
    if (D.on) {
        if (const Hot* h = hotAt(M.x, M.y); h && takes(D.from, *h)) art::frame(h->x - 2, h->y - 2, h->w + 4, h->h + 4, 3, kTeal);
        art::box(M.x - 46, M.y - 36, 92, 72, 0xC6D0DEC0);
        if (D.from.item) drawThing(D.from.item, M.x - 42, M.y - 32, 84, 64);
        else art::icon(pic::set, M.x - 20, M.y - 20, 40, 40);
    }
    if (!S.pad) art::cursor(M.x, M.y);
}
