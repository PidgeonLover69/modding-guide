// SettingsDemo: a line on the screen whose text, place, size and colour come from a settings
// file, mods\SettingsDemo\SettingsDemo.ini. Change the file in Notepad and save it while the game
// runs: within a second the line changes. A key and a controller combination from the same file
// show a message. A line in the file that cannot be used keeps its normal value, and the mod says
// so once on the screen and in its own log, mods\SettingsDemo\SettingsDemo.log.
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// docs/05-a-menu-and-settings.md explains it.
#include "files.h"
#include "input.h"
#include "settings.h"

namespace {

// The settings, with their normal values. read() below starts from a fresh copy each time.
struct Values {
    bool showLine = true;
    char text[120] = "Hello from the settings file. Change me in SettingsDemo.ini.";
    float x = 0.02f, y = 0.02f, size = 0.022f;
    uint32_t colour = 0xFFFFFFFF;
    int key = keys::kPause;
    int pad = keys::kLS | keys::kRS;
};
Values g_now;

// The table: name in the file, type, variable, range, text size, explanation.
void describe(Values* v, settings::Item* items) {
    const settings::Item list[] = {
        {"show_line", settings::Type::Flag, &v->showLine, 0, 1, 0, "1 shows the line, 0 hides it."},
        {"text", settings::Type::Text, v->text, 0, 0, int(sizeof v->text), "The text of the line, up to 119 letters."},
        {"x", settings::Type::Number, &v->x, 0, 0.95f, 0, "Where the line starts, from 0 (left edge) to 0.95."},
        {"y", settings::Type::Number, &v->y, 0, 0.95f, 0, "From 0 (top) to 0.95."},
        {"size", settings::Type::Number, &v->size, 0.012f, 0.06f, 0, "Height of the letters, 0.012 to 0.06. 0.022 is about 24 pixels at 1080 lines."},
        {"colour", settings::Type::Colour, &v->colour, 0, 0, 0, "RRGGBBAA in hexadecimal: FFFFFFFF white, FFD080FF gold, 80FF80FF green."},
        {"key", settings::Type::Key, &v->key, 0, 0, 0, "A key that shows a message. F1 to F12, A to Z, 0 to 9, Home, End, Page Up, Page Down, Pause, Num 0 to Num 9, or none."},
        {"pad", settings::Type::Pad, &v->pad, 0, 0, 0, "Controller buttons, two or more with + between them: LB, RB, LS, RS, View, D-pad up, D-pad down, D-pad left, D-pad right, A, B, X, Y. Or none."},
    };
    for (int i = 0; i < 8; ++i) items[i] = list[i];
}
const int kItems = 8;

const char* const kHeading[] = {
    "SettingsDemo. Save this file and the change counts within a second, also while you play.",
    "A line that cannot be used keeps its normal value. Delete this file to start over.",
};

wchar_t g_file[700];
uint64_t g_seen = 0;  // when the file was saved, when we last read it

// Writes a fresh file with the normal values and every explanation.
void writeFresh() {
    Values normal;
    settings::Item items[kItems];
    describe(&normal, items);
    static char text[4096];
    const size_t n = settings::write(text, sizeof text, kHeading, 2, items, kItems);
    files::makeFolder();
    if (n && files::writeAll(g_file, text, n)) files::log("wrote a fresh SettingsDemo.ini");
    else files::log("could not write SettingsDemo.ini");
}

// Reads the file again when it was saved since the last time. Called about once a second.
void look() {
    const uint64_t at = files::savedAt(g_file);
    if (at == 0) {
        writeFresh();
        g_seen = files::savedAt(g_file);
        g_now = Values{};
        return;
    }
    if (at == g_seen) return;
    static char text[16384];
    const int size = files::readAll(g_file, text, int(sizeof text));
    if (size < 0) return;  // Notepad may hold it for a moment: the next look reads it
    g_seen = at;
    Values fresh;  // starts with the normal values
    settings::Item items[kItems];
    describe(&fresh, items);
    const settings::Result r = settings::read(text, size_t(size), items, kItems);
    if (fresh.key == 0 && fresh.pad == 0) fresh.key = keys::kPause;  // never no way at all
    g_now = fresh;
    files::log("read SettingsDemo.ini: %d lines could not be used", r.bad);
    if (r.bad) {
        files::log("%s", r.all);
        char line[240];
        snprintf(line, sizeof line, "SettingsDemo.ini, %s", r.first);
        showNotification(line);
    }
}

void scriptMain() {
    files::log("started, game build %u, ViceHook %06X", getGameVersion(), getHookVersion());
    ULONGLONG next = 0;
    for (;;) {
        input::frame();
        if (GetTickCount64() >= next) {
            next = GetTickCount64() + 1000;
            look();
        }
        if ((g_now.key && input::pressed(g_now.key)) || (g_now.pad && input::comboPressed(uint16_t(g_now.pad)))) {
            showNotification("SettingsDemo: you pressed the key or the buttons from the file");
        }
        if (g_now.pad && input::comboDown(uint16_t(g_now.pad))) blockGameInput(VH_BLOCK_PAD_NAV);
        if (g_now.showLine) drawText(g_now.text, g_now.x, g_now.y, g_now.size, g_now.colour, 0);
        scriptWait(0);
    }
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        files::setUp(module, L"SettingsDemo");
        files::path(L"SettingsDemo.ini", g_file, 700);
        keyboardHandlerRegister(input::onKey);
        scriptRegister(module, scriptMain);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(input::onKey);
        scriptUnregister(module);
    }
    return TRUE;
}
