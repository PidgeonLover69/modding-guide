// Follow: sit in a car and press Delete, or LB and D-pad right on a controller, and a copy of that car
// appears behind you and follows you, on foot or in a car. Press it again and the copy goes away.
// When the plugins are loaded again (Insert), the mod removes its car by itself.
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// It shows a thing the mod makes and then moves in every tick: the steering is arithmetic in
// steer.h (tested in examples/tests), the plugin reads where things are and sets the car's speed
// and heading. docs/04-talking-to-the-game.md explains it.
#include "input.h"
#include "natives.h"
#include "newer.h"
#include "note.h"
#include "steer.h"

namespace {

const int kKey = keys::kDelete;
const uint16_t kCombo = keys::kLB | keys::kDpadRight;

steer::Tune g_tune;
Vehicle g_car;            // the copy that follows; empty while there is none
float g_lastZ = 0;        // its height one tick earlier, to keep its own falling and climbing
const char* const kNote = "GUIDE_FOLLOW_CAR";  // for a ViceHook without unload handlers, see note.h

// Removes the copy. Used by the key and by the unload handler, so it must not wait.
void removeCar() {
    if (g_car.valid() && ENTITY::DOES_ENTITY_EXIST(g_car)) {
        const Vehicle mine = PED::GET_VEHICLE_PED_IS_USING(PLAYER::PLAYER_PED_ID(), FALSE);
        if (g_car == mine) ENTITY::SET_VEHICLE_AS_NO_LONGER_NEEDED(&g_car);  // you sit in it: the game keeps it
        else ENTITY::DELETE_ENTITY(&g_car);
    }
    g_car = Vehicle{};
    note::remove(kNote);
}

void onUnload() { removeCar(); }

// A copy of the car the player sits in, `gap` metres behind it. spawnVehicle waits a few frames,
// so this runs in the script, never in the keyboard handler.
void makeCar(Ped me) {
    const newer::SpawnVehicle spawn = newer::spawnVehicle();
    const Vehicle mine = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
    if (!spawn || !mine.valid()) {
        showNotification(spawn ? "Follow: sit in a car and press Delete" : "Follow: this ViceHook has no spawnVehicle");
        return;
    }
    const float heading = ENTITY::GET_ENTITY_HEADING(mine);
    const Vector3 at = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(mine, Vector3{0.0f, -g_tune.gap, 0.0f});
    Vehicle car;
    if (!spawn(ENTITY::GET_ENTITY_MODEL(mine), at, heading, &car) || !car.valid()) {
        showNotification("Follow: the game made no car. See ViceHook.log");
        return;
    }
    g_car = car;
    g_lastZ = at.z;
    note::leave(kNote, &g_car, sizeof g_car);
    showNotification("Follow: it follows you. Delete again sends it away");
}

// Once per tick while the copy is there.
void steerCar(Ped me, float dt) {
    if (!ENTITY::DOES_ENTITY_EXIST(g_car) || ENTITY::IS_ENTITY_DEAD(g_car)) {  // the game took it, or it burnt out
        removeCar();
        showNotification("Follow: the car is gone");
        return;
    }
    const Vector3 c = ENTITY::GET_ENTITY_COORDS(g_car, FALSE);
    const Vehicle mine = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
    if (mine == g_car) {  // the player got into it: then it does not drive itself
        g_lastZ = c.z;
        return;
    }
    const Entity leader = mine.valid() ? mine : me;
    const Vector3 p = ENTITY::GET_ENTITY_COORDS(leader, FALSE);
    steer::Vec player, car;
    player.x = p.x, player.y = p.y, player.z = p.z;
    car.x = c.x, car.y = c.y, car.z = c.z;
    const steer::Answer a = steer::step(car, ENTITY::GET_ENTITY_HEADING(g_car), player, g_tune, dt);
    if (a.distance > g_tune.tooFar) {  // left far behind: put it behind the player again
        const steer::Vec back = steer::behind(player, ENTITY::GET_ENTITY_HEADING(leader), g_tune.gap);
        ENTITY::SET_ENTITY_COORDS(g_car, Vector3{back.x, back.y, back.z}, FALSE, FALSE, FALSE, FALSE, -1.0f);
        g_lastZ = back.z;
        return;
    }
    // Up and down stay the car's own: the speed it had in the last tick, from the change of height.
    float vz = dt > 0 ? (c.z - g_lastZ) / dt : 0;
    vz = vz < -30 ? -30 : (vz > 10 ? 10 : vz);
    g_lastZ = c.z;
    // Turn it with the tilt it has now: SET_ENTITY_HEADING would put it level, also on a slope. FALSE
    // at the end: with TRUE its wheels sink into the road. The speed comes last, or the turn takes it away.
    if (a.vx != 0 || a.vy != 0) {
        Vector3 rotation = ENTITY::GET_ENTITY_ROTATION(g_car, 2);
        rotation.z = a.heading;
        ENTITY::SET_ENTITY_ROTATION(g_car, rotation, 2, FALSE);
    }
    ENTITY::SET_ENTITY_VELOCITY(g_car, Vector3{a.vx, a.vy, vz});
}

void scriptMain() {
    logLine("Follow: started. Delete or LB + D-pad right in a car makes a copy that follows you");
    Vehicle left;
    if (note::take(kNote, &left, sizeof left)) {  // the copy before a reload left its car behind
        g_car = left;
        removeCar();
    }
    // Not GetTickCount64: it moves in steps of about 16 ms, too coarse for a speed from tick to tick.
    LARGE_INTEGER frequency, last, now;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&last);
    for (;;) {
        input::frame();
        QueryPerformanceCounter(&now);
        const float dt = float(double(now.QuadPart - last.QuadPart) / double(frequency.QuadPart));
        last = now;
        if (input::comboDown(kCombo)) blockGameInput(VH_BLOCK_PAD_NAV);
        const Ped me = PLAYER::PLAYER_PED_ID();
        const bool usable = me.valid() && ENTITY::DOES_ENTITY_EXIST(me) && !ENTITY::IS_ENTITY_DEAD(me);
        if (input::pressed(kKey) || input::comboPressed(kCombo)) {
            if (g_car.valid()) {
                removeCar();
                showNotification("Follow: the car is gone");
            } else if (usable) {
                makeCar(me);
            } else {
                showNotification("Follow: not now");
            }
        }
        if (g_car.valid() && usable) steerCar(me, dt);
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
