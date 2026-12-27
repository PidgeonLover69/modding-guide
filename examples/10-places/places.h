// places.h: a list of saved places, written to a text file and read back. Only text and numbers.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// The file has one line per place, a name and four numbers: where it is (x, y, z, in metres) and
// which way to face (the heading, in radians):
//
//     Place 1 = 120.5, -340.25, 21, 1.5708
//
// The player may rename a place, reorder the lines or delete one in Notepad. Lines that start
// with ; are explanations. ini.h takes the lines apart. This file has no Windows code in it, so
// examples/tests can test it on any computer.
#pragma once
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../common/ini.h"  // the same file the plugin finds as "ini.h"

namespace places {

const int kMost = 10;  // places in one file

struct Place {
    char name[32] = {};
    float x = 0, y = 0, z = 0, heading = 0;
};

// Four numbers with commas between them, like "120.5, -340.25, 21, 1.5708". False when it is not
// exactly four finite numbers.
inline bool fourNumbers(const char* text, float* out) {
    const char* at = text;
    for (int i = 0; i < 4; ++i) {
        char* end = nullptr;
        out[i] = strtof(at, &end);
        if (end == at || !isfinite(out[i])) return false;
        at = end;
        while (*at == ' ') ++at;
        if (i < 3) {
            if (*at != ',') return false;
            ++at;
        }
    }
    return *at == 0;
}

// Reads the places from `text` into `out`, at most `cap`. Returns how many. `*bad` (when given)
// counts the lines that could not be used; they are left out.
inline int read(const char* text, size_t size, Place* out, int cap, int* bad = nullptr) {
    ini::Reader reader(text, size);
    ini::Line line;
    int count = 0, wrong = 0;
    while (reader.next(&line)) {
        if (line.junk) ++wrong;
        if (!line.setting) continue;
        float v[4];
        if (count >= cap || !fourNumbers(line.value, v)) {
            ++wrong;
            continue;
        }
        Place& p = out[count++];
        snprintf(p.name, sizeof p.name, "%s", line.name);
        p.x = v[0], p.y = v[1], p.z = v[2], p.heading = v[3];
    }
    if (bad) *bad = wrong;
    return count;
}

// Writes the places as a whole file into `out`: two lines of explanation, then one line per
// place. Returns the length, or 0 when `cap` is too small.
inline size_t write(char* out, size_t cap, const Place* list, int count) {
    size_t used = 0;
    const auto add = [&](int n) { used = (n < 0 || used + size_t(n) >= cap) ? cap : used + size_t(n); };
    add(snprintf(out, cap, "; Places: name = x, y, z, heading. Shift + End saves a new one, End goes to the next.\r\n"
                           "; You may rename, reorder or delete lines here. At most %d places.\r\n", kMost));
    for (int i = 0; i < count && used < cap; ++i)
        add(snprintf(out + used, cap - used, "%s = %.2f, %.2f, %.2f, %.4f\r\n", list[i].name, double(list[i].x),
                     double(list[i].y), double(list[i].z), double(list[i].heading)));
    return used < cap ? used : 0;
}

}  // namespace places
