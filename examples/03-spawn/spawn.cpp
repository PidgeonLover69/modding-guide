// Spawn: sit in a car and press F7, and the mod remembers that car's model. Get out and press F7
// again, and a copy of it stands in front of you. Shift + F7 removes every car the mod made.
// When the plugins are loaded again (Insert), the mod removes its cars by itself.
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// docs/04-talking-to-the-game.md explains it.
#include <stdio.h>

#include "input.h"
#include "natives.h"
#include "newer.h"
#include "note.h"

namespace {

const int kKey = keys::kF1 + 6;  // F7
const int kMost = 10;            // the most cars this mod keeps at one time

uint64_t g_model = 0;            // the model key to copy, 0 while none was remembered
Vehicle g_cars[kMost];           // the cars this mod made; empty handles are free places
bool g_spawnMissing = false;     // this ViceHook has no spawnVehicle
const char* const kNote = "GUIDE_SPAWN_CARS";  // for a ViceHook without unload handlers, see note.h

// Removes the cars this mod made. Used by Shift + F7 and by the unload handler, so it must not
// wait: no scriptWait, no spawnVehicle here.
void removeAll() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    const Vehicle mine = me.valid() ? PED::GET_VEHICLE_PED_IS_USING(me, FALSE) : Vehicle{};
    for (Vehicle& car : g_cars) {
        if (!car.valid()) continue;
        if (ENTITY::DOES_ENTITY_EXIST(car)) {
            if (car == mine) ENTITY::SET_VEHICLE_AS_NO_LONGER_NEEDED(&car);  // you sit in it: the game keeps it
            else ENTITY::DELETE_ENTITY(&car);
        }
        car = Vehicle{};
    }
    note::remove(kNote);
}

// Runs once, just before a reload unloads this plugin (older ViceHook versions may not have unload handlers).
void onUnload() { removeAll(); }

// F7 in a car: remember its model.
void remember(Vehicle car) {
    g_model = ENTITY::GET_ENTITY_MODEL(car);
    char line[96];
    snprintf(line, sizeof line, "Spawn: remembered model %016llX", static_cast<unsigned long long>(g_model));
    logLine(line);
    showNotification("Spawn: car remembered. Get out and press F7");
}

// F7 on foot: a copy of the remembered car, 6 metres ahead. spawnVehicle waits a few frames,
// so this runs in the script, never in the keyboard handler. (If Insert comes during those
// frames, the new car is not in g_cars yet, and the unload handler cannot remove it.)
void spawnCopy(Ped me) {
    const newer::SpawnVehicle spawn = newer::spawnVehicle();
    if (!spawn) {
        if (!g_spawnMissing) showNotification("Spawn: this ViceHook has no spawnVehicle");
        g_spawnMissing = true;
        return;
    }
    if (!g_model) {
        showNotification("Spawn: sit in a car and press F7 first");
        return;
    }
    int free = -1;
    for (int i = 0; i < kMost && free < 0; ++i)
        if (!g_cars[i].valid() || !ENTITY::DOES_ENTITY_EXIST(g_cars[i])) free = i;
    if (free < 0) {
        showNotification("Spawn: 10 cars already. Shift + F7 removes them");
        return;
    }
    // x is to the right, y ahead, z up, in metres, from where the player stands.
    const Vector3 place = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(me, Vector3{0.0f, 6.0f, 0.0f});
    const float heading = ENTITY::GET_ENTITY_HEADING(me);  // the same way you face, in radians
    Vehicle car;
    if (!spawn(g_model, place, heading, &car) || !car.valid()) {
        showNotification("Spawn: the game made no car. See ViceHook.log");
        return;
    }
    g_cars[free] = car;
    note::leave(kNote, g_cars, sizeof g_cars);
    showNotification("Spawn: here it is");
}

void scriptMain() {
    logLine("Spawn: started. F7 in a car remembers it, F7 on foot makes a copy, Shift + F7 removes them");
    if (note::take(kNote, g_cars, sizeof g_cars)) removeAll();  // the copy before a reload left cars behind
    for (;;) {
        input::frame();
        if (input::pressed(kKey)) {
            const Ped me = PLAYER::PLAYER_PED_ID();
            if (!me.valid() || !ENTITY::DOES_ENTITY_EXIST(me) || ENTITY::IS_ENTITY_DEAD(me)) {
                showNotification("Spawn: not now");
            } else if (input::down(keys::kShift)) {
                removeAll();
                showNotification("Spawn: the cars are gone");
            } else {
                const Vehicle car = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
                if (car.valid()) remember(car);
                else spawnCopy(me);
            }
        }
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
