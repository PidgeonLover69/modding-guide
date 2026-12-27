// settings_file.h: a mod's settings file on the disk, written fresh when it is missing and read
// again whenever the player saves it.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// settings.h takes the text apart and files.h reads and writes files; this file joins the two
// for the usual case. How to use it (examples/07-settings and 09-template do):
//
//     settings::File g_file = {"MyMod.ini", kHeading, 2};   // in the mod's own folder
//
//     // about once a second, from your script:
//     Values fresh;                       // your settings with their normal values
//     settings::Item items[kItems];
//     describe(&fresh, items);            // your table, pointing at `fresh`
//     if (settings::look(g_file, items, kItems)) g_now = fresh;
//
// A line that cannot be used keeps its normal value. look() says so once, on the screen and in
// the mod's own log, naming the line.
#pragma once
#include "files.h"
#include "settings.h"

namespace settings {

struct File {
    const char* name;            // the file name in the mod's own folder, like "MyMod.ini" (plain letters only)
    const char* const* heading;  // lines written at the top of a fresh file
    int headingLines;
    uint64_t seen = 0;           // when the file was saved, when it was last read
};

namespace detail {
inline bool fullPath(const File& f, wchar_t* out, size_t cap) {
    wchar_t name[80];
    size_t i = 0;
    for (; f.name[i] && i + 1 < 80; ++i) name[i] = wchar_t(f.name[i]);
    name[i] = 0;
    return files::path(name, out, cap);
}
}  // namespace detail

// Writes a whole fresh file: the heading, then each setting with its explanation and the value
// its variable holds now. False when it could not.
inline bool save(File& f, const Item* items, int count) {
    wchar_t file[700];
    if (!detail::fullPath(f, file, 700)) return false;
    static char text[8192];
    const size_t n = write(text, sizeof text, f.heading, f.headingLines, items, count);
    files::makeFolder();
    const bool ok = n && files::writeAll(file, text, n);
    f.seen = files::savedAt(file);
    files::log(ok ? "wrote %s" : "could not write %s", f.name);
    return ok;
}

// Call about once a second, with `items` pointing at variables that hold the normal values.
// True when they were filled: from the file when it was saved since the last look, or with the
// normal values, written into a fresh file, when there was none. False when nothing changed, or
// when the file cannot be read right now (Notepad may hold it for a moment; the next look reads
// it).
inline bool look(File& f, const Item* items, int count) {
    wchar_t file[700];
    if (!detail::fullPath(f, file, 700)) return false;
    const uint64_t at = files::savedAt(file);
    if (at == 0) {
        save(f, items, count);
        return true;
    }
    if (at == f.seen) return false;
    static char text[16384];
    const int size = files::readAll(file, text, int(sizeof text));
    if (size < 0) return false;
    f.seen = at;
    const Result r = read(text, size_t(size), items, count);
    files::log("read %s: %d lines could not be used", f.name, r.bad);
    if (r.bad) {
        files::log("%s", r.all);
        char line[300];
        snprintf(line, sizeof line, "%s, %s", f.name, r.first);
        showNotification(line);
    }
    return true;
}

}  // namespace settings
