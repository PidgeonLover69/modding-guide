// Camera: Page Up switches to a camera of your own that follows the player from behind, or the
// car the player drives. Page Up again gives the game's camera back. Shift + Page Up changes
// the distance. The game's camera also comes back by itself when the player dies, when the
// picture fades to black, and when the plugins are loaded again (Insert).
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// docs/04-talking-to-the-game.md and docs/06-turning-the-player.md explain it.
#include <stdio.h>

#include "follow.h"
#include "hash.h"
#include "input.h"
#include "natives.h"
#include "newer.h"
#include "note.h"

namespace {

const int kKey = keys::kPageUp;
const float kDistances[] = {4.5f, 7.0f, 11.0f};  // metres behind, on foot; a car gets twice as much
const int kDistanceCount = int(sizeof kDistances / sizeof kDistances[0]);

int g_cam = -1;            // the game's number for our camera; -1 while there is none
int g_distance = 1;        // which of kDistances
float g_yaw = 0;           // the camera's own heading, which follows the player's softly
ULONGLONG g_checkAt = 0;   // from then on keep() looks whether the game still shows our camera
int g_lost = 0;            // ticks in a row in which the game showed its own camera instead
bool g_told = false;
const char* const kNote = "GUIDE_CAMERA";  // for a ViceHook without unload handlers, see note.h

// Gives the game's camera back. `ease` blends over 0.7 seconds; the unload handler uses no
// blending, because the plugin is gone a moment later.
void giveBack(bool ease) {
    if (g_cam < 0) return;
    CAM::RENDER_SCRIPT_CAMS(FALSE, ease ? TRUE : FALSE, ease ? 700 : 0, TRUE, FALSE, 0);
    CAM::SET_CAM_ACTIVE(g_cam, FALSE);
    CAM::DESTROY_CAM(g_cam, FALSE);
    g_cam = -1;
    note::remove(kNote);
}

void onUnload() { giveBack(false); }

bool make() {
    // The camera kind is named by its hash. ViceHook's own code uses this name.
    g_cam = CAM::CREATE_CAMERA(joaat("DEFAULT_SCRIPTED_CAMERA"), FALSE);
    if (g_cam < 0) note::remove(kNote);
    else note::leave(kNote, &g_cam, sizeof g_cam);
    return g_cam >= 0;
}

bool take(Ped me) {
    if (!make()) {
        showNotification("Camera: the game made no camera");
        return false;
    }
    g_lost = 0;
    g_yaw = ENTITY::GET_ENTITY_HEADING(me);
    CAM::SET_CAM_ACTIVE(g_cam, TRUE);
    CAM::RENDER_SCRIPT_CAMS(TRUE, TRUE, 700, TRUE, FALSE, 0);  // 700 ms of blending, as Dragon Mode does
    g_checkAt = GetTickCount64() + 1500;
    return true;
}

// The game can switch back to its own camera at any time, for example when the player starts to
// walk. Then this takes the picture back in the same tick. A camera of a scene or of another mod
// is left alone. False when the game keeps its own camera for 60 ticks in a row.
bool keep() {
    if (!CAM::IS_GAMEPLAY_CAM_RENDERING()) {
        g_lost = 0;
        return true;
    }
    if (++g_lost > 60) return false;
    if (!CAM::DOES_CAM_EXIST(g_cam) && !make()) return false;
    CAM::SET_CAM_ACTIVE(g_cam, TRUE);
    CAM::RENDER_SCRIPT_CAMS(TRUE, FALSE, 0, TRUE, FALSE, 0);
    if (!g_told) logLine("Camera: the game had switched to its own camera; taken back");
    g_told = true;
    return true;
}

// Once per tick while our camera is on.
void place(Ped me, float dt) {
    const Vehicle car = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
    const Entity followed = car.valid() ? car : me;
    const Vector3 p = ENTITY::GET_ENTITY_COORDS(followed, FALSE);
    const float wanted = ENTITY::GET_ENTITY_HEADING(followed);
    g_yaw = follow::ease(g_yaw, wanted, dt, car.valid() ? 0.25f : 0.45f);
    const float distance = kDistances[g_distance] * (car.valid() ? 2.0f : 1.0f);
    follow::Vec target;
    target.x = p.x, target.y = p.y, target.z = p.z;
    const follow::View v = follow::behind(target, g_yaw, distance, distance * 0.3f, 0.6f);
    CAM::SET_CAM_COORD(g_cam, Vector3{v.at.x, v.at.y, v.at.z}, FALSE);
    CAM::SET_CAM_ROT(g_cam, Vector3{v.pitch, 0.0f, v.yaw}, 2, FALSE);  // pitch, roll, yaw in radians; order 2
    CAM::SET_CAM_FOV(g_cam, 55.0f);
}

void scriptMain() {
    logLine("Camera: started. Page Up switches the camera");
    if (note::take(kNote, &g_cam, sizeof g_cam)) giveBack(false);  // the copy before a reload left its camera on
    ULONGLONG last = GetTickCount64();
    for (;;) {
        input::frame();
        const ULONGLONG nowMs = GetTickCount64();
        const float dt = float(nowMs - last) / 1000.0f;
        last = nowMs;
        const Ped me = PLAYER::PLAYER_PED_ID();
        const bool usable = me.valid() && ENTITY::DOES_ENTITY_EXIST(me) && !ENTITY::IS_ENTITY_DEAD(me) &&
                            !CAM::IS_SCREEN_FADED_OUT() && !STREAMING::IS_PLAYER_SWITCH_IN_PROGRESS();
        if (input::pressed(kKey)) {
            if (input::down(keys::kShift)) {
                g_distance = (g_distance + 1) % kDistanceCount;
            } else if (g_cam >= 0) {
                giveBack(true);
            } else if (!usable) {
                showNotification("Camera: not now");
            } else {
                take(me);
            }
        }
        if (g_cam >= 0 && !usable) giveBack(true);  // dead, black picture, or another character
        if (g_cam >= 0 && nowMs >= g_checkAt && !keep()) {
            giveBack(false);
            showNotification("Camera: the game does not show it here");
            logLine("Camera: the game kept its own camera; this one is off");
        }
        if (g_cam >= 0) place(me, dt);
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
