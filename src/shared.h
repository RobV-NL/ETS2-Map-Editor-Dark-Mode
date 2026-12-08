#pragma once
#include <windows.h>
#include <string>
#include <cwchar>
#include "title_match.h"

namespace common {
inline constexpr wchar_t messageName[] = L"ETS2DarkMode.v0830.ApplyTheme.74d13c";
inline constexpr WPARAM magic = 0x45545332;
inline constexpr wchar_t ackProp[] = L"ETS2DarkMode.v0830.PulseOK";
inline bool IsGamePath(const wchar_t* path) {
    const wchar_t* base = wcsrchr(path, L'\\');
    return _wcsicmp(base ? base + 1 : path, L"eurotrucks2.exe") == 0;
}
inline bool IsEditorTitle(HWND hwnd) {
    wchar_t text[512]{};
    GetWindowTextW(hwnd, text, 512);
    return IsEditorTitleText(text);
}
inline bool IsTarget(DWORD pid) {
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) return false;
    wchar_t path[32768]{};
    DWORD size = static_cast<DWORD>(sizeof(path) / sizeof(*path));
    const bool match = QueryFullProcessImageNameW(process, 0, path, &size) && IsGamePath(path);
    CloseHandle(process);
    return match;
}
inline bool Equals(const wchar_t* a, const wchar_t* b) { return _wcsicmp(a,b) == 0; }
inline std::wstring Class(HWND hwnd) {
    wchar_t cls[256]{};
    GetClassNameW(hwnd, cls, 256);
    return cls;
}
}
