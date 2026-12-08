// Native Windows launcher shell. No rendering, game hooks or game modifications here.
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <filesystem>
#include <string>
#include <algorithm>
#include <vector>
#include <cwchar>
#include <stdexcept>

namespace fs=std::filesystem;
namespace {
constexpr wchar_t appName[]=L"ETS2 Map Editor Dark Mode";
constexpr wchar_t mutexName[]=L"Local\\ETS2DarkMode.GUI.v1";
constexpr UINT trayMsg=WM_APP+1;
constexpr UINT_PTR timerId=1;
enum : int { Start=101, Stop, Logs, Tray, Startup, Auto, Quit, Show, Help };
constexpr COLORREF bg=RGB(23,23,23), surface=RGB(38,38,38), fg=RGB(233,233,233), muted=RGB(174,174,174), accent=RGB(110,206,157);
HWND win=nullptr, stateText=nullptr, detailText=nullptr, startBtn=nullptr, stopBtn=nullptr, autoBtn=nullptr, trayBtn=nullptr, startupBtn=nullptr;
HFONT font=nullptr, titleFont=nullptr; HBRUSH bgBrush=nullptr;
HANDLE child=nullptr, pipeRead=nullptr, stopEvent=nullptr, mutex=nullptr;
NOTIFYICONDATAW nid{}; bool trayAdded=false, monitoring=false, closing=false, stopRequested=false, autoMonitor=true, minimizeTray=true, startup=false, sawAck=false;
UINT taskbarCreated=0; UINT dpi=96; fs::path home, dataDir, prefs; std::string pending; std::wstring lastLine=L""; ULONGLONG nextStart=0;
int S(int n){return MulDiv(n,dpi,96);}
std::wstring Error(DWORD e){return L"Windows error "+std::to_wstring(e);}
void State(const wchar_t* title,const std::wstring& details=L"") { SetWindowTextW(stateText,title); SetWindowTextW(detailText,details.c_str()); }
void Buttons(){EnableWindow(startBtn,!monitoring&&!child&&!closing);EnableWindow(stopBtn,(monitoring||child)&&!stopRequested&&!closing);InvalidateRect(win,nullptr,FALSE);}
void CloseHandleIf(HANDLE& h){if(h){CloseHandle(h);h=nullptr;}}
std::wstring ExePath(){std::vector<wchar_t> b(32768);DWORD n=GetModuleFileNameW(nullptr,b.data(),static_cast<DWORD>(b.size())); if(!n||n>=b.size())return {};return std::wstring(b.data(),n);}
void SavePrefs(){const auto f=prefs.wstring();WritePrivateProfileStringW(L"Launcher",L"AutoMonitor",autoMonitor?L"1":L"0",f.c_str());WritePrivateProfileStringW(L"Launcher",L"MinimizeToTray",minimizeTray?L"1":L"0",f.c_str());}
bool StartupEnabled(){HKEY k=nullptr; if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",0,KEY_QUERY_VALUE,&k)!=ERROR_SUCCESS)return false;wchar_t b[32768]{};DWORD len=sizeof(b)-sizeof(wchar_t),type=0;const LONG r=RegQueryValueExW(k,L"ETS2DarkMode",nullptr,&type,reinterpret_cast<BYTE*>(b),&len);RegCloseKey(k);return r==ERROR_SUCCESS && type==REG_SZ && std::wstring(b)==L"\""+ExePath()+L"\" --tray";}
bool SetStartup(bool enable){HKEY k=nullptr;if(RegCreateKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",0,nullptr,0,KEY_SET_VALUE,nullptr,&k,nullptr)!=ERROR_SUCCESS)return false;LONG r; if(enable){auto v=L"\""+ExePath()+L"\" --tray";r=RegSetValueExW(k,L"ETS2DarkMode",0,REG_SZ,reinterpret_cast<const BYTE*>(v.c_str()),static_cast<DWORD>((v.size()+1)*sizeof(wchar_t)));}else{r=RegDeleteValueW(k,L"ETS2DarkMode");if(r==ERROR_FILE_NOT_FOUND)r=ERROR_SUCCESS;}RegCloseKey(k);return r==ERROR_SUCCESS;}
void AddTray(){if(trayAdded)return;nid={};nid.cbSize=sizeof(nid);nid.hWnd=win;nid.uID=1;nid.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;nid.uCallbackMessage=trayMsg;nid.hIcon=LoadIconW(nullptr,IDI_APPLICATION);wcscpy_s(nid.szTip,appName);trayAdded=Shell_NotifyIconW(NIM_ADD,&nid)!=FALSE;}
void RemoveTray(){if(trayAdded)Shell_NotifyIconW(NIM_DELETE,&nid);trayAdded=false;}
void ShowMain(){ShowWindow(win,SW_RESTORE);SetForegroundWindow(win);}
void ShowLogs(){std::error_code ec;fs::create_directories(dataDir,ec);if(ec||reinterpret_cast<INT_PTR>(ShellExecuteW(win,L"open",dataDir.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)MessageBoxW(win,L"Could not open the diagnostics folder.",appName,MB_OK|MB_ICONWARNING);}
void OpenHelp(){MessageBoxW(win,L"1. Start monitoring.\n2. Open ETS2 Map Editor through Steam as usual.\n3. Keep this launcher running (it can sit in the tray).\n\nTo restore the light theme, stop monitoring, save and close ETS2, then reopen it. Stopping does not undo the current theme immediately.\n\nIn Content Browser, select Settings > Color scheme > Dark.\n\nUpdates: close ETS2 and this launcher, then install the newer version. No online update service is used.",appName,MB_OK|MB_ICONINFORMATION);}
void ConsumeLine(std::string line){if(!line.empty()&&line.back()=='\r')line.pop_back(); if(line.empty())return; int n=MultiByteToWideChar(CP_ACP,0,line.data(),static_cast<int>(line.size()),nullptr,0);if(n>0){lastLine.assign(static_cast<size_t>(n),L' ');MultiByteToWideChar(CP_ACP,0,line.data(),static_cast<int>(line.size()),lastLine.data(),n);} if(closing||stopRequested)return;
    if(line.find("acknowledged: YES")!=std::string::npos){sawAck=true;State(L"Dark mode active",L"Editor acknowledged the theme request. Keep monitoring enabled.");}
    else if(line.find("acknowledged: NO")!=std::string::npos){sawAck=false;State(L"Waiting for editor response",L"The theme request was not acknowledged. Monitoring will retry.");}
    else if(line.find("Found eurotrucks2.exe")!=std::string::npos)State(L"Map Editor detected",L"Applying the existing v0.8.30 theme engine...");
    else if(line.find("failed")!=std::string::npos||line.find("Cannot load")!=std::string::npos||line.find("Error:")!=std::string::npos)State(L"Theme worker reported a problem",lastLine);
}
void ReadPipe(){if(!pipeRead)return; char buf[4096]; for(int i=0;i<16;++i){DWORD avail=0,n=0;if(!PeekNamedPipe(pipeRead,nullptr,0,nullptr,&avail,nullptr)||!avail)break;if(!ReadFile(pipeRead,buf,(std::min)(avail,static_cast<DWORD>(sizeof(buf))),&n,nullptr)||!n)break;pending.append(buf,n);size_t pos;while((pos=pending.find('\n'))!=std::string::npos){ConsumeLine(pending.substr(0,pos));pending.erase(0,pos+1);}if(pending.size()>8192)pending.clear();}}
void StartWorker(){if(child||closing||!monitoring)return; pending.clear();lastLine.clear();sawAck=false;stopRequested=false;
    const auto worker=home/L"ETS2DarkModeLauncher.exe"; const auto dll=home/L"ETS2DarkMode.dll";
    std::error_code fileError;
    if(!fs::is_regular_file(worker,fileError)||!fs::is_regular_file(dll,fileError)){monitoring=false;State(L"Installation incomplete",L"The worker EXE or theme DLL is missing. Reinstall or rebuild.");Buttons();return;}
    const std::wstring ev=L"Local\\ETS2DarkMode.Stop."+std::to_wstring(GetCurrentProcessId())+L"."+std::to_wstring(GetTickCount64());
    stopEvent=CreateEventW(nullptr,TRUE,FALSE,ev.c_str());HANDLE write=nullptr, input=nullptr;
    SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
    auto fail=[&](DWORD err){CloseHandleIf(write);CloseHandleIf(input);CloseHandleIf(pipeRead);CloseHandleIf(stopEvent);monitoring=false;State(L"Could not start monitoring",Error(err));Buttons();};
    if(!stopEvent||!CreatePipe(&pipeRead,&write,&sa,0)||!SetHandleInformation(pipeRead,HANDLE_FLAG_INHERIT,0)){fail(GetLastError());return;}
    input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);if(input==INVALID_HANDLE_VALUE){input=nullptr;fail(GetLastError());return;}
    STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;si.hStdInput=input;si.hStdOutput=write;si.hStdError=write;
    PROCESS_INFORMATION pi{};std::wstring cmd=L"\""+worker.wstring()+L"\" --gui-worker \""+ev+L"\" "+std::to_wstring(GetCurrentProcessId());
    if(!CreateProcessW(worker.c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW,nullptr,home.c_str(),&si,&pi)){fail(GetLastError());return;}
    CloseHandle(pi.hThread);child=pi.hProcess;CloseHandleIf(write);CloseHandleIf(input);State(L"Waiting for Map Editor",L"Open ETS2 Map Editor through Steam as usual.");Buttons();
}
void RequestStop(bool exit){closing=exit;monitoring=false;if(child){stopRequested=true;SetEvent(stopEvent);State(L"Stopping monitoring...",L"Waiting for the current theme request to finish.");Buttons();}else if(exit)DestroyWindow(win);else {State(L"Monitoring stopped",L"Restart ETS2 without monitoring to restore the original theme.");Buttons();}}
void ConfirmStop(bool exit){if((monitoring||child)&&MessageBoxW(win,L"Stop applying dark mode to newly opened windows?\n\nThe current editor may stay dark until ETS2 is restarted. Save your map before closing ETS2.",appName,MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;RequestStop(exit);}
void Tick(){ReadPipe();if(child&&WaitForSingleObject(child,0)==WAIT_OBJECT_0){ReadPipe();if(!pending.empty())ConsumeLine(pending);DWORD code=1;GetExitCodeProcess(child,&code);CloseHandleIf(child);CloseHandleIf(pipeRead);CloseHandleIf(stopEvent);stopRequested=false;if(closing){DestroyWindow(win);return;}if(monitoring&&code==0){nextStart=GetTickCount64()+1000;State(L"Waiting for Map Editor",L"Editor closed. Monitoring will automatically resume for the next session.");}else{monitoring=false;State(code?L"Monitoring stopped with an error":L"Monitoring stopped",code?L"Worker exit code: "+std::to_wstring(code)+L". "+lastLine:L"Restart ETS2 without monitoring to restore the original theme.");}Buttons();}if(monitoring&&!child&&!closing&&GetTickCount64()>=nextStart)StartWorker();}
HWND Control(const wchar_t* cls,const wchar_t* txt,DWORD style,int id,int x,int y,int w,int h,HFONT f=nullptr){HWND c=CreateWindowExW(0,cls,txt,WS_CHILD|WS_VISIBLE|style,S(x),S(y),S(w),S(h),win,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(f?f:font),TRUE);return c;}
void DrawButton(const DRAWITEMSTRUCT& d){HDC dc=d.hDC;RECT r=d.rcItem;const bool disabled=(d.itemState&ODS_DISABLED)!=0,pressed=(d.itemState&ODS_SELECTED)!=0;const bool check=d.CtlID==Auto||d.CtlID==Tray||d.CtlID==Startup;const bool checked=d.CtlID==Auto?autoMonitor:d.CtlID==Tray?minimizeTray:startup;HBRUSH b=CreateSolidBrush(check?bg:disabled?RGB(31,31,31):pressed?RGB(58,58,58):d.CtlID==Start?RGB(32,84,60):surface);FillRect(dc,&r,b);DeleteObject(b);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,disabled?RGB(115,115,115):fg);auto old=SelectObject(dc,font);wchar_t txt[160]{};GetWindowTextW(d.hwndItem,txt,160);if(check){RECT square{r.left+S(2),r.top+S(6),r.left+S(19),r.top+S(23)};HBRUSH border=CreateSolidBrush(checked?accent:muted);FrameRect(dc,&square,border);if(checked){InflateRect(&square,-S(3),-S(3));FillRect(dc,&square,border);}DeleteObject(border);r.left+=S(27);}else{HBRUSH border=CreateSolidBrush(RGB(75,75,75));FrameRect(dc,&r,border);DeleteObject(border);}DrawTextW(dc,txt,-1,&r,DT_SINGLELINE|DT_VCENTER|(check?DT_LEFT:DT_CENTER)|DT_NOPREFIX);if(d.itemState&ODS_FOCUS){RECT focus=d.rcItem;InflateRect(&focus,-S(2),-S(2));DrawFocusRect(dc,&focus);}SelectObject(dc,old);}
void TrayMenu(){POINT p{};GetCursorPos(&p);HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,Show,L"Open launcher");AppendMenuW(menu,MF_STRING|(monitoring?MF_GRAYED:0),Start,L"Start monitoring");AppendMenuW(menu,MF_STRING|(!monitoring?MF_GRAYED:0),Stop,L"Stop monitoring");AppendMenuW(menu,MF_SEPARATOR,0,nullptr);AppendMenuW(menu,MF_STRING,Quit,L"Exit");SetForegroundWindow(win);TrackPopupMenu(menu,TPM_RIGHTBUTTON,p.x,p.y,0,win,nullptr);DestroyMenu(menu);PostMessageW(win,WM_NULL,0,0);}
LRESULT CALLBACK WndProc(HWND h,UINT msg,WPARAM w,LPARAM l){if(msg==taskbarCreated&&taskbarCreated){trayAdded=false;AddTray();if(!trayAdded)ShowMain();return 0;}switch(msg){
case WM_CTLCOLORSTATIC:{HDC dc=reinterpret_cast<HDC>(w);SetTextColor(dc,reinterpret_cast<HWND>(l)==stateText?accent:fg);SetBkColor(dc,bg);return reinterpret_cast<LRESULT>(bgBrush);}
case WM_DRAWITEM:DrawButton(*reinterpret_cast<DRAWITEMSTRUCT*>(l));return TRUE;
case WM_TIMER:if(w==timerId)Tick();return 0;
case WM_SIZE:if(w==SIZE_MINIMIZED&&minimizeTray&&trayAdded)ShowWindow(h,SW_HIDE);return 0;
case WM_CLOSE:if(minimizeTray&&trayAdded&&!closing){ShowWindow(h,SW_HIDE);return 0;}ConfirmStop(true);return 0;
case trayMsg:if(l==WM_LBUTTONUP||l==WM_LBUTTONDBLCLK)ShowMain();else if(l==WM_RBUTTONUP||l==WM_CONTEXTMENU)TrayMenu();return 0;
case WM_COMMAND:switch(LOWORD(w)){case Start:if(!closing&&!child){monitoring=true;nextStart=0;StartWorker();}break;case Stop:ConfirmStop(false);break;case Quit:ConfirmStop(true);break;case Show:ShowMain();break;case Logs:ShowLogs();break;case Help:OpenHelp();break;case Auto:autoMonitor=!autoMonitor;SavePrefs();InvalidateRect(autoBtn,nullptr,TRUE);break;case Tray:minimizeTray=!minimizeTray;SavePrefs();InvalidateRect(trayBtn,nullptr,TRUE);break;case Startup:if(SetStartup(!startup))startup=!startup;else MessageBoxW(h,L"Could not change Windows startup preference.",appName,MB_OK|MB_ICONWARNING);InvalidateRect(startupBtn,nullptr,TRUE);break;}return 0;
case WM_DESTROY:KillTimer(h,timerId);RemoveTray();if(stopEvent)SetEvent(stopEvent);CloseHandleIf(child);CloseHandleIf(pipeRead);CloseHandleIf(stopEvent);PostQuitMessage(0);return 0;
}return DefWindowProcW(h,msg,w,l);}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR command,int show){try{
    mutex=CreateMutexW(nullptr,TRUE,mutexName);if(!mutex)throw std::runtime_error("Single instance guard unavailable");if(GetLastError()==ERROR_ALREADY_EXISTS){if(auto existing=FindWindowW(L"ETS2DarkMode.GUI",nullptr)){ShowWindow(existing,SW_RESTORE);SetForegroundWindow(existing);}if(mutex)CloseHandle(mutex);return 0;}
    home=fs::path(ExePath()).parent_path();PWSTR local=nullptr;if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local)))throw std::runtime_error("Local AppData unavailable");dataDir=fs::path(local)/L"ETS2DarkMode";CoTaskMemFree(local);fs::create_directories(dataDir);prefs=dataDir/L"launcher.ini";autoMonitor=GetPrivateProfileIntW(L"Launcher",L"AutoMonitor",1,prefs.c_str())!=0;minimizeTray=GetPrivateProfileIntW(L"Launcher",L"MinimizeToTray",1,prefs.c_str())!=0;startup=StartupEnabled();
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);dpi=GetDpiForSystem();if(!dpi)dpi=96;bgBrush=CreateSolidBrush(bg);font=CreateFontW(-S(15),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");titleFont=CreateFontW(-S(25),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=WndProc;wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);wc.hbrBackground=bgBrush;wc.lpszClassName=L"ETS2DarkMode.GUI";if(!RegisterClassExW(&wc))throw std::runtime_error("Window class failed");DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;RECT rect{0,0,S(520),S(380)};AdjustWindowRectExForDpi(&rect,style,FALSE,0,dpi);win=CreateWindowExW(0,wc.lpszClassName,appName,style,CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);if(!win)throw std::runtime_error("Window creation failed");BOOL dark=TRUE;DwmSetWindowAttribute(win,20,&dark,sizeof(dark));
    Control(L"STATIC",L"Map Editor Dark Mode",0,0,24,21,472,34,titleFont);Control(L"STATIC",L"Launcher 0.9.0  |  Theme engine 0.8.30",0,0,25,61,470,23);stateText=Control(L"STATIC",L"Ready",0,0,25,101,470,25);detailText=Control(L"STATIC",L"Start monitoring, then open the editor normally.",0,0,25,131,470,48);
    const DWORD button=BS_OWNERDRAW|WS_TABSTOP;startBtn=Control(L"BUTTON",L"Start monitoring",button,Start,24,186,230,38);stopBtn=Control(L"BUTTON",L"Stop monitoring",button,Stop,266,186,230,38);autoBtn=Control(L"BUTTON",L"Start monitoring when launcher opens",button,Auto,24,238,470,30);trayBtn=Control(L"BUTTON",L"Minimise / close to system tray",button,Tray,24,268,470,30);startupBtn=Control(L"BUTTON",L"Start launcher with Windows",button,Startup,24,298,470,30);Control(L"BUTTON",L"Diagnostics",button,Logs,24,338,145,30);Control(L"BUTTON",L"Help",button,Help,187,338,145,30);Control(L"BUTTON",L"Exit",button,Quit,350,338,146,30);
    taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");AddTray();if(!SetTimer(win,timerId,250,nullptr))throw std::runtime_error("Monitoring timer failed");Buttons();if(!(command&&wcsstr(command,L"--tray")&&trayAdded))ShowWindow(win,show?show:SW_SHOWNORMAL);if(autoMonitor){monitoring=true;StartWorker();}else State(L"Monitoring stopped",L"Select Start monitoring to enable automatic editor detection.");MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){if(!IsDialogMessageW(win,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}DeleteObject(font);DeleteObject(titleFont);DeleteObject(bgBrush);CloseHandleIf(mutex);return static_cast<int>(msg.wParam);
}catch(...){MessageBoxW(nullptr,L"The launcher could not initialise. Check that the installation and Local AppData folder are accessible.",appName,MB_OK|MB_ICONERROR);if(win)DestroyWindow(win);CloseHandleIf(mutex);return 1;}}
