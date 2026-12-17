#include "db.h"

#include <windows.h>
#include <cstring>
#include <map>

#include "kerosene.h"
#include "main.h"
#include "nativecaller.h"
#include "patch.h"

namespace dp::db {
namespace {
constexpr int kBuild = 1794606036;
constexpr uint64_t kNameTypes = 0x76EFB79531395BE1ull, kNameType = 0x2FF8C2B53540A2BEull, kNameWord = 0x23129158651A9EF0ull,
                   kPictures = 0x2398539F4790833Dull, kByName = 0x82CBE33BD59EF411ull, kItemInfo = 0x4023EC4D016F5443ull;
// In the game: the words behind a code, and the lock around them (as One Wheel and ViceHook read them).
constexpr uint64_t kWordLock = 0xAB444B8, kLock = 0x4B40, kUnlock = 0x4D9DAB0, kFindWord = 0x37580D0, kPlainWord = 0x3756770;

bool copy(void* to, uint64_t from, size_t n) {
    __try { memcpy(to, reinterpret_cast<const void*>(from), n); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
template <class T> T get(uint64_t at) { T v{}; copy(&v, at, sizeof v); return v; }

uint64_t findWord(uint32_t code) {
    const uint64_t base = patch::base();
    const auto lock = reinterpret_cast<void (*)(void*)>(base + kLock), unlock = reinterpret_cast<void (*)(void*)>(base + kUnlock);
    const auto look = reinterpret_cast<uint64_t (*)(uint64_t*, uint32_t, bool, void*)>(base + kFindWord);
    void* const key = reinterpret_cast<void*>(base + kWordLock);
    uint64_t any = 0xFFFFFFFF00000000ull, e = 0;
    lock(key);
    __try { e = look(&any, code, true, nullptr); }
    __except (EXCEPTION_EXECUTE_HANDLER) { e = 0; }
    unlock(key);
    return e;
}
std::string plain(const std::string& s) {  // "NINE1NINE~n~VICE CITY" -> two lines, without the game's colour codes
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '~') { o += s[i]; continue; }
        const size_t e = s.find('~', i + 1);
        if (e == std::string::npos || e - i > 24) { o += s[i]; continue; }
        if (s.compare(i, 3, "~n~") == 0) o += '\n';
        i = e;
    }
    while (!o.empty() && (o.back() == ' ' || o.back() == '\n')) o.pop_back();
    return o;
}
}  // namespace

bool ready(std::string* why) {
    if (getGameVersion() != kBuild) { *why = "this is another version of the game"; return false; }
    for (uint64_t n : {kNameTypes, kNameType, kNameWord, kPictures, kByName, kItemInfo})
        if (!nativeExists(n)) { *why = "one of the game's own commands is missing"; return false; }
    static const uint8_t kIs[] = {0x48, 0x8B, 0x01, 0xFF, 0x49, 0x10, 0x75, 0x2A};
    if (memcmp(reinterpret_cast<const void*>(patch::base() + kUnlock), kIs, sizeof kIs) != 0) { *why = "the game's code is not the one it was made for"; return false; }
    return true;
}
std::string words(uint32_t code) {
    const uint64_t e = code ? findWord(code) : 0;
    if (!e || get<uint64_t>(get<uint64_t>(e) + 8) != patch::base() + kPlainWord) return {};
    std::string s;
    for (uint64_t w = get<uint64_t>(e + 8); w && s.size() < 4000; ++w) {
        const char c = get<char>(w);
        if (!c) break;
        s += c;
    }
    return plain(s);
}
const Info& of(uint32_t item) {
    static std::map<uint32_t, Info> known;
    if (const auto it = known.find(item); it != known.end()) return it->second;
    Info n;
    std::string generic, full, shown;
    const int types = vh::invoke<int>(kNameTypes, int(item), 0);
    for (int i = 0; i < types && i < 16; ++i) {
        const uint32_t type = vh::invoke<uint32_t>(kNameType, int(item), i, 0);
        const std::string w = words(vh::invoke<uint32_t>(kNameWord, int(item), int(type), 0u, 0));
        if (w.empty()) continue;
        switch (type) {
            case 0x00DCA6E6u: generic = w; break;
            case 0x73186832u: full = w; break;
            case 0x1E32A1BBu: shown = w; break;
            case 0x6226C767u: n.sort = w; break;
            case 0x15E1EF00u: n.calibre = w; break;
            case 0x5AE7CC58u: n.maker = w; break;
            case 0x6BB4C3BCu: n.about = w; break;
            case 0xD9C9E275u: case 0x66CC76D4u: case 0xF7B398A0u: case 0x10754FCBu: case 0xFE3EAB5Eu: n.pages.push_back(w); break;
            default: break;
        }
    }
    n.name = !shown.empty() ? shown : !generic.empty() ? generic : full;
    if (n.name.empty()) n.name = "No name";
    if (full != n.name) n.variant = full;
    alignas(16) uint64_t buf[64] = {};
    const uint64_t array = vh::invoke<int>(kPictures, item, buf, 0) ? buf[1] : 0;
    for (uint32_t i = 0, m = array ? get<uint32_t>(array + 0x0C) : 0; i < m && i < 16; ++i) {
        const uint64_t e = array + 0x28 + 24ull * i, key = get<uint64_t>(e);
        const uint32_t kind = get<uint32_t>(e + 20);
        if (kind == 0xAB4B056Du) n.picture = key;
        if (kind == 0x0C7D4B6Du) n.large = key;
    }
    n.own = n.picture != 0;
    if (!n.picture) n.picture = n.large;
    if (!n.large) n.large = n.picture;
    return known[item] = n;
}
Use use(uint32_t item) {
    Use u;
    alignas(16) uint64_t b[64] = {}, i[64] = {};
    if (!vh::invoke<BOOL>(kByName, item, b, 0)) return u;
    // Its tags: a count, then pairs of a word and what kind of word it is.
    const uint64_t tags = b[5];
    for (uint32_t k = 0, n = tags ? get<uint32_t>(tags + 8) : 0; k < n && k < 32; ++k)
        if (get<uint32_t>(tags + 0x28 + 8ull * k + 4) == 0xC76BC07Du) u.action = get<uint32_t>(tags + 0x28 + 8ull * k);
    if (vh::invoke<BOOL>(kItemInfo, item, i, 0)) u.model = i[2];
    return u;
}
}  // namespace dp::db
