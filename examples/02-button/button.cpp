// Button: press F9, or hold LB and press D-pad left on a controller, to fill up your health.
// A line at the top of the screen shows your health, so you see the change.
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// docs/03-first-mod.md explains it line by line.
#include <stdio.h>

#include "loader.h"
#include "natives.h"
#include "pad.h"

namespace {

const DWORD kKey = VK_F9;                                   // the keyboard key
const uint16_t kCombo = keys::kLB | keys::kDpadLeft;        // the controller buttons, held together

// Set by the keyboard handler, read and cleared by the script. The loader calls keyboard
// handlers on the script thread, between two passes of the script, so a plain bool is enough.
bool g_keyPressed = false;

// Called once for every key that goes down or up. Only take note here: game functions must
// not be called from a keyboard handler.
void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow) {
    if (key == kKey && !wasDownBefore && !isUpNow) g_keyPressed = true;   // a fresh press, not a repeat
}

// What the button does. Runs in the script, so game functions are fine here.
void fillHealth() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!me.valid() || !ENTITY::DOES_ENTITY_EXIST(me) || ENTITY::IS_ENTITY_DEAD(me)) {
        showNotification("Button: not now");
        return;
    }
    const int most = ENTITY::GET_ENTITY_MAX_HEALTH(me, FALSE);
    ENTITY::SET_ENTITY_HEALTH(me, most, Entity{}, FALSE, FALSE);
    showNotification("Button: health filled up");
}

void scriptMain() {
    logLine(pad::available() ? "Button: started, keyboard and controller"
                             : "Button: started, keyboard only (this ViceHook has no getPadState)");
    bool comboBefore = false;   // was the combination held in the last frame?
    char line[128];
    for (;;) {
        // The controller: act once when both buttons are held, not again until they are let go.
        // pad::read answers false while another program is in front.
        pad::State p;
        const bool combo = pad::read(&p) && (p.buttons & kCombo) == kCombo;
        if (combo) blockGameInput(VH_BLOCK_PAD_NAV);   // this frame, the game does not see the D-pad
        const bool comboPressed = combo && !comboBefore;
        comboBefore = combo;

        if (g_keyPressed || comboPressed) {
            g_keyPressed = false;
            fillHealth();
        }

        // The line on the screen, drawn again in every frame.
        const Ped me = PLAYER::PLAYER_PED_ID();
        if (me.valid()) {
            snprintf(line, sizeof line, "Health %d of %d.  F9 or LB + D-pad left fills it up.",
                     ENTITY::GET_ENTITY_HEALTH(me), ENTITY::GET_ENTITY_MAX_HEALTH(me, FALSE));
            drawRect(0.02f, 0.02f, 0.38f, 0.04f, 0x101418C0);
            drawText(line, 0.03f, 0.027f, 0.022f, 0xFFFFFFFF, 0);
        }
        scriptWait(0);
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        keyboardHandlerRegister(onKey);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(onKey);
        scriptUnregister(module);
    }
    return TRUE;
}
