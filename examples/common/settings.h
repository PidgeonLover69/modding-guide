// settings.h: a settings file described by a table, read into your own variables.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// You list your settings once, with a name, a type, the variable it goes into, the range and a
// line of explanation for the player. Then settings::read() takes a file apart into those
// variables, and settings::write() makes a fresh file with every explanation in it.
//
// A line that cannot be used never stops the mod. Its setting keeps its normal value, and the
// answer of read() says which line it was, so that the mod can tell the player once.
//
// This file has no Windows code in it, so examples/tests can test it on any computer.
// files.h reads and writes the file on the disk.
#pragma once
#include <stdio.h>

#include "ini.h"
#include "keys.h"

namespace settings {

enum class Type {
    Flag,    // bool: 1 or 0 (yes, no, on, off work too)
    Number,  // float, kept between lo and hi
    Text,    // char[cap]
    Colour,  // uint32_t, written RRGGBBAA
    Key,     // int: a key name from keys.h, or none
    Pad,     // int: controller buttons with + between them, or none
};

struct Item {
    const char* name;   // as it stands in the file, like "show_line"
    Type type;
    void* value;        // your variable, of the type named above
    float lo, hi;       // Number: the range
    int cap;            // Text: the size of your char array
    const char* about;  // one line for the player, written above the setting
};

struct Result {
    bool any = false;     // at least one line was a setting
    int bad = 0;          // how many lines could not be used
    char first[240] = {}; // what was wrong with the first of them, for the screen and the log
    char all[1200] = {};  // up to the first 10 of them, one per line, for the log
};

namespace detail {
inline void complain(Result* r, const ini::Line& line, const char* why) {
    ++r->bad;
    char one[240];
    snprintf(one, sizeof one, "line %d (%.60s): %.150s", line.number, line.text, why);
    if (r->bad == 1) snprintf(r->first, sizeof r->first, "%s", one);
    if (r->bad <= 10) {
        const size_t used = strlen(r->all);
        snprintf(r->all + used, sizeof r->all - used, "%s%s", used ? "\n" : "", one);
    }
}

inline void show(const Item& it, char* out, size_t cap) {
    switch (it.type) {
        case Type::Flag: snprintf(out, cap, "%d", *static_cast<const bool*>(it.value) ? 1 : 0); break;
        case Type::Number: snprintf(out, cap, "%g", double(*static_cast<const float*>(it.value))); break;
        case Type::Text: snprintf(out, cap, "%s", static_cast<const char*>(it.value)); break;
        case Type::Colour: snprintf(out, cap, "%08X", unsigned(*static_cast<const uint32_t*>(it.value))); break;
        case Type::Key: {
            const int k = *static_cast<const int*>(it.value);
            snprintf(out, cap, "%s", k ? keys::keyName(k) : "none");
            break;
        }
        case Type::Pad: keys::padName(uint16_t(*static_cast<const int*>(it.value)), out, cap); break;
    }
}
}  // namespace detail

// Reads `text` into the variables of `items`. Fill the variables with their normal values first:
// a setting that is missing or cannot be used keeps what its variable holds.
inline Result read(const char* text, size_t size, const Item* items, int count) {
    Result r;
    ini::Reader reader(text, size);
    ini::Line line;
    while (reader.next(&line)) {
        if (line.junk) {
            detail::complain(&r, line, "not a \"name = value\" line, left out");
            continue;
        }
        if (!line.setting) continue;
        r.any = true;
        const Item* it = nullptr;
        for (int i = 0; i < count && !it; ++i) if (ini::sameName(line.name, items[i].name)) it = &items[i];
        if (!it) {
            detail::complain(&r, line, "no setting has this name, left out");
            continue;
        }
        char normal[96];
        detail::show(*it, normal, sizeof normal);
        char why[160];
        snprintf(why, sizeof why, "cannot be used, %s stays %s", it->name, normal);
        switch (it->type) {
            case Type::Flag: {
                bool v = false;
                if (ini::flag(line.value, &v)) *static_cast<bool*>(it->value) = v;
                else detail::complain(&r, line, why);
                break;
            }
            case Type::Number: {
                float v = 0;
                bool clamped = false;
                if (!ini::number(line.value, it->lo, it->hi, &v, &clamped)) {
                    detail::complain(&r, line, why);
                    break;
                }
                *static_cast<float*>(it->value) = v;
                if (clamped) {
                    char range[160];
                    snprintf(range, sizeof range, "outside %g to %g, %g is used", double(it->lo), double(it->hi), double(v));
                    detail::complain(&r, line, range);
                }
                break;
            }
            case Type::Text: {
                char* out = static_cast<char*>(it->value);
                if (it->cap > 0) snprintf(out, size_t(it->cap), "%s", line.value);
                break;
            }
            case Type::Colour: {
                uint32_t v = 0;
                if (ini::colour(line.value, &v)) *static_cast<uint32_t*>(it->value) = v;
                else detail::complain(&r, line, why);
                break;
            }
            case Type::Key: {
                const int k = keys::keyFromName(line.value);
                const char* problem = k > 0 ? keys::keyProblem(k) : nullptr;
                if (k < 0) {
                    detail::complain(&r, line, why);
                } else if (problem) {
                    char said[200];
                    snprintf(said, sizeof said, "%s, %s stays %s", problem, it->name, normal);
                    detail::complain(&r, line, said);
                } else {
                    *static_cast<int*>(it->value) = k;
                }
                break;
            }
            case Type::Pad: {
                const int m = keys::padFromName(line.value);
                const char* problem = m > 0 ? keys::padProblem(uint16_t(m)) : nullptr;
                if (m < 0) {
                    detail::complain(&r, line, why);
                } else if (problem) {
                    char said[200];
                    snprintf(said, sizeof said, "%s, %s stays %s", problem, it->name, normal);
                    detail::complain(&r, line, said);
                } else {
                    *static_cast<int*>(it->value) = m;
                }
                break;
            }
        }
    }
    return r;
}

// Writes a whole settings file into `out`: the heading lines, then for each setting its
// explanation and its value now. Returns the length, or 0 when `cap` is too small.
inline size_t write(char* out, size_t cap, const char* const* heading, int headingLines, const Item* items, int count) {
    size_t used = 0;
    const auto add = [&](const char* a, const char* b, const char* c) {
        if (used >= cap) return;
        const int n = snprintf(out + used, cap - used, "%s%s%s\r\n", a, b, c);
        used = n < 0 ? cap : used + size_t(n);
    };
    for (int i = 0; i < headingLines; ++i) add("; ", heading[i], "");
    for (int i = 0; i < count; ++i) {
        char value[96];
        detail::show(items[i], value, sizeof value);
        add("", "", "");
        add("; ", items[i].about, "");
        add(items[i].name, " = ", value);
    }
    return used < cap ? used : 0;
}

}  // namespace settings
