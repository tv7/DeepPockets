#include "photos.h"

#include <windows.h>
#include <psapi.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>

#include "art.h"
#include "core.h"
#include "main.h"
#include "game.h"

namespace photos {
namespace {
namespace fs = std::filesystem;
struct Photo { int id = -1; uint64_t look = 0; };
fs::path g_home;  // mods/DeepPockets
std::map<uint32_t, Photo> g_known;
dp::Wants g_wants;
HANDLE g_run = nullptr;
uint64_t g_until = 0;  // pictures may still turn up until then
bool g_off = false;
std::set<uint32_t> g_none;  // the picture maker has no recipe for these

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}
void readNone() {
    std::istringstream s(slurp(g_home / L"pictures" / L"none.txt"));
    for (std::string l; std::getline(s, l);) if (l.size() >= 8) g_none.insert(uint32_t(strtoul(l.c_str(), nullptr, 16)));
}
fs::path path(uint32_t item) {
    wchar_t name[16];
    swprintf_s(name, L"%08X.png", item);
    return g_home / L"pictures" / name;
}
bool isGame(const fs::path& dir) {
    std::error_code e;
    return !dir.empty() && fs::exists(dir / L"game_scarlett_master.exe", e);
}
fs::path loadedFrom() {  // \Device\HarddiskVolume3\... of the game's image, as C:\...
    wchar_t dev[MAX_PATH * 2] = {};
    if (!GetMappedFileNameW(GetCurrentProcess(), getGameBase(), dev, MAX_PATH * 2)) return {};
    const std::wstring d = dev;
    wchar_t drive[] = L"A:", target[MAX_PATH] = {};
    for (wchar_t c = L'A'; c <= L'Z'; ++c) {
        drive[0] = c;
        if (!QueryDosDeviceW(drive, target, MAX_PATH)) continue;
        const std::wstring t = std::wstring(target) + L"\\";
        if (d.starts_with(t)) {
            const fs::path p = fs::path(std::wstring(drive) + L"\\" + d.substr(t.size())).parent_path();
            return isGame(p) ? p : fs::path();
        }
    }
    return {};
}
fs::path vodkaGameDir() {  // VODKA keeps it in its launcher's settings: "gameDir": "G:\\GTA6..."
    wchar_t* roaming = nullptr;
    size_t n = 0;
    if (_wdupenv_s(&roaming, &n, L"APPDATA") || !roaming) return {};
    const std::string j = slurp(fs::path(roaming) / L"app.skuza.vodka" / L"launcher-config.json");
    free(roaming);
    size_t at = j.find("\"gameDir\"");
    if (at == std::string::npos || (at = j.find('"', j.find(':', at))) == std::string::npos) return {};
    std::string s;
    for (size_t i = at + 1; i < j.size() && j[i] != '"'; ++i) s += j[i] == '\\' && i + 1 < j.size() ? j[++i] : j[i];
    const fs::path p(std::u8string(s.begin(), s.end()));
    return isGame(p) ? p : fs::path();
}
fs::path gameFolder() {
    for (const fs::path& p : {g_home / L"game-dir.txt", g_home.parent_path().parent_path() / L"game-dir.txt"}) {  // yours, else AMER's
        std::string s = slurp(p);
        if (s.starts_with("\xEF\xBB\xBF")) s.erase(0, 3);
        s.erase(std::min(s.find_first_of("\r\n"), s.size()));
        if (!s.empty()) return fs::path(std::u8string(s.begin(), s.end()));
    }
    if (fs::path p = loadedFrom(); !p.empty()) return p;  // any layer: the file the game's code was read from
    if (fs::path p = vodkaGameDir(); !p.empty()) return p;
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    return fs::path(exe).parent_path();
}
void off(const std::string& why) {
    g_off = true;
    util::log("no new pictures: %s", why.c_str());
}
void run(const std::vector<uint32_t>& items) {
    const fs::path exe = g_home / L"DeepPocketsPictures.exe", out = g_home / L"pictures", list = out / L"want.txt";
    std::error_code e;
    if (!fs::exists(exe, e)) return off("DeepPockets/DeepPocketsPictures.exe isn't there");
    fs::create_directories(out, e);
    {
        std::ofstream f(list, std::ios::binary | std::ios::trunc);
        f << dp::wantList(items);
        if (!f.flush()) return off("can't write in DeepPockets/pictures");
    }
    std::wstring line = L"\"" + exe.wstring() + L"\"";
    for (const fs::path& p : {gameFolder(), out, list}) {
        std::wstring s = p.wstring();
        while (!s.empty() && (s.back() == L'\\' || s.back() == L'/')) s.pop_back();  // a \\ before the quote would eat it
        if (s.ends_with(L':')) s += L"/";
        line += L" \"" + s + L"\"";
    }
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe.c_str(), line.data(), nullptr, nullptr, FALSE, BELOW_NORMAL_PRIORITY_CLASS | CREATE_NO_WINDOW, nullptr, g_home.c_str(), &si, &pi))
        return off("DeepPocketsPictures.exe doesn't start, error " + std::to_string(GetLastError()));
    CloseHandle(pi.hThread);
    g_run = pi.hProcess;
    util::log("making pictures: %d things looked up", int(items.size()));
}

// Pictures an older picture maker made that a newer one makes better: they go, and are made again when next seen.
// 2: watch faces (1.5.0).
constexpr int kEdition = 2;
constexpr uint32_t kRedo2[] = {
    0x06CDA1E6, 0x0F864F0D, 0x147077F4, 0x1CCF08BD, 0x1DBC24AC, 0x1FAA9401, 0x2C012721, 0x2D4CF867, 0x2DABD563,
    0x3C90732C, 0x3CA00518, 0x3ECF2F6C, 0x4314CA46, 0x484BB7DB, 0x4A5C93B6, 0x4F490BF6, 0x4FE62BA4, 0x55C9D860,
    0x5BEE36D9, 0x617AEA39, 0x6F88A32D, 0x79EEEBD3, 0x7B0F8C4A, 0x7DF8ABE8, 0x8459F6C8, 0x89072839, 0x9232927D,
    0x9287928C, 0x96BCBC6A, 0x98D147CD, 0xA01E4C13, 0xA7C2BD02, 0xB0319C82, 0xBD36EECF, 0xC1BEC798, 0xC24FBEB7,
    0xC4B12183, 0xD05ADC09, 0xD12F9C6C, 0xD683C528, 0xD9BFE381, 0xDDAA75D6, 0xDE00E343, 0xE04D3AA7, 0xE3F8C1FE,
    0xE7847A6B, 0xFE46AC8E
};
void renew() {
    const fs::path mark = g_home / L"pictures" / L"edition.txt";
    const int had = atoi(slurp(mark).c_str());
    if (had >= kEdition) return;
    std::error_code e;
    if (!fs::exists(g_home / L"pictures", e)) {  // a first start: every picture will be made by this picture maker
        fs::create_directories(g_home / L"pictures", e);
        std::ofstream(mark, std::ios::binary | std::ios::trunc) << kEdition;
        return;
    }
    int gone = 0, stuck = 0;
    if (had < 2) for (const uint32_t i : kRedo2) {
        fs::remove(path(i), e) ? ++gone : 0;
        stuck += fs::exists(path(i), e) ? 1 : 0;  // open somewhere: next start
    }
    if (!stuck) std::ofstream(mark, std::ios::binary | std::ios::trunc) << kEdition;
    if (gone || stuck) util::log("%d older pictures will be made again, %d next start", gone, stuck);
}
}  // namespace

void start(const std::wstring& modFolder) {
    g_home = fs::path(modFolder) / L"DeepPockets";
    renew();
    readNone();
}
void want(const std::vector<uint32_t>& items) {
    std::error_code e;
    for (const uint32_t i : items) if (!g_none.count(i) && !fs::exists(path(i), e)) g_wants.ask(i);
}
int of(uint32_t item, bool sure) {
    const uint64_t now = GetTickCount64();
    const auto [it, first] = g_known.try_emplace(item);
    Photo& p = it->second;
    if (p.id >= 0) return p.id;
    if (first || (now >= p.look && (g_run || now < g_until))) {
        p.look = now + 500;
        p.id = art::file(path(item).wstring());
    }
    if (p.id < 0 && !g_none.count(item)) {
        if (sure) g_wants.ask(item);
        else g_wants.maybe(item, now);
    }
    return p.id;
}
void turn() {
    if (g_run && WaitForSingleObject(g_run, 0) == WAIT_OBJECT_0) {
        DWORD code = 1;
        GetExitCodeProcess(g_run, &code);
        CloseHandle(g_run);
        g_run = nullptr;
        g_until = GetTickCount64() + 2000;
        readNone();
        std::string said = slurp(g_home / L"pictures" / L"log.txt");
        said.erase(std::min(said.find('\n'), said.size()));
        if (code) off(said.empty() ? "the picture maker broke off" : said);
        else util::log("%s", said.c_str());
    }
    if (g_off) return;
    if (const auto items = g_wants.take(GetTickCount64(), g_run != nullptr); !items.empty()) run(items);
}
}  // namespace photos
