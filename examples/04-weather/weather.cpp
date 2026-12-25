// Weather: F11 moves the clock one hour on. Shift + F11 changes the weather: sunny, then fog,
// then back to the game's own weather. A line at the top shows the time of day.
// When the plugins are loaded again (Insert), the game gets its own weather back.
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// docs/04-talking-to-the-game.md explains it.
#include <stdio.h>

#include "hash.h"
#include "input.h"
#include "natives.h"
#include "newer.h"
#include "note.h"

namespace {

const int kKey = keys::kF1 + 10;  // F11

// The weather is chosen by the 32-bit hash ("joaat") of its name. These two names are the ones
// ViceHook's own cookbook uses. Other names can be found with ViceHook's console.
const char* const kWeatherNames[] = {"sunny", "fog"};
const int kWeatherCount = 2;

int g_weather = -1;  // which of kWeatherNames is set; -1: the game chooses
const char* const kNote = "GUIDE_WEATHER";  // for a ViceHook without unload handlers, see note.h

// Gives the game its own weather back. Also runs from the unload handler, so it does not wait.
void gameWeather() {
    if (g_weather < 0) return;
    MISC::CLEAR_OVERRIDE_WEATHER();
    MISC::CLEAR_WEATHER_TYPE_PERSIST();
    g_weather = -1;
    note::remove(kNote);
}

void onUnload() { gameWeather(); }

void nextWeather() {
    if (g_weather + 1 >= kWeatherCount) {
        gameWeather();
        showNotification("Weather: the game chooses again (it may take a minute)");
        return;
    }
    ++g_weather;
    note::leave(kNote, &g_weather, sizeof g_weather);
    // TRUE, TRUE, TRUE, 0.0, TRUE, FALSE as in ViceHook's cookbook: at once, and it stays.
    MISC::SET_WEATHER_TYPE(joaat(kWeatherNames[g_weather]), TRUE, TRUE, TRUE, 0.0f, TRUE, FALSE);
    char line[64];
    snprintf(line, sizeof line, "Weather: %s", kWeatherNames[g_weather]);
    showNotification(line);
}

void nextHour() {
    const int hour = (CLOCK::GET_CLOCK_HOURS() + 1) % 24;
    CLOCK::SET_CLOCK_TIME(hour, CLOCK::GET_CLOCK_MINUTES(), 0, FALSE);
}

void scriptMain() {
    logLine("Weather: started. F11 one hour on, Shift + F11 the weather");
    char line[96];
    if (note::take(kNote, &g_weather, sizeof g_weather)) gameWeather();  // left behind by the copy before a reload
    for (;;) {
        input::frame();
        if (input::pressed(kKey)) {
            if (input::down(keys::kShift)) nextWeather();
            else nextHour();
        }
        snprintf(line, sizeof line, "%02d:%02d   F11 one hour on, Shift + F11 weather", CLOCK::GET_CLOCK_HOURS(),
                 CLOCK::GET_CLOCK_MINUTES());
        drawRect(0.02f, 0.02f, 0.30f, 0.04f, 0x101418C0);
        drawText(line, 0.03f, 0.027f, 0.022f, 0xFFFFFFFF, 0);
        scriptWait(0);
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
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
