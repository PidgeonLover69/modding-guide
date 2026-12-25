// MyMod: a clean start for a mod of your own. It has a menu (Home, or LB and D-pad up), a
// settings file read again while the game runs (mods\MyMod\MyMod.ini), a log of its own
// (mods\MyMod\MyMod.log), a check that this ViceHook and this game have what the mod needs, and an
// unload handler that puts things back before a reload.
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// To make it yours: copy the folder, rename MyMod everywhere (this file, build.bat, the name in
// files::setUp), then replace the parts marked "YOUR MOD". docs/10-not-breaking-other-peoples-games.md
// explains the checks.
#include <stdio.h>

#include "files.h"
#include "input.h"
#include "menu.h"
#include "natives.h"
#include "newer.h"
#include "settings.h"

namespace {

HMODULE g_module = nullptr;
const char* const kName = "MyMod";
const char* const kVersion = "1.0.0";  // YOUR MOD: raise it with every release

// ---- What the mod needs -------------------------------------------------------------------------
// A floor for the ViceHook version, as 0xMMmmpp: 0x000200 is 0.2.0. Keep it low. It does not tell
// which functions ViceHook has: the mod looks those up at run time (newer.h) and does without them.
const uint32_t kOldestHook = 0x000200;
// Every game function the mod calls. YOUR MOD: add the id of each one you use.
const uint64_t kNatives[] = {
    0x6471F11FF69D8A77ull,  // PLAYER::PLAYER_PED_ID
    0x3D4E6E6637D30DF7ull,  // CLOCK::GET_CLOCK_HOURS
    0x47DC2440B1E9DDCEull,  // CLOCK::GET_CLOCK_MINUTES
};
// Game builds the mod is known to work on, by their build stamp (getGameVersion). Leave it empty
// when the mod only calls natives: natives are found by their id on any build. A mod that reads
// or writes the game's memory must list the builds it was made for, and stay off on any other.
const uint32_t kBuilds[] = {0};  // 0: any build
const char* g_off = nullptr;  // why the mod stays off; nullptr while it may run

// ---- Settings -----------------------------------------------------------------------------------
struct Values {
    int menuKey = keys::kHome;
    int menuPad = keys::kLB | keys::kDpadUp;
    bool showClock = true;
    char greeting[80] = "Hello from MyMod.";
};
Values g_now;
const int kItems = 4;
void describe(Values* v, settings::Item* items) {
    const settings::Item list[kItems] = {
        {"menu_key", settings::Type::Key, &v->menuKey, 0, 0, 0, "Key that opens the menu: F1 to F12, A to Z, Home, End, Page Up, Page Down, Pause, Num 0 to Num 9, or none."},
        {"menu_pad", settings::Type::Pad, &v->menuPad, 0, 0, 0, "Controller buttons that open the menu, two or more with + between them, or none."},
        {"show_clock", settings::Type::Flag, &v->showClock, 0, 1, 0, "1 shows the game's clock at the top, 0 hides it."},
        {"greeting", settings::Type::Text, v->greeting, 0, 0, int(sizeof v->greeting), "What \"Say hello\" in the menu says."},
    };
    for (int i = 0; i < kItems; ++i) items[i] = list[i];
}
const char* const kHeading[] = {
    "MyMod. Save this file and the change counts within a second, also while you play.",
    "A line that cannot be used keeps its normal value. Delete this file to start over.",
};
wchar_t g_file[700];
uint64_t g_seen = 0;

void save() {
    settings::Item items[kItems];
    describe(&g_now, items);
    static char text[4096];
    const size_t n = settings::write(text, sizeof text, kHeading, 2, items, kItems);
    files::makeFolder();
    if (!n || !files::writeAll(g_file, text, n)) files::log("could not write MyMod.ini");
    g_seen = files::savedAt(g_file);
}

void look() {
    const uint64_t at = files::savedAt(g_file);
    if (at == 0) {
        g_now = Values{};
        save();
        files::log("wrote a fresh MyMod.ini");
        return;
    }
    if (at == g_seen) return;
    static char text[16384];
    const int size = files::readAll(g_file, text, int(sizeof text));
    if (size < 0) return;  // Notepad may hold it for a moment: the next look reads it
    g_seen = at;
    Values fresh;
    settings::Item items[kItems];
    describe(&fresh, items);
    const settings::Result r = settings::read(text, size_t(size), items, kItems);
    if (fresh.menuKey == 0 && fresh.menuPad == 0) fresh.menuKey = keys::kHome;  // the menu must stay reachable
    g_now = fresh;
    if (r.bad) {
        files::log("MyMod.ini: %d lines could not be used:\n%s", r.bad, r.all);
        char line[240];
        snprintf(line, sizeof line, "MyMod.ini, %s", r.first);
        showNotification(line);
    }
}

// ---- The menu -----------------------------------------------------------------------------------
enum { kSayHello, kShowClock, kClose, kRowCount };
menu::Row g_rows[kRowCount] = {
    {"Say hello", menu::Kind::Action, 0, 0, 1, 1, nullptr},
    {"Show the clock", menu::Kind::Toggle, 1, 0, 1, 1, nullptr},
    {"Close", menu::Kind::Action, 0, 0, 1, 1, nullptr},
};
menu::Menu g_menu("MyMod", g_rows, kRowCount);

void act(const menu::Answer& a) {
    if (a.event != menu::Event::Used && a.event != menu::Event::Changed) return;
    switch (a.row) {
        case kSayHello: showNotification(g_now.greeting); break;  // YOUR MOD: your own rows here
        case kShowClock:
            g_now.showClock = g_rows[kShowClock].value != 0;
            save();  // the menu's change goes into the file, so it is kept for the next start
            break;
        case kClose: g_menu.setOpen(g_module, false); break;
        default: break;
    }
}

// ---- Checks -------------------------------------------------------------------------------------
// Decides once, when the script starts, whether the mod may run. Says why not, on the screen
// and in both logs, and then stays off: it calls nothing of the game any more.
void check() {
    if (getHookVersion() < kOldestHook) g_off = "this ViceHook is too old";
    bool knownBuild = kBuilds[0] == 0;
    for (uint32_t b : kBuilds) knownBuild = knownBuild || b == getGameVersion();
    if (!g_off && !knownBuild) g_off = "this version of the game is not known";
    for (uint64_t id : kNatives) {
        if (g_off) break;
        if (!nativeExists(id)) {
            files::log("the game has no native %016llX", static_cast<unsigned long long>(id));
            g_off = "this version of the game lacks a function the mod needs";
        }
    }
    files::log("%s %s: game build %u, ViceHook %06X: %s", kName, kVersion, getGameVersion(), getHookVersion(), g_off ? g_off : "all there");
    if (g_off) {
        char line[160];
        snprintf(line, sizeof line, "%s stays off: %s", kName, g_off);
        logLine(line);
        showNotification(line);
    }
}

// ---- Putting back -------------------------------------------------------------------------------
// Runs just before a reload unloads the plugin. YOUR MOD: undo here what the mod changed in the
// game (cars it made, settings of the player). Natives work here; waiting does not.
void onUnload() { files::log("unloaded"); }

void scriptMain() {
    scriptWait(3000);  // the answers of the checks are only right once the game runs
    check();
    while (g_off) scriptWait(1000);  // stays off: no more game calls
    ULONGLONG next = 0;
    for (;;) {
        input::frame();
        if (GetTickCount64() >= next) {
            next = GetTickCount64() + 1000;
            look();
            g_rows[kShowClock].value = g_now.showClock ? 1 : 0;
        }
        g_menu.openKey = g_now.menuKey;
        g_menu.openPad = uint16_t(g_now.menuPad);
        act(g_menu.tick(g_module));
        if (g_now.showClock) {  // YOUR MOD: what it does in every tick
            char line[32];
            snprintf(line, sizeof line, "%02d:%02d", CLOCK::GET_CLOCK_HOURS(), CLOCK::GET_CLOCK_MINUTES());
            drawText(line, 0.5f, 0.02f, 0.03f, 0xFFFFFFFF, 1);
        }
        g_menu.draw();
        scriptWait(0);
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        DisableThreadLibraryCalls(module);
        files::setUp(module, L"MyMod");
        files::path(L"MyMod.ini", g_file, 700);
        if (const newer::UnloadHandlerRegister f = newer::unloadHandlerRegister()) f(module, onUnload);
        keyboardHandlerRegister(input::onKey);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(input::onKey);
        scriptUnregister(module);
    }
    return TRUE;
}
