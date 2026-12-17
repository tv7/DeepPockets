#include "art.h"

#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "game.h"
#include "main.h"
#include "natives.h"
#include "steady.h"

namespace art {
namespace {
constexpr uint64_t kDraw = 0x8D4DB9B0A2CE7065ull, kAsk = 0xBD5AB7AE2F0DABE6ull, kThere = 0xCBEFB608075B7A5Bull, kExists = 0xD1ACB47F05307118ull,
                   kFind = 0x44FB010;  // in the game: picture, and the file it's in -> the loaded picture
constexpr float kW = 1280, kH = 720;

struct Picture { float w = 0, h = 0; bool none = false; uint64_t asked = 0; };
std::map<uint64_t, Picture> g_pictures;
std::vector<uint64_t> g_want;

bool readable(uint64_t p, size_t n) {
    if (p < 0x10000 || p + n < p) return false;
    for (uint64_t q = p & ~0xFFFull; q < p + n; q += 0x1000) {
        MEMORY_BASIC_INFORMATION mi;
        if (!VirtualQuery(reinterpret_cast<void*>(q), &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) || !(mi.Protect & 0xEE)) return false;
    }
    return true;
}
uint64_t rd64(uint64_t p) { return readable(p, 8) ? *reinterpret_cast<uint64_t*>(p) : 0; }
uint32_t rd32(uint64_t p) { return readable(p, 4) ? *reinterpret_cast<uint32_t*>(p) : 0; }

// Loading runs as one of the game's own background tasks, and a task needs the number of its kind in the script
// program that asks. Found as Kerosene finds it (MIT, spawn.cpp): the thread's block with a script context at +0x1478.
uint64_t program() {
    static int slot = -1;
    static uint64_t lo = 0, hi = 0;
    if (!hi) {
        lo = reinterpret_cast<uint64_t>(getGameBase());
        hi = lo + rd32(lo + rd32(lo + 0x3C) + 0x50);
    }
    const auto inGame = [](uint64_t p) { return p >= lo && p < hi; };
    const auto via = [&](int k) -> uint64_t {
        const uint64_t block = rd64(__readgsqword(0x58) + uint64_t(k) * 8), ctx = block ? rd64(block + 0x1478) : 0, vt = ctx ? rd64(ctx) : 0;
        const uint64_t f = inGame(vt) ? rd64(vt + 0x20) : 0;
        if (!inGame(f)) return 0;
        const uint64_t p = reinterpret_cast<uint64_t (*)(uint64_t)>(f)(ctx);
        const uint32_t n = p ? rd32(p + 0x144) : 0;
        return n > 0 && n <= 64 && readable(rd64(p + 0x148), 24) ? p : 0;
    };
    if (slot >= 0)
        if (const uint64_t p = via(slot)) return p;
    for (int k = 0; k < 128; ++k)
        if (const uint64_t p = via(k)) { slot = k; return p; }
    return 0;
}
uint32_t taskNumber() {
    constexpr uint64_t kTask = 0xB160382E3F59FF92ull;
    static uint64_t knownFor = 0;
    static uint32_t known = 0;
    const uint64_t prog = program();
    if (!prog) return 0;
    if (prog == knownFor) return known;
    const uint64_t table = rd64(prog + 0x148);
    for (uint32_t i = 0, n = rd32(prog + 0x144); i < n && i < 64; ++i) {
        const uint64_t e = table + i * 24ull;
        if (!readable(e, 24)) break;
        const uint64_t records = rd64(rd64(e) + 0x30);
        const uint32_t first = rd32(e + 0x10), end = rd32(e + 0x14);
        if (!records || end <= first || end - first > 200000) continue;
        for (uint32_t t = first; t < end; t += 1024) {
            const uint32_t m = std::min<uint32_t>(1024, end - t);
            const uint64_t block = records + uint64_t(t - first) * 136;
            if (!readable(block, size_t(m) * 136)) break;
            for (uint32_t k = 0; k < m; ++k)
                if (*reinterpret_cast<uint64_t*>(block + uint64_t(k) * 136 + 0x10) == kTask) {
                    knownFor = prog;
                    return known = t + k;
                }
        }
    }
    return 0;
}
void ask(const std::vector<uint64_t>& pictures) {
    const uint32_t task = taskNumber();
    if (!task) {
        static bool said = false;
        if (!said) util::log("no pictures: the game's script program wasn't found");
        said = true;
        return;
    }
    // The game's array of 64-bit keys. One picture each: a single one it can't give fails the whole list. Kept, like
    // every list it may still be reading: each one is used again in turn.
    struct List { uint64_t head; uint32_t count, room, stride, one; uint64_t spare[2]; uint64_t at[3]; };
    static_assert(offsetof(List, at) == 0x28 && sizeof(List) == 0x40);
    alignas(16) static List lists[128];
    static int turn = 0;
    for (const uint64_t p : pictures) {
        List& l = lists[turn++ % 128];
        l = {0, 1, 1, 8, 1, {}, {p}};
        vh::invoke<uint64_t>(kAsk, reinterpret_cast<Any>(&l), Any(0), int(task));
    }
}
const Picture* picture(uint64_t key) {  // nullptr: not there (yet)
    if (!key) return nullptr;
    Picture& p = g_pictures[key];
    if (p.none) return nullptr;
    if (!vh::invoke<BOOL>(kThere, Any(key))) {
        const uint64_t now = GetTickCount64();
        if (!p.asked && !vh::invoke<BOOL>(kExists, Any(key))) { p.none = true; return nullptr; }
        if (now - p.asked > 1000) { p.asked = now; g_want.push_back(key); }
        return nullptr;
    }
    if (p.w <= 0) {
        static const uint8_t kIs[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCE};
        const uint64_t at = reinterpret_cast<uint64_t>(getGameBase()) + kFind;
        static const bool known = memcmp(reinterpret_cast<void*>(at), kIs, sizeof kIs) == 0;
        const uint64_t t = known ? reinterpret_cast<uint64_t (*)(uint64_t, uint64_t)>(at)(key, key) : 0;
        const uint32_t size = rd32(t + 0x38);
        p.w = float(size & 0xFFFF);
        p.h = float(size >> 16);
        if (p.w < 1 || p.h < 1 || p.w > 8192 || p.h > 8192) p.w = p.h = 1;
    }
    return &p;
}
float wide() {  // 1 on a 16:9 screen; less on a wider one, so nothing is stretched
    const float a = vh::invoke<float>(0xF9F0FE6C20641BA6ull);
    return a > 1 && a < 5 ? (16.0f / 9) / a : 1;
}
float X(float x) { return x < 640 ? x / kW * wide() : 1 - (kW - x) / kW * wide(); }  // each half stays at its own side
void draw(uint64_t key, float x, float y, float w, float h, uint32_t c) {
    const float l = X(x), r = X(x + w);
    const uint32_t before = steady::drawn();
    vh::invoke<void>(kDraw, Any(key), Any(key), (l + r) / 2, (y + h / 2) / kH, r - l, h / kH, 0.0f, int(c >> 24), int(c >> 16 & 255), int(c >> 8 & 255), int(c & 255), 0.0f, 0.0f, 1.0f, 1.0f);
    steady::took(before);
}
struct Place { float x, y, w, h; };
std::vector<Place> g_covered;
float g_fade = 1;
bool covered(float x, float y, float w, float h) {
    for (const Place& p : g_covered) if (x < p.x + p.w && x + w > p.x && y < p.y + p.h && y + h > p.y) return true;
    return false;
}
uint32_t faded(uint32_t c) { return (c & 0xFFFFFF00u) | uint32_t(float(c & 255) * g_fade); }
std::wstring wide16(const std::string& s) {
    std::wstring w(s.size(), 0);
    w.resize(size_t(MultiByteToWideChar(CP_UTF8, 0, s.c_str(), int(s.size()), w.data(), int(w.size()))));
    return w;
}
}  // namespace

bool has(uint64_t key) { return picture(key) != nullptr; }
void icon(uint64_t key, float x, float y, float w, float h, float strength) { tinted(key, x, y, w, h, 0xFFFFFF00u | uint32_t(255 * strength)); }
void tinted(uint64_t key, float x, float y, float w, float h, uint32_t rgba) {
    const Picture* p = picture(key);
    if (!p) return;
    const float k = std::min(w / p->w, h / p->h), iw = p->w * k, ih = p->h * k;
    draw(key, x + (w - iw) / 2, y + (h - ih) / 2, iw, ih, rgba);
}
void box(float x, float y, float w, float h, uint32_t rgba) {
    if (picture(kWhite)) draw(kWhite, x, y, w, h, rgba);
}
void frame(float x, float y, float w, float h, float t, uint32_t c) {
    box(x, y, w, t, c);
    box(x, y + h - t, w, t, c);
    box(x, y + t, t, h - 2 * t, c);
    box(x + w - t, y + t, t, h - 2 * t, c);
}
// ViceHook puts the top of the line at y. In its letters (Segoe UI) the capitals stand 1.079 of the size under that,
// and are 0.70 high.
void text(const std::string& s, float x, float cy, float size, uint32_t c, int align, bool shadow) {
    if (!g_covered.empty()) {
        const float w = width(s, size);
        if (covered(align == 1 ? x - w / 2 : align == 2 ? x - w : x, cy - size * .5f, w, size)) return;
    }
    const float y = cy - size * (1.079f - 0.70f / 2);
    c = faded(c);
    if (shadow) drawText(s.c_str(), X(x) + 1.2f / kW, (y + 1.4f) / kH, size / kH, faded(0x000000A0u), align);
    drawText(s.c_str(), X(x), y / kH, size / kH, c, align);
}
float width(const std::string& s, float size) {  // measured in the letters ViceHook draws with
    static std::map<std::string, float> known;
    if (const auto it = known.find(s); it != known.end()) return it->second * size;
    constexpr int kEm = 200;
    static const HDC dc = [] {
        const HDC d = CreateCompatibleDC(nullptr);
        SelectObject(d, CreateFontW(-kEm, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, 0, 0, L"Segoe UI Semibold"));
        return d;
    }();
    const std::wstring w = wide16(s);
    SIZE z{};
    GetTextExtentPoint32W(dc, w.c_str(), int(w.size()), &z);
    if (known.size() > 2000) known.clear();
    return (known[s] = float(z.cx) / kEm) * size;
}
std::string upper(const std::string& s) {
    std::wstring w = wide16(s);
    CharUpperBuffW(w.data(), DWORD(w.size()));
    std::string o(w.size() * 3, 0);
    o.resize(size_t(WideCharToMultiByte(CP_UTF8, 0, w.c_str(), int(w.size()), o.data(), int(o.size()), nullptr, nullptr)));
    return o;
}
std::string fitted(const std::string& s, float size, float most) {
    if (width(s, size) <= most) return s;
    std::string o = s;
    while (!o.empty() && width(o + "\xE2\x80\xA6", size) > most) {
        while (!o.empty() && (o.back() & 0xC0) == 0x80) o.pop_back();  // never through a letter
        if (!o.empty()) o.pop_back();
    }
    while (!o.empty() && o.back() == ' ') o.pop_back();
    return o + "\xE2\x80\xA6";
}
std::vector<std::string> lines(const std::string& s, float size, float most) {
    std::vector<std::string> v;
    std::string line;
    for (size_t i = 0; i <= s.size();) {
        const size_t e = std::min(s.find_first_of(" \n", i), s.size());
        const std::string word = s.substr(i, e - i), longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && width(longer, size) > most) { v.push_back(line); line = word; }
        else line = longer;
        if (e == s.size() || s[e] == '\n') { v.push_back(line); line.clear(); }
        i = e + 1;
    }
    return v;
}
int file(const std::wstring& path) {
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return -1;
    std::string s(path.size() * 3 + 1, 0);
    s.resize(size_t(WideCharToMultiByte(CP_UTF8, 0, path.c_str(), int(path.size()), s.data(), int(s.size()), nullptr, nullptr)));
    return createTexture(s.c_str());
}
void photo(int id, float x, float y, float w, float h) {
    const float a = std::min(w, h);
    x += (w - a) / 2;
    y += (h - a) / 2;
    if (id < 0 || covered(x, y, a, a)) return;
    drawImage(id, X(x), y / kH, X(x + a) - X(x), a / kH, g_fade);
}
void cover(float x, float y, float w, float h) { g_covered.push_back({x, y, w, h}); }
void uncover() { g_covered.clear(); }
void fade(float strength) { g_fade = strength; }
void sheet(float x, float y, float w, float h, uint32_t c) { drawRect(X(x), y / kH, X(x + w) - X(x), h / kH, c); }
void cursor(float x, float y) {  // an arrow of thin lines, above everything
    constexpr float kLines[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 6, 6, 5, 3};
    for (size_t i = 0; i < std::size(kLines); ++i) {
        const float ly = y + float(i) * 1.15f, lx = X(x), w = kLines[i] * .95f;
        drawRect(lx - 1.1f / kW * wide(), (ly - 1) / kH, (w + 2.2f) / kW * wide(), 3.1f / kH, 0x101420FFu);
    }
    for (size_t i = 0; i < std::size(kLines); ++i) drawRect(X(x), (y + float(i) * 1.15f) / kH, kLines[i] * .95f / kW * wide(), 1.2f / kH, 0xFFFFFFFFu);
}
void finish() {
    if (!g_want.empty()) ask(g_want);
    g_want.clear();
}
}  // namespace art
