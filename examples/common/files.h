// files.h: the plugin's own folder beside it, reading and writing whole files there, and a log
// file of its own.
//
// Part of the modding guide examples. MIT License, see LICENSE in the root of this repository.
//
// A plugin keeps its files in a folder of its own in the mods folder, named after it:
// mods\SettingsDemo\SettingsDemo.ini and mods\SettingsDemo\SettingsDemo.log. Then a player sees
// which files belong to which mod, and can delete them together.
//
// How to use it:
//   - in DllMain, when the plugin is loaded: files::setUp(module, L"SettingsDemo");
//   - from your script: files::log("started"), files::readAll(...), files::writeAll(...);
//   - in DllMain, when the plugin is unloaded: files::shutDown().
// GetModuleFileNameW gives the plugin's path in the mods folder, even though ViceHook runs a
// copy of it (ViceHook's documentation says so).
#pragma once
#include <stdarg.h>
#include <stdio.h>

#include "loader.h"

namespace files {

namespace detail {
inline wchar_t g_folder[600];   // ...\mods\Name\ with the backslash
inline wchar_t g_name[64];      // Name
inline HANDLE g_log = INVALID_HANDLE_VALUE;
inline bool g_logTried;
inline unsigned g_logBytes;

// Puts a and b one after the other into `out`. False when they do not fit.
inline bool join(wchar_t* out, size_t cap, const wchar_t* a, const wchar_t* b) {
    size_t n = 0;
    const wchar_t* parts[2] = {a, b};
    for (const wchar_t* p : parts)
        for (; *p; ++p) {
            if (n + 1 >= cap) return false;
            out[n++] = *p;
        }
    out[n] = 0;
    return true;
}
}  // namespace detail

// Call from DllMain when the plugin is loaded. `name` names the folder and the files in it.
inline void setUp(HMODULE module, const wchar_t* name) {
    wchar_t self[520] = {};
    const DWORD n = GetModuleFileNameW(module, self, 519);
    DWORD cut = 0;
    for (DWORD i = 0; i < n; ++i) if (self[i] == L'\\' || self[i] == L'/') cut = i + 1;
    self[cut] = 0;  // the mods folder, with the backslash
    detail::join(detail::g_name, 64, name, L"");
    wchar_t folder[600];
    if (detail::join(folder, 600, self, name)) detail::join(detail::g_folder, 600, folder, L"\\");
}

// The full path of a file in the plugin's own folder. False when it does not fit into `out`.
inline bool path(const wchar_t* file, wchar_t* out, size_t cap) { return detail::join(out, cap, detail::g_folder, file); }

// Makes the folder if it is not there yet.
inline void makeFolder() { CreateDirectoryW(detail::g_folder, nullptr); }

// Reads a whole file into `buffer` and returns how many bytes it has, at most `cap`.
// -1 when the file is not there or cannot be read.
inline int readAll(const wchar_t* file, char* buffer, int cap) {
    const HANDLE h = CreateFileW(file, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                                 OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return -1;
    int total = 0;
    for (DWORD got = 0; total < cap && ReadFile(h, buffer + total, DWORD(cap - total), &got, nullptr) && got > 0;)
        total += int(got);
    CloseHandle(h);
    return total;
}

// Writes a whole file. It writes a file beside it first and then puts that one in place, so a
// crash of the game never leaves half a file behind.
inline bool writeAll(const wchar_t* file, const char* text, size_t size) {
    wchar_t part[640];
    if (!detail::join(part, 640, file, L".new")) return false;
    const HANDLE h = CreateFileW(part, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD put = 0;
    const bool ok = WriteFile(h, text, DWORD(size), &put, nullptr) && put == size;
    CloseHandle(h);
    if (!ok) {
        DeleteFileW(part);
        return false;
    }
    return MoveFileExW(part, file, MOVEFILE_REPLACE_EXISTING) != FALSE;
}

// When the file was last saved, as a number that grows; 0 when it is not there.
inline uint64_t savedAt(const wchar_t* file) {
    WIN32_FILE_ATTRIBUTE_DATA a = {};
    if (!GetFileAttributesExW(file, GetFileExInfoStandard, &a)) return 0;
    return (uint64_t(a.ftLastWriteTime.dwHighDateTime) << 32) | a.ftLastWriteTime.dwLowDateTime;
}

// Writes one line with the time into the plugin's own log, Name.log in its folder. The log is
// started anew when the game starts; after a reload (Insert) the new copy goes on in the same
// file, so the lines from before the reload stay. It stops growing at 1 MB. Notepad can open it
// while the game runs. Only from your script (it is not made for several threads).
inline void log(const char* format, ...) {
    if (!detail::g_logTried) {
        detail::g_logTried = true;
        wchar_t name[80], file[700], mark[90];
        makeFolder();
        // A mark in the game's environment says that an earlier copy of this plugin already
        // started the log in this run of the game (see note.h for the idea).
        const bool marked = detail::join(mark, 90, L"GUIDE_LOG_", detail::g_name);
        const bool again = marked && GetEnvironmentVariableW(mark, nullptr, 0) > 0;
        if (detail::join(name, 80, detail::g_name, L".log") && path(name, file, 700))
            detail::g_log = CreateFileW(file, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                        again ? OPEN_ALWAYS : CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (detail::g_log != INVALID_HANDLE_VALUE) {
            LARGE_INTEGER size = {};
            GetFileSizeEx(detail::g_log, &size);
            detail::g_logBytes = size.QuadPart > (1 << 20) ? (1u << 20) + 1 : unsigned(size.QuadPart);
            SetFilePointer(detail::g_log, 0, nullptr, FILE_END);
            if (marked) SetEnvironmentVariableW(mark, L"1");
            if (again) log("---- loaded again (Insert) ----");
        }
    }
    if (detail::g_log == INVALID_HANDLE_VALUE || detail::g_logBytes > (1u << 20)) return;
    char line[600];
    SYSTEMTIME t;
    GetLocalTime(&t);
    int n = snprintf(line, sizeof line, "[%02u:%02u:%02u] ", unsigned(t.wHour), unsigned(t.wMinute), unsigned(t.wSecond));
    const size_t room = sizeof line - size_t(n) - 2;  // 2 left for the line end
    va_list args;
    va_start(args, format);
    int more = vsnprintf(line + n, room, format, args);
    va_end(args);
    if (more < 0) more = 0;
    if (size_t(more) >= room) more = int(room - 1);  // cut to fit
    n += more;
    line[n++] = '\r';
    line[n++] = '\n';
    DWORD put = 0;
    WriteFile(detail::g_log, line, DWORD(n), &put, nullptr);
    detail::g_logBytes += put;
}

// Call from DllMain when the plugin is unloaded: closes the log, so that the next copy of the
// plugin can open it after a reload.
inline void shutDown() {
    if (detail::g_log != INVALID_HANDLE_VALUE) CloseHandle(detail::g_log);
    detail::g_log = INVALID_HANDLE_VALUE;
}

}  // namespace files
