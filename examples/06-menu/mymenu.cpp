// MyMenu: a small menu of your own. Home, or LB and D-pad up on a controller, opens and closes it.
// Its rows fill up your health, make you unhurtable, set the hour and choose the weather.
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// docs/05-a-menu-and-settings.md explains it.
#include "hash.h"
#include "input.h"
#include "menu.h"
#include "natives.h"
#include "newer.h"
#include "note.h"

namespace {

HMODULE g_module = nullptr;

// The rows, in the order they are shown. The numbers below name them.
enum { kHeal, kSafe, kHour, kWeather, kClose, kRowCount };
const char* const kWeatherRow[] = {"The game's", "Sunny", "Fog"};
const char* const kWeatherNames[] = {nullptr, "sunny", "fog"};  // as in ViceHook's cookbook

menu::Row g_rows[kRowCount] = {
    {"Fill up health", menu::Kind::Action, 0, 0, 1, 1, nullptr},
    {"Nothing hurts me", menu::Kind::Toggle, 0, 0, 1, 1, nullptr},
    {"Hour", menu::Kind::Number, 12, 0, 23, 1, nullptr},
    {"Weather", menu::Kind::Choice, 0, 0, 2, 1, kWeatherRow},
    {"Close", menu::Kind::Action, 0, 0, 1, 1, nullptr},
};
// For a ViceHook without unload handlers, see note.h: 1 for "Nothing hurts me", 2 for the weather.
const char* const kNote = "GUIDE_MENU";
void keepNote() {
    const int left = (g_rows[kSafe].value ? 1 : 0) | (g_rows[kWeather].value ? 2 : 0);
    if (left) note::leave(kNote, &left, sizeof left);
    else note::remove(kNote);
}
menu::Menu g_menu("My menu", g_rows, kRowCount);

// Puts back what the menu changed. Also runs from the unload handler, so it does not wait.
void putBack() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (g_rows[kSafe].value && me.valid() && ENTITY::DOES_ENTITY_EXIST(me)) ENTITY::SET_ENTITY_INVINCIBLE(me, FALSE);
    g_rows[kSafe].value = 0;
    if (g_rows[kWeather].value) {
        MISC::CLEAR_OVERRIDE_WEATHER();
        MISC::CLEAR_WEATHER_TYPE_PERSIST();
    }
    g_rows[kWeather].value = 0;
    keepNote();
}

void onUnload() { putBack(); }

// What a row does when it is used or changed.
void act(int row) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    const bool alive = me.valid() && ENTITY::DOES_ENTITY_EXIST(me) && !ENTITY::IS_ENTITY_DEAD(me);
    switch (row) {
        case kHeal:
            if (alive) ENTITY::SET_ENTITY_HEALTH(me, ENTITY::GET_ENTITY_MAX_HEALTH(me, FALSE), Entity{}, FALSE, FALSE);
            break;
        case kSafe:
            if (alive) ENTITY::SET_ENTITY_INVINCIBLE(me, g_rows[kSafe].value ? TRUE : FALSE);
            break;
        case kHour:
            CLOCK::SET_CLOCK_TIME(g_rows[kHour].value, 0, 0, FALSE);
            break;
        case kWeather:
            if (const char* name = kWeatherNames[g_rows[kWeather].value]) {
                MISC::SET_WEATHER_TYPE(joaat(name), TRUE, TRUE, TRUE, 0.0f, TRUE, FALSE);
            } else {
                MISC::CLEAR_OVERRIDE_WEATHER();
                MISC::CLEAR_WEATHER_TYPE_PERSIST();
            }
            break;
        case kClose:
            g_menu.setOpen(g_module, false);
            break;
        default:
            break;
    }
}

void scriptMain() {
    g_menu.openKey = keys::kHome;
    g_menu.openPad = keys::kLB | keys::kDpadUp;
    logLine(pad::available() ? "MyMenu: started. Home or LB + D-pad up opens it" : "MyMenu: started. Home opens it (no getPadState in this ViceHook, so no controller)");
    int left = 0;
    if (note::take(kNote, &left, sizeof left)) {  // the copy before a reload left something changed
        g_rows[kSafe].value = left & 1;
        g_rows[kWeather].value = left & 2 ? 1 : 0;
        putBack();
    }
    ULONGLONG again = 0;
    for (;;) {
        input::frame();
        const bool wasOpen = g_menu.isOpen();
        const menu::Answer a = g_menu.tick(g_module);
        if (!wasOpen && g_menu.isOpen()) g_rows[kHour].value = CLOCK::GET_CLOCK_HOURS();  // show the hour it is now
        if (a.event == menu::Event::Used || a.event == menu::Event::Changed) {
            act(a.row);
            keepNote();
        }

        // The game's own scripts can put such a setting back (Dragon Mode found that and says its
        // settings again twice a second). So while the row is on, this mod says it once a second.
        if (g_rows[kSafe].value && GetTickCount64() >= again) {
            again = GetTickCount64() + 1000;
            const Ped me = PLAYER::PLAYER_PED_ID();
            if (me.valid() && ENTITY::DOES_ENTITY_EXIST(me)) ENTITY::SET_ENTITY_INVINCIBLE(me, TRUE);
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
        if (const newer::UnloadHandlerRegister f = newer::unloadHandlerRegister()) f(module, onUnload);
        keyboardHandlerRegister(input::onKey);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(input::onKey);
        scriptUnregister(module);
    }
    return TRUE;
}
