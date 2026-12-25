// ini.h: reads a settings file made of lines like "name = value".
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// Lines that start with ; or # are explanations for the player and are skipped, so are empty
// lines and [sections]. Upper and lower case of names do not count. Spaces around the name and
// the value do not count. The file may be saved by Notepad with or without a "BOM" and with
// Windows or Unix line ends.
//
// This file has no Windows code in it, so examples/tests can test it on any computer.
// files.h reads the file from the disk; this file only takes the text apart.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

namespace ini {

// One line of the file, taken apart. `name` and `value` end with a 0 and are cut to fit.
struct Line {
    int number = 0;        // 1 for the first line of the file
    bool setting = false;  // true: a "name = value" line
    bool junk = false;     // true: neither a setting, nor empty, nor an explanation
    char name[32] = {};
    char value[160] = {};
    char text[64] = {};    // the start of the line as it stands, for messages
};

// Goes through a text line by line.
class Reader {
public:
    Reader(const char* text, size_t size) : at_(text), end_(text + size) {
        if (size >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF)
            at_ += 3;  // Notepad's "UTF-8 with BOM"
    }

    // Fills `out` with the next line. False at the end of the text.
    bool next(Line* out) {
        if (at_ >= end_) return false;
        const char* start = at_;
        while (at_ < end_ && *at_ != '\n') ++at_;
        const char* stop = at_;
        if (at_ < end_) ++at_;  // over the '\n'
        *out = Line{};
        out->number = ++number_;
        copy(out->text, sizeof out->text, start, stop);
        trim(&start, &stop);
        if (start == stop || *start == ';' || *start == '#' || *start == '[') return true;
        const char* eq = start;
        while (eq < stop && *eq != '=') ++eq;
        if (eq == stop) {
            out->junk = true;
            return true;
        }
        const char* nameEnd = eq;
        const char* value = eq + 1;
        trim(&start, &nameEnd);
        trim(&value, &stop);
        if (start == nameEnd) {
            out->junk = true;
            return true;
        }
        out->setting = true;
        copy(out->name, sizeof out->name, start, nameEnd);
        copy(out->value, sizeof out->value, value, stop);
        return true;
    }

private:
    static void trim(const char** a, const char** b) {
        while (*a < *b && (**a == ' ' || **a == '\t' || **a == '\r')) ++*a;
        while (*b > *a && ((*b)[-1] == ' ' || (*b)[-1] == '\t' || (*b)[-1] == '\r')) --*b;
    }
    static void copy(char* out, size_t cap, const char* a, const char* b) {
        size_t n = 0;
        for (; a < b && n + 1 < cap; ++a) out[n++] = (*a == '\r' || *a == '\t') ? ' ' : *a;
        out[n] = 0;
    }
    const char* at_;
    const char* end_;
    int number_ = 0;
};

// True when two names are the same, upper or lower case not counting.
inline bool sameName(const char* a, const char* b) {
    for (;; ++a, ++b) {
        const char x = (*a >= 'A' && *a <= 'Z') ? char(*a + 32) : *a;
        const char y = (*b >= 'A' && *b <= 'Z') ? char(*b + 32) : *b;
        if (x != y) return false;
        if (x == 0) return true;
    }
}

// A number from `text`, kept between `lo` and `hi`. False when the text is not a number; then
// `out` is not changed. A number outside the range is moved to its nearest end, and
// `*clamped` (when given) says so.
inline bool number(const char* text, float lo, float hi, float* out, bool* clamped = nullptr) {
    char* end = nullptr;
    const float v = strtof(text, &end);
    if (end == text || !isfinite(v)) return false;
    while (*end == ' ') ++end;
    if (*end != 0 && *end != '%') return false;  // "120 %" is fine, "12abc" is not
    const float kept = v < lo ? lo : (v > hi ? hi : v);
    if (clamped) *clamped = kept != v;
    *out = kept;
    return true;
}

// 1, yes, on, true give true; 0, no, off, false give false. False when it is none of these.
inline bool flag(const char* text, bool* out) {
    static const char* const yes[] = {"1", "yes", "on", "true"};
    static const char* const no[] = {"0", "no", "off", "false"};
    for (const char* y : yes) if (sameName(text, y)) return *out = true, true;
    for (const char* n : no) if (sameName(text, n)) return *out = false, true;
    return false;
}

// A colour written as 8 hexadecimal digits, RRGGBBAA, like FFFFFFFF for white. An optional 0x
// in front is fine.
inline bool colour(const char* text, uint32_t* out) {
    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) text += 2;
    uint32_t v = 0;
    int digits = 0;
    for (; *text; ++text, ++digits) {
        const char c = *text;
        const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (d < 0 || digits == 8) return false;
        v = v << 4 | uint32_t(d);
    }
    if (digits != 8) return false;
    *out = v;
    return true;
}

}  // namespace ini
