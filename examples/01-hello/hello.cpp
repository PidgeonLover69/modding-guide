// Hello: a line of text at the top of the screen, and one line in ViceHook.log.
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// It calls no game function at all, so it is a good first test that building and loading work.
// docs/03-first-mod.md explains it line by line.
#include <stdio.h>

#include "loader.h"

namespace {

// The script. The loader starts it on the next frame after the plugin was loaded, and it runs
// until the game closes or the plugins are loaded again (Insert).
void scriptMain() {
    // One line in ViceHook.log, so that you can see the plugin started.
    const uint32_t hook = getHookVersion();   // 0xMMmmpp
    char line[160];
    snprintf(line, sizeof line, "Hello: started. Game build %u, ViceHook %u.%u.%u", getGameVersion(),
             (hook >> 16) & 0xFF, (hook >> 8) & 0xFF, hook & 0xFF);
    logLine(line);
    showNotification("Hello: the mod is loaded");

    const ULONGLONG start = GetTickCount64();
    for (;;) {   // one pass of this loop per frame: the script's tick
        const unsigned seconds = unsigned((GetTickCount64() - start) / 1000);
        snprintf(line, sizeof line, "Hello from my first mod. It has run for %u s.", seconds);

        // A dark box with the text on it, near the top left corner. Both must be drawn again
        // in every frame, or they vanish.
        drawRect(0.02f, 0.02f, 0.34f, 0.04f, 0x101418C0);   // x, y, width, height, colour
        drawText(line, 0.03f, 0.027f, 0.022f, 0xFFFFFFFF, 0);  // left aligned, white

        scriptWait(0);   // give the frame back to the game; go on in the next frame
    }
}

}  // namespace

// Windows calls DllMain when the plugin is loaded and unloaded. Only register here:
// no game functions, no waiting.
BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        scriptUnregister(module);
    }
    return TRUE;
}
