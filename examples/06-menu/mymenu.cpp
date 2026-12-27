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
menu::Menu g_menu("My menu", g_rows, kRowCount);
Ped g_safe;  // the character that "Nothing hurts me" was given to; the game may switch characters

// For a ViceHook without unload handlers, see note.h: what is changed now, for the next copy.
const char* const kNote = "GUIDE_MENU";
struct Left {
    int weather = 0;  // 1 while the menu set the weather
    Ped safe;         // the character that nothing hurts, or empty
};
void keepNote() {
    Left left;
    left.weather = g_rows[kWeather].value ? 1 : 0;
    left.safe = g_safe;
    if (left.weather || left.safe.valid()) note::leave(kNote, &left, sizeof left);
    else note::remove(kNote);
}

// Gives "Nothing hurts me" to the character played now, and takes it from the one before.
void makeSafe(bool on) {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (g_safe.valid() && (!on || g_safe != me) && ENTITY::DOES_ENTITY_EXIST(g_safe)) ENTITY::SET_ENTITY_INVINCIBLE(g_safe, FALSE);
    g_safe = Ped{};
    if (on && me.valid() && ENTITY::DOES_ENTITY_EXIST(me)) {
        ENTITY::SET_ENTITY_INVINCIBLE(me, TRUE);
        g_safe = me;
    }
}

// Puts back what the menu changed. Also runs from the unload handler, so it does not wait.
void putBack() {
    makeSafe(false);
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
            makeSafe(g_rows[kSafe].value != 0);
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
    Left left;
    if (note::take(kNote, &left, sizeof left)) {  // the copy before a reload left something changed
        g_safe = left.safe;
        g_rows[kWeather].value = left.weather;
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
            const Ped before = g_safe;
            makeSafe(true);  // also follows a switch to another character
            if (g_safe != before) keepNote();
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
