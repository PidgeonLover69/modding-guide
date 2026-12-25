// Fly: Page Down, or both sticks pressed in on a controller, lets the player fly.
//   Keyboard: W faster, S slower, A and D turn, Space up, Ctrl down.
//   Controller: left stick forward, back and to the sides, right trigger up, left trigger down.
// Page Down again puts you down on the ground below. Low and slow, you land by yourself.
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
// Written for this guide; it is not Dragon Mode's code. flight.h has the flight model.
//
// docs/06-turning-the-player.md explains it.
#include <stdio.h>

#include "flight.h"
#include "input.h"
#include "natives.h"
#include "newer.h"
#include "note.h"

namespace {

HMODULE g_module = nullptr;
const int kKey = keys::kPageDown;
const uint16_t kCombo = keys::kLS | keys::kRS;
const int kSteerKeys[] = {'W', 'A', 'S', 'D', keys::kSpace, keys::kCtrl};

fly::Tune g_tune;
fly::State g_fly;
Ped g_who;                    // the player that flies; the game may switch characters meanwhile
ULONGLONG g_again = 0;        // when to say the player's settings again
ULONGLONG g_softUntil = 0;    // after landing, nothing hurts the player until then
Ped g_soft;                   // the player that landed last
bool g_toldOldPad = false;
const char* const kNote = "GUIDE_FLY_PLAYER";  // for a ViceHook without unload handlers, see note.h

// The height of the ground below a point, if the game knows it there.
bool groundBelow(const Vector3& at, float* z) {
    alignas(16) float found[4] = {};
    alignas(16) float normal[4] = {};
    const Vector3 from{at.x, at.y, at.z + 2.0f};
    if (!MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(from, found, normal) || !isfinite(found[0])) return false;
    *z = found[0];
    return true;
}

// The player's settings while flying. Said again twice a second, because the game's own scripts
// can put some of them back (Dragon Mode found the same).
void holdPlayer(Ped me) {
    ENTITY::FREEZE_ENTITY_POSITION(me, TRUE);           // the model moves it, not gravity
    ENTITY::SET_ENTITY_COLLISION(me, FALSE, FALSE, FALSE);
    ENTITY::SET_ENTITY_INVINCIBLE(me, TRUE);
    PED::SET_PED_CAN_RAGDOLL(me, FALSE);
}

// Ends the flight and hands the player back. `waitAllowed` is false in the unload handler.
void land(bool waitAllowed) {
    if (!g_fly.flying && !g_who.valid()) return;
    g_fly.flying = false;
    const Ped me = g_who;
    g_who = Ped{};
    if (const auto hold = newer::holdGameSaves()) hold(0);  // a save that waited is made now
    if (!me.valid() || !ENTITY::DOES_ENTITY_EXIST(me)) {
        note::remove(kNote);
        return;
    }
    ENTITY::SET_ENTITY_COLLISION(me, TRUE, TRUE, FALSE);
    ENTITY::FREEZE_ENTITY_POSITION(me, FALSE);
    PED::SET_PED_CAN_RAGDOLL(me, TRUE);
    const Vector3 at = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    float ground = 0;
    if (groundBelow(at, &ground)) {
        ENTITY::SET_ENTITY_COORDS_NO_OFFSET(me, Vector3{at.x, at.y, ground + g_tune.feet}, FALSE, FALSE, FALSE, 0.0f);
        ENTITY::SET_ENTITY_VELOCITY(me, Vector3{0.0f, 0.0f, 0.0f});
    }
    if (waitAllowed) {
        g_softUntil = GetTickCount64() + 3000;  // a soft landing: the script turns it off later
        g_soft = me;
    } else {
        ENTITY::SET_ENTITY_INVINCIBLE(me, FALSE);
    }
}

void onUnload() {
    land(false);
    note::remove(kNote);
    if (g_softUntil && g_soft.valid() && ENTITY::DOES_ENTITY_EXIST(g_soft)) ENTITY::SET_ENTITY_INVINCIBLE(g_soft, FALSE);
    g_softUntil = 0;
}

void takeOff(Ped me) {
    if (PED::GET_VEHICLE_PED_IS_USING(me, FALSE).valid()) {
        showNotification("Fly: get out of the vehicle first");
        return;
    }
    const Vector3 at = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    fly::Vec start;
    start.x = at.x, start.y = at.y, start.z = at.z;
    g_fly = fly::takeOff(start, ENTITY::GET_ENTITY_HEADING(me));
    g_who = me;
    note::leave(kNote, &g_who, sizeof g_who);
    if (g_softUntil && g_soft.valid() && g_soft != me && ENTITY::DOES_ENTITY_EXIST(g_soft))
        ENTITY::SET_ENTITY_INVINCIBLE(g_soft, FALSE);  // another character landed a moment ago
    g_softUntil = 0;
    holdPlayer(me);
    g_again = GetTickCount64() + 500;
    showNotification("Fly: W, A, S, D, Space and Ctrl, or the left stick and the triggers");
}

// What the keys and the controller ask for this tick.
fly::Input readInput() {
    fly::Input in;
    const pad::State& p = input::padState();
    in.turn = input::stick(p.leftX);
    in.throttle = input::stick(p.leftY);
    in.climb = input::trigger(p.rightTrigger) - input::trigger(p.leftTrigger);
    if (input::down('D')) in.turn = 1;
    if (input::down('A')) in.turn = -1;
    if (input::down('W')) in.throttle = 1;
    if (input::down('S')) in.throttle = -1;
    if (input::down(keys::kSpace)) in.climb = 1;
    if (input::down(keys::kCtrl)) in.climb = -1;
    return in;
}

// Keeps the steering keys and the controller's left stick and triggers from the game while
// flying, so that the player does not also jump, crouch, aim or shoot.
void keepFromGame() {
    if (const auto block = newer::blockGameKey())
        for (int k : kSteerKeys) block(k);
    const auto hold = newer::holdGamePad();
    if (hold) hold(g_module, "Fly", VH_PADMASK_LEFT_STICK | VH_PADMASK_LT | VH_PADMASK_RT);
    if (!hold && !g_toldOldPad && input::hasPad()) {
        g_toldOldPad = true;
        logLine("Fly: this ViceHook has no holdGamePad, so the sticks and triggers still reach the game");
    }
}

void flyTick(Ped me, float dt) {
    keepFromGame();
    if (const auto hold = newer::holdGameSaves()) hold(1000);  // no save while the player hangs in the air
    if (GetTickCount64() >= g_again) {
        g_again = GetTickCount64() + 500;
        holdPlayer(me);
    }
    const Vector3 now{g_fly.at.x, g_fly.at.y, g_fly.at.z};
    float ground = 0;
    const bool known = groundBelow(now, &ground);
    fly::step(&g_fly, readInput(), g_tune, dt, ground, known);
    if (!isfinite(g_fly.at.x) || !isfinite(g_fly.at.y) || !isfinite(g_fly.at.z)) {
        land(true);
        return;
    }
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(me, Vector3{g_fly.at.x, g_fly.at.y, g_fly.at.z}, FALSE, FALSE, FALSE, 0.0f);
    ENTITY::SET_ENTITY_HEADING(me, g_fly.heading);
    if (!g_fly.flying) {
        land(true);
        showNotification("Fly: landed");
        return;
    }
    char line[96];
    if (known) snprintf(line, sizeof line, "%3.0f km/h   %4.0f m above the ground", double(g_fly.speed * 3.6f), double(g_fly.at.z - ground - g_tune.feet));
    else snprintf(line, sizeof line, "%3.0f km/h   no ground known below", double(g_fly.speed * 3.6f));
    drawRect(0.40f, 0.92f, 0.20f, 0.04f, 0x101418C0);
    drawText(line, 0.50f, 0.927f, 0.022f, 0xFFFFFFFF, 1);
}

void scriptMain() {
    logLine("Fly: started. Page Down or LS + RS");
    if (note::take(kNote, &g_who, sizeof g_who)) land(false);  // the copy before a reload left the player in the air
    LARGE_INTEGER frequency, last, now;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&last);
    for (;;) {
        input::frame();
        QueryPerformanceCounter(&now);
        const float dt = float(double(now.QuadPart - last.QuadPart) / double(frequency.QuadPart));
        last = now;
        const Ped me = PLAYER::PLAYER_PED_ID();
        const bool usable = me.valid() && ENTITY::DOES_ENTITY_EXIST(me) && !ENTITY::IS_ENTITY_DEAD(me) &&
                            !CAM::IS_SCREEN_FADED_OUT() && !STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS();
        if (input::comboDown(kCombo)) blockGameInput(VH_BLOCK_PAD_NAV);
        const bool asked = input::pressed(kKey) || input::comboPressed(kCombo);
        if (g_fly.flying && (!usable || me != g_who)) {
            land(true);  // dead, a black picture, or another character: hand back at once
        } else if (asked && g_fly.flying) {
            land(true);
            showNotification("Fly: put down on the ground below");
        } else if (asked) {
            if (usable) takeOff(me);
            else showNotification("Fly: not now");
        }
        if (g_fly.flying) flyTick(me, dt);
        if (g_softUntil && GetTickCount64() >= g_softUntil) {
            g_softUntil = 0;
            if (!g_fly.flying) note::remove(kNote);
            if (g_soft.valid() && ENTITY::DOES_ENTITY_EXIST(g_soft)) ENTITY::SET_ENTITY_INVINCIBLE(g_soft, FALSE);
        }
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
