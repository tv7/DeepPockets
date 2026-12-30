// Part of ui.cpp: keys, the controller and the mouse, and one whole turn.

struct Key { unsigned long key; unsigned char scan; unsigned long is = 0; };  // is: what it means, by the player's keys (keys::meaning)
std::vector<Key> g_events;  // pressed since the last turn
bool g_down[256] = {};
// down and hit: what the buttons mean on the screen, by the player's buttons; raw and rawHit: the buttons themselves.
struct Pad { bool there = false; uint32_t down = 0, hit = 0, raw = 0, rawHit = 0; float rx = 0, ry = 0; } P;
enum PadBits : uint32_t { kUp = 1, kDownB = 2, kLeftB = 4, kRightB = 8, kLs = 0x40, kRs = 0x80, kLb = 0x100, kRb = 0x200, kA = 0x1000, kB = 0x2000, kX = 0x4000, kY = 0x8000, kLt = 0x10000, kRt = 0x20000, kView = 0x20 };
int g_control = 0;       // 1: the player stands still because of us
uint32_t g_rest = 0;     // what was still down when the screen closed: not for the game

void keyEvent(unsigned long key, unsigned char scan, bool up) {
    if (key >= 0xC3 && key <= 0xDA) return;  // the controller is read by itself
    if (key >= 256) return;
    const bool ours = S.open || S.quick;  // then the presses come from mouse.cpp: none is missed there
    if (!up && !g_down[key] && !ours) g_events.push_back({key, scan});
    if (up || !ours) g_down[key] = !up;
}
std::string letterOf(const Key& k) {  // what this key writes; with a keyboard of other letters, the Latin ones
    BYTE state[256] = {};
    if (g_down[VK_SHIFT] || g_down[VK_LSHIFT] || g_down[VK_RSHIFT]) state[VK_SHIFT] = 0x80;
    wchar_t w[4] = {};
    if (g_down[VK_CONTROL] || g_down[VK_MENU]) return "";
    if (ToUnicode(k.key, k.scan, state, w, 4, 4) == 1 && w[0] >= 32 && w[0] < 127) return std::string(1, char(w[0]));
    const bool shift = state[VK_SHIFT] != 0;
    if (k.key >= 'A' && k.key <= 'Z') return std::string(1, char(shift ? k.key : k.key + 32));
    if (k.key >= '0' && k.key <= '9') return std::string(1, char(k.key));
    return k.key == VK_SPACE ? " " : "";
}
void readPad() {
    using Get = BOOL (*)(VhPad*);
    static const auto get = reinterpret_cast<Get>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "getPadState")));
    VhPad p{};
    const uint32_t was = P.down, wasRaw = P.raw;
    P = {};
    gipad::tick();
    gistub::State g{};  // the pad as the game gets it: also a PlayStation pad the layer reads itself, which ViceHook doesn't see
    const bool gi = gipad::read(&g);
    const bool vh = get && get(&p);
    if (!vh && !gi) return;
    VhPad own{};
    if (gi) {
        const auto s16 = [](float v) { return SHORT(std::clamp(v, -1.f, 1.f) * 32767.f); };
        own.buttons = WORD(gistub::toXInput(g.buttons));
        own.leftTrigger = BYTE(std::clamp(g.lt, 0.f, 1.f) * 255.f);
        own.rightTrigger = BYTE(std::clamp(g.rt, 0.f, 1.f) * 255.f);
        own.thumbLX = s16(g.lx);
        own.thumbLY = s16(g.ly);
        own.thumbRX = s16(g.rx);
        own.thumbRY = s16(g.ry);
    }
    const auto pushed = [](const VhPad& v) {
        return v.buttons || v.leftTrigger > 60 || v.rightTrigger > 60 || abs(v.thumbLX) >= 8000 || abs(v.thumbLY) >= 8000 || abs(v.thumbRX) >= 8000 || abs(v.thumbRY) >= 8000;
    };
    static gistub::OneReader reader;  // never both together: one tap would be two presses
    if (reader.pick(vh && pushed(p), gi && pushed(own), GetTickCount64())) p = own;
    P.there = true;
    P.raw = p.buttons | (p.leftTrigger > 100 ? kLt : 0u) | (p.rightTrigger > 100 ? kRt : 0u);
    P.rawHit = P.raw & ~wasRaw;
    P.down = keys::meaningPad(binds(), P.raw);
    if (S.open) {  // the left stick walks too, once you push it all the way
        if (p.thumbLY > 20000) P.down |= kUp;
        if (p.thumbLY < -20000) P.down |= kDownB;
        if (p.thumbLX < -20000) P.down |= kLeftB;
        if (p.thumbLX > 20000) P.down |= kRightB;
    }
    const auto axis = [](SHORT v) { return abs(v) < 8000 ? 0.0f : float(v) / 32768.0f; };
    P.rx = axis(p.thumbRX);
    P.ry = axis(p.thumbRY);
    P.hit = P.down & ~was;
}

// ---- Opening and closing ---------------------------------------------------------------------------------------------
void control(bool ours) {  // keeps every button of the controller from moving you while the screen is open
    if (ours == (g_control != 0)) return;
    const int player = vh::invoke<int>(0x26A8372BB81C7A4Full);
    vh::invoke<void>(0xD9EE36D7A7D55161ull, player, ours ? FALSE : TRUE, 0);
    g_control = ours;
}
constexpr wchar_t kNote[] = L"DEEPPOCKETS_OPEN";
// While the mod is unloaded it can't ask the game for anything. So it leaves a note, and the next one tidies up.
void tidy() {
    wchar_t w[4];
    if (!GetEnvironmentVariableW(kNote, w, 4)) return;
    if (w[0] == L'2') vh::invoke<void>(0x6D40C881B2E5A6F3ull, FALSE);  // 1.3 stopped the clock
    SetEnvironmentVariableW(kNote, nullptr);
    cam::off();
    vh::invoke<void>(0xD9EE36D7A7D55161ull, vh::invoke<int>(0x26A8372BB81C7A4Full), TRUE, 0);
    vh::invoke<void>(0xAF7AB7A9697D509Full, 1.0f);
}
void open(const Ped& me, int who) {
    SetEnvironmentVariableW(kNote, L"1");
    S.open = true;
    S.me = S.who = who;
    S.hp = ENTITY::GET_ENTITY_HEALTH(me);
    S.leftAt = -1;
    S.turn = 0;
    S.typing = false;
    S.query.clear();
    S.dialogs.clear();
    S.undo.clear();
    S.sayUntil = 0;
    S.openedAt = now();
    for (int& r : S.row) r = 0;
    D = {};
    refresh(me, true);
    putFirst();
    mouse::listen(true);
    mouse::put(640, 400);
}
void close() {
    const Ped me = game_::me();
    S.open = S.quick = S.typing = false;
    S.dialogs.clear();
    D = {};
    mouse::listen(false);
    cam::stop(me);
    control(false);
    SetEnvironmentVariableW(kNote, nullptr);
    g_rest = P.raw;
}

// ---- Walking with the arrows or the controller -----------------------------------------------------------------------
void step(int dx, int dy) {
    if (S.leftAt >= 0) {
        const int columns = S.tab == Items ? 4 : 1, n = int(g_left.size());
        if (dx > 0 && (columns == 1 || S.leftAt % columns == columns - 1 || S.leftAt == n - 1)) { S.leftAt = -1; relist(); return; }
        const int to = S.leftAt + dx + dy * columns;
        if (to >= 0 && to < n) { select(g_left[size_t(to)]); S.leftAt = to; }
        return;
    }
    const Grid g = gridOf(S.tab);
    const int n = countOf(S.tab), at = std::max(0, selectedAt());
    if (!n) return;
    const int to = walk(at, n, g.columns, dx, dy);
    if (to == -1) {
        if (!g_left.empty() && S.tab != Loadouts && S.tab != Collection) {
            const int l = std::min(int(g_left.size()) - 1, S.tab == Clothes ? at / g.columns - S.row[S.tab] : 0);
            select(g_left[size_t(l)]);
            S.leftAt = l;
        }
        return;
    }
    if (to < 0) return;
    if (S.tab == Loadouts) S.loAt = to;
    else select(S.cards[S.tab][size_t(S.list[size_t(to)])].item);
    S.row[S.tab] = scrollTo(S.row[S.tab], to / g.columns, g.rows);
}
void stepDialog(int dx, int dy) {
    Dialog& d = S.dialogs.back();
    const int n = int(d.is.size());
    if (dy && (d.picture || !d.pages.empty())) { d.row = std::max(0, d.row + dy); return; }
    if (!n) return;
    if (dx && d.columns == 1) {
        if (d.is[size_t(d.at)].side) { const auto side = d.is[size_t(d.at)].side; side(dx); }
        return;
    }
    const int to = walk(d.at, n, d.columns, dx, dy);
    if (to >= 0 && to != d.at) d.at = to;
    else if (dy && d.columns == 1) d.at = dy < 0 ? n - 1 : 0;  // round the ends
    d.row = scrollTo(d.row, d.at / d.columns, shapeOf(d).rows);
}

// ---- Drag and drop ---------------------------------------------------------------------------------------------------
bool canDrag(const Hot& h) {
    if (h.item) return h.zone == kGridZ || h.zone == kLeft;
    return S.tab == Loadouts && h.zone == kGridZ && h.n < int(loadouts().size());
}
void drop(const Hot& from, const Hot& to) {
    if (!takes(from, to)) return;
    const uint32_t item = from.item;
    const bool onLeft = to.zone == kLeft || to.zone == kLeftBack || to.zone == kStage, onGrid = to.zone == kGridZ || to.zone == kGridBack;
    if (!item) {  // a loadout
        if (onLeft) return wearLoadout(loadouts()[size_t(from.n)]);
        if (to.zone == kGridZ && to.n != from.n && to.n < int(loadouts().size())) {
            const int a = from.n, b = to.n;
            keepStore([&] { std::swap(loadouts()[size_t(a)], loadouts()[size_t(b)]); });
            S.loAt = b;
        }
        return;
    }
    if (to.zone == kStar) { if (!store().favourites.count(item)) { favourite(item); say(nameOf(item) + " is a favourite"); } return; }
    if (S.tab == Loadouts && to.zone == kGridZ) {
        if (to.n < int(loadouts().size())) { S.loAt = to.n; addToLoadout(item, to.n); }
        return;
    }
    if (const bag::Weapon* w = weapon(item)) {
        if (from.zone == kGridZ && onLeft) {
            if (w->gun.carried) return hold(item);
            const bag::Weapon* there = to.item ? weapon(to.item) : nullptr;
            return carry(item, there && there->gun.carried && there->gun.kind == w->gun.kind ? to.item : 0);
        }
        if (from.zone == kLeft && onGrid) {
            if (w->gun.kind == Kind::Other) return say("This one stays on you", true);
            return putAway(item);
        }
        return;
    }
    if (const Card* c = cardOf(Clothes, item)) {
        if ((onLeft && !c->on) || (onGrid && from.zone == kLeft && c->on)) wearIt(item);
        return;
    }
    if (const Card* c = cardOf(Items, item)) {
        if (to.zone == kWho && to.n != S.who) return giveIt(item);
        if (from.zone == kGridZ && onLeft && c->theirs) return takeIt(item);
    }
}
void useMouse() {
    M = mouse::look();
    if (M.moved || M.clicks || M.right || M.wheel) S.pad = false;
    const Hot* at = hotAt(M.x, M.y);
    if (M.clicks) {
        D = {};
        if (at) { D.pressed = true; D.from = *at; D.x = M.x; D.y = M.y; }
        if (S.typing && !(at && at->y == 60 && at->w == 190)) S.typing = false;
    }
    if (D.pressed && !D.on && S.dialogs.empty() && hypotf(M.x - D.x, M.y - D.y) > 8 && canDrag(D.from)) D.on = true;
    if (D.pressed && D.from.zone == kStage && S.dialogs.empty()) { S.turn += (M.x - D.x) * .012f; D.x = M.x; }
    static uint64_t over = 0;  // held over the Loadouts tab: it opens, so you can drop it on one
    if (!D.on || !at || at->zone != kTabZ || at->n != Loadouts || S.tab == Loadouts) over = now();
    else if (now() - over > 400) goTab(Loadouts);
    if (M.ups && D.pressed) {
        const Drag d = D;
        D = {};
        if (d.on) {
            if (at) drop(d.from, *at);
        } else if (at && at->x == d.from.x && at->y == d.from.y) {
            const bool twice = d.from.zone == kGridZ || d.from.zone == kLeft;
            const bool second = twice && now() - g_lastClick.at < 430 && hypotf(M.x - g_lastClick.x, M.y - g_lastClick.y) < 14;
            g_lastClick = {second ? 0 : now(), M.x, M.y, d.from.item};
            const bool card = d.from.zone == kGridZ || (d.from.zone == kLeft && d.from.item);
            if (second && card) mainThing();
            else if (d.from.go) d.from.go();
        }
        at = nullptr;
    }
    if (M.right && S.dialogs.empty()) {
        if (at && (at->zone == kGridZ || (at->zone == kLeft && at->item)) && !(S.tab == Loadouts && at->zone == kGridZ && at->n >= int(loadouts().size()))) {
            if (at->go) { const Do go = at->go; go(); }
            moreThings();
        }
    } else if (M.right) {
        shut();
    }
    if (M.wheel) {
        if (!S.dialogs.empty()) {
            Dialog& d = S.dialogs.back();
            const Shape s = shapeOf(d);
            const int all = (int(d.is.size()) + d.columns - 1) / d.columns;
            d.row = std::clamp(d.row - M.wheel * (s.look ? 3 : 1), 0, s.look ? 10000 : std::max(0, all - s.rows));
        } else if (M.x > 932) {
            S.detail = std::max(0, S.detail - M.wheel);
        } else {
            S.row[S.tab] = std::max(0, S.row[S.tab] - M.wheel);
        }
    }
}

// ---- Keys ------------------------------------------------------------------------------------------------------------
bool typed(const Key& k, std::string& into) {
    if (k.key == VK_BACK) { if (!into.empty()) into.pop_back(); return true; }
    const std::string c = letterOf(k);
    if (c.empty()) return false;
    if (into.size() < 24) into += c;
    return true;
}
void dialogKey(const Key& k) {
    Dialog& d = S.dialogs.back();
    if (k.key == VK_ESCAPE) return shut();
    if (k.key == VK_RETURN) return choose(d.text && d.columns > 1 ? int(d.is.size()) - 1 : d.at);
    if (d.text) {
        std::string s = *d.offer ? "" : *d.text;
        if (typed(k, s)) { *d.text = s; *d.offer = false; }
        return;
    }
    switch (k.is) {
        case VK_LEFT: case 'A': return stepDialog(-1, 0);
        case VK_RIGHT: case 'D': return stepDialog(1, 0);
        case VK_UP: case 'W': return stepDialog(0, -1);
        case VK_DOWN: case 'S': return stepDialog(0, 1);
        case VK_SPACE: return choose(d.at);
        case VK_BACK: return shut();
        default: break;
    }
}
void screenKey(const Key& k) {
    if (S.typing) {
        if (k.key == VK_ESCAPE) { S.typing = false; return search(""); }
        if (k.key == VK_RETURN || k.key == VK_DOWN) { S.typing = false; return; }
        std::string s = S.query;
        if (typed(k, s)) search(s);
        return;
    }
    switch (k.is) {
        case 'N': case VK_ESCAPE: return close();
        case VK_BACK: return close();
        case 'Q': return goTab(S.tab - 1);
        case 'E': case VK_TAB: return goTab(S.tab + 1);
        case VK_OEM_4: return goFilter(0, -1);
        case VK_OEM_6: return goFilter(0, 1);
        case VK_OEM_2: case VK_DIVIDE: if (S.tab != Loadouts) S.typing = true; return;
        case VK_LEFT: case 'A': return step(-1, 0);
        case VK_RIGHT: case 'D': return step(1, 0);
        case VK_UP: case 'W': return step(0, -1);
        case VK_DOWN: case 'S': return step(0, 1);
        case VK_PRIOR: for (int i = 0; i < gridOf(S.tab).rows; ++i) step(0, -1); return;
        case VK_NEXT: for (int i = 0; i < gridOf(S.tab).rows; ++i) step(0, 1); return;
        case VK_RETURN: case VK_SPACE: return mainThing();
        case 'X': return secondThing();
        case 'T': return fourthThing();
        case 'F': if (S.tab != Loadouts) thirdThing(); return;
        case 'R': if (S.tab == Loadouts) rename(); return;
        case 'M': return moreThings();
        case 'U': return undoLast();
        case 'C': return show(other());
        default: if (k.is >= '1' && k.is <= '5') goTab(int(k.is - '1')); return;
    }
}
void usePad() {
    static uint64_t aSince = 0;
    static bool aDone = false;
    if (P.rawHit & ~(padBind(keys::PHold) | padBind(keys::POpen) | padBind(keys::PQuick)) || (P.hit && S.pad)) S.pad = true;
    if (fabsf(P.rx) > .3f || fabsf(P.ry) > .3f) S.pad = true;
    if (!S.dialogs.empty()) {
        aSince = 0;
        if (P.hit & kA) return choose(S.dialogs.back().at);
        if (P.hit & kB) return shut();
        if (P.hit & kY && S.dialogs.back().text && S.dialogs.back().text->size()) { if (*S.dialogs.back().offer) S.dialogs.back().text->clear(); else S.dialogs.back().text->pop_back(); *S.dialogs.back().offer = false; }
        return;
    }
    if (P.hit & kA) { aSince = now(); aDone = false; }
    if (aSince && !(P.down & kA)) { aSince = 0; if (!aDone) return mainThing(); }
    if (aSince && !aDone && now() - aSince > 450) { aDone = true; return moreThings(); }
    if (P.hit & kB) return close();
    static uint64_t xSince = 0;  // X: let go for the second action, hold for the third (as A)
    static bool xDone = false;
    if (P.hit & kX) { xSince = now(); xDone = false; }
    if (xSince && !(P.down & kX)) { xSince = 0; if (!xDone) return secondThing(); }
    if (xSince && !xDone && now() - xSince > 450) { xDone = true; return fourthThing(); }
    if (P.hit & kY) return thirdThing();
    if (P.hit & kLb) return goTab(S.tab - 1);
    if (P.hit & kRb) return goTab(S.tab + 1);
    if (P.hit & kLt) return goFilter(0, -1);
    if (P.hit & kRt) return goFilter(0, 1);
    if (P.hit & kLs) return undoLast();
    if (P.hit & kRs) return viewMenu();
    if (P.hit & kView) return show(other());
    S.turn += P.rx * .05f;
    static uint64_t rolled = 0;
    if (fabsf(P.ry) > .5f && now() - rolled > 90) { rolled = now(); S.detail = std::max(0, S.detail + (P.ry < 0 ? 1 : -1)); }
}
// The same arrow again and again while it's held.
void useArrows() {
    static int held = -1;
    static uint64_t next = 0;
    constexpr struct { uint32_t pad; int key, dx, dy; } kWays[] = {{kLeftB, VK_LEFT, -1, 0}, {kRightB, VK_RIGHT, 1, 0}, {kUp, VK_UP, 0, -1}, {kDownB, VK_DOWN, 0, 1}};
    const auto go = [&](int i) { S.dialogs.empty() ? step(kWays[i].dx, kWays[i].dy) : stepDialog(kWays[i].dx, kWays[i].dy); };
    for (int i = 0; i < 4; ++i)
        if (P.hit & kWays[i].pad) { go(i); held = i; next = now() + 350; return; }
    for (int i = 0; i < 4; ++i)
        if (g_down[kWays[i].key] && held != i) { held = i; next = now() + 350; return; }  // the press itself came as an event
    if (held < 0) return;
    if (!(P.down & kWays[held].pad) && !g_down[kWays[held].key]) { held = -1; return; }
    if (now() >= next) { next = now() + 80; go(held); }
}

// ---- The quick row: hold N, or RB and up, and let go on a loadout ----------------------------------------------------
void quick(const Ped& me, const std::vector<Key>& keys) {
    const int n = std::min(int(store().loadouts[size_t(S.me)].size()), 8);
    int by = 0;
    for (const Key& k : keys) {
        if (k.is == VK_LEFT || k.is == 'A') --by;
        if (k.is == VK_RIGHT || k.is == 'D') ++by;
        if (k.is == VK_ESCAPE) return close();
        if (k.key >= '1' && k.key < '1' + unsigned(n)) { S.quickAt = int(k.key - '1'); S.quickMoved = true; }
    }
    by += int((P.hit & kRightB) != 0) - int((P.hit & kLeftB) != 0);
    by -= mouse::look().wheel;
    if (P.hit & kB) return close();
    if (by && n) { S.quickAt = ((S.quickAt + by) % n + n) % n; S.quickMoved = true; }
    // The key is held, and letting go puts it on. With a controller it stays open: RB with left or right is Kerosene's.
    const bool yes = S.quickPad && (P.hit & kA);
    if (S.quickPad ? !yes : g_down[openKey()]) return drawQuick();
    const bool go = (S.quickMoved || yes) && S.quickAt < n;
    const Loadout l = go ? store().loadouts[size_t(S.me)][size_t(S.quickAt)] : Loadout{};
    close();
    if (go && game_::fit(me)) putOn(l, true, true);
}

void takeBinding(const std::vector<Key>& pressed) {
    const auto done = [] { S.bindKey = S.bindPad = -1; };
    if (now() - S.bindSince > 10000 || mouse::look().clicks) return done();  // nothing pressed, or a click: as it was
    for (const Key& k : pressed) {
        if (k.key == VK_ESCAPE || k.key <= VK_XBUTTON2) return done();
        if (S.bindKey < 0) continue;
        if (k.key >= 256 || !keys::canBeKey(uint8_t(k.key))) {
            say("That key always does its own thing: pick another one", true);
            return done();
        }
        keys::set(store().binds, keys::Act(S.bindKey), uint8_t(k.key));
        H->save();
        return done();
    }
    if (S.bindPad < 0 || !P.rawHit) return;
    const uint32_t bit = P.rawHit & (0u - P.rawHit);  // the first one pressed
    if (!keys::canBePad(keys::PadAct(S.bindPad), bit)) {
        say("The d-pad moves on the screen: pick another button", true);
        return done();
    }
    keys::setPad(store().binds, keys::PadAct(S.bindPad), bit);
    H->save();
    done();
}
void turn() {
    std::vector<Key> keys;
    keys.swap(g_events);
    Key next{};
    for (bool up = false; mouse::key(&next.key, &next.scan, &up);) {
        if (!up) keys.push_back(next);
        g_down[next.key] = !up;
    }
    if (steady::resumed()) { keys.clear(); memset(g_down, 0, sizeof g_down); }  // pressed in the pause menu
    for (Key& k : keys) k.is = k.key < 256 ? keys::meaning(binds(), uint8_t(k.key)) : k.key;
    const bool front = [] { DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); return pid == GetCurrentProcessId(); }();
    if (!front) memset(g_down, 0, sizeof g_down);
    readPad();
    padblock::set(S.open || S.quick || g_rest != 0);  // the controller is ours, and the press that closed it too
    const bool allOurs = S.open || S.quick || g_rest != 0;  // the same for any pad
    if (allOurs) gipad::keep(gipad::Keep::All);
  // the controller is ours, and the press that closed it too
    const Ped me = game_::me();
    const bool busy = game_::there(me) && game_::busy(me);
    const int who = game_::there(me) && !busy ? game_::who(me) : -1;  // busy: as if you weren't there
    if (busy && (S.open || S.quick)) util::log("closed: the game needs the screen (a cutscene, an arrest, a loading screen)");
    static uint64_t nSince = 0;
    if (!S.open && !S.quick) {
        bool esc = false;
        for (const bool d : {g_down[openKey()], g_down[VK_ESCAPE], g_down[VK_RETURN], g_down[VK_SPACE]}) esc |= d;
        if (g_rest || S.restKeys) {  // the press that closed it isn't the game's
            g_rest &= P.raw;
            S.restKeys = S.restKeys && esc;
        }
        // RB and up must not take out your phone too: while the hold button is down, the open and quick buttons aren't
        // the game's. A and B go through.
        const uint32_t hold = padBind(keys::PHold), combo = padBind(keys::POpen) | padBind(keys::PQuick);
        const bool ours = who >= 0 && (P.raw & hold) && !(P.raw & (kA | kB) & ~combo);
        if (g_rest || S.restKeys || ours) blockGameInput((g_rest || (ours && (combo & keys::kDpad)) ? VH_BLOCK_PAD_NAV : 0) | (S.restKeys ? VH_BLOCK_KEYBOARD : 0));
        if (ours && !g_rest) gipad::keep(gipad::Keep::Some, combo);
        else if (!allOurs) gipad::keep(gipad::Keep::Nothing);
        if (const std::string s = H->said(); !s.empty()) { S.say = s; S.sayUntil = now() + 3000; S.bad = true; S.canUndo = false; }
        if (now() < S.sayUntil && S.bad) drawToast();
        if (who < 0) { nSince = 0; return art::finish(); }
        for (const Key& k : keys) if (k.is == 'N') nSince = now();
        const bool padOpen = (P.raw & hold) && (P.rawHit & padBind(keys::POpen)), padQuick = (P.raw & hold) && (P.rawHit & padBind(keys::PQuick));
        const bool wants = padOpen || padQuick || (nSince && (!g_down[openKey()] || now() - nSince > 300));
        if (const char* d = wants ? game_::danger(me, padQuick || (nSince && g_down[openKey()])) : nullptr) {  // it would hold your controller where that is dangerous
            nSince = 0;
            S.say = d;
            S.sayUntil = now() + 2500;
            S.bad = true;
            S.canUndo = false;
            return art::finish();
        }
        if (padOpen || (nSince && !g_down[openKey()])) {
            nSince = 0;
            S.pad = padOpen;
            open(me, who);
        } else if (padQuick || (nSince && now() - nSince > 300)) {
            nSince = 0;
            S.pad = S.quickPad = padQuick;
            S.quick = true;
            S.quickMoved = false;
            S.quickAt = 0;
            S.me = S.who = who;
            S.hp = ENTITY::GET_ENTITY_HEALTH(me);
            refresh(me, false);
            mouse::listen(true);
            const auto& v = loadouts();
            for (size_t i = 0; i < std::min<size_t>(v.size(), 8); ++i) if (isOn(v[i])) S.quickAt = int(i);
        }
        return art::finish();
    }
    S.restKeys = true;
    blockGameInput(VH_BLOCK_KEYBOARD | VH_BLOCK_PAD_NAV);
    if (who != S.me) return close();
    {  // the world goes on: when it gets dangerous, or you are hurt, you get your controller back at once
        const int hp = ENTITY::GET_ENTITY_HEALTH(me);
        const char* d = game_::danger(me, S.quick);
        if (d || hp < S.hp) {
            close();
            S.say = d ? d : "Closed: you are hurt";
            S.sayUntil = now() + 2500;
            S.bad = true;
            S.canUndo = false;
            return art::finish();
        }
        S.hp = hp;
    }
    if (S.quick) {
        quick(me, keys);
        return art::finish();
    }
    control(true);
    if (now() - S.readAt > 1000 && !H->busy()) refresh(me, false);
    if (const std::string s = H->said(); !s.empty()) {
        if (S.canUndo && !S.undo.empty()) S.undo.pop_back();  // it didn't happen
        say(s, true);
        S.readAt = 0;
    }

    if (S.bindKey >= 0 || S.bindPad >= 0) {  // Settings > Keys: the next key or button is the new one
        takeBinding(keys);
        if (!unseen()) drawAll(me);
        return art::finish();
    }
    for (const Key& k : keys) {
        if (!S.open) return;
        if (k.key > VK_XBUTTON2) S.pad = false;
        if (!S.dialogs.empty()) dialogKey(k);
        else screenKey(k);
    }
    if (S.open) useMouse();
    if (S.open && P.there && now() - S.openedAt > 120) usePad();
    if (S.open) useArrows();
    if (!S.open) return art::finish();

    const Ped them = playing() ? Ped{} : game_::other(S.who);
    S.beside = game_::there(them);
    if (S.tab == Clothes && (S.beside || (playing() && game_::fit(me)))) {
        const Ped shown = S.beside ? them : me;  // the other one, when they are with you
        static Ped seen{};
        if (cam::running() && shown != seen) { cam::stop(seen); S.noRoom = false; }
        seen = shown;
        if (!cam::running() && !S.noRoom) S.noRoom = !cam::start(shown);
        const Card* c = current();
        cam::frame(shown, c ? clothKind(c->item).at : cam::On::Body, S.turn);
    } else {
        cam::stop(me);
        S.noRoom = false;
        S.turn = 0;
    }
    if (!unseen()) drawAll(me);
    art::finish();
}
