// Places: Shift + End saves the place where you stand. End takes you to the next saved place, or
// LB and D-pad down on a controller. The places are kept in a file of the mod's own,
// mods\Places\places.txt, so they are still there after a restart of the game.
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// It shows a file the mod itself writes and reads back (places.h, tested in examples/tests), and a
// wait for the ground that keeps the game and the mod running: the player is held in the air and
// the script looks once per tick, instead of a loop of scriptWait.
// docs/04-talking-to-the-game.md explains the teleport, docs/05-a-menu-and-settings.md the file.
#include <stdio.h>

#include "files.h"
#include "input.h"
#include "natives.h"
#include "newer.h"
#include "note.h"
#include "places.h"

namespace {

const int kKey = keys::kEnd;
const uint16_t kCombo = keys::kLB | keys::kDpadDown;

places::Place g_places[places::kMost];
int g_count = 0;
int g_next = 0;            // the place End goes to next
wchar_t g_file[700];
uint64_t g_seen = 0;       // when places.txt was saved, when it was last read

Entity g_held;             // what hangs in the air while the ground loads: the player or the car
ULONGLONG g_heldUntil = 0; // after this, let go anyway
float g_heading = 0;       // the heading to face once there
const char* const kNote = "GUIDE_PLACES_HELD";  // for a ViceHook without unload handlers, see note.h

// Reads places.txt again when it was saved since the last time, also by the player in Notepad.
void load() {
    const uint64_t at = files::savedAt(g_file);
    if (at == 0 || at == g_seen) return;
    static char text[8192];
    const int size = files::readAll(g_file, text, int(sizeof text));
    if (size < 0) return;  // Notepad may hold it for a moment: the next look reads it
    g_seen = at;
    int bad = 0;
    g_count = places::read(text, size_t(size), g_places, places::kMost, &bad);
    if (g_next >= g_count) g_next = 0;
    files::log("read places.txt: %d places, %d lines left out", g_count, bad);
    if (bad) showNotification("Places: some lines of places.txt could not be used. See Places.log");
}

void save() {
    static char text[8192];
    const size_t n = places::write(text, sizeof text, g_places, g_count);
    files::makeFolder();
    if (n && files::writeAll(g_file, text, n)) g_seen = files::savedAt(g_file);
    else showNotification("Places: could not write places.txt");
}

// Shift + End: the place where the player stands becomes a new one.
void remember(Ped me) {
    if (g_count >= places::kMost) {
        showNotification("Places: 10 places already. Delete some in places.txt");
        return;
    }
    places::Place& p = g_places[g_count];
    const Vector3 at = ENTITY::GET_ENTITY_COORDS(me, FALSE);
    p.x = at.x, p.y = at.y, p.z = at.z;
    p.heading = ENTITY::GET_ENTITY_HEADING(me);
    snprintf(p.name, sizeof p.name, "Place %d", g_count + 1);
    ++g_count;
    save();
    char line[64];
    snprintf(line, sizeof line, "Places: saved as %s", p.name);
    showNotification(line);
}

// Lets the player or the car fall again. Also runs from the unload handler, so it does not wait.
void letGo() {
    if (g_held.valid() && ENTITY::DOES_ENTITY_EXIST(g_held)) ENTITY::FREEZE_ENTITY_POSITION(g_held, FALSE);
    g_held = Entity{};
    note::remove(kNote);
}

void onUnload() { letGo(); }

// End: moves the player, or the car the player drives, to the next place, and holds it there
// until the ground has loaded. arrive() lets go.
void goToNext(Ped me) {
    if (g_count == 0) {
        showNotification("Places: none saved yet. Shift + End saves one");
        return;
    }
    const places::Place& p = g_places[g_next];
    g_next = (g_next + 1) % g_count;
    const Vehicle car = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
    g_held = car.valid() ? car : me;  // move the car, and the player in it goes along
    note::leave(kNote, &g_held, sizeof g_held);
    g_heading = p.heading;
    const Vector3 to{p.x, p.y, p.z};
    ENTITY::FREEZE_ENTITY_POSITION(g_held, TRUE);
    ENTITY::SET_ENTITY_COORDS(g_held, to, FALSE, FALSE, FALSE, FALSE, -1.0f);  // as ViceHook's cookbook passes them
    STREAMING::REQUEST_COLLISION_AT_COORD(to);
    g_heldUntil = GetTickCount64() + 5000;
    char line[64];
    snprintf(line, sizeof line, "Places: %s", p.name);
    showNotification(line);
}

// Once per tick while something is held: is the ground there yet?
void arrive() {
    const bool gone = !ENTITY::DOES_ENTITY_EXIST(g_held);
    const bool loaded = !gone && ENTITY::HAS_COLLISION_LOADED_AROUND_ENTITY(g_held);
    if (!gone && !loaded && GetTickCount64() < g_heldUntil) return;  // look again in the next tick
    if (!gone) ENTITY::SET_ENTITY_HEADING(g_held, g_heading);
    if (!gone && !loaded) logLine("Places: the ground did not load within 5 seconds; let go anyway");
    letGo();
}

void scriptMain() {
    logLine("Places: started. Shift + End saves a place, End or LB + D-pad down goes to the next");
    Entity left;
    if (note::take(kNote, &left, sizeof left)) {  // the copy before a reload left something frozen
        g_held = left;
        letGo();
    }
    ULONGLONG nextLook = 0;
    for (;;) {
        input::frame();
        if (GetTickCount64() >= nextLook) {
            nextLook = GetTickCount64() + 1000;
            load();
        }
        if (input::comboDown(kCombo)) blockGameInput(VH_BLOCK_PAD_NAV);
        const bool asked = input::pressed(kKey) || input::comboPressed(kCombo);
        if (g_held.valid()) {
            arrive();
        } else if (asked) {
            const Ped me = PLAYER::PLAYER_PED_ID();
            if (!me.valid() || !ENTITY::DOES_ENTITY_EXIST(me) || ENTITY::IS_ENTITY_DEAD(me)) showNotification("Places: not now");
            else if (input::pressed(kKey) && input::down(keys::kShift)) remember(me);
            else goToNext(me);
        }
        scriptWait(0);
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        files::setUp(module, L"Places");
        files::path(L"places.txt", g_file, 700);
        if (const newer::UnloadHandlerRegister f = newer::unloadHandlerRegister()) f(module, onUnload);
        keyboardHandlerRegister(input::onKey);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(input::onKey);
        scriptUnregister(module);
        files::shutDown();
    }
    return TRUE;
}
