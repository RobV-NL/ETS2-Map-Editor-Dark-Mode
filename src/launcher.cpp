#include "shared.h"
static_assert(sizeof(void*) == 8, "Build x64 only");
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
#include <map>
#include <iomanip>
#include <sstream>
#include <chrono>
#include <tlhelp32.h>
#include <cwctype>
#include <cstdlib>

namespace fs = std::filesystem;
namespace {
struct Target { DWORD pid = 0; HWND main = nullptr; };
BOOL CALLBACK Find(HWND hwnd, LPARAM param) {
    if (!IsWindowVisible(hwnd) || !common::IsEditorTitle(hwnd)) return TRUE;
    DWORD pid = 0; GetWindowThreadProcessId(hwnd,&pid);
    if (!pid || !common::IsTarget(pid)) return TRUE;
    auto& t = *reinterpret_cast<Target*>(param);
    t = {pid,hwnd}; return FALSE;
}
Target FindTarget() { Target target; EnumWindows(Find,reinterpret_cast<LPARAM>(&target)); return target; }
struct Windows { DWORD pid; std::vector<HWND> handles; };
BOOL CALLBACK Add(HWND hwnd, LPARAM param) {
    auto& windows = *reinterpret_cast<Windows*>(param);
    DWORD pid = 0; GetWindowThreadProcessId(hwnd,&pid);
    if (pid == windows.pid) windows.handles.push_back(hwnd);
    return TRUE;
}
BOOL CALLBACK AddRoot(HWND hwnd, LPARAM param) {
    auto& windows = *reinterpret_cast<Windows*>(param);
    DWORD pid = 0; GetWindowThreadProcessId(hwnd,&pid);
    if (pid == windows.pid) { windows.handles.push_back(hwnd); EnumChildWindows(hwnd,Add,param); }
    return TRUE;
}
std::string Utf8(const std::wstring& s) {
    if (s.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),nullptr,0,nullptr,nullptr);
    if (n <= 0) return {};
    std::string out(static_cast<size_t>(n),'\0');
    WideCharToMultiByte(CP_UTF8,0,s.data(),static_cast<int>(s.size()),out.data(),n,nullptr,nullptr);
    for (char& ch : out) if (ch == '\r' || ch == '\n' || ch == '\t') ch = ' ';
    return out;
}
fs::path ReportPath() {
    wchar_t local[32768]{};
    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA",local,32768);
    auto dir = n && n < 32768 ? fs::path(local)/L"ETS2DarkMode" : fs::temp_directory_path()/L"ETS2DarkMode";
    fs::create_directories(dir); return dir/L"window-report.txt";
}
void RuntimeModules(DWORD pid, std::ostream& out) {
    // Read-only inventory of relevant module basenames; no full paths or memory reads.
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,pid);
    out << "Relevant UI/runtime modules (names only):\n";
    if(snap==INVALID_HANDLE_VALUE) { out << "Unavailable (Win32 " << GetLastError() << ")\n"; return; }
    MODULEENTRY32W e{}; e.dwSize=sizeof(e); bool found=false;
    if(Module32FirstW(snap,&e)) do {
        std::wstring name=e.szModule, lower=name;
        for(auto& c:lower) c=static_cast<wchar_t>(towlower(c));
        if(lower.find(L"wx") == 0 || lower.find(L"windows.forms")!=std::wstring::npos ||
           lower==L"clr.dll" || lower==L"coreclr.dll" || lower==L"mscoree.dll" || lower==L"mscorwks.dll" ||
           lower==L"hostfxr.dll" || lower==L"hostpolicy.dll" || lower==L"gdiplus.dll" || lower==L"comctl32.dll") {
            out << "  " << Utf8(name) << "\n"; found=true;
        }
    } while(Module32NextW(snap,&e));
    CloseHandle(snap);
    if(!found) out << "  No matching module names. Static linking is possible.\n";
    out << "Module names alone do not establish which UI framework owns a window.\n\n";
}
void Report(const Windows& windows, const fs::path& path) {
    std::ofstream out(path,std::ios::trunc);
    if (!out) { std::wcerr << L"Could not write " << path.wstring() << L'\n'; return; }
    out << "ETS2 Dark Mode v0.8.30 | process " << windows.pid << " | " << windows.handles.size() << " HWNDs\n";
    out << "Top-level titles only; child input text intentionally omitted.\n";
    RuntimeModules(windows.pid,out);
    for (HWND h : windows.handles) {
        DWORD pid = 0, tid = GetWindowThreadProcessId(h,&pid);
        if (pid != windows.pid) continue;
        RECT r{}; GetWindowRect(h,&r);
        auto style = GetWindowLongPtrW(h,GWL_STYLE);
        wchar_t title[512]{};
        if (!(style & WS_CHILD)) GetWindowTextW(h,title,512);
        out << "hwnd=0x" << std::hex << reinterpret_cast<ULONG_PTR>(h)
            << " parent=0x" << reinterpret_cast<ULONG_PTR>(GetParent(h))
            << " style=0x" << static_cast<DWORD>(style)
            << " exstyle=0x" << static_cast<DWORD>(GetWindowLongPtrW(h,GWL_EXSTYLE))
            << std::dec << " tid=" << tid << " visible=" << !!IsWindowVisible(h)
            << " id=" << GetDlgCtrlID(h) << " rect=" << r.left << ',' << r.top << ',' << r.right << ',' << r.bottom
            << " class=\"" << Utf8(common::Class(h)) << "\" title=\"" << Utf8(title) << "\"\n";
    }
}
// Preserve the normal report, and save a separate snapshot whenever Weather editor is visible.
void ReportWeather(const Windows& windows,const fs::path& normalPath) {
    for(HWND h:windows.handles) {
        if(!IsWindowVisible(h) || (GetWindowLongPtrW(h,GWL_STYLE)&WS_CHILD)) continue;
        wchar_t title[128]{};
        if(!GetWindowTextW(h,title,128) || !common::Equals(title,L"Weather editor")) continue;
        Windows weather{windows.pid,{h}};
        EnumChildWindows(h,Add,reinterpret_cast<LPARAM>(&weather));
        Report(weather,normalPath.parent_path()/L"weather-window-report.txt");
        break;
    }
}
using HookProc = LRESULT (CALLBACK*)(int,WPARAM,LPARAM);
bool Pulse(HMODULE dll, HookProc proc, UINT message, DWORD tid, HWND hwnd, DWORD expectedPid, ULONG_PTR token) {
    DWORD pid = 0;
    if (GetWindowThreadProcessId(hwnd,&pid) != tid || pid != expectedPid) return false;
    // Only the verified editor UI thread; never a desktop-wide hook.
    HHOOK hook = SetWindowsHookExW(WH_CALLWNDPROC,proc,dll,tid);
    if (!hook) { std::wcerr << L"Hook failed (thread " << tid << L", Win32 " << GetLastError() << L").\n"; return false; }
    DWORD_PTR result = 0;
    auto sent = SendMessageTimeoutW(hwnd,message,common::magic,static_cast<LPARAM>(token),SMTO_ABORTIFHUNG | SMTO_BLOCK,1500,&result);
    DWORD err = sent ? 0 : GetLastError();
    UnhookWindowsHookEx(hook);
    if (!sent) { std::wcerr << L"Theme message timed out/failed (thread " << tid << L", Win32 " << err << L").\n"; return false; }
    return GetPropW(hwnd,common::ackProp) == reinterpret_cast<HANDLE>(token);
}
}
int wmain(int argc, wchar_t** argv) {
    // Optional GUI supervision. Original console behavior is retained otherwise.
    std::wcout << std::unitbuf;
    std::wcerr << std::unitbuf;
    std::cerr << std::unitbuf;
    struct Handle { HANDLE h=nullptr; ~Handle(){if(h) CloseHandle(h);} } stop, parent;
    if(argc==4 && common::Equals(argv[1],L"--gui-worker")) {
        stop.h=OpenEventW(SYNCHRONIZE,FALSE,argv[2]);
        wchar_t* end=nullptr;
        const unsigned long pid=wcstoul(argv[3],&end,10);
        if(end && !*end && pid) parent.h=OpenProcess(SYNCHRONIZE,FALSE,pid);
        if(!stop.h || !parent.h) { std::wcerr << L"Cannot connect to GUI supervisor.\n"; return 5; }
    }
    auto waitOrStop=[&](DWORD ms) {
        if(!stop.h) { Sleep(ms); return false; }
        HANDLE handles[]={stop.h,parent.h};
        return WaitForMultipleObjects(2,handles,FALSE,ms)!=WAIT_TIMEOUT;
    };
    try {
        const bool diagnostic = argc > 1 && common::Equals(argv[1],L"--diagnostic");
        std::wcout << L"ETS2 Map Editor Dark Mode v0.8.30 " << (diagnostic?L"[report only]":L"[experimental theme]") << L"\n";
        std::wcout << L"Open ETS2 Map Editor normally through Steam. Waiting for the Map editor window...\n";
        Target target;
        while (!(target = FindTarget()).pid) if(waitOrStop(1000)) return 0;
        if(waitOrStop(0)) return 0;
        std::wcout << L"Found eurotrucks2.exe, PID " << target.pid << L".\n";
        auto path = ReportPath();
        std::wcout << L"Report: " << path.wstring() << L"\n";
        Windows first{target.pid,{}};
        EnumWindows(AddRoot,reinterpret_cast<LPARAM>(&first)); Report(first,path); ReportWeather(first,path);
        if (diagnostic) { std::wcout << L"Report saved. No theme DLL was loaded.\n"; return 0; }
        wchar_t self[32768]{};
        if (!GetModuleFileNameW(nullptr,self,32768)) return 2;
        auto dllPath = fs::path(self).parent_path()/L"ETS2DarkMode.dll";
        HMODULE dll = LoadLibraryW(dllPath.c_str());
        if (!dll) { std::wcerr << L"Cannot load " << dllPath.wstring() << L" (Win32 " << GetLastError() << L").\n"; return 3; }
        auto proc = reinterpret_cast<HookProc>(GetProcAddress(dll,"ThemeHook"));
        UINT message = RegisterWindowMessageW(common::messageName);
        if (!proc || !message) { std::wcerr << L"Hook export/message unavailable.\n"; FreeLibrary(dll); return 4; }
        std::wcout << L"Applying theme. Keep this window open for new panels.\n"
                   << L"Close ETS2 and restart without this launcher to restore the normal theme.\n";
        unsigned cycle = 0;
        while (!waitOrStop(0)) {
            Target live = FindTarget();
            if (live.pid != target.pid) break;
            Windows windows{target.pid,{}};
            EnumWindows(AddRoot,reinterpret_cast<LPARAM>(&windows));
            // The supplied diagnostic shows the editor UI lives on the main
            // thread. Do not hook the separate WCTM_LIBAPI/IME helper thread.
            DWORD verifiedPid = 0;
            DWORD tid = GetWindowThreadProcessId(live.main, &verifiedPid);
            ULONG_PTR token = static_cast<ULONG_PTR>(GetTickCount64()) | 1;
            bool acknowledged = tid && verifiedPid == target.pid &&
                Pulse(dll,proc,message,tid,live.main,target.pid,token);
            if (cycle % 3 == 0 || !acknowledged) {
                Report(windows,path); ReportWeather(windows,path);
                std::wcout << L"Windows: " << windows.handles.size()
                    << L" | Editor UI thread acknowledged: " << (acknowledged?L"YES":L"NO") << L"\n";
            }
            ++cycle; if(waitOrStop(2000)) break;
        }
        FreeLibrary(dll);
        std::wcout << L"Editor closed or left editor mode. Launcher stopped.\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << "Error: " << e.what() << '\n'; return 1; }
}
