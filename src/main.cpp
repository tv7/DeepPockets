// Deep Pockets: an inventory for GTA VI. This file: starting, stopping, the two scripts, and your settings on disk.
#include <windows.h>
#include <deque>
#include <fstream>
#include <iterator>

#include "core.h"
#include "db.h"
#include "game.h"
#include "hide.h"
#include "main.h"
#include "mouse.h"
#include "photos.h"
#include "gipad.h"
#include "padblock.h"
#include "steady.h"
#include "ui.h"

using namespace dp;

namespace {
std::wstring g_dir;
Store g_store;

std::string slurp(const std::wstring& path) {
    std::ifstream f(path.c_str(), std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}
void save() {  // whole, or not at all: a crash halfway never costs you your loadouts
    const std::wstring to = g_dir + L"\\DeepPockets.ini", part = to + L".new";
    {
        std::ofstream f(part.c_str(), std::ios::binary | std::ios::trunc);
        f << write(g_store);
        if (!f.flush()) { util::log("can't write DeepPockets.ini"); return; }
    }
    if (!MoveFileExW(part.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) util::log("can't write DeepPockets.ini");
}

// ---- The worker: one thing after another, each may take a second ----------------------------------------------------
std::deque<std::function<std::string()>> g_jobs;
bool g_working = false;
std::string g_said;
void worker() {
    for (;; WAIT(0)) {
        if (g_jobs.empty()) continue;
        g_working = true;
        const auto job = std::move(g_jobs.front());
        g_jobs.pop_front();
        if (std::string s = job(); !s.empty()) g_said = std::move(s);
        g_working = false;
    }
}

// ---- Guns on your back ------------------------------------------------------------------------------------------------
void guns() {
    static uint64_t next = 0, busyUntil = 0;
    static uint32_t hand = 0;
    static bool hidden = false;
    const uint64_t now = GetTickCount64();
    const Ped me = game_::me();
    if (!game_::there(me)) return;
    game_::rightHand(me);
    if (const uint32_t h = game_::inHand(me); h != hand) {
        hand = h;
        busyUntil = now + 4000;  // something is on its way to your back
    }
    if (now < next) return;
    next = now < busyUntil ? 0 : now + 250;
    const bool on = hide::armed() && g_store.hideGuns;
    hide::set(on);
    // A strap that has just been hung on your back only goes when the place turns from shown to hidden. Both in one
    // frame: nothing of it is ever drawn.
    if (on || hidden) game_::showStowed(me, true);
    if (on) game_::showStowed(me, false);
    hidden = on;
}

void mainScript() {
    std::string why;
    while (!game_::there(game_::me())) WAIT(500);
    if (!db::ready(&why)) {
        util::log("off: %s", why.c_str());
        showNotification("Deep Pockets is off: it needs game version 1.0.2.1");
        for (;;) WAIT(60000);
    }
    if (GetFileAttributesW((g_dir + L"\\DeepPockets.ini").c_str()) != INVALID_FILE_ATTRIBUTES) {
        g_store = read(slurp(g_dir + L"\\DeepPockets.ini"));
    } else if (const std::string old = slurp(g_dir + L"\\OneWheel.ini"); !old.empty()) {
        g_store = fromOneWheel(old);
        util::log("your loadouts of One Wheel came along");
    }
    mouse::start();
    photos::start(g_dir);
    if (!hide::arm(&why)) util::log("guns on your back stay visible: %s", why.c_str());
    if (!steady::arm(&why)) util::log("the screen can flicker: %s", why.c_str());
    if (!padblock::arm(&why)) util::log("the controller also reaches the game while the screen is open: %s", why.c_str());
    if (!padblock::mouse()) util::log("the mouse's movement also reaches the camera while the screen is open: the layer's mouse import isn't there");
    if (!hide::armed()) game_::showStowed(game_::me(), true);
    const ui::Host host{&g_store, save, [](std::function<std::string()> job) { g_jobs.push_back(std::move(job)); },
                        [] { return g_working || !g_jobs.empty(); },
                        [] { std::string s; s.swap(g_said); return s; }, g_dir};
    util::log("ready");
    for (;; WAIT(0)) {
        ui::frame(host);
        steady::publish();
        guns();
        photos::turn();
    }
}
}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID ending) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        wchar_t p[MAX_PATH] = {};
        GetModuleFileNameW(module, p, MAX_PATH);
        g_dir = p;
        g_dir.resize(g_dir.find_last_of(L'\\'));
        keyboardHandlerRegister(ui::onKey);
        scriptRegister(module, mainScript);
        scriptRegister(module, worker);
    } else if (reason == DLL_PROCESS_DETACH && !ending) {  // a reload; when the game itself ends there is nothing to put back
        keyboardHandlerUnregister(ui::onKey);
        mouse::stop();
        hide::disarm();
        steady::disarm();
        padblock::disarm();
        gipad::disarm();
        scriptUnregister(module);
    }
    return TRUE;
}
