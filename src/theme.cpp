#include "shared.h"
#include "dock_sash_geometry.h"
#include "browser_blank_geometry.h"
static_assert(sizeof(void*) == 8, "Build x64 only");
#include <commctrl.h>
#include <richedit.h>
#include <algorithm>
#include <dwmapi.h>
#include <uxtheme.h>
#include <filesystem>
#include <mutex>
#include <vector>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <cstring>
#include <oleacc.h>

namespace {
constexpr wchar_t appliedProp[] = L"ETS2DarkMode.v0830.Applied";
constexpr UINT_PTR subclassId = 0x45545332;
HMODULE selfModule = nullptr;
std::once_flag initOnce;
bool ready = false, useColors = true, paintPanels = true;
bool assetDraw = false, mapOptions = true, tagsBackground = true, infoErase = false;
bool assetClassic=false, assetPalette=false, collectionClassic=true, blankPreview=false, blankInfo=false;
bool menuBar=true, toolbarTheme=true, statusPalette=true, dockPalette=true;
// New opt-in-by-default features, isolated from the approved main toolbar.
bool coordinateNativeStatus=true, findDialogTheme=true, weatherDialogChrome=false;
bool weatherToolbarRefine=false;
bool polishFrames=true, polishScrollbars=true;
bool uiMapSplitterPolish=true, uiMapDividerPolish=true;
bool uiMapHorizontalSeam=true;
bool browserDockHover=true;
bool browserHorizontalSashes=true;
bool browserEmptyCategories=true, browserEmptyPreview=true, browserAssetBorders=true;
unsigned long long categoryBlankPaints=0, categoryColorRepairs=0, previewBlankChecks=0, previewBlankPaints=0, assetBorderPaints=0, assetBorderSkips=0;
unsigned long long browserHorizontalCandidates=0,browserHorizontalPaints=0,browserHorizontalSkips=0;
unsigned long long browserDockInstalls=0,browserDockPasses=0,browserDockCaptionPaints=0,browserDockSashPaints=0,browserDockSkips=0;
bool itemDialogs=true, nodeDialogs=true, brushDialog=true, modalToolbarLabels=true;
unsigned long long itemFormRoots=0,nodeFormRoots=0,brushFormRoots=0, formParents=0,formControls=0,formColors=0,formPreserved=0,modalLabelInstalls=0,modalLabelPaints=0;
bool nodeDialogVisible=false;
unsigned long long modalOwnerTransitions=0;
unsigned long long uiMapSeamInstalls=0, uiMapSeamPaints=0, uiMapSeamSkips=0;
LONG uiMapSeamLastHeight=0;
unsigned long long uiMapSplitterInstalls=0, uiMapSplitterPaints=0, uiMapSplitterSkips=0, uiMapDividerApplied=0, uiMapDividerFailed=0;
unsigned long long polishMenuLines=0, polishFrameInstalls=0, polishFramePasses=0, polishFrameSkips=0;
unsigned long long polishInfoScroll=0, polishMapScroll=0, polishScrollAccepted=0, polishScrollFailed=0;
unsigned long long polishInfoV=0, polishInfoH=0, polishMapV=0, polishMapH=0;
unsigned long long polishClientInstalls=0, polishClientPasses=0, polishScrollInstalls=0, polishScrollRefreshes=0;
int polishThemeProbe=-1;
unsigned long long weatherChromeControls=0, weatherToolbarScopes=0, weatherToolbarGapFills=0, weatherToolbarGapSkips=0;
unsigned long long coordinateThemeAttempts=0, coordinateThemeAccepted=0;
unsigned long long findWindows=0, weatherWindows=0, dialogParents=0, dialogTabs=0, weatherToolbars=0;
unsigned long long dialogTabPaints=0, dialogColorCalls=0;
bool assetBuffered=false, informationPalette=false, breadcrumbPalette=true;
thread_local bool assetPrinting=false;
bool nativeBrowser=true, toolbarTail=true, sliderChrome=true, thinSeparators=true, panelGutters=true, previewToggle=true;
bool nativeScrollbarTheme=true, nativeWxScrollbarTheme=true, toolbarMasks=false, searchChrome=true, infoGdi=false;
bool toolbarNativePaint=true, toolbarIconPalette=true, toolbarGapFill=true, infoBlit=false;
bool browserScrollbarRedirect=true;
bool browserScrollbarStartupRefresh=true;
unsigned long long browserRefreshAttempts=0, browserRefreshRetries=0, browserRefreshLookupLater=0;
unsigned long long browserRefreshStateChanged=0, browserRefreshLookupDuring=0, browserRefreshNoLookup=0;
unsigned long long browserRefreshFrameFailed=0;
unsigned long long browserRefreshDeferred=0, browserRefreshNoSlot=0;
unsigned long long browserScrollTargets=0, browserScrollProbeAttempts=0, browserScrollSlots=0;
unsigned long long browserScrollUnresolved=0, browserScrollRequests=0, browserScrollRedirected=0, browserScrollFallback=0;

// Only the report-identified main toolbar is eligible for the wx background pass.
bool toolbarWxBackground=true, toolbarWxGapFallback=true;
thread_local HWND toolbarWxPaintWindow=nullptr;
unsigned long long toolbarWxImportSlots=0, toolbarWxBrushCalls=0, toolbarWxBrushMapped=0;
unsigned long long toolbarWxPaintScopes=0, toolbarWxLateFills=0, toolbarWxLateSkipped=0;
unsigned long long toolbarGapPasses=0, toolbarGapProtected=0, toolbarGapSkipped=0, toolbarGapEmpty=0;
unsigned long long extraIconMatches=0, extraIconPasses=0;
unsigned long long toolbarPost=0, toolbarIconPasses=0, toolbarIconPixels=0, toolbarSeparatorPasses=0, toolbarCaptureFailures=0;
unsigned long long toolbarPre=0, toolbarItem=0, toolbarSkip=0, infoBlitSlots=0, infoBlitSeen=0, infoBlitMapped=0, infoBlitFallback=0, infoTargets=0;
std::filesystem::path configUsed;
constexpr wchar_t toolbarMarker[]=L"ETS2DarkMode.v0814.NativeToolbar";
constexpr wchar_t infoMarker[]=L"ETS2DarkMode.v0814.InfoBlitTarget";
unsigned long long scrollNativeAttempts=0, scrollNativeSuccess=0, scrollNativeFailures=0, scrollNativeSkipped=0, maskLists=0, searchThemes=0, infoGdiPaints=0, infoGdiCalls=0, infoGdiSlots=0;
unsigned long long tailPaints=0, sliderPaints=0, separatorPaints=0, gutterPaints=0, chromeInstalls=0, chromeFailures=0;
// Counters are updated only on the editor UI thread; no text or asset data is collected.
struct PaintStats { unsigned long long assetNotify=0, assetBuffer=0, assetBufferMiss=0, assetMapped=0, infoPaint=0, infoMapped=0, previewPaint=0; } stats;
void SavePaintStats() {
    static ULONGLONG last=0;
    ULONGLONG now=GetTickCount64(); if(last && now-last<5000) return; last=now;
    wchar_t local[32768]{}; DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",local,32768);
    if(!n || n>=32768) return;
    auto dir=std::filesystem::path(local)/L"ETS2DarkMode";
    std::error_code ec; std::filesystem::create_directories(dir,ec);
    std::ofstream out(dir/L"paint-report-v0830.txt",std::ios::trunc);
    out << "ETS2DarkMode v0.8.30 | PID " << GetCurrentProcessId() << "\n"
        << "Asset custom draw postpaint: " << stats.assetNotify << "\n"
        << "Asset buffered paints: " << stats.assetBuffer << "\n"
        << "Asset buffered fallback to native: " << stats.assetBufferMiss << "\n"
        << "Asset palette passes: " << stats.assetMapped << "\n"
        << "Information paint calls: " << stats.infoPaint << "\n"
        << "Information palette passes: " << stats.infoMapped << "\n"
        << "Preview paint calls: " << stats.previewPaint << "\n"
        << "Native browser colors preserved: " << nativeBrowser << "\n"
        << "Chrome subclass installs: " << chromeInstalls << " failures: " << chromeFailures << "\n"
        << "Toolbar tail paints: " << tailPaints << "\n"
        << "Slider channel paints: " << sliderPaints << "\n"
        << "Separator paints: " << separatorPaints << "\n"
        << "Panel gutter paints: " << gutterPaints << "\n"
        << "Scrollbar overlay painter: removed\n"
        << "Native scrollbar theme enabled: " << nativeScrollbarTheme << "\n"
        << "Native wx scrollbar theme enabled: " << nativeWxScrollbarTheme << "\n"
        << "Native scrollbar theme attempts: " << scrollNativeAttempts << "\n"
        << "Native scrollbar theme successes (API only): " << scrollNativeSuccess << "\n"
        << "Native scrollbar theme failures: " << scrollNativeFailures << "\n"
        << "Native scrollbar theme skipped (high contrast or unavailable): " << scrollNativeSkipped << "\n"
        << "Browser scrollbar redirect enabled: " << browserScrollbarRedirect << "\n"
        << "Browser scrollbar marked targets: " << browserScrollTargets << "\n"
        << "Browser scrollbar import probe attempts: " << browserScrollProbeAttempts << "\n"
        << "Browser scrollbar import slots installed: " << browserScrollSlots << "\n"
        << "Browser scrollbar unresolved or foreign import slots skipped: " << browserScrollUnresolved << "\n"
        << "Browser scrollbar matching theme requests: " << browserScrollRequests << "\n"
        << "Browser scrollbar redirected themes returned: " << browserScrollRedirected << "\n"
        << "Browser scrollbar failed redirected opens: " << browserScrollFallback << "\n"
        << "Browser scrollbar startup refresh enabled: " << browserScrollbarStartupRefresh << "\n"
        << "Browser scrollbar startup theme-change requests: " << browserRefreshAttempts << "\n"
        << "Browser scrollbar bounded retries: " << browserRefreshRetries << "\n"
        << "Browser scrollbar nonclient repaint request failures: " << browserRefreshFrameFailed << "\n"
        << "Browser scrollbar range/page/position changed or unreadable: " << browserRefreshStateChanged << "\n"
        << "Browser scrollbar refreshes with synchronous redirected lookup: " << browserRefreshLookupDuring << "\n"
        << "Browser scrollbar deferred redirected lookup observed: " << browserRefreshLookupLater << "\n"
        << "Browser scrollbar final requests without synchronous lookup: " << browserRefreshNoLookup << "\n"
        << "Browser scrollbar refresh deferred (interaction): " << browserRefreshDeferred << "\n"
        << "Browser scrollbar refresh skipped (redirect unavailable): " << browserRefreshNoSlot << "\n"
        << "Toolbar image lists set transparent: " << maskLists << "\n"
        << "Search control theme successes: " << searchThemes << "\n"
        << "Information GDI experiment enabled: " << infoGdi << "\n"
        << "Information GDI import slots: " << infoGdiSlots << "\n"
        << "Information GDI paint scopes: " << infoGdiPaints << "\n"
        << "Information GDI color substitutions: " << infoGdiCalls << "\n"
        << "Config loaded from: " << configUsed.u8string() << "\n"
        << "Toolbar native paint enabled: " << toolbarNativePaint << "\n"
        << "Toolbar prepaint: " << toolbarPre << " item: " << toolbarItem << " original skip: " << toolbarSkip << "\n"
        << "Toolbar icon palette enabled: " << toolbarIconPalette << "\n"
        << "Toolbar native postpaint: " << toolbarPost << "\n"
        << "Toolbar corrected icon regions: " << toolbarIconPasses << " pixels: " << toolbarIconPixels << "\n"
        << "Toolbar separator fills: " << toolbarSeparatorPasses << "\n"
        << "Extra toolbar icon targets resolved: " << extraIconMatches << " corrected passes: " << extraIconPasses << "\n"
        << "Toolbar capture failures: " << toolbarCaptureFailures << "\n"
        << "Toolbar gap fill enabled: " << toolbarGapFill << "\n"
        << "Main toolbar gap fills: " << toolbarGapPasses << "\n"
        << "Main toolbar protected button rectangles: " << toolbarGapProtected << "\n"
        << "Main toolbar gap fill skipped (geometry or DC failure): " << toolbarGapSkipped << "\n"
        << "Main toolbar gap fill empty clip: " << toolbarGapEmpty << "\n"
        << "Toolbar wx background enabled: " << toolbarWxBackground << "\n"
        << "Toolbar wx FillRect import slots: " << toolbarWxImportSlots << "\n"
        << "Toolbar wx paint scopes: " << toolbarWxPaintScopes << "\n"
        << "Toolbar wx brush calls: " << toolbarWxBrushCalls << " mapped: " << toolbarWxBrushMapped << "\n"
        << "Toolbar wx late-gap fallback enabled: " << toolbarWxGapFallback << "\n"
        << "Toolbar wx late-gap fills: " << toolbarWxLateFills << " skipped: " << toolbarWxLateSkipped << "\n"
        << "Information blit enabled: " << infoBlit << "\n"
        << "Information blit import slots: " << infoBlitSlots << "\n"
        << "Information target windows: " << infoTargets << "\n"
        << "Information target blits: " << infoBlitSeen << "\n"
        << "Information converted blits: " << infoBlitMapped << "\n"
        << "Information original blits: " << infoBlitFallback << "\n"
        << "Coordinate native status enabled: " << coordinateNativeStatus << "\n"
        << "Coordinate native status requests: " << coordinateThemeAttempts << " accepted: " << coordinateThemeAccepted << "\n"
        << "Find dialog roots themed: " << findWindows << "\n"
        << "Weather editor roots themed: " << weatherWindows << "\n"
        << "Extra dialog parents installed: " << dialogParents << "\n"
        << "Find tabs installed: " << dialogTabs << " paints: " << dialogTabPaints << "\n"
        << "Extra dialog control color calls: " << dialogColorCalls << "\n"
        << "Weather toolbar installs: " << weatherToolbars << "\n"
        << "Polish frames enabled: " << polishFrames << " menu seam paints: " << polishMenuLines << "\n"
        << "Polish frame installs: " << polishFrameInstalls << " painted: " << polishFramePasses << " skipped: " << polishFrameSkips << "\n"
        << "Polish native scrollbar theme probe: " << polishThemeProbe << " (-1 not tried, 0 Explorer, 1 DarkMode_DarkTheme)\n"
        << "Polish scrollbar requests Information: " << polishInfoScroll << " UI map: " << polishMapScroll << " accepted: " << polishScrollAccepted << " failed: " << polishScrollFailed << "\n"
        << "Polish visible scrollbar observations Information V/H: " << polishInfoV << "/" << polishInfoH << " UI map V/H: " << polishMapV << "/" << polishMapH << "\n"
        << "Polish client gutter installs: " << polishClientInstalls << " passes: " << polishClientPasses << "\n"
        << "Polish scrollbar refresh subclasses: " << polishScrollInstalls << " refreshes: " << polishScrollRefreshes << "\n"
        << "UI map splitter enabled: " << uiMapSplitterPolish << " installs: " << uiMapSplitterInstalls << " paints: " << uiMapSplitterPaints << " skips: " << uiMapSplitterSkips << "\n"
        << "UI map native toolbar divider enabled: " << uiMapDividerPolish << " applied: " << uiMapDividerApplied << " failed: " << uiMapDividerFailed << "\n"
        << "UI map horizontal seam enabled: " << uiMapHorizontalSeam << " installs: " << uiMapSeamInstalls << " paints: " << uiMapSeamPaints << " skips: " << uiMapSeamSkips << " last gap height: " << uiMapSeamLastHeight << "\n"
        << "Item/Node/Brush form roots: " << itemFormRoots << "/" << nodeFormRoots << "/" << brushFormRoots << "\n"
        << "Form parents: " << formParents << " controls: " << formControls << " color calls: " << formColors << " custom colors preserved: " << formPreserved << "\n"
        << "Modal toolbar label installs: " << modalLabelInstalls << " paints: " << modalLabelPaints << "\n"
        << "Modal main-window enable transitions: " << modalOwnerTransitions << "\n"
        << "Browser dock hover enabled: " << browserDockHover << " installs: " << browserDockInstalls << " passes: " << browserDockPasses << "\n"
        << "Browser dock caption repairs: " << browserDockCaptionPaints << " sash repairs: " << browserDockSashPaints << " skips: " << browserDockSkips << "\n"
        << "Browser horizontal sashes enabled: " << browserHorizontalSashes << " candidates: " << browserHorizontalCandidates << " paints: " << browserHorizontalPaints << " skips: " << browserHorizontalSkips << "\n"
        << "Browser empty Categories enabled: " << browserEmptyCategories << " color repairs: " << categoryColorRepairs << " blank fills: " << categoryBlankPaints << "\n"
        << "Browser empty Preview enabled: " << browserEmptyPreview << " checks: " << previewBlankChecks << " blank fills: " << previewBlankPaints << "\n"
        << "Browser asset borders enabled: " << browserAssetBorders << " paints: " << assetBorderPaints << " skips: " << assetBorderSkips << "\n"
        << "Weather toolbar refinement enabled: " << weatherToolbarRefine << "\n"
        << "Weather toolbar controls themed: " << weatherChromeControls << "\n"
        << "Weather toolbar paint scopes: " << weatherToolbarScopes << "\n"
        << "Weather toolbar gap fills: " << weatherToolbarGapFills << " skipped: " << weatherToolbarGapSkips << "\n";
}
COLORREF panel = RGB(32,32,32), field = RGB(43,43,43), foreground = RGB(232,232,232);
HBRUSH panelBrush = nullptr, fieldBrush = nullptr;
using SetModeFn = int (WINAPI*)(int);
using AllowWindowFn = bool (WINAPI*)(HWND,bool);
using FlushFn = void (WINAPI*)();
AllowWindowFn allowWindow = nullptr;
thread_local bool inPulse = false;

bool HostIsGame() {
    wchar_t path[32768]{};
    return GetModuleFileNameW(nullptr, path, 32768) && common::IsGamePath(path);
}
bool Windows11OrLater() {
    using VersionFn = LONG (WINAPI*)(OSVERSIONINFOW*);
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    auto version = ntdll ? reinterpret_cast<VersionFn>(GetProcAddress(ntdll,"RtlGetVersion")) : nullptr;
    OSVERSIONINFOW info{}; info.dwOSVersionInfoSize = sizeof(info);
    return version && version(&info) == 0 && info.dwMajorVersion == 10 && info.dwBuildNumber >= 22000;
}
void Initialize() {
    // Pin for the lifetime of the host: subclass callbacks must never outlive DLL code.
    HMODULE pinned = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(&appliedProp), &pinned)) return;
    wchar_t path[32768]{};
    if (!GetModuleFileNameW(selfModule, path, 32768)) return;
    configUsed = std::filesystem::path(path).parent_path() / L"config.ini";
    const auto ini = configUsed.wstring();
    wchar_t profile[32]{};
    GetPrivateProfileStringW(L"Theme", L"Profile", L"charcoal", profile, 32, ini.c_str());
    if (common::Equals(profile, L"oled")) { panel = RGB(0,0,0); field = RGB(20,20,20); }
    useColors = GetPrivateProfileIntW(L"Theme", L"ControlColors", 1, ini.c_str()) != 0;
    paintPanels = GetPrivateProfileIntW(L"Theme", L"PanelBackgrounds", 1, ini.c_str()) != 0;
    assetDraw = GetPrivateProfileIntW(L"Theme", L"AssetCustomDraw", 0, ini.c_str()) != 0;
    mapOptions = GetPrivateProfileIntW(L"Theme", L"MapOptionsPaint", 1, ini.c_str()) != 0;
    tagsBackground = GetPrivateProfileIntW(L"Theme", L"EmptyTagsBackground", 1, ini.c_str()) != 0;
    infoErase = GetPrivateProfileIntW(L"Theme", L"InformationErase", 0, ini.c_str()) != 0;
    auto flag=[&](const wchar_t* key){return GetPrivateProfileIntW(L"Theme",key,1,ini.c_str())!=0;};
    auto optional=[&](const wchar_t* key){return GetPrivateProfileIntW(L"Theme",key,0,ini.c_str())!=0;};
    assetClassic=optional(L"AssetClassic"); assetPalette=optional(L"AssetPaletteFallback");
    collectionClassic=flag(L"CollectionClassic"); blankPreview=optional(L"BlankPreview"); blankInfo=optional(L"BlankInformation");
    menuBar=flag(L"MenuBar"); toolbarTheme=flag(L"ToolbarTheme"); statusPalette=flag(L"StatusPalette"); dockPalette=flag(L"DockPalette");
    coordinateNativeStatus=flag(L"CoordinateNativeStatus");
    findDialogTheme=flag(L"FindDialogTheme"); weatherDialogChrome=flag(L"WeatherDialogChrome");
    weatherToolbarRefine=optional(L"WeatherToolbarRefine");
    weatherDialogChrome=false; weatherToolbarRefine=false;
    polishFrames=flag(L"PolishFrames"); polishScrollbars=flag(L"PolishScrollbars");
    uiMapSplitterPolish=flag(L"UiMapSplitterPolish"); uiMapDividerPolish=flag(L"UiMapDividerPolish");
    uiMapHorizontalSeam=flag(L"UiMapHorizontalSeam");
    browserDockHover=flag(L"BrowserDockHover");
    browserHorizontalSashes=flag(L"BrowserHorizontalSashes");
    browserEmptyCategories=flag(L"BrowserEmptyCategories"); browserEmptyPreview=flag(L"BrowserEmptyPreview");
    browserAssetBorders=flag(L"BrowserAssetBorders");
    itemDialogs=flag(L"ItemDialogs"); nodeDialogs=flag(L"NodeDialogs");
    brushDialog=flag(L"BrushDialog"); modalToolbarLabels=flag(L"ModalToolbarLabels");
    assetBuffered=optional(L"AssetBufferedPaint"); informationPalette=optional(L"InformationPalette"); breadcrumbPalette=flag(L"BreadcrumbPalette");
    nativeBrowser=flag(L"PreserveNativeBrowser"); toolbarTail=flag(L"ToolbarTail");
    sliderChrome=flag(L"SliderChrome"); thinSeparators=flag(L"ThinSeparators");
    panelGutters=flag(L"PanelGutters"); previewToggle=flag(L"PreviewToggle");
    nativeScrollbarTheme=flag(L"NativeScrollbarTheme");
    nativeWxScrollbarTheme=flag(L"NativeWxScrollbarTheme");
    browserScrollbarRedirect=flag(L"BrowserScrollbarRedirect");
    browserScrollbarStartupRefresh=flag(L"BrowserScrollbarStartupRefresh");
    toolbarMasks=optional(L"ToolbarMasks"); searchChrome=flag(L"SearchChrome"); infoGdi=optional(L"InformationGdi");
    toolbarNativePaint=flag(L"ToolbarNativePaint"); toolbarIconPalette=flag(L"ToolbarIconPalette"); toolbarGapFill=flag(L"ToolbarGapFill"); infoBlit=optional(L"InformationBlit");
    toolbarWxBackground=flag(L"ToolbarWxBackground"); toolbarWxGapFallback=flag(L"ToolbarWxGapFallback");
    // Never combine source recoloring with the final-buffer experiment.
    // The final-buffer path may still use the safe post-paint Information pass.
    if(infoBlit) infoGdi=false;
    if(infoGdi) { informationPalette=false; blankInfo=false; infoErase=false; }
    if(infoBlit) { blankInfo=false; infoErase=false; }
    if(nativeBrowser) { assetDraw=false; assetClassic=false; assetPalette=false; assetBuffered=false; blankPreview=false; }
    panelBrush = CreateSolidBrush(panel); fieldBrush = CreateSolidBrush(field);
    if (Windows11OrLater() && GetPrivateProfileIntW(L"Theme", L"NativeDark", 1, ini.c_str()) != 0) {
        // Private ordinal interfaces: experimental on Windows 11, never required for basic colors.
        HMODULE ux = GetModuleHandleW(L"uxtheme.dll");
        if (ux) {
            auto mode = reinterpret_cast<SetModeFn>(GetProcAddress(ux, MAKEINTRESOURCEA(135)));
            allowWindow = reinterpret_cast<AllowWindowFn>(GetProcAddress(ux, MAKEINTRESOURCEA(133)));
            auto flush = reinterpret_cast<FlushFn>(GetProcAddress(ux, MAKEINTRESOURCEA(136)));
            if (mode && allowWindow) { mode(2); if (flush) flush(); } // ForceDark
            else allowWindow = nullptr;
        }
    }
    ready = true;
}

// IDs are taken from the user's v0.3 window report, not from HWND addresses.
// Restrict painting to known containers; never the 3D viewport, UI map canvas,
// asset preview (501), or information canvas (456).
// Only classify a child that has the three expected direct native controls.
// Never query a root window title from MapSettingsContainer(root).
// GetWindowTextW sends WM_GETTEXT to a same-process HWND synchronously.
bool MapSettingsContainer(HWND hwnd) {
    if (!hwnd || !(GetWindowLongPtrW(hwnd,GWL_STYLE) & WS_CHILD) ||
        common::Class(hwnd) != L"wxWindowNR") return false;
    HWND group=GetDlgItem(hwnd,1101), action=GetDlgItem(hwnd,1601), toggle=GetDlgItem(hwnd,1201);
    if (!group || !action || !toggle || GetParent(group)!=hwnd ||
        GetParent(action)!=hwnd || GetParent(toggle)!=hwnd) return false;
    if (common::Class(group)!=L"Button" || common::Class(action)!=L"Button" ||
        common::Class(toggle)!=L"Button" ||
        (GetWindowLongPtrW(group,GWL_STYLE)&BS_TYPEMASK)!=BS_GROUPBOX) return false;
    HWND root=GetAncestor(hwnd,GA_ROOT);
    if (!root || root==hwnd) return false;
    wchar_t title[128]{};
    return GetWindowTextW(root,title,128) && common::Equals(title,L"UI map");
}
bool KnownPanel(HWND hwnd) {
    if (common::Class(hwnd) != L"wxWindowNR") return false;
    HWND root = GetAncestor(hwnd, GA_ROOT);
    if (!root) return false;
    wchar_t title[128]{};
    GetWindowTextW(root, title, 128);
    if (common::Equals(title, L"Content browser")) {
        if (hwnd == root) return true;
        switch (GetDlgCtrlID(hwnd)) {
            case -31889: case -31888: case -31887: case -31886:
            case -31877: case -31873: case -31872: case -31871:
            case 407: case 320: case 321: case -31867: return true;
            case 456: return infoErase;
            default: return false;
        }
    }
    if (common::Equals(title, L"UI map")) {
        if (hwnd==root) return true;
        if (!mapOptions) return false;
        if (MapSettingsContainer(hwnd)) return true;
        for (HWND child=GetWindow(hwnd,GW_CHILD); child; child=GetWindow(child,GW_HWNDNEXT))
            if (MapSettingsContainer(child)) return true;
        return false;
    }
    return false;
}
bool IsTextStatic(HWND child) {
    const auto style = GetWindowLongPtrW(child, GWL_STYLE) & SS_TYPEMASK;
    return style == SS_LEFT || style == SS_CENTER || style == SS_RIGHT ||
           style == SS_SIMPLE || style == SS_LEFTNOWORDWRAP;
}

bool RootTitle(HWND hwnd, const wchar_t* expected) {
    wchar_t text[128]{};
    HWND root = GetAncestor(hwnd, GA_ROOT);
    return root && GetWindowTextW(root,text,128) && common::Equals(text,expected);
}
bool AssetList(HWND hwnd) {
    return GetDlgCtrlID(hwnd) == 401 && common::Class(hwnd) == L"SysListView32" && RootTitle(hwnd,L"Content browser");
}
bool MapPanel(HWND hwnd) {
    return paintPanels && mapOptions && MapSettingsContainer(hwnd);
}
bool InMapOptions(HWND hwnd) {
    if (!paintPanels || !mapOptions || !RootTitle(hwnd,L"UI map")) return false;
    for (HWND p = GetParent(hwnd); p; p = GetParent(p)) {
        if (MapPanel(p)) return true;
        // Only direct settings children and controls inside native group boxes.
        if (common::Class(p) != L"Button" ||
            (GetWindowLongPtrW(p,GWL_STYLE) & BS_TYPEMASK) != BS_GROUPBOX) break;
    }
    return false;
}
DWORD ButtonKind(HWND hwnd) { return static_cast<DWORD>(GetWindowLongPtrW(hwnd,GWL_STYLE)) & BS_TYPEMASK; }
bool ToggleKind(DWORD t) {
    return t == BS_CHECKBOX || t == BS_AUTOCHECKBOX || t == BS_RADIOBUTTON ||
           t == BS_AUTORADIOBUTTON || t == BS_3STATE || t == BS_AUTO3STATE || t == BS_GROUPBOX;
}
void ExcludeChildren(HWND hwnd,HDC dc) {
    for (HWND child = GetWindow(hwnd,GW_CHILD); child; child = GetWindow(child,GW_HWNDNEXT)) {
        if (!(GetWindowLongPtrW(child,GWL_STYLE) & WS_VISIBLE)) continue;
        RECT r{}; if (!GetWindowRect(child,&r)) continue;
        MapWindowPoints(HWND_DESKTOP,hwnd,reinterpret_cast<POINT*>(&r),2);
        ExcludeClipRect(dc,r.left,r.top,r.right,r.bottom);
    }
}
void PaintButton(HWND hwnd,HDC dc) {
    RECT r{}; if (!GetClientRect(hwnd,&r) || !dc) return;
    int saved = SaveDC(dc); if (!saved) return;
    const DWORD type = ButtonKind(hwnd);
    const bool enabled = IsWindowEnabled(hwnd) != FALSE;
    const auto style = GetWindowLongPtrW(hwnd,GWL_STYLE);
    const UINT dpi = GetDpiForWindow(hwnd);
    const int scale = dpi ? static_cast<int>(dpi) : 96;
    auto px = [scale](int n) { return MulDiv(n,scale,96); };
    HFONT font = reinterpret_cast<HFONT>(SendMessageW(hwnd,WM_GETFONT,0,0));
    if (font) SelectObject(dc,font);
    SetTextColor(dc,enabled ? foreground : RGB(155,155,155));
    SetBkMode(dc,TRANSPARENT);
    wchar_t label[512]{}; GetWindowTextW(hwnd,label,512);
    const UINT cue = static_cast<UINT>(SendMessageW(hwnd,WM_QUERYUISTATE,0,0));
    UINT flags = DT_SINGLELINE | DT_VCENTER | ((cue & UISF_HIDEACCEL) ? DT_HIDEPREFIX : 0);
    if (type == BS_GROUPBOX) {
        // Paint just the frame and caption, never over the group's children.
        ExcludeChildren(hwnd,dc);
        // wxWidgets can place group members as siblings, not just children.
        HWND parent=GetParent(hwnd);
        for (HWND sib=GetWindow(parent,GW_CHILD); sib; sib=GetWindow(sib,GW_HWNDNEXT)) {
            if (sib==hwnd || !(GetWindowLongPtrW(sib,GWL_STYLE)&WS_VISIBLE)) continue;
            RECT sr{}; if (!GetWindowRect(sib,&sr)) continue;
            MapWindowPoints(HWND_DESKTOP,hwnd,reinterpret_cast<POINT*>(&sr),2);
            ExcludeClipRect(dc,sr.left,sr.top,sr.right,sr.bottom);
        }
        FillRect(dc,&r,panelBrush);
        SIZE sz{}; GetTextExtentPoint32W(dc,label,lstrlenW(label),&sz);
        RECT frame = r; frame.top += std::max<LONG>(px(7),sz.cy/2);
        frame.right -= 1; frame.bottom -= 1;
        HBRUSH edge = CreateSolidBrush(RGB(102,102,102));
        if (edge) { FrameRect(dc,&frame,edge); DeleteObject(edge); }
        RECT text = {r.left+px(8),r.top,r.left+px(14)+sz.cx,r.top+std::max<LONG>(sz.cy,px(14))};
        FillRect(dc,&text,panelBrush); text.left += px(3);
        DrawTextW(dc,label,-1,&text,flags);
    } else {
        FillRect(dc,&r,panelBrush);
        int side = std::min<int>(px(13), std::max<int>(1,r.bottom-r.top-2));
        const bool right = (style & BS_LEFTTEXT) != 0;
        int left = right ? r.right-side-px(1) : r.left+px(1);
        int top = (r.bottom-r.top-side)/2;
        RECT glyph{left,top,left+side,top+side};
        const bool radio = type == BS_RADIOBUTTON || type == BS_AUTORADIOBUTTON;
        UINT state = static_cast<UINT>(SendMessageW(hwnd,BM_GETCHECK,0,0));
        UINT push = static_cast<UINT>(SendMessageW(hwnd,BM_GETSTATE,0,0));
        COLORREF edgeColor = enabled ? RGB(153,153,153) : RGB(100,100,100);
        COLORREF fill = state != BST_UNCHECKED && enabled ? RGB(48,102,160) : field;
        if (push & BST_PUSHED) fill = RGB(70,70,70);
        HPEN pen = CreatePen(PS_SOLID,1,edgeColor); HBRUSH brush = CreateSolidBrush(fill);
        if (pen && brush) {
            HGDIOBJ oldPen=SelectObject(dc,pen), oldBrush=SelectObject(dc,brush);
            if (radio) Ellipse(dc,glyph.left,glyph.top,glyph.right,glyph.bottom);
            else Rectangle(dc,glyph.left,glyph.top,glyph.right,glyph.bottom);
            SelectObject(dc,oldPen); SelectObject(dc,oldBrush);
        }
        if (pen) DeleteObject(pen); if (brush) DeleteObject(brush);
        if (state != BST_UNCHECKED) {
            HPEN mark=CreatePen(PS_SOLID,std::max(1,px(2)),enabled ? foreground : RGB(160,160,160));
            if (mark) {
                HGDIOBJ old=SelectObject(dc,mark);
                if (radio) {
                    HGDIOBJ ob=SelectObject(dc,GetStockObject(NULL_BRUSH));
                    Ellipse(dc,left+side/3,top+side/3,left+side*2/3+1,top+side*2/3+1);
                    SelectObject(dc,ob);
                } else if (state == BST_INDETERMINATE) {
                    MoveToEx(dc,left+side/4,top+side/2,nullptr); LineTo(dc,left+side*3/4,top+side/2);
                } else {
                    MoveToEx(dc,left+side/4,top+side/2,nullptr); LineTo(dc,left+side*2/5,top+side*3/4); LineTo(dc,left+side*4/5,top+side/4);
                }
                SelectObject(dc,old); DeleteObject(mark);
            }
        }
        RECT text=r; if (right) text.right=left-px(3); else text.left=glyph.right+px(4);
        DrawTextW(dc,label,-1,&text,flags | DT_END_ELLIPSIS);
        if (GetFocus()==hwnd && !(cue & UISF_HIDEFOCUS)) DrawFocusRect(dc,&text);
    }
    RestoreDC(dc,saved);
}
LRESULT CALLBACK ButtonPaintProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if (msg == WM_NCDESTROY) { RemoveWindowSubclass(hwnd,ButtonPaintProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    if (msg == WM_PAINT) { PAINTSTRUCT ps{}; HDC dc=BeginPaint(hwnd,&ps); if(dc) PaintButton(hwnd,dc); EndPaint(hwnd,&ps); return 0; }
    if (msg == WM_PRINTCLIENT && w) { PaintButton(hwnd,reinterpret_cast<HDC>(w)); return 0; }
    if (msg == WM_ERASEBKGND) return 1;
    LRESULT result=DefSubclassProc(hwnd,msg,w,l);
    switch(msg) {
        case BM_SETCHECK: case BM_SETSTATE: case WM_ENABLE: case WM_SETTEXT:
        case WM_SETFONT: case WM_SETFOCUS: case WM_KILLFOCUS: case WM_UPDATEUISTATE:
        case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_KEYDOWN: case WM_KEYUP:
        case WM_CAPTURECHANGED: InvalidateRect(hwnd,nullptr,FALSE); break;
    }
    return result;
}

// Render-only fallbacks. No image lists, map files or SCS rendering resources are edited.
// A DIB is allocated only during actual paint, capped to 4 million pixels.
enum class Surface { Asset, Blank, Chrome, Collection, Information };
struct PaintDib {
    HDC dc=nullptr; HBITMAP bitmap=nullptr; HGDIOBJ old=nullptr; std::uint32_t* pixels=nullptr;
    PaintDib(HDC source,int width,int height) {
        BITMAPINFO bi{}; bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth=width; bi.bmiHeader.biHeight=-height;
        bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32; bi.bmiHeader.biCompression=BI_RGB;
        dc=CreateCompatibleDC(source);
        void* bits=nullptr;
        if(dc) bitmap=CreateDIBSection(source,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
        if(bitmap) { old=SelectObject(dc,bitmap); if(old && old!=HGDI_ERROR) pixels=static_cast<std::uint32_t*>(bits); }
    }
    ~PaintDib(){ if(old && old!=HGDI_ERROR) SelectObject(dc,old); if(bitmap) DeleteObject(bitmap); if(dc) DeleteDC(dc); }
    PaintDib(const PaintDib&)=delete; PaintDib& operator=(const PaintDib&)=delete;
};
int Level(std::uint32_t p) { return static_cast<int>((p>>8)&255); }
bool Neutral(std::uint32_t p,int tolerance=4) {
    int r=static_cast<int>((p>>16)&255),g=Level(p),b=static_cast<int>(p&255);
    return std::max({r,g,b})-std::min({r,g,b})<=tolerance;
}
std::uint32_t DibColor(COLORREF c) { return (static_cast<std::uint32_t>(GetRValue(c))<<16)|(static_cast<std::uint32_t>(GetGValue(c))<<8)|GetBValue(c); }
std::uint32_t Gray(int v) { auto n=static_cast<std::uint32_t>(std::clamp(v,0,255)); return (n<<16)|(n<<8)|n; }
// Work on the invalidated region, not the whole desktop; GetDCEx clips sibling and child windows.
// The only color converted inside thumbnail image regions is the observed flat gray #E6E6E6.
// This can still affect gray pixels in an asset and is independently switchable.
void RecolorSurface(HWND hwnd,HDC dc,const RECT& area,Surface kind) {
    int width=area.right-area.left,height=area.bottom-area.top;
    if(!dc || width<=0 || height<=0 || static_cast<long long>(width)*height>4000000) return;
    PaintDib dib(dc,width,height); if(!dib.pixels) return;
    if(!BitBlt(dib.dc,0,0,width,height,dc,area.left,area.top,SRCCOPY)) return;
    GdiFlush();
    const size_t count=static_cast<size_t>(width)*height;
    auto* bits=dib.pixels;
    if(kind==Surface::Blank) {
        // Never paint a nonblank preview or information surface. A near-white flat GDI frame only.
        for(size_t i=0;i<count;++i) if(!Neutral(bits[i],5)||Level(bits[i])<244) return;
        FillRect(dc,&area,panelBrush); return;
    }
    // Recognize a light surface before doing anything. This also avoids reprocessing a dark paint.
    size_t bright=0;
    for(size_t i=0;i<count;i+=4) {
        if(kind==Surface::Asset ? (bits[i]&0xFFFFFFu)==0xE6E6E6u : (Neutral(bits[i],8)&&Level(bits[i])>=175)) ++bright;
    }
    if(bright*4<count/5) return;
    if(kind==Surface::Asset) {
        std::vector<RECT> labels, selected;
        // LVNI_VISIBLEONLY is not reliable for every icon/virtual list implementation.
        // Use it first, plus selected-item bounds; a bounded fallback scans native item rectangles.
        auto addItem=[&](int item) {
            RECT r{}, clipped{};
            if(ListView_GetItemState(hwnd,item,LVIS_SELECTED)&LVIS_SELECTED) {
                if(ListView_GetItemRect(hwnd,item,&r,LVIR_BOUNDS) && IntersectRect(&clipped,&r,&area)) selected.push_back(clipped);
            } else if(ListView_GetItemRect(hwnd,item,&r,LVIR_LABEL) && IntersectRect(&clipped,&r,&area)) labels.push_back(clipped);
        };
        int item=-1;
        for(int i=0;i<512;++i) {
            int next=ListView_GetNextItem(hwnd,item,LVNI_VISIBLEONLY);
            if(next<0||next==item) break;
            item=next; addItem(item);
        }
        if(item<0) {
            int total=ListView_GetItemCount(hwnd);
            int top=std::max(0,ListView_GetTopIndex(hwnd));
            // Avoid an expensive scan of the editor's thousands of virtual items.
            for(int i=top;i<total && i-top<512;++i) addItem(i);
        }
        // In the captured browser the background is #E6E6E6. Convert the exact
        // background and dark antialiased label pixels only within label bounds.
        // An identical gray in an actual thumbnail can still change; switchable.
        for(const auto& r:labels) {
            size_t light=0;
            for(int y=r.top;y<r.bottom;++y) for(int x=r.left;x<r.right;++x)
                if((bits[static_cast<size_t>(y-area.top)*width+(x-area.left)]&0xFFFFFFu)==0xE6E6E6u) ++light;
            if(light*5<static_cast<size_t>(r.right-r.left)*(r.bottom-r.top)) continue;
            for(int y=r.top;y<r.bottom;++y) for(int x=r.left;x<r.right;++x) {
                auto& p=bits[static_cast<size_t>(y-area.top)*width+(x-area.left)];
                if(Neutral(p,25)&&Level(p)<=230) p=Gray(GetGValue(panel)+(230-Level(p))*(GetGValue(foreground)-GetGValue(panel))/230);
            }
        }
        // Avoid changing selected tiles (including gray selected backgrounds).
        for(int y=0;y<height;++y) for(int x=0;x<width;++x) {
            auto& p=bits[static_cast<size_t>(y)*width+x];
            if((p&0xFFFFFFu)!=0xE6E6E6u) continue;
            bool keep=false; for(const auto& r:selected) if(PtInRect(&r,POINT{x+area.left,y+area.top})) {keep=true;break;}
            if(!keep) p=DibColor(panel);
        }
    } else if(kind==Surface::Information) {
        // Property grid is UI, not the asset renderer. Preserve saturated colors.
        // Observed backgrounds are ~220 and group headings ~198, not pure white.
        for(size_t i=0;i<count;++i) if(Neutral(bits[i],22)) {
            int v=Level(bits[i]); int base=GetGValue(panel);
            int shade=v>=180 ? base+std::max(0,220-v)*26/40 : base+26+(180-v)*(GetGValue(foreground)-base-26)/180;
            bits[i]=Gray(shade);
        }
    } else {
        // UI-only chrome: preserve saturated colors; never include renderer children.
        for(size_t i=0;i<count;++i) if(Neutral(bits[i],18)) {
            int v=Level(bits[i]);
            bits[i]=Gray(GetGValue(panel)+(255-v)*(GetGValue(foreground)-GetGValue(panel))/255);
        }
    }
    if(BitBlt(dc,area.left,area.top,width,height,dib.dc,0,0,SRCCOPY)) {
        if(kind==Surface::Asset) ++stats.assetMapped;
        if(kind==Surface::Information) ++stats.infoMapped;
    }
}
void PostPaint(HWND hwnd,RECT area,Surface kind) {
    if(!IsWindowVisible(hwnd)||!panelBrush) return;
    HDC dc=GetDCEx(hwnd,nullptr,DCX_CACHE|DCX_CLIPSIBLINGS|DCX_CLIPCHILDREN);
    if(!dc) return;
    try { RecolorSurface(hwnd,dc,area,kind); } catch(...) { /* allocation failure: leave native paint */ }
    ReleaseDC(hwnd,dc);
}
bool Collection(HWND hwnd) { return common::Class(hwnd)==L"SysTreeView32" && GetDlgCtrlID(hwnd)==201 && RootTitle(hwnd,L"Content browser"); }
bool TargetToolbar(HWND hwnd) { return common::Class(hwnd)==L"ToolbarWindow32" && (common::IsEditorTitle(GetAncestor(hwnd,GA_ROOT)) || RootTitle(hwnd,L"UI map")); }
bool TargetStatus(HWND hwnd) { return common::Class(hwnd)==L"msctls_statusbar32" && (common::IsEditorTitle(GetAncestor(hwnd,GA_ROOT)) || RootTitle(hwnd,L"Content browser")); }
bool BrowserRoot(HWND hwnd) { return hwnd==GetAncestor(hwnd,GA_ROOT) && RootTitle(hwnd,L"Content browser"); }
// Only cached role flags are consulted in the new callbacks. No window-title queries.
constexpr UINT_PTR chromeId=subclassId+12;
enum class ChromeRole : DWORD_PTR { Toolbar, Slider, Separator, Gutter };
constexpr wchar_t sliderMarker[]=L"ETS2DarkMode.v0814.SizeSlider";
constexpr wchar_t previewToggleMarker[]=L"ETS2DarkMode.v0814.PreviewToggle";
void PaintToolbarTail(HWND hwnd,HDC dc) {
    if(!dc || !panelBrush) return;
    RECT client{}; if(!GetClientRect(hwnd,&client)) return;
    LRESULT count=SendMessageW(hwnd,TB_BUTTONCOUNT,0,0);
    if(count<=0 || count>512) return;
    LONG right=client.left;
    for(int i=0;i<static_cast<int>(count);++i) {
        TBBUTTON button{};
        if(!SendMessageW(hwnd,TB_GETBUTTON,i,reinterpret_cast<LPARAM>(&button))) return;
        if(button.fsState & TBSTATE_HIDDEN) continue;
        RECT item{};
        if(!SendMessageW(hwnd,TB_GETITEMRECT,i,reinterpret_cast<LPARAM>(&item))) return;
        right=std::max(right,item.right);
    }
    for(HWND c=GetWindow(hwnd,GW_CHILD); c; c=GetWindow(c,GW_HWNDNEXT)) {
        if(!(GetWindowLongPtrW(c,GWL_STYLE)&WS_VISIBLE)) continue;
        RECT r{}; if(!GetWindowRect(c,&r)) return;
        MapWindowPoints(HWND_DESKTOP,hwnd,reinterpret_cast<POINT*>(&r),2);
        right=std::max(right,r.right);
    }
    // Never paint any button, dropdown, or embedded toolbar image.
    if(right<=client.left || right>=client.right) return;
    client.left=right;
    int saved=SaveDC(dc); if(!saved) return;
    ExcludeChildren(hwnd,dc); FillRect(dc,&client,panelBrush); RestoreDC(dc,saved); ++tailPaints;
}
// Fill the complement of the actual native button and visible child rectangles.
// This includes inter-item gaps, hidden-control placeholders, and the padding
// around embedded labels/dropdowns. Use only the original custom-draw DC and
// its existing clip; do not paint a child, change its geometry, or acquire a DC.
// Main toolbar ID 99 is verified in the v0.8.10 window report; its parent is
// already verified by TargetToolbar when the marker is installed.
void FillMainToolbarGaps(HWND hwnd,HDC dc,const RECT& client,LRESULT count,bool late=false) {
    if((late ? !toolbarWxGapFallback : !toolbarGapFill) || GetDlgCtrlID(hwnd)!=99 || !dc || !panelBrush ||
       count<=0 || count>512) return;
    int saved=SaveDC(dc);
    if(!saved) { ++toolbarGapSkipped; return; }
    bool ok=true;
    unsigned long long protectedRects=0;
    // Fail closed on geometry errors rather than painting over real controls.
    for(HWND c=GetWindow(hwnd,GW_CHILD); c; c=GetWindow(c,GW_HWNDNEXT)) {
        if(!(GetWindowLongPtrW(c,GWL_STYLE)&WS_VISIBLE)) continue;
        RECT r{};
        if(!GetWindowRect(c,&r)) { ok=false; break; }
        SetLastError(ERROR_SUCCESS);
        if(!MapWindowPoints(HWND_DESKTOP,hwnd,reinterpret_cast<POINT*>(&r),2) &&
           GetLastError()!=ERROR_SUCCESS) { ok=false; break; }
        if(ExcludeClipRect(dc,r.left,r.top,r.right,r.bottom)==ERROR) { ok=false; break; }
    }
    for(int i=0;ok && i<static_cast<int>(count);++i) {
        TBBUTTON b{}; RECT r{};
        if(!SendMessageW(hwnd,TB_GETBUTTON,i,reinterpret_cast<LPARAM>(&b))) { ok=false; break; }
        if((b.fsState&TBSTATE_HIDDEN) || (b.fsStyle&BTNS_SEP)) continue;
        if(!SendMessageW(hwnd,TB_GETITEMRECT,i,reinterpret_cast<LPARAM>(&r)) ||
           r.right<=r.left || r.bottom<=r.top) { ok=false; break; }
        if(ExcludeClipRect(dc,r.left,r.top,r.right,r.bottom)==ERROR) { ok=false; break; }
        ++protectedRects;
    }
    if(ok) {
        RECT clip{};
        const int kind=GetClipBox(dc,&clip);
        if(kind==NULLREGION) ++toolbarGapEmpty;
        else if(kind==ERROR || !FillRect(dc,&client,panelBrush)) ++toolbarGapSkipped;
        else { ++toolbarGapPasses; toolbarGapProtected+=protectedRects; if(late) ++toolbarWxLateFills; }
    } else ++toolbarGapSkipped;
    RestoreDC(dc,saved);
}
// Apply the old light-gray ramp only to light-backed bitmap buttons, in the
// native paint DC. Do not recolor the already-dark toolbar or its text labels.
// A white/gray pixel within icon artwork can still change; independently switchable.
// Resolve only the two previously marked bitmap buttons using their adjacent
// native label controls. No screen coordinates, generated child IDs or guessed
// command IDs are used. Resolve once during the initial theme pass, not WM_PAINT.
constexpr wchar_t extraHelpProp[]=L"ETS2DarkMode.v0814.ExtraHelp";
constexpr wchar_t extraCameraProp[]=L"ETS2DarkMode.v0814.ExtraCamera";
void ResolveExtraToolbarIcons(HWND hwnd) {
    if(GetDlgCtrlID(hwnd)!=99) return;
    RECT edit{},camera{},snap{},tools{};
    bool e=false,c=false,s=false,t=false;
    for(HWND child=GetWindow(hwnd,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)) {
        if(!(GetWindowLongPtrW(child,GWL_STYLE)&WS_VISIBLE) || common::Class(child)!=L"Static") continue;
        wchar_t label[64]{}; if(!GetWindowTextW(child,label,64)) continue;
        std::wstring name(label); name.erase(std::remove(name.begin(),name.end(),L'&'),name.end());
        RECT r{}; if(!GetWindowRect(child,&r)) continue;
        MapWindowPoints(HWND_DESKTOP,hwnd,reinterpret_cast<POINT*>(&r),2);
        if(common::Equals(name.c_str(),L"Edit Mode")) {edit=r;e=true;}
        else if(common::Equals(name.c_str(),L"Camera")) {camera=r;c=true;}
        else if(common::Equals(name.c_str(),L"Snap")) {snap=r;s=true;}
        else if(common::Equals(name.c_str(),L"Tools")) {tools=r;t=true;}
    }
    struct Candidate { LONG x; LONG width; int command; };
    std::vector<Candidate> buttons;
    const LRESULT n=SendMessageW(hwnd,TB_BUTTONCOUNT,0,0);
    if(n<=0 || n>512) return;
    for(int i=0;i<static_cast<int>(n);++i) {
        TBBUTTON b{}; RECT r{};
        if(!SendMessageW(hwnd,TB_GETBUTTON,i,reinterpret_cast<LPARAM>(&b)) ||
           (b.fsState&TBSTATE_HIDDEN) || (b.fsStyle&BTNS_SEP) || b.iBitmap==I_IMAGENONE || b.idCommand<=0 ||
           !SendMessageW(hwnd,TB_GETITEMRECT,i,reinterpret_cast<LPARAM>(&r)) || r.right<=r.left) continue;
        buttons.push_back({r.left+(r.right-r.left)/2,r.right-r.left,b.idCommand});
    }
    std::sort(buttons.begin(),buttons.end(),[](const Candidate& a,const Candidate& b){return a.x<b.x;});
    auto resolve=[&](const RECT& left,const RECT& right,size_t ordinal,const wchar_t* prop) {
        size_t seen=0;
        for(const auto& item:buttons) {
            if(item.x<=left.right || item.x>=right.left) continue;
            if(++seen!=ordinal) continue;
            // Fail closed if layout has unexpected spacing.
            if(item.x-left.right>static_cast<LONG>(ordinal+1)*item.width) return;
            if(SetPropW(hwnd,prop,reinterpret_cast<HANDLE>(static_cast<INT_PTR>(item.command)))) ++extraIconMatches;
            return;
        }
    };
    if(e&&s) resolve(edit,snap,5,extraHelpProp);
    if(c&&t) resolve(camera,tools,1,extraCameraProp);
}
bool IsExtraToolbarIcon(HWND hwnd,int command) {
    if(GetDlgCtrlID(hwnd)!=99 || command<=0) return false;
    const auto value=reinterpret_cast<HANDLE>(static_cast<INT_PTR>(command));
    return GetPropW(hwnd,extraHelpProp)==value || GetPropW(hwnd,extraCameraProp)==value;
}

void FinishToolbarPaint(HWND hwnd,HDC dc) {
    if(!dc || !panelBrush || !IsWindow(hwnd) || GetMapMode(dc)!=MM_TEXT) return;
    RECT client{}, clip{}, area{};
    if(!GetClientRect(hwnd,&client) || GetClipBox(dc,&clip)<=NULLREGION ||
       !IntersectRect(&area,&client,&clip)) return;
    const int width=client.right-client.left, height=client.bottom-client.top;
    if(width<=0 || height<=0 || height>160 || static_cast<long long>(width)*height>1000000) return;
    const LRESULT count=SendMessageW(hwnd,TB_BUTTONCOUNT,0,0);
    if(count<=0 || count>512) return;
    const int saved=SaveDC(dc); if(!saved) return;
    ExcludeChildren(hwnd,dc);
    FillMainToolbarGaps(hwnd,dc,client,count);
    if(toolbarTail) PaintToolbarTail(hwnd,dc);
    for(int i=0;i<static_cast<int>(count);++i) {
        TBBUTTON b{}; RECT item{}, r{}, dirty{};
        if(!SendMessageW(hwnd,TB_GETBUTTON,i,reinterpret_cast<LPARAM>(&b)) || (b.fsState&TBSTATE_HIDDEN) ||
           !SendMessageW(hwnd,TB_GETITEMRECT,i,reinterpret_cast<LPARAM>(&item)) ||
           !IntersectRect(&r,&item,&client) || !IntersectRect(&dirty,&r,&area)) continue;
        if(b.fsStyle&BTNS_SEP) {
            // Preserve a subdued divider; visible embedded controls are clipped out.
            FillRect(dc,&r,panelBrush);
            RECT line=r; line.left=r.left+(r.right-r.left)/2; line.right=line.left+1;
            line.top+=2; line.bottom-=2;
            if(line.bottom>line.top) FillRect(dc,&line,fieldBrush);
            ++toolbarSeparatorPasses; continue;
        }
        if(!toolbarIconPalette || b.iBitmap==I_IMAGENONE) continue;
        const int w=r.right-r.left, h=r.bottom-r.top;
        if(w<4 || h<4 || w>160 || h>160) continue;
        PaintDib dib(dc,w,h);
        if(!dib.pixels || !BitBlt(dib.dc,0,0,w,h,dc,r.left,r.top,SRCCOPY) || !GdiFlush()) {
            ++toolbarCaptureFailures; continue;
        }
        size_t changed=0;
        if(IsExtraToolbarIcon(hwnd,b.idCommand)) {
            try {
            const size_t n=static_cast<size_t>(w)*h;
            std::vector<unsigned char> seen(n,0);
            std::vector<size_t> component, best;
            size_t bright=0, bestArea=0;
            int bx0=w, by0=h, bx1=0, by1=0;
            auto brightNeutral=[&](std::uint32_t p){ return Neutral(p,18) && Level(p)>=170; };
            for(int y=0;y<h;++y) for(int x=0;x<w;++x) {
                const size_t start=static_cast<size_t>(y)*w+x;
                if(seen[start] || !brightNeutral(dib.pixels[start])) continue;
                component.clear();
                int x0=x, y0=y, x1=x+1, y1=y+1;
                size_t head=0;
                seen[start]=1; component.push_back(start);
                while(head<component.size()) {
                    const size_t current=component[head++];
                    const int cx=static_cast<int>(current%static_cast<size_t>(w));
                    const int cy=static_cast<int>(current/static_cast<size_t>(w));
                    ++bright;
                    x0=std::min(x0,cx); y0=std::min(y0,cy);
                    x1=std::max(x1,cx+1); y1=std::max(y1,cy+1);
                    const int nx[4]={cx-1,cx+1,cx,cx};
                    const int ny[4]={cy,cy,cy-1,cy+1};
                    for(int k=0;k<4;++k) {
                        if(nx[k]<0 || ny[k]<0 || nx[k]>=w || ny[k]>=h) continue;
                        const size_t next=static_cast<size_t>(ny[k])*w+nx[k];
                        if(seen[next] || !brightNeutral(dib.pixels[next])) continue;
                        seen[next]=1; component.push_back(next);
                    }
                }
                if(component.size()>bestArea) {
                    bestArea=component.size(); best=component;
                    bx0=x0; by0=y0; bx1=x1; by1=y1;
                }
            }
            // Accept either the dominant light-background component or the old broad-background case.
            const bool largeComponent = bestArea>=std::max<size_t>(12,n/10) && bx1-bx0>=4 && by1-by0>=4;
            const bool broadBackground = bright*8>=n && bx1-bx0>=4 && by1-by0>=4;
            if(!largeComponent && !broadBackground) continue;
            const int base=GetGValue(panel), fg=GetGValue(foreground);
            auto remap=[&](size_t index) {
                auto& p=dib.pixels[index];
                if(!Neutral(p,18)) return; // preserve saturated colored artwork
                const int v=Level(p);
                if(v<170) return;
                const auto mapped=Gray(base+(255-v)*(fg-base)/255);
                if((p&0xFFFFFFu)!=mapped) { p=mapped; ++changed; }
            };
            if(largeComponent) {
                for(size_t index:best) remap(index);
            } else {
                for(size_t index=0; index<n; ++index) remap(index);
            }
            } catch(...) { continue; }
        } else {
            const size_t n=static_cast<size_t>(w)*h;
            size_t bright=0;
            int x0=w,y0=h,x1=0,y1=0;
            for(int y=0;y<h;++y) for(int x=0;x<w;++x) {
                const auto p=dib.pixels[static_cast<size_t>(y)*w+x];
                if(Neutral(p,18) && Level(p)>=180) {
                    ++bright; x0=std::min(x0,x); y0=std::min(y0,y);
                    x1=std::max(x1,x+1); y1=std::max(y1,y+1);
                }
            }
            // Reject dark buttons with isolated bright details or white text.
            if(bright*4<n || x1-x0<4 || y1-y0<4) continue;
            const int base=GetGValue(panel), fg=GetGValue(foreground);
            for(int y=y0;y<y1;++y) for(int x=x0;x<x1;++x) {
                auto& p=dib.pixels[static_cast<size_t>(y)*w+x];
                if(!Neutral(p,18)) continue; // preserve saturated colored artwork
                const int v=Level(p);
                // Avoid turning the new native dark background into a bright surface.
                // Bright gray is the old background ramp; dark glyphs remain untouched.
                if(v<180) continue;
                const auto mapped=Gray(base+(255-v)*(fg-base)/255);
                if((p&0xFFFFFFu)!=mapped) {p=mapped; ++changed;}
            }
        }
        if(changed && BitBlt(dc,r.left,r.top,w,h,dib.dc,0,0,SRCCOPY)) {
            ++toolbarIconPasses; toolbarIconPixels+=changed;
            if(IsExtraToolbarIcon(hwnd,b.idCommand)) ++extraIconPasses;
        }
    }
    RestoreDC(dc,saved);
}
void PaintGutters(HWND hwnd,HDC dc) {
    RECT r{}; if(!dc || !panelBrush || !GetClientRect(hwnd,&r)) return;
    const UINT dpi=GetDpiForWindow(hwnd);
    const LONG n=std::max<LONG>(1,MulDiv(4,dpi?static_cast<int>(dpi):96,96));
    if(r.right-r.left<=2*n || r.bottom-r.top<=2*n) return;
    const int saved=SaveDC(dc); if(!saved) return;
    ExcludeChildren(hwnd,dc);
    RECT edges[]={{r.left,r.top,r.left+n,r.bottom},{r.right-n,r.top,r.right,r.bottom},
                  {r.left+n,r.top,r.right-n,r.top+n},{r.left+n,r.bottom-n,r.right-n,r.bottom}};
    for(const RECT& edge:edges) FillRect(dc,&edge,panelBrush);
    RestoreDC(dc,saved); ++gutterPaints;
}
LRESULT CALLBACK ChromeProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data) {
    const auto role=static_cast<ChromeRole>(data);
    if(msg==WM_NCDESTROY) {
        if(role==ChromeRole::Slider) RemovePropW(hwnd,sliderMarker);
        if(role==ChromeRole::Toolbar) { RemovePropW(hwnd,toolbarMarker); RemovePropW(hwnd,extraHelpProp); RemovePropW(hwnd,extraCameraProp); }
        RemoveWindowSubclass(hwnd,ChromeProc,id); return DefSubclassProc(hwnd,msg,w,l);
    }
    if((role==ChromeRole::Toolbar || role==ChromeRole::Slider || role==ChromeRole::Separator) && msg==WM_ERASEBKGND && w && panelBrush) {
        RECT r{}; if(GetClientRect(hwnd,&r)) {
            HDC dc=reinterpret_cast<HDC>(w); int saved=SaveDC(dc);
            if(saved) { ExcludeChildren(hwnd,dc); FillRect(dc,&r,panelBrush); RestoreDC(dc,saved); return 1; }
        }
    }
    if(role==ChromeRole::Separator && (msg==WM_PAINT || (msg==WM_PRINTCLIENT && w)) && panelBrush && fieldBrush) {
        PAINTSTRUCT ps{}; HDC dc=msg==WM_PAINT?BeginPaint(hwnd,&ps):reinterpret_cast<HDC>(w);
        RECT r{};
        if(dc && GetClientRect(hwnd,&r)) { FillRect(dc,&r,fieldBrush); ++separatorPaints; }
        if(msg==WM_PAINT) EndPaint(hwnd,&ps); return 0;
    }
    // wxWidgets can exclude control placeholders from the native update region,
    // then erase them itself after the native custom-draw cycle. Keep the scope
    // active until the original wx window procedure has returned.
    if(role==ChromeRole::Toolbar && GetDlgCtrlID(hwnd)==99 &&
       GetPropW(hwnd,toolbarMarker) && toolbarNativePaint &&
       (toolbarWxBackground || toolbarWxGapFallback) &&
       (msg==WM_PAINT || (msg==WM_PRINTCLIENT && w)) && !toolbarWxPaintWindow) {
        const bool realPaint=msg==WM_PAINT && IsWindowVisible(hwnd) && GetUpdateRect(hwnd,nullptr,FALSE);
        struct Scope {
            explicit Scope(HWND h) { toolbarWxPaintWindow=h; }
            ~Scope() { toolbarWxPaintWindow=nullptr; }
        };
        LRESULT result=0;
        {
            Scope scope(hwnd);
            ++toolbarWxPaintScopes;
            result=DefSubclassProc(hwnd,msg,w,l);
        }
        // Unlike the native custom-draw HDC, this DC is not restricted to the
        // earlier wx update region. Correct only the exposed complement of
        // actual button and visible child rectangles. No icon/child/scrollbar
        // rendering, no timer, and no forced paint or input interception.
        if(realPaint && toolbarWxGapFallback && IsWindow(hwnd) && IsWindowVisible(hwnd) && GetPropW(hwnd,toolbarMarker)) {
            RECT r{};
            LRESULT count=SendMessageW(hwnd,TB_BUTTONCOUNT,0,0);
            const auto before=toolbarWxLateFills;
            if(count>0 && count<=512 && GetClientRect(hwnd,&r) && r.right>r.left && r.bottom>r.top) {
                HDC dc=GetDCEx(hwnd,nullptr,DCX_CACHE|DCX_CLIPCHILDREN|DCX_CLIPSIBLINGS);
                if(dc) {
                    FillMainToolbarGaps(hwnd,dc,r,count,true);
                    ReleaseDC(hwnd,dc);
                }
            }
            if(before==toolbarWxLateFills) ++toolbarWxLateSkipped;
        }
        return result;
    }
    const bool post=((role==ChromeRole::Toolbar && !toolbarNativePaint) || role==ChromeRole::Gutter) && msg==WM_PAINT && IsWindowVisible(hwnd) && GetUpdateRect(hwnd,nullptr,FALSE);
    LRESULT result=DefSubclassProc(hwnd,msg,w,l);
    if(post && IsWindow(hwnd)) {
        HDC dc=GetDCEx(hwnd,nullptr,DCX_CACHE|DCX_CLIPCHILDREN|DCX_CLIPSIBLINGS);
        if(dc) {
            if(role==ChromeRole::Toolbar) PaintToolbarTail(hwnd,dc); else PaintGutters(hwnd,dc);
            ReleaseDC(hwnd,dc);
        }
    }
    return result;
}
bool InstallChrome(HWND hwnd,ChromeRole role) {
    const bool ok=SetWindowSubclass(hwnd,ChromeProc,chromeId,static_cast<DWORD_PTR>(role))!=FALSE;
    if(ok) ++chromeInstalls; else ++chromeFailures;
    return ok;
}
LRESULT CALLBACK SurfaceProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data) {
    if(msg==WM_NCDESTROY){ RemoveWindowSubclass(hwnd,SurfaceProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    auto kind=static_cast<Surface>(data);
    // Blank-only checks inspect the full client, so a partially repainted white patch cannot hide a model.
    RECT area{}; bool paint=msg==WM_PAINT && GetUpdateRect(hwnd,&area,FALSE);
    if(paint && kind==Surface::Blank) GetClientRect(hwnd,&area);
    if(paint && kind==Surface::Information) { ++stats.infoPaint; GetClientRect(hwnd,&area); }
    if(paint && kind==Surface::Blank && GetDlgCtrlID(hwnd)==501) ++stats.previewPaint;
    auto result=DefSubclassProc(hwnd,msg,w,l);
    if(paint) PostPaint(hwnd,area,kind);
    return result;
}
// UAH is an undocumented Windows 11 menu-bar drawing contract; only its prefix is used.
// See adzm/win32-custom-menubar-aero-theme (UAHMenuBar.h). Normal menu command dispatch is unchanged.
struct MenuPaint { HMENU menu; HDC dc; DWORD flags; };
struct MenuItemPaint { DRAWITEMSTRUCT draw; MenuPaint bar; int position; };
// The line below a native menu belongs to the non-client area, not to the toolbar.
void PaintMenuSeam(HWND hwnd) {
    if(!polishFrames || !panelBrush || !IsWindowVisible(hwnd)) return;
    MENUBARINFO mbi{}; mbi.cbSize=sizeof(mbi);
    RECT client{}, win{};
    if(!GetMenuBarInfo(hwnd,OBJID_MENU,0,&mbi) || !GetClientRect(hwnd,&client) || !GetWindowRect(hwnd,&win)) return;
    MapWindowPoints(hwnd,HWND_DESKTOP,reinterpret_cast<POINT*>(&client),2);
    const LONG gap=client.top-mbi.rcBar.bottom;
    if(gap<0 || gap>4 || client.right<=client.left || client.top<=win.top) return;
    RECT line{client.left-win.left,client.top-win.top-1,client.right-win.left,client.top-win.top};
    HDC dc=GetWindowDC(hwnd); if(!dc) return;
    if(FillRect(dc,&line,panelBrush)) ++polishMenuLines;
    ReleaseDC(hwnd,dc);
}
LRESULT CALLBACK MenuProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if(msg==WM_NCDESTROY){RemoveWindowSubclass(hwnd,MenuProc,id);return DefSubclassProc(hwnd,msg,w,l);}
    HMENU menu=GetMenu(hwnd);
    if(menu && l && panelBrush && msg==0x0091) {
        const auto* p=reinterpret_cast<const MenuPaint*>(l);
        MENUBARINFO mbi{}; mbi.cbSize=sizeof(mbi); RECT window{};
        if(p->menu==menu && p->dc && GetMenuBarInfo(hwnd,OBJID_MENU,0,&mbi) && GetWindowRect(hwnd,&window)) {
            RECT r=mbi.rcBar; OffsetRect(&r,-window.left,-window.top); FillRect(p->dc,&r,panelBrush); return 0;
        }
    }
    if(menu && l && panelBrush && msg==0x0092) {
        const auto* p=reinterpret_cast<const MenuItemPaint*>(l);
        if(p->bar.menu==menu && p->bar.dc && p->position>=0 && p->position<GetMenuItemCount(menu)) {
            wchar_t label[512]{}; MENUITEMINFOW info{}; info.cbSize=sizeof(info);
            info.fMask=MIIM_STRING|MIIM_FTYPE; info.dwTypeData=label; info.cch=511;
            if(GetMenuItemInfoW(menu,static_cast<UINT>(p->position),TRUE,&info) && !(info.fType&(MFT_OWNERDRAW|MFT_BITMAP|MFT_SEPARATOR))) {
                HDC dc=p->bar.dc; RECT r=p->draw.rcItem; int saved=SaveDC(dc);
                if(saved) {
                    const UINT state=p->draw.itemState;
                    FillRect(dc,&r,(state&(ODS_SELECTED|ODS_HOTLIGHT))?fieldBrush:panelBrush);
                    SetBkMode(dc,TRANSPARENT); SetTextColor(dc,(state&(ODS_DISABLED|ODS_GRAYED))?RGB(150,150,150):foreground);
                    DrawTextW(dc,label,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|((state&ODS_NOACCEL)?DT_HIDEPREFIX:0));
                    RestoreDC(dc,saved); return 0;
                }
            }
        }
    }
    const auto result=DefSubclassProc(hwnd,msg,w,l);
    if(polishFrames && (msg==WM_NCPAINT || msg==WM_NCACTIVATE) && IsWindow(hwnd)) PaintMenuSeam(hwnd);
    return result;
}
bool TryBufferedAssetPaint(HWND hwnd) {
    RECT client{}; if(!GetClientRect(hwnd,&client)) return false;
    int width=client.right,height=client.bottom;
    if(width<=0 || height<=0 || static_cast<long long>(width)*height>4000000) return false;
    HDC screen=GetDC(hwnd); if(!screen) return false;
    PaintDib dib(screen,width,height); ReleaseDC(hwnd,screen);
    if(!dib.pixels) return false;
    const size_t count=static_cast<size_t>(width)*height;
    constexpr std::uint32_t marker=0x00F10BE7u;
    std::fill_n(dib.pixels,count,marker);
    // Native list-view painting into a real memory DC, not a desktop screenshot.
    // Keep callbacks/data/selection native; do not request virtual item text.
    assetPrinting=true;
    DefSubclassProc(hwnd,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dib.dc),PRF_CLIENT|PRF_ERASEBKGND);
    assetPrinting=false; GdiFlush();
    // If WM_PRINTCLIENT isn't supported or leaves gaps, do not present this buffer.
    bool variation=false; const auto first=dib.pixels[0]&0xFFFFFFu;
    for(size_t i=0;i<count;++i) {
        auto value=dib.pixels[i]&0xFFFFFFu;
        if(value==marker) return false;
        if(value!=first) variation=true;
    }
    // Some list-view implementations print only an empty background; let the
    // original WM_PAINT handle those instead of accidentally hiding populated lists.
    if(!variation && ListView_GetItemCount(hwnd)>0) return false;
    RecolorSurface(hwnd,dib.dc,client,Surface::Asset);
    PAINTSTRUCT ps{}; HDC paint=BeginPaint(hwnd,&ps);
    if(paint) BitBlt(paint,0,0,width,height,dib.dc,0,0,SRCCOPY);
    EndPaint(hwnd,&ps); ++stats.assetBuffer;
    return true;
}
LRESULT CALLBACK AssetProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if (msg == WM_NCDESTROY) { RemoveWindowSubclass(hwnd,AssetProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    RECT area{}; bool painting=msg==WM_PAINT && AssetList(hwnd) && GetUpdateRect(hwnd,&area,FALSE);
    if (painting) {
        if (ListView_GetBkColor(hwnd)!=panel) ListView_SetBkColor(hwnd,panel);
        if (ListView_GetTextBkColor(hwnd)!=panel) ListView_SetTextBkColor(hwnd,panel);
        if (ListView_GetTextColor(hwnd)!=foreground) ListView_SetTextColor(hwnd,foreground);
    }
    if(painting && assetPalette && assetBuffered && !assetPrinting) {
        try { if(TryBufferedAssetPaint(hwnd)) return 0; } catch(...) { assetPrinting=false; }
        ++stats.assetBufferMiss;
    }
    auto result=DefSubclassProc(hwnd,msg,w,l);
    if(painting && assetPalette && !assetPrinting) PostPaint(hwnd,area,Surface::Asset);
    return result;
}
LRESULT CALLBACK TagsProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data) {
    if (msg == WM_NCDESTROY) { RemoveWindowSubclass(hwnd,TagsProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    if (msg == WM_PAINT) {
        bool empty = GetWindowTextLengthW(hwnd)==0;
        if (empty != (data != 0)) {
            SetWindowSubclass(hwnd,TagsProc,id,empty ? 1 : 0);
            SendMessageW(hwnd,EM_SETBKGNDCOLOR,empty ? FALSE : TRUE,empty ? field : 0);
        }
    }
    return DefSubclassProc(hwnd,msg,w,l);
}

LRESULT CALLBACK ColorProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, ColorProc, id);
        return DefSubclassProc(hwnd,msg,w,l);
    }
    // Text queries must be forwarded without further title queries. Also gate
    // structural classification on the message BEFORE calling MapPanel.
    if (msg == WM_GETTEXT || msg == WM_GETTEXTLENGTH)
        return DefSubclassProc(hwnd,msg,w,l);
    if ((msg == WM_PAINT || (msg == WM_PRINTCLIENT && w)) && panelBrush && MapPanel(hwnd)) {
        // This report-identified panel contains only UI controls, not a render canvas.
        PAINTSTRUCT ps{};
        HDC dc = msg == WM_PAINT ? BeginPaint(hwnd,&ps) : reinterpret_cast<HDC>(w);
        if (dc) {
            int saved=SaveDC(dc);
            if(saved) { ExcludeChildren(hwnd,dc); RECT r{}; GetClientRect(hwnd,&r); FillRect(dc,&r,panelBrush); RestoreDC(dc,saved); }
        }
        if (msg == WM_PAINT) EndPaint(hwnd,&ps);
        return 0;
    }
    if(useColors && sliderChrome && msg==WM_NOTIFY && l) {
        auto* hdr=reinterpret_cast<NMHDR*>(l);
        if(hdr->code==NM_CUSTOMDRAW && GetPropW(hdr->hwndFrom,sliderMarker)) {
            auto* d=reinterpret_cast<NMCUSTOMDRAW*>(l);
            const DWORD stage=d->dwDrawStage;
            const LRESULT original=DefSubclassProc(hwnd,msg,w,l);
            if(original&CDRF_SKIPDEFAULT || !d->hdc) return original;
            if(stage==CDDS_PREPAINT) {
                RECT r{}; if(GetClientRect(hdr->hwndFrom,&r)) FillRect(d->hdc,&r,panelBrush);
                return original|CDRF_NOTIFYITEMDRAW;
            }
            if(stage==CDDS_ITEMPREPAINT && d->dwItemSpec==TBCD_CHANNEL && fieldBrush) {
                FillRect(d->hdc,&d->rc,fieldBrush); ++sliderPaints;
                return original|CDRF_SKIPDEFAULT;
            }
            return original;
        }
    }
    if(useColors && toolbarTheme && msg==WM_NOTIFY && l) {
        auto* header=reinterpret_cast<NMHDR*>(l);
        if(header->code==NM_CUSTOMDRAW && GetPropW(header->hwndFrom,toolbarMarker)) {
            auto* d=reinterpret_cast<NMTBCUSTOMDRAW*>(l);
            auto original=DefSubclassProc(hwnd,msg,w,l);
            if(original&CDRF_SKIPDEFAULT) { ++toolbarSkip; return original; }
            if(!d->nmcd.hdc || !panelBrush || !fieldBrush) return original;
            if(d->nmcd.dwDrawStage==CDDS_PREPAINT) {
                ++toolbarPre;
                RECT r{}; int saved=SaveDC(d->nmcd.hdc);
                if(saved) {
                    GetClientRect(header->hwndFrom,&r);
                    ExcludeChildren(header->hwndFrom,d->nmcd.hdc);
                    FillRect(d->nmcd.hdc,&r,panelBrush);
                    RestoreDC(d->nmcd.hdc,saved);
                }
                return original|CDRF_NOTIFYITEMDRAW|(toolbarNativePaint && (toolbarIconPalette || toolbarTail || toolbarGapFill) ? CDRF_NOTIFYPOSTPAINT : 0);
            }
            if(d->nmcd.dwDrawStage==CDDS_POSTPAINT && toolbarNativePaint && (toolbarIconPalette || toolbarTail || toolbarGapFill)) {
                ++toolbarPost;
                FinishToolbarPaint(header->hwndFrom,d->nmcd.hdc);
                return original;
            }
            if(d->nmcd.dwDrawStage==CDDS_ITEMPREPAINT) {
                ++toolbarItem;
                d->clrText=foreground; d->clrBtnFace=panel; d->clrBtnHighlight=field;
                if(toolbarNativePaint) {
                    const UINT state=d->nmcd.uItemState;
                    const bool active=(state&(CDIS_HOT|CDIS_SELECTED|CDIS_CHECKED))!=0;
                    const int saved=SaveDC(d->nmcd.hdc);
                    if(!saved) return original;
                    ExcludeChildren(header->hwndFrom,d->nmcd.hdc);
                    FillRect(d->nmcd.hdc,&d->nmcd.rc,active?fieldBrush:panelBrush);
                    if(active) {
                        SetDCBrushColor(d->nmcd.hdc,RGB(100,130,165));
                        FrameRect(d->nmcd.hdc,&d->nmcd.rc,reinterpret_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
                    }
                    RestoreDC(d->nmcd.hdc,saved);
                    d->clrText=(state&CDIS_DISABLED)?RGB(155,155,155):foreground;
                    d->clrHighlightHotTrack=field; d->nStringBkMode=TRANSPARENT;
                    return original|TBCDRF_NOBACKGROUND|TBCDRF_NOEDGES|TBCDRF_USECDCOLORS;
                }
                if(!(d->nmcd.uItemState&(CDIS_HOT|CDIS_SELECTED|CDIS_CHECKED))) return original|TBCDRF_NOBACKGROUND;
            }
            return original;
        }
    }
    if (useColors && assetDraw && msg == WM_NOTIFY && l) {
        auto* header=reinterpret_cast<NMHDR*>(l);
        if (header->code == NM_CUSTOMDRAW && AssetList(header->hwndFrom)) {
            auto* draw=reinterpret_cast<NMLVCUSTOMDRAW*>(l);
            LRESULT original=DefSubclassProc(hwnd,msg,w,l);
            if (original & CDRF_SKIPDEFAULT) return original;
            if (draw->nmcd.dwDrawStage==CDDS_PREPAINT) return original | CDRF_NOTIFYITEMDRAW | (assetPalette ? CDRF_NOTIFYPOSTPAINT : 0);
            if (draw->nmcd.dwDrawStage==CDDS_POSTPAINT && assetPalette && !assetPrinting && draw->nmcd.hdc) {
                ++stats.assetNotify;
                RECT area{}, client{}; GetClientRect(header->hwndFrom,&client);
                if(GetClipBox(draw->nmcd.hdc,&area)!=ERROR && IntersectRect(&area,&area,&client)) {
                    try { RecolorSurface(header->hwndFrom,draw->nmcd.hdc,area,Surface::Asset); } catch(...) {}
                }
                return original;
            }
            if ((draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT || draw->nmcd.dwDrawStage == (CDDS_ITEMPREPAINT | CDDS_SUBITEM)) &&
                !(draw->nmcd.uItemState & (CDIS_SELECTED | CDIS_HOT))) {
                draw->clrText=foreground; draw->clrTextBk=panel;
                return original | CDRF_NEWFONT;
            }
            return original;
        }
    }
    if (paintPanels && msg == WM_ERASEBKGND && panelBrush && KnownPanel(hwnd) && w) {
        RECT rect{};
        if (GetClientRect(hwnd, &rect)) {
            HDC dc=reinterpret_cast<HDC>(w);
            int saved=SaveDC(dc);
            if (!saved) return DefSubclassProc(hwnd,msg,w,l);
            ExcludeChildren(hwnd,dc);
            FillRect(dc,&rect,panelBrush);
            RestoreDC(dc,saved);
            return 1;
        }
    }
    if (useColors && (msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORLISTBOX || msg == WM_CTLCOLORBTN)) {
        const HWND child = reinterpret_cast<HWND>(l);
        if(sliderChrome && GetPropW(child,sliderMarker) && panelBrush) {
            SetBkColor(reinterpret_cast<HDC>(w),panel); SetTextColor(reinterpret_cast<HDC>(w),foreground);
            return reinterpret_cast<LRESULT>(panelBrush);
        }
        if(previewToggle && GetPropW(child,previewToggleMarker) && panelBrush) {
            SetBkColor(reinterpret_cast<HDC>(w),panel); SetTextColor(reinterpret_cast<HDC>(w),foreground);
            return reinterpret_cast<LRESULT>(panelBrush);
        }
        const auto cls = common::Class(child);
        const bool edit = common::Equals(cls.c_str(), L"Edit");
        const bool list = common::Equals(cls.c_str(), L"ListBox") || common::Equals(cls.c_str(), L"ComboLBox");
        const bool label = common::Equals(cls.c_str(), L"Static") && IsTextStatic(child);
        if (cls == L"Button" && ToggleKind(ButtonKind(child)) && !InMapOptions(child)) {
            // Preserve a readable classic light fallback outside the targeted dark options panel.
            SetTextColor(reinterpret_cast<HDC>(w),GetSysColor(COLOR_BTNTEXT));
            SetBkColor(reinterpret_cast<HDC>(w),GetSysColor(COLOR_BTNFACE));
            return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
        }
        if ((edit || list || label) && panelBrush && fieldBrush) {
            HDC dc = reinterpret_cast<HDC>(w);
            // Labels on unknown/light parents retain their original drawing.
            if (label && !(paintPanels && KnownPanel(hwnd)) && common::Class(hwnd) != L"#32770" && !(toolbarTheme && TargetToolbar(hwnd)))
                return DefSubclassProc(hwnd,msg,w,l);
            SetTextColor(dc, IsWindowEnabled(child) ? foreground : RGB(155,155,155));
            SetBkColor(dc, label ? panel : field);
            return reinterpret_cast<LRESULT>(label ? panelBrush : fieldBrush);
        }
    }
    // Only the native dialog class, never arbitrary SCS or viewport backgrounds.
    if (useColors && msg == WM_CTLCOLORDLG && panelBrush && common::Class(hwnd) == L"#32770") {
        SetTextColor(reinterpret_cast<HDC>(w), foreground);
        SetBkColor(reinterpret_cast<HDC>(w), panel);
        return reinterpret_cast<LRESULT>(panelBrush);
    }
    return DefSubclassProc(hwnd,msg,w,l);
}
bool OwnThread(HWND hwnd) {
    DWORD pid = 0;
    DWORD tid = GetWindowThreadProcessId(hwnd,&pid);
    return pid == GetCurrentProcessId() && tid == GetCurrentThreadId();
}

// Optional source-color experiment: modify only direct named imports of the host EXE,
// only while the identified Information HWND is painting. No bitmap conversion,
// brush-cache mutation, undocumented function offsets or other modules are patched.
thread_local HWND infoPaintWindow=nullptr;
HBRUSH infoGroupBrush=nullptr;
COLORREF infoGroupColor=RGB(54,54,54);
bool GrayColor(COLORREF c) { return (c&0xff000000u)==0 && GetRValue(c)==GetGValue(c) && GetGValue(c)==GetBValue(c); }
COLORREF InfoBackground(COLORREF c) {
    if(!GrayColor(c) || GetRValue(c)<170) return c;
    return GetRValue(c)<205 ? infoGroupColor : panel;
}
COLORREF InfoForeground(COLORREF c) {
    if(!GrayColor(c) || GetRValue(c)>125) return c;
    return GetRValue(c)<55 ? foreground : RGB(170,170,170);
}
bool InfoDC(HDC dc) {
    if(!infoPaintWindow || !dc) return false;
    // wxWidgets often uses a compatible memory DC. Other window DCs must not be modified.
    HWND owner=WindowFromDC(dc);
    return owner==infoPaintWindow || (!owner && GetObjectType(dc)==OBJ_MEMDC);
}
struct TextColors {
    HDC dc; int saved=0;
    explicit TextColors(HDC h):dc(h) {
        if(!InfoDC(h)) return;
        COLORREF oldFg=GetTextColor(h),oldBg=GetBkColor(h);
        COLORREF fg=InfoForeground(oldFg),bg=InfoBackground(oldBg);
        if(fg==oldFg && bg==oldBg) return;
        saved=SaveDC(h); if(!saved) return;
        SetTextColor(h,fg); SetBkColor(h,bg); ++infoGdiCalls;
    }
    ~TextColors(){if(saved) RestoreDC(dc,saved);}
};
HBRUSH MappedBrush(HBRUSH brush) {
    if(!brush) return brush;
    LOGBRUSH lb{};
    // FillRect accepts a system color index + 1 in place of a brush handle.
    if(reinterpret_cast<ULONG_PTR>(brush)<=COLOR_MENUBAR+1) {
        lb.lbStyle=BS_SOLID; lb.lbColor=GetSysColor(static_cast<int>(reinterpret_cast<ULONG_PTR>(brush))-1);
    } else if(GetObjectW(brush,sizeof(lb),&lb)!=sizeof(lb)) return brush;
    if(lb.lbStyle!=BS_SOLID) return brush;
    COLORREF mapped=InfoBackground(lb.lbColor);
    if(mapped==lb.lbColor) return brush;
    HBRUSH replacement=mapped==panel?panelBrush:infoGroupBrush;
    if(!replacement) return brush;
    ++infoGdiCalls; return replacement;
}
// Source-level replacement for wxWidgets' solid background fill. Only the
// exact main toolbar window DC qualifies; never a memory DC, child, asset,
// viewport or unrelated paint on this thread. Do not mutate the original brush.
HBRUSH ToolbarWxBrush(HDC dc,HBRUSH brush) {
    if(!toolbarWxBackground || !toolbarWxPaintWindow || !dc || !brush || !panelBrush ||
       WindowFromDC(dc)!=toolbarWxPaintWindow) return brush;
    ++toolbarWxBrushCalls;
    LOGBRUSH lb{};
    const auto value=reinterpret_cast<ULONG_PTR>(brush);
    if(value>0 && value<=COLOR_MENUBAR+1) {
        lb.lbStyle=BS_SOLID; lb.lbColor=GetSysColor(static_cast<int>(value)-1);
    } else if(GetObjectW(brush,sizeof(lb),&lb)!=sizeof(lb)) return brush;
    if(lb.lbStyle!=BS_SOLID || !GrayColor(lb.lbColor) || GetRValue(lb.lbColor)<170) return brush;
    ++toolbarWxBrushMapped; return panelBrush;
}
int WINAPI InfoFillRect(HDC dc,const RECT* r,HBRUSH brush) {
    HBRUSH mapped=ToolbarWxBrush(dc,brush);
    if(mapped==brush && InfoDC(dc)) mapped=MappedBrush(brush);
    return FillRect(dc,r,mapped);
}
BOOL WINAPI InfoRectangle(HDC dc,int a,int b,int c,int d) {
    if(!InfoDC(dc)) return Rectangle(dc,a,b,c,d);
    HBRUSH old=reinterpret_cast<HBRUSH>(GetCurrentObject(dc,OBJ_BRUSH));
    HBRUSH mapped=MappedBrush(old); int saved=0;
    if(mapped!=old && (saved=SaveDC(dc))) SelectObject(dc,mapped);
    BOOL result=Rectangle(dc,a,b,c,d); if(saved) RestoreDC(dc,saved); return result;
}
BOOL WINAPI InfoPatBlt(HDC dc,int x,int y,int w,int h,DWORD rop) {
    if(!InfoDC(dc) || rop!=PATCOPY) return PatBlt(dc,x,y,w,h,rop);
    HBRUSH old=reinterpret_cast<HBRUSH>(GetCurrentObject(dc,OBJ_BRUSH));
    HBRUSH mapped=MappedBrush(old); int saved=0;
    if(mapped!=old && (saved=SaveDC(dc))) SelectObject(dc,mapped);
    BOOL result=PatBlt(dc,x,y,w,h,rop); if(saved) RestoreDC(dc,saved); return result;
}
BOOL WINAPI InfoTextOutW(HDC dc,int x,int y,LPCWSTR text,int n) {TextColors scope(dc);return TextOutW(dc,x,y,text,n);}
BOOL WINAPI InfoExtTextOutW(HDC dc,int x,int y,UINT options,const RECT* r,LPCWSTR text,UINT n,const INT* dx) {TextColors scope(dc);return ExtTextOutW(dc,x,y,options,r,text,n,dx);}
int WINAPI InfoDrawTextW(HDC dc,LPCWSTR text,int n,LPRECT r,UINT format) {TextColors scope(dc);return DrawTextW(dc,text,n,r,format);}
// Final-buffer experiment: inspect only a source memory DC already being copied
// into the report-identified property grid. Never capture the screen, request a
// new paint, or alter the source bitmap. One original transfer, from scratch.
int InfoTone(int v) {
    const int base=GetGValue(panel), fg=GetGValue(foreground);
    // Screenshot palette: rows ~220, headings ~198, text near black.
    if(v>=220) return base; // keep all bright page surfaces dark
    if(v>=198) return base+(220-v)*22/22;
    return base+22+(198-v)*(fg-base-22)/198;
}
BOOL WINAPI InfoBitBlt(HDC dest,int x,int y,int width,int height,HDC source,int sx,int sy,DWORD rop) {
    if(!infoBlit || !dest || !source) return BitBlt(dest,x,y,width,height,source,sx,sy,rop);
    const DWORD lastError=GetLastError();
    HWND owner=WindowFromDC(dest);
    if(!owner || !GetPropW(owner,infoMarker) || GetWindowThreadProcessId(owner,nullptr)!=GetCurrentThreadId()) {
        SetLastError(lastError); return BitBlt(dest,x,y,width,height,source,sx,sy,rop);
    }
    ++infoBlitSeen;
    auto fallback=[&]() { ++infoBlitFallback; SetLastError(lastError); return BitBlt(dest,x,y,width,height,source,sx,sy,rop); };
    if(rop!=SRCCOPY || width<80 || height<12 || static_cast<long long>(width)*height>2000000 ||
       GetObjectType(source)!=OBJ_MEMDC || GetMapMode(dest)!=MM_TEXT || GetMapMode(source)!=MM_TEXT ||
       GetGraphicsMode(dest)!=GM_COMPATIBLE || GetGraphicsMode(source)!=GM_COMPATIBLE) return fallback();
    // Require a genuine light property-grid buffer, not tiny bitmap icons or an already-dark frame.
    PaintDib scratch(dest,width,height);
    if(!scratch.pixels || !BitBlt(scratch.dc,0,0,width,height,source,sx,sy,SRCCOPY)) return fallback();
    if(!GdiFlush()) return fallback();
    const size_t count=static_cast<size_t>(width)*height;
    size_t sampled=0,light=0;
    for(size_t i=0;i<count;i+=4) { ++sampled; if(Neutral(scratch.pixels[i],10) && Level(scratch.pixels[i])>=190) ++light; }
    if(light*3<sampled) return fallback();
    for(size_t i=0;i<count;++i) {
        auto& p=scratch.pixels[i];
        // Convert near-gray UI pixels using luminance rather than separate RGB channels.
        // Preserve strongly colored UI elements such as the blue checkbox.
        if(!Neutral(p,65)) continue;
        int lum=(54*static_cast<int>((p>>16)&255)+183*Level(p)+19*static_cast<int>(p&255))/256;
        p=Gray(InfoTone(lum));
    }
    SetLastError(lastError);
    const BOOL result=BitBlt(dest,x,y,width,height,scratch.dc,0,0,SRCCOPY);
    if(result) { ++infoBlitMapped; return result; }
    return fallback();
}
// Check both import name and current resolved address; do not overwrite another hook.
void InstallInfoImports() {
    struct Entry {const char* name; FARPROC replacement; const wchar_t* dll;};
    const Entry entries[]={
        {"FillRect",reinterpret_cast<FARPROC>(InfoFillRect),L"user32.dll"},
        {"Rectangle",reinterpret_cast<FARPROC>(InfoRectangle),L"gdi32.dll"},
        {"PatBlt",reinterpret_cast<FARPROC>(InfoPatBlt),L"gdi32.dll"},
        {"TextOutW",reinterpret_cast<FARPROC>(InfoTextOutW),L"gdi32.dll"},
        {"ExtTextOutW",reinterpret_cast<FARPROC>(InfoExtTextOutW),L"gdi32.dll"},
        {"DrawTextW",reinterpret_cast<FARPROC>(InfoDrawTextW),L"user32.dll"},
        {"BitBlt",reinterpret_cast<FARPROC>(InfoBitBlt),L"gdi32.dll"}};
    auto* base=reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr)); if(!base) return;
    const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<0 || dos->e_lfanew>0x100000) return;
    const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC || nt->OptionalHeader.NumberOfRvaAndSizes<=IMAGE_DIRECTORY_ENTRY_IMPORT) return;
    size_t size=nt->OptionalHeader.SizeOfImage;
    auto valid=[&](size_t offset,size_t n){return offset<size && n<=size-offset;};
    auto dir=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if(!dir.VirtualAddress || !valid(dir.VirtualAddress,dir.Size)) return;
    if(infoGdi) { infoGroupColor=RGB(54,54,54); infoGroupBrush=CreateSolidBrush(infoGroupColor); }
    // The toolbar uses the already-owned panelBrush, not the Information brush.
    for(size_t off=dir.VirtualAddress; off+sizeof(IMAGE_IMPORT_DESCRIPTOR)<=static_cast<size_t>(dir.VirtualAddress)+dir.Size; off+=sizeof(IMAGE_IMPORT_DESCRIPTOR)) {
        const auto* desc=reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base+off);
        if(!desc->Name) break;
        if(!desc->OriginalFirstThunk || !desc->FirstThunk) continue;
        for(size_t index=0;index<65536;++index) {
            size_t nameOff=static_cast<size_t>(desc->OriginalFirstThunk)+index*sizeof(IMAGE_THUNK_DATA64), slotOff=static_cast<size_t>(desc->FirstThunk)+index*sizeof(IMAGE_THUNK_DATA64);
            if(!valid(nameOff,sizeof(IMAGE_THUNK_DATA64))||!valid(slotOff,sizeof(IMAGE_THUNK_DATA64))) break;
            auto value=reinterpret_cast<const IMAGE_THUNK_DATA64*>(base+nameOff)->u1.AddressOfData;
            if(!value) break;
            if(IMAGE_SNAP_BY_ORDINAL64(value)||!valid(static_cast<size_t>(value),sizeof(WORD)+1)) continue;
            const char* name=reinterpret_cast<const char*>(base+value+sizeof(WORD));
            size_t remain=size-static_cast<size_t>(value)-sizeof(WORD);
            if(!std::memchr(name,0,std::min<size_t>(remain,128))) continue;
            for(const auto& e:entries) if(std::strcmp(name,e.name)==0) {
                const bool finalBlit=std::strcmp(e.name,"BitBlt")==0;
                const bool toolbarFill=toolbarWxBackground && std::strcmp(e.name,"FillRect")==0;
                if(finalBlit ? !infoBlit : (!infoGdi && !toolbarFill)) continue;
                HMODULE module=GetModuleHandleW(e.dll); FARPROC original=module?GetProcAddress(module,e.name):nullptr;
                auto* slot=reinterpret_cast<PVOID volatile*>(base+slotOff);
                if(!original || *slot!=reinterpret_cast<PVOID>(original)) continue;
                DWORD old=0; if(!VirtualProtect(base+slotOff,sizeof(PVOID),PAGE_READWRITE,&old)) continue;
                if(InterlockedCompareExchangePointer(slot,reinterpret_cast<PVOID>(e.replacement),reinterpret_cast<PVOID>(original))==reinterpret_cast<PVOID>(original)) {
                    if(finalBlit) ++infoBlitSlots;
                    else { if(infoGdi) ++infoGdiSlots; if(toolbarFill) ++toolbarWxImportSlots; }
                }
                DWORD ignored=0; VirtualProtect(base+slotOff,sizeof(PVOID),old,&ignored);
            }
        }
    }
}
LRESULT CALLBACK InfoSourceProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if(msg==WM_NCDESTROY){RemoveWindowSubclass(hwnd,InfoSourceProc,id);return DefSubclassProc(hwnd,msg,w,l);}
    if(msg!=WM_PAINT && msg!=WM_ERASEBKGND && msg!=WM_PRINTCLIENT) return DefSubclassProc(hwnd,msg,w,l);
    struct Scope {HWND previous; Scope(HWND h):previous(infoPaintWindow){infoPaintWindow=h;} ~Scope(){infoPaintWindow=previous;}} scope(hwnd);
    ++infoGdiPaints; return DefSubclassProc(hwnd,msg,w,l);
}

// Request a native visual style once per known scrollbar host. Never draw
// over a scrollbar or modify its geometry, state, range, or input messages.
// This class name is a best-effort Windows theme implementation detail.
// Success of SetWindowTheme does NOT guarantee a dark nonclient scrollbar.

// Native nonclient scrollbar experiment. The common-controls theme selection
// is redirected only for the marked Content Browser asset list HWNDs. No
// drawing, new subclass, input interception or scrollbar geometry changes.
// OpenNcThemeData ordinal 49 is undocumented; fail closed if absent or if the
// import is unresolved, already hooked, or not in the expected system DLL.
constexpr wchar_t browserScrollMarker[]=L"ETS2DarkMode.v0830.BrowserScrollTarget";
constexpr wchar_t browserLookupMarker[]=L"ETS2DarkMode.v0830.BrowserScrollLookup";
using OpenNcThemeFn=HTHEME (WINAPI*)(HWND,LPCWSTR);
OpenNcThemeFn originalOpenNcTheme=nullptr;
DWORD browserScrollThread=0;
HTHEME WINAPI BrowserOpenNcTheme(HWND hwnd,LPCWSTR classList) {
    // The pinned theme DLL outlives the replacement import. Other threads and
    // all unmarked windows immediately retain their original theme lookup.
    if(GetCurrentThreadId()==browserScrollThread && hwnd && classList &&
       GetPropW(hwnd,browserScrollMarker) && _wcsicmp(classList,L"ScrollBar")==0) {
        ++browserScrollRequests;
        HIGHCONTRASTW hc{}; hc.cbSize=sizeof(hc);
        if(SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0) && !(hc.dwFlags&HCF_HIGHCONTRASTON)) {
            // Native Windows rendering continues to own all states and animations.
            if(HTHEME theme=originalOpenNcTheme(nullptr,L"Explorer::ScrollBar")) {
                ++browserScrollRedirected;
                SetPropW(hwnd,browserLookupMarker,reinterpret_cast<HANDLE>(1));
                return theme;
            }
        }
        ++browserScrollFallback;
    }
    return originalOpenNcTheme(hwnd,classList);
}
bool InstallBrowserScrollRedirect(HWND hwnd) {
    if(browserScrollSlots) return true;
    ++browserScrollProbeAttempts;
    HMODULE ux=GetModuleHandleW(L"uxtheme.dll");
    if(!ux || !allowWindow || !Windows11OrLater()) return false;
    if(!originalOpenNcTheme) {
        originalOpenNcTheme=reinterpret_cast<OpenNcThemeFn>(GetProcAddress(ux,MAKEINTRESOURCEA(49)));
        if(!originalOpenNcTheme) return false;
        browserScrollThread=GetCurrentThreadId();
    }
    HMODULE module=reinterpret_cast<HMODULE>(GetClassLongPtrW(hwnd,GCLP_HMODULE));
    if(!module) return false;
    wchar_t path[32768]{};
    if(!GetModuleFileNameW(module,path,32768)) return false;
    const wchar_t* name=wcsrchr(path,L'\\');
    if(!name || !common::Equals(name+1,L"comctl32.dll")) return false;
    auto* base=reinterpret_cast<BYTE*>(module);
    const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<0 || dos->e_lfanew>0x100000) return false;
    const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(base+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
       nt->OptionalHeader.NumberOfRvaAndSizes<=IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT) return false;
    const size_t size=nt->OptionalHeader.SizeOfImage;
    auto valid=[&](size_t offset,size_t bytes){return offset<size && bytes<=size-offset;};
    // RVA-based delay import descriptor (eight 32-bit fields, PE format).
    struct DelayDesc {DWORD attrs,name,module,iat,intTable,bound,unload,stamp;};
    static_assert(sizeof(DelayDesc)==32,"PE delay import layout");
    const auto dir=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_DELAY_IMPORT];
    if(!dir.VirtualAddress || !valid(dir.VirtualAddress,dir.Size)) return false;
    for(size_t off=dir.VirtualAddress; off+sizeof(DelayDesc)<=static_cast<size_t>(dir.VirtualAddress)+dir.Size; off+=sizeof(DelayDesc)) {
        const auto* desc=reinterpret_cast<const DelayDesc*>(base+off);
        if(!desc->name) break;
        if(desc->attrs!=1 || !desc->iat || !desc->intTable || !valid(desc->name,1)) continue;
        const char* dll=reinterpret_cast<const char*>(base+desc->name);
        if(!std::memchr(dll,0,std::min<size_t>(size-desc->name,128)) || _stricmp(dll,"uxtheme.dll")!=0) continue;
        for(size_t i=0;i<65536;++i) {
            const size_t nameOff=static_cast<size_t>(desc->intTable)+i*sizeof(IMAGE_THUNK_DATA64);
            const size_t slotOff=static_cast<size_t>(desc->iat)+i*sizeof(IMAGE_THUNK_DATA64);
            if(!valid(nameOff,sizeof(IMAGE_THUNK_DATA64)) || !valid(slotOff,sizeof(IMAGE_THUNK_DATA64))) break;
            const auto v=reinterpret_cast<const IMAGE_THUNK_DATA64*>(base+nameOff)->u1.Ordinal;
            if(!v) break;
            if(!IMAGE_SNAP_BY_ORDINAL64(v) || IMAGE_ORDINAL64(v)!=49) continue;
            auto* slot=reinterpret_cast<PVOID volatile*>(base+slotOff);
            const auto expected=reinterpret_cast<PVOID>(originalOpenNcTheme);
            if(*slot!=expected) { ++browserScrollUnresolved; continue; }
            DWORD old=0;
            if(!VirtualProtect(base+slotOff,sizeof(PVOID),PAGE_READWRITE,&old)) continue;
            const auto prior=InterlockedCompareExchangePointer(slot,reinterpret_cast<PVOID>(BrowserOpenNcTheme),expected);
            DWORD ignored=0; VirtualProtect(base+slotOff,sizeof(PVOID),old,&ignored);
            if(prior==expected) { ++browserScrollSlots; return true; }
            ++browserScrollUnresolved;
        }
    }
    return false;
}

void RequestNativeScrollbarTheme(HWND hwnd) {
    HIGHCONTRASTW hc{}; hc.cbSize=sizeof(hc);
    if (!allowWindow || !SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0) ||
        (hc.dwFlags&HCF_HIGHCONTRASTON)) { ++scrollNativeSkipped; return; }
    ++scrollNativeAttempts;
    if (!allowWindow(hwnd,true)) { ++scrollNativeFailures; return; }
    const HRESULT hr=SetWindowTheme(hwnd,L"DarkMode_Explorer",nullptr);
    if (SUCCEEDED(hr)) ++scrollNativeSuccess; else ++scrollNativeFailures;
    // SetWindowTheme itself sends WM_THEMECHANGED. No forced paint or timer.
    // The SCS native color scheme and thumbnail imagery are not rewritten.
}

// Request a native theme-handle refresh for the marked asset list only.
// A second request is allowed on the next existing launcher pulse if no
// successful lookup was observed. Never hide a scrollbar or modify its range.
// No new timer, paint hook, category/selection changes or input simulation.
constexpr wchar_t browserRefreshMarker[]=L"ETS2DarkMode.v0830.BrowserScrollRefreshStage";
BOOL CALLBACK RefreshBrowserScrollChild(HWND hwnd, LPARAM) {
    if(!GetPropW(hwnd,browserScrollMarker) || !OwnThread(hwnd) || !IsWindowVisible(hwnd) ||
       !(GetWindowLongPtrW(hwnd,GWL_STYLE)&WS_VSCROLL)) return TRUE;
    const auto phase=reinterpret_cast<ULONG_PTR>(GetPropW(hwnd,browserRefreshMarker));
    if(phase>=2) return TRUE;
    if(!browserScrollSlots) { ++browserRefreshNoSlot; return TRUE; }
    HIGHCONTRASTW hc{}; hc.cbSize=sizeof(hc);
    if(!SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0) ||
       (hc.dwFlags&HCF_HIGHCONTRASTON)) return TRUE;
    if(phase==1 && GetPropW(hwnd,browserLookupMarker)) {
        if(SetPropW(hwnd,browserRefreshMarker,reinterpret_cast<HANDLE>(2))) ++browserRefreshLookupLater;
        return TRUE;
    }
    SCROLLBARINFO bar{}; bar.cbSize=sizeof(bar);
    if(!GetScrollBarInfo(hwnd,OBJID_VSCROLL,&bar) ||
       (bar.rgstate[0]&(STATE_SYSTEM_INVISIBLE|STATE_SYSTEM_OFFSCREEN|STATE_SYSTEM_UNAVAILABLE)) ||
       bar.rcScrollBar.right<=bar.rcScrollBar.left || bar.rcScrollBar.bottom<=bar.rcScrollBar.top) return TRUE;
    SCROLLINFO before{}; before.cbSize=sizeof(before); before.fMask=SIF_RANGE|SIF_PAGE|SIF_POS;
    if(!GetScrollInfo(hwnd,SB_VERT,&before) || before.nMax<=before.nMin ||
       static_cast<long long>(before.nMax)-before.nMin+1<=static_cast<long long>(before.nPage)) return TRUE;
    GUITHREADINFO gui{}; gui.cbSize=sizeof(gui);
    if(!GetGUIThreadInfo(GetCurrentThreadId(),&gui) || gui.hwndCapture ||
       (gui.flags&(GUI_INMENUMODE|GUI_INMOVESIZE|GUI_SYSTEMMENUMODE|GUI_POPUPMENUMODE))) {
        ++browserRefreshDeferred; return TRUE;
    }
    for(DWORD state:bar.rgstate) if(state&STATE_SYSTEM_PRESSED) {
        ++browserRefreshDeferred; return TRUE;
    }
    // Set state before synchronous messages. Ignore a lookup that happened
    // before this request, and observe only this HWND's subsequent lookups.
    if(!SetPropW(hwnd,browserRefreshMarker,reinterpret_cast<HANDLE>(phase+1))) return TRUE;
    RemovePropW(hwnd,browserLookupMarker);
    ++browserRefreshAttempts;
    if(phase==1) ++browserRefreshRetries;
    SendMessageW(hwnd,WM_THEMECHANGED,0,0);
    if(!IsWindow(hwnd) || !GetPropW(hwnd,browserScrollMarker) ||
       !GetPropW(hwnd,browserRefreshMarker)) return TRUE;
    // Normal nonclient invalidation only: do not draw, force a frame change,
    // or alter window geometry. Native paint may reopen the theme later.
    if(!RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_FRAME)) ++browserRefreshFrameFailed;
    if(GetPropW(hwnd,browserLookupMarker)) {
        ++browserRefreshLookupDuring;
        SetPropW(hwnd,browserRefreshMarker,reinterpret_cast<HANDLE>(2));
    } else if(phase==1) ++browserRefreshNoLookup;
    SCROLLINFO after{}; after.cbSize=sizeof(after); after.fMask=before.fMask;
    if(!GetScrollInfo(hwnd,SB_VERT,&after) || after.nMin!=before.nMin ||
       after.nMax!=before.nMax || after.nPage!=before.nPage || after.nPos!=before.nPos)
        ++browserRefreshStateChanged;
    return TRUE;
}
BOOL CALLBACK RefreshBrowserScrollRoot(HWND hwnd, LPARAM) {
    if(OwnThread(hwnd) && IsWindowVisible(hwnd) && BrowserRoot(hwnd))
        EnumChildWindows(hwnd,RefreshBrowserScrollChild,0);
    return TRUE;
}

// Narrow polish pass. Never target main toolbar, coordinate bar, Find, asset list,
// preview, or the map rendering canvas. Native scrollbar state and input are untouched.
constexpr wchar_t polishScrollMarker[]=L"ETS2DarkMode.v0830.PolishScrollAxes";
constexpr UINT_PTR polishFrameId=subclassId+40;
constexpr UINT_PTR polishClientId=subclassId+41;
constexpr UINT_PTR polishScrollId=subclassId+42;
bool VisibleBar(HWND hwnd,LONG object,RECT* rect=nullptr) {
    SCROLLBARINFO bar{}; bar.cbSize=sizeof(bar);
    if(!GetScrollBarInfo(hwnd,object,&bar) ||
       (bar.rgstate[0]&(STATE_SYSTEM_INVISIBLE|STATE_SYSTEM_OFFSCREEN)) ||
       bar.rcScrollBar.right<=bar.rcScrollBar.left || bar.rcScrollBar.bottom<=bar.rcScrollBar.top) return false;
    if(rect) *rect=bar.rcScrollBar;
    return true;
}
void RequestPolishScrollbar(HWND hwnd,bool info,bool standalone,bool force=false) {
    if(!polishScrollbars || !nativeWxScrollbarTheme || !allowWindow || !IsWindowVisible(hwnd)) return;
    const LONG_PTR style=GetWindowLongPtrW(hwnd,GWL_STYLE);
    const bool v=standalone ? ((style&SBS_VERT)!=0 && VisibleBar(hwnd,OBJID_CLIENT)) : ((style&WS_VSCROLL)!=0 && VisibleBar(hwnd,OBJID_VSCROLL));
    const bool h=standalone ? ((style&SBS_VERT)==0 && VisibleBar(hwnd,OBJID_CLIENT)) : ((style&WS_HSCROLL)!=0 && VisibleBar(hwnd,OBJID_HSCROLL));
    if(info) { polishInfoV+=v; polishInfoH+=h; } else { polishMapV+=v; polishMapH+=h; }
    const ULONG_PTR axes=(v?1u:0u)|(h?2u:0u);
    const auto old=reinterpret_cast<ULONG_PTR>(GetPropW(hwnd,polishScrollMarker));
    if(!axes) { if(old) RemovePropW(hwnd,polishScrollMarker); return; }
    if(!force && old==axes) return;
    HIGHCONTRASTW hc{}; hc.cbSize=sizeof(hc);
    GUITHREADINFO gui{}; gui.cbSize=sizeof(gui);
    if(!SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0) || (hc.dwFlags&HCF_HIGHCONTRASTON) ||
       !GetGUIThreadInfo(GetCurrentThreadId(),&gui) || gui.hwndCapture ||
       (gui.flags&(GUI_INMENUMODE|GUI_INMOVESIZE|GUI_SYSTEMMENUMODE|GUI_POPUPMENUMODE))) return;
    if(!SetPropW(hwnd,polishScrollMarker,reinterpret_cast<HANDLE>(axes))) return;
    if(info) ++polishInfoScroll; else ++polishMapScroll;
    if(polishThemeProbe<0) {
        HTHEME t=OpenThemeData(nullptr,L"DarkMode_DarkTheme::ScrollBar");
        polishThemeProbe=t?1:0; if(t) CloseThemeData(t);
    }
    if(!allowWindow(hwnd,true)) { ++polishScrollFailed; return; }
    // wxMSW uses Explorer for ordinary wx windows; newer builds expose a dark theme.
    const wchar_t* name=polishThemeProbe==1?L"DarkMode_DarkTheme":L"Explorer";
    HRESULT hr=SetWindowTheme(hwnd,name,nullptr);
    if(FAILED(hr) && polishThemeProbe==1) hr=SetWindowTheme(hwnd,L"Explorer",nullptr);
    if(FAILED(hr)) { ++polishScrollFailed; return; }
    ++polishScrollAccepted;
    if(!IsWindow(hwnd)) return;
    SendMessageW(hwnd,WM_THEMECHANGED,0,0);
    if(IsWindow(hwnd)) RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_FRAME);
}
// Only actual nonclient border bands (at most four logical pixels), excluding
// both scrollbar rectangles. Never fill the client, titlebar or a canvas.
void PaintPolishFrame(HWND hwnd) {
    if(!panelBrush || !IsWindowVisible(hwnd)) return;
    RECT win{}, client{};
    if(!GetWindowRect(hwnd,&win) || !GetClientRect(hwnd,&client)) return;
    MapWindowPoints(hwnd,HWND_DESKTOP,reinterpret_cast<POINT*>(&client),2);
    const LONG width=win.right-win.left, height=win.bottom-win.top;
    const LONG limit=std::max<LONG>(1,MulDiv(4,static_cast<int>(GetDpiForWindow(hwnd)),96));
    if(width<=0 || height<=0) return;
    RECT bars[2]{}; bool v=VisibleBar(hwnd,OBJID_VSCROLL,&bars[0]), h=VisibleBar(hwnd,OBJID_HSCROLL,&bars[1]);
    // A style-bearing scrollbar with unknown bounds is not safe to paint near.
    const auto style=GetWindowLongPtrW(hwnd,GWL_STYLE);
    if(((style&WS_VSCROLL)&&!v)||((style&WS_HSCROLL)&&!h)) { ++polishFrameSkips; return; }
    HDC dc=GetWindowDC(hwnd); if(!dc) return;
    const int saved=SaveDC(dc); if(!saved) { ReleaseDC(hwnd,dc); return; }
    RECT c=client; OffsetRect(&c,-win.left,-win.top);
    ExcludeClipRect(dc,c.left,c.top,c.right,c.bottom);
    for(int i=0;i<2;++i) if(i==0?v:h) {
        RECT r=bars[i]; OffsetRect(&r,-win.left,-win.top); ExcludeClipRect(dc,r.left,r.top,r.right,r.bottom);
    }
    // Only the thin outer perimeter. The clip excludes the entire client and both bars.
    // A border thicker than the limit is not a decorative line and is left alone.
    RECT edges[]={{0,0,width,std::min(limit,std::max<LONG>(0,c.top))},
                  {0,height-std::min(limit,std::max<LONG>(0,height-c.bottom)),width,height},
                  {0,0,std::min(limit,std::max<LONG>(0,c.left)),height},
                  {width-std::min(limit,std::max<LONG>(0,width-c.right)),0,width,height}};
    bool did=false;
    for(const RECT& r:edges) if(r.right>r.left && r.bottom>r.top) { FillRect(dc,&r,panelBrush); did=true; }
    RestoreDC(dc,saved); ReleaseDC(hwnd,dc);
    if(did) ++polishFramePasses; else ++polishFrameSkips;
}
void PaintMapTopSeam(HWND hwnd) {
    if(!panelBrush || !IsWindowVisible(hwnd)) return;
    RECT client{}, win{};
    if(!GetClientRect(hwnd,&client) || !GetWindowRect(hwnd,&win)) return;
    MapWindowPoints(hwnd,HWND_DESKTOP,reinterpret_cast<POINT*>(&client),2);
    if(client.top<=win.top || client.right<=client.left) return;
    RECT seam{client.left-win.left,client.top-win.top-1,client.right-win.left,client.top-win.top};
    HDC dc=GetWindowDC(hwnd); if(!dc) return;
    if(FillRect(dc,&seam,panelBrush)) ++polishFramePasses;
    ReleaseDC(hwnd,dc);
}
LRESULT CALLBACK PolishFrameProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR role) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(hwnd,PolishFrameProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    const auto result=DefSubclassProc(hwnd,msg,w,l);
    if(IsWindow(hwnd) && (msg==WM_NCPAINT || (role==1 && msg==WM_NCACTIVATE))) {
        if(role==1) PaintMapTopSeam(hwnd); else PaintPolishFrame(hwnd);
    }
    return result;
}
void PaintPolishClientGutters(HWND hwnd) {
    if(!panelBrush || !IsWindowVisible(hwnd)) return;
    RECT client{}; if(!GetClientRect(hwnd,&client) || client.right<=client.left || client.bottom<=client.top) return;
    HDC dc=GetDC(hwnd); if(!dc) return;
    const int saved=SaveDC(dc); if(!saved) { ReleaseDC(hwnd,dc); return; }
    for(HWND child=GetWindow(hwnd,GW_CHILD); child; child=GetWindow(child,GW_HWNDNEXT)) {
        if(!IsWindowVisible(child)) continue;
        RECT rc{}; if(!GetWindowRect(child,&rc)) continue;
        MapWindowPoints(HWND_DESKTOP,hwnd,reinterpret_cast<POINT*>(&rc),2);
        ExcludeClipRect(dc,rc.left,rc.top,rc.right,rc.bottom);
    }
    if(FillRect(dc,&client,panelBrush)) ++polishClientPasses;
    RestoreDC(dc,saved); ReleaseDC(hwnd,dc);
}
LRESULT CALLBACK PolishClientProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(hwnd,PolishClientProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    const auto result=DefSubclassProc(hwnd,msg,w,l);
    if(IsWindow(hwnd) && (msg==WM_PAINT || msg==WM_PRINTCLIENT || msg==WM_SIZE || msg==WM_WINDOWPOSCHANGED))
        PaintPolishClientGutters(hwnd);
    return result;
}
LRESULT CALLBACK PolishScrollProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR role) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(hwnd,PolishScrollProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    const auto result=DefSubclassProc(hwnd,msg,w,l);
    if(!IsWindow(hwnd) || !IsWindowVisible(hwnd)) return result;
    switch(msg) {
        case WM_SHOWWINDOW:
        case WM_SIZE:
        case WM_STYLECHANGED:
        case WM_WINDOWPOSCHANGED:
            ++polishScrollRefreshes;
            RequestPolishScrollbar(hwnd,(role&1u)!=0,(role&2u)!=0,true);
            break;
    }
    return result;
}
bool NeedsPolishClientGutters(HWND hwnd,bool infoRoot) {
    if(common::Class(hwnd)!=L"wxWindowNR") return false;
    if(infoRoot) {
        HWND grid=GetDlgItem(hwnd,456);
        return grid && GetParent(grid)==hwnd;
    }
    HWND map=GetDlgItem(hwnd,1001);
    if(map && GetParent(map)==hwnd) return true;
    if(MapSettingsContainer(hwnd)) return true;
    for(HWND child=GetWindow(hwnd,GW_CHILD); child; child=GetWindow(child,GW_HWNDNEXT))
        if(MapSettingsContainer(child)) return true;
    return false;
}
bool UnderInfo(HWND hwnd) {
    for(HWND p=hwnd;p;p=GetParent(p)) {
        if(GetDlgCtrlID(p)==456 && common::Class(p)==L"wxWindowNR") return true;
        if(!(GetWindowLongPtrW(p,GWL_STYLE)&WS_CHILD)) break;
    }
    return false;
}
bool UnderMapSettings(HWND hwnd) {
    for(HWND p=hwnd;p;p=GetParent(p)) {
        if(MapSettingsContainer(p)) return true;
        if(!(GetWindowLongPtrW(p,GWL_STYLE)&WS_CHILD)) break;
    }
    return false;
}
BOOL CALLBACK PolishChild(HWND hwnd,LPARAM mode) {
    if(!OwnThread(hwnd) || !IsWindowVisible(hwnd)) return TRUE;
    const bool infoRoot=mode==1;
    const auto cls=common::Class(hwnd);
    const bool wx=cls==L"wxWindowNR" || cls==L"wxWindow";
    const bool bar=cls==L"ScrollBar";
    const bool info=infoRoot && UnderInfo(hwnd);
    const bool settings=!infoRoot && UnderMapSettings(hwnd);
    if((wx||bar) && (info||settings)) {
        RequestPolishScrollbar(hwnd,info,bar);
        DWORD_PTR data=0;
        if(!GetWindowSubclass(hwnd,PolishScrollProc,polishScrollId,&data) &&
           SetWindowSubclass(hwnd,PolishScrollProc,polishScrollId,(info?1u:0u)|(bar?2u:0u)))
            ++polishScrollInstalls;
    }
    // Only confirmed information and map settings containers; not rendered map canvas.
    if(polishFrames && wx && (info || settings || (!infoRoot && GetDlgItem(hwnd,1001) && GetParent(GetDlgItem(hwnd,1001))==hwnd))) {
        DWORD_PTR data=0;
        if(!GetWindowSubclass(hwnd,PolishFrameProc,polishFrameId,&data) && SetWindowSubclass(hwnd,PolishFrameProc,polishFrameId,0)) {
            ++polishFrameInstalls; RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_FRAME);
        }
    }
    if(wx && NeedsPolishClientGutters(hwnd,infoRoot)) {
        DWORD_PTR data=0;
        if(!GetWindowSubclass(hwnd,PolishClientProc,polishClientId,&data) && SetWindowSubclass(hwnd,PolishClientProc,polishClientId,0)) {
            ++polishClientInstalls; RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
        }
    }
    return TRUE;
}
// v0.8.30: only the UI map top-level parent and its own native toolbar.
// Derive the sash from actual sibling geometry, not screen coordinates or fixed IDs.
// No capture, hit-testing, cursor, scroll, layout or input changes.
constexpr UINT_PTR uiMapSplitterId=subclassId+43;
struct UiMapPanes { HWND map=nullptr, settings=nullptr, toolbar=nullptr; };
UiMapPanes FindUiMapPanes(HWND root) {
    UiMapPanes panes{};
    for(HWND c=GetWindow(root,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) {
        if(!IsWindowVisible(c)) continue;
        const auto cls=common::Class(c);
        if(cls==L"ToolbarWindow32") { if(panes.toolbar) return {}; panes.toolbar=c; continue; }
        if(cls!=L"wxWindowNR") continue;
        HWND map=GetDlgItem(c,1001);
        if(map && GetParent(map)==c && common::Class(map)==L"wxWindow" && IsWindowVisible(map)) {
            if(panes.map) return {}; panes.map=c;
        }
        for(HWND child=GetWindow(c,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)) {
            if(IsWindowVisible(child) && MapSettingsContainer(child)) {
                if(panes.settings) return {}; panes.settings=c; break;
            }
        }
    }
    return panes;
}
bool UiMapClientRect(HWND root,HWND child,RECT& r) {
    if(!child || !GetWindowRect(child,&r)) return false;
    SetLastError(ERROR_SUCCESS);
    if(!MapWindowPoints(HWND_DESKTOP,root,reinterpret_cast<POINT*>(&r),2) && GetLastError()!=ERROR_SUCCESS) return false;
    return r.right>r.left && r.bottom>r.top;
}
void PaintUiMapSplitter(HWND root) {
    if(!panelBrush || !IsWindowVisible(root) || GetCapture()) return;
    const auto panes=FindUiMapPanes(root);
    RECT a{},b{},client{},gap{};
    if(!UiMapClientRect(root,panes.map,a) || !UiMapClientRect(root,panes.settings,b) || !GetClientRect(root,&client)) { ++uiMapSplitterSkips; return; }
    // The sash is the exposed vertical strip between the two pane windows.
    if(a.left>b.left) std::swap(a,b);
    RECT raw{a.right,std::max(a.top,b.top),b.left,std::min(a.bottom,b.bottom)};
    const UINT dpi=GetDpiForWindow(root);
    const LONG limit=std::max<LONG>(1,MulDiv(12,dpi?static_cast<int>(dpi):96,96));
    if(raw.right<=raw.left || raw.right-raw.left>limit || !IntersectRect(&gap,&raw,&client)) { ++uiMapSplitterSkips; return; }
    HDC dc=GetDCEx(root,nullptr,DCX_CACHE|DCX_CLIPCHILDREN|DCX_CLIPSIBLINGS);
    if(!dc) { ++uiMapSplitterSkips; return; }
    const int saved=SaveDC(dc);
    if(saved) {
        bool ok=true;
        for(HWND c=GetWindow(root,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) {
            if(!IsWindowVisible(c)) continue;
            RECT r{};
            if(!UiMapClientRect(root,c,r) || ExcludeClipRect(dc,r.left,r.top,r.right,r.bottom)==ERROR) { ok=false; break; }
        }
        if(ok && FillRect(dc,&gap,panelBrush)) ++uiMapSplitterPaints; else ++uiMapSplitterSkips;
        RestoreDC(dc,saved);
    }
    ReleaseDC(root,dc);
}
LRESULT CALLBACK UiMapSplitterProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(hwnd,UiMapSplitterProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    const LRESULT result=DefSubclassProc(hwnd,msg,w,l);
    if(IsWindow(hwnd) && (msg==WM_PAINT || msg==WM_SIZE || msg==WM_WINDOWPOSCHANGED || msg==WM_CAPTURECHANGED || msg==WM_LBUTTONUP))
        PaintUiMapSplitter(hwnd);
    return result;
}
// v0.8.30: the exposed parent-client strip BETWEEN the UI map toolbar
// and the two pane hosts. Never draw inside any child window, change styles,
// or change the approved splitter/scrollbar rendering.
constexpr UINT_PTR uiMapSeamId=subclassId+44;
void PaintUiMapHorizontalSeam(HWND root) {
    if(!uiMapHorizontalSeam || !panelBrush || !IsWindowVisible(root) || GetCapture()) return;
    const auto panes=FindUiMapPanes(root);
    RECT toolbar{},a{},b{},client{},gap{};
    if(!UiMapClientRect(root,panes.toolbar,toolbar) || !UiMapClientRect(root,panes.map,a) ||
       !UiMapClientRect(root,panes.settings,b) || !GetClientRect(root,&client)) { ++uiMapSeamSkips; return; }
    const UINT dpi=GetDpiForWindow(root);
    const LONG limit=std::max<LONG>(1,MulDiv(8,dpi?static_cast<int>(dpi):96,96));
    const LONG bottom=std::min(a.top,b.top);
    const LONG height=bottom-toolbar.bottom;
    // Both panes must start at substantially the same height and below the toolbar.
    if(height<=0 || height>limit || std::max(a.top,b.top)-bottom>1) { ++uiMapSeamSkips; return; }
    const RECT raw{toolbar.left,toolbar.bottom,toolbar.right,bottom};
    if(!IntersectRect(&gap,&raw,&client)) { ++uiMapSeamSkips; return; }
    uiMapSeamLastHeight=gap.bottom-gap.top;
    HDC dc=GetDCEx(root,nullptr,DCX_CACHE|DCX_CLIPCHILDREN|DCX_CLIPSIBLINGS);
    if(!dc) { ++uiMapSeamSkips; return; }
    const int saved=SaveDC(dc);
    if(saved) {
        bool ok=true;
        for(HWND c=GetWindow(root,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) {
            if(!IsWindowVisible(c)) continue;
            RECT r{};
            if(!UiMapClientRect(root,c,r) || ExcludeClipRect(dc,r.left,r.top,r.right,r.bottom)==ERROR) { ok=false; break; }
        }
        if(ok && FillRect(dc,&gap,panelBrush)) ++uiMapSeamPaints; else ++uiMapSeamSkips;
        RestoreDC(dc,saved);
    } else ++uiMapSeamSkips;
    ReleaseDC(root,dc);
}
LRESULT CALLBACK UiMapSeamProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(hwnd,UiMapSeamProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    const LRESULT result=DefSubclassProc(hwnd,msg,w,l);
    if(IsWindow(hwnd) && (msg==WM_PAINT || msg==WM_SIZE || msg==WM_WINDOWPOSCHANGED || msg==WM_CAPTURECHANGED || msg==WM_LBUTTONUP))
        PaintUiMapHorizontalSeam(hwnd);
    return result;
}
void InstallUiMapHorizontalSeam(HWND root) {
    if(!uiMapHorizontalSeam) return;
    const auto panes=FindUiMapPanes(root);
    if(!panes.toolbar || !panes.map || !panes.settings) return;
    DWORD_PTR data=0;
    if(!GetWindowSubclass(root,UiMapSeamProc,uiMapSeamId,&data) && SetWindowSubclass(root,UiMapSeamProc,uiMapSeamId,0)) {
        ++uiMapSeamInstalls;
        PaintUiMapHorizontalSeam(root);
    }
}
void InstallUiMapFinalPolish(HWND root) {
    if(!uiMapSplitterPolish && !uiMapDividerPolish) return;
    const auto panes=FindUiMapPanes(root);
    if(!panes.map || !panes.settings) return;
    if(uiMapSplitterPolish) {
        DWORD_PTR data=0;
        if(!GetWindowSubclass(root,UiMapSplitterProc,uiMapSplitterId,&data) && SetWindowSubclass(root,UiMapSplitterProc,uiMapSplitterId,0)) {
            ++uiMapSplitterInstalls;
            RedrawWindow(root,nullptr,nullptr,RDW_INVALIDATE|RDW_NOCHILDREN);
        }
    }
    // CCS_NODIVIDER suppresses the native two-pixel toolbar highlight.
    // Do not resize, move, autosize or recolor the toolbar or any of its buttons.
    if(uiMapDividerPolish && panes.toolbar && OwnThread(panes.toolbar)) {
        const auto style=GetWindowLongPtrW(panes.toolbar,GWL_STYLE);
        if(!(style&CCS_NODIVIDER)) {
            SetLastError(ERROR_SUCCESS);
            const auto prior=SetWindowLongPtrW(panes.toolbar,GWL_STYLE,style|CCS_NODIVIDER);
            if(!prior && GetLastError()!=ERROR_SUCCESS) { ++uiMapDividerFailed; return; }
            ++uiMapDividerApplied;
            if(!SetWindowPos(panes.toolbar,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED)) ++uiMapDividerFailed;
            RedrawWindow(panes.toolbar,nullptr,nullptr,RDW_INVALIDATE|RDW_FRAME);
        }
    }
}
// v0.8.30: Content Browser docking chrome only. wxAUI can draw with a
// client DC during mouse events, without issuing WM_PAINT. Keep the original
// SurfaceProc and all child-control painting intact; repair exposed chrome
// after native dispatch, using current pane geometry, not screen coordinates.
constexpr UINT_PTR browserDockHoverId=subclassId+54;
struct BrowserDockPane { RECT rect{}; bool center=false; };
struct BrowserDockLayout { BrowserDockPane panes[8]{}; int count=0; RECT center{}; bool hasCenter=false; };
BrowserDockLayout FindBrowserDockLayout(HWND root) {
    BrowserDockLayout layout{};
    for(HWND c=GetWindow(root,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) {
        if(!IsWindowVisible(c) || common::Class(c)!=L"wxWindowNR") continue;
        auto direct=[&](int id,const wchar_t* cls) {
            HWND child=GetDlgItem(c,id);
            return child && GetParent(child)==c && IsWindowVisible(child) && common::Class(child)==cls;
        };
        const bool center=direct(407,L"wxWindowNR");
        const bool pane=direct(101,L"ListBox") || direct(201,L"SysTreeView32") ||
            direct(301,L"SysTreeView32") || direct(501,L"wxWindowNR") ||
            direct(456,L"wxWindowNR") || direct(320,L"wxWindowNR") || direct(321,L"wxWindowNR");
        if(!center && !pane) continue;
        RECT r{}; if(!UiMapClientRect(root,c,r) || layout.count>=8) return {};
        if(center) { if(layout.hasCenter) return {}; layout.center=r; layout.hasCenter=true; }
        layout.panes[layout.count++]={r,center};
    }
    return layout;
}
// Skip a proposed region if ANY visible child overlaps it. Never read or
// recolor a scrollbar, thumbnail, preview, information grid or native input.
bool ExposedBrowserDockRect(HWND root,const RECT& r) {
    for(HWND c=GetWindow(root,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) {
        if(!IsWindowVisible(c)) continue;
        RECT child{},overlap{};
        if(!UiMapClientRect(root,c,child) || IntersectRect(&overlap,&r,&child)) return false;
    }
    return true;
}
void FixBrowserDockRegion(HWND root,HDC dc,const RECT& raw,const RECT& client,bool caption) {
    RECT r{};
    if(!IntersectRect(&r,&raw,&client) || !ExposedBrowserDockRect(root,r)) { ++browserDockSkips; return; }
    const int width=r.right-r.left,height=r.bottom-r.top;
    if(width<=0 || height<=0 || static_cast<long long>(width)*height>200000) { ++browserDockSkips; return; }
    PaintDib dib(dc,width,height);
    if(!dib.pixels || !BitBlt(dib.dc,0,0,width,height,dc,r.left,r.top,SRCCOPY)) { ++browserDockSkips; return; }
    GdiFlush();
    const size_t count=static_cast<size_t>(width)*height;
    size_t bright=0;
    for(size_t i=0;i<count;++i) if(Neutral(dib.pixels[i],18) && Level(dib.pixels[i])>=150) ++bright;
    // A light caption has a predominantly light background. Do not invert
    // an already-dark header just because its text/close glyph is light.
    if(caption && bright*2<=count) return;
    if(!caption && !bright) return;
    bool changed=false;
    const int base=GetGValue(panel), fg=GetGValue(foreground);
    for(size_t i=0;i<count;++i) {
        auto& p=dib.pixels[i];
        if(!Neutral(p,18)) continue;
        const int v=Level(p);
        if(caption) { p=Gray(base+(255-v)*(fg-base)/255); changed=true; }
        else if(v>=150) { p=Gray(base+(255-v)*30/105); changed=true; }
    }
    if(changed && BitBlt(dc,r.left,r.top,width,height,dib.dc,0,0,SRCCOPY)) {
        if(caption) ++browserDockCaptionPaints; else ++browserDockSashPaints;
    }
}
// Only proven gaps between stacked panes in the same side column.
// This is an exposed parent-client strip, not a child scrollbar or header.
void PaintBrowserHorizontalSashes(HWND root,HDC dc,const BrowserDockLayout& layout,
                                  const RECT& client,LONG captionHeight,LONG sashLimit,LONG tolerance) {
    for(int i=0;i<layout.count;++i) {
        if(layout.panes[i].center) continue;
        for(int j=0;j<layout.count;++j) {
            if(i==j || layout.panes[j].center) continue;
            RECT sash{}, clipped{};
            if(!dock_sash::Horizontal(layout.panes[i].rect,layout.panes[j].rect,layout.center,
                                      captionHeight,sashLimit,tolerance,sash)) continue;
            ++browserHorizontalCandidates;
            // Fail closed on ambiguous geometry or any visible child intersection.
            if(!IntersectRect(&clipped,&sash,&client) || !EqualRect(&clipped,&sash) ||
               !ExposedBrowserDockRect(root,sash)) { ++browserHorizontalSkips; continue; }
            // Native wx docking handles input; repaint only its narrow exposed strip.
            if(FillRect(dc,&sash,panelBrush)) ++browserHorizontalPaints;
            else ++browserHorizontalSkips;
        }
    }
}
// v0.8.30: only three report-confirmed browser control families.
// IDs are stable control roles, not HWND values or absolute screen positions.
constexpr UINT_PTR browserBlankId=subclassId+56;
constexpr UINT_PTR browserBorderId=subclassId+57;
enum class BrowserBlankRole : DWORD_PTR { Categories=1, Preview=2 };
struct BrowserEmptyTargets { HWND tree=nullptr, preview=nullptr, asset=nullptr; int assets=0; };
BOOL CALLBACK FindBrowserEmptyTargets(HWND h,LPARAM data) {
    auto& t=*reinterpret_cast<BrowserEmptyTargets*>(data);
    if(!IsWindowVisible(h)) return TRUE;
    const int id=GetDlgCtrlID(h);
    if(id==301 && common::Class(h)==L"SysTreeView32") t.tree=h;
    if(id==501 && common::Class(h)==L"wxWindowNR") t.preview=h;
    if(id==401 && common::Class(h)==L"SysListView32") { t.asset=h; ++t.assets; }
    return TRUE;
}
BrowserEmptyTargets GetBrowserEmptyTargets(HWND root) {
    BrowserEmptyTargets t{}; EnumChildWindows(root,FindBrowserEmptyTargets,reinterpret_cast<LPARAM>(&t)); return t;
}
bool BrowserIdlePaint(HWND h) {
    if(!panelBrush || !IsWindowVisible(h) || !IsWindowEnabled(h) || GetCapture()) return false;
    HWND root=GetAncestor(h,GA_ROOT);
    if(!root || IsIconic(root) || !IsWindowEnabled(root)) return false;
    HIGHCONTRASTW hc{}; hc.cbSize=sizeof(hc);
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0) && !(hc.dwFlags&HCF_HIGHCONTRASTON);
}
void RepairCategoryColors(HWND h) {
    if(!browserEmptyCategories || !useColors || !BrowserIdlePaint(h)) return;
    if(TreeView_GetBkColor(h)!=panel) { TreeView_SetBkColor(h,panel); ++categoryColorRepairs; }
    if(TreeView_GetTextColor(h)!=foreground) TreeView_SetTextColor(h,foreground);
}
void PaintCategoryBlank(HWND h) {
    if(!browserEmptyCategories || !BrowserIdlePaint(h)) return;
    RECT client{}; if(!GetClientRect(h,&client)) return;
    // Walk only displayed rows from the first visible item. A visible child
    // row below the client means there is no empty trailing area to repair.
    HTREEITEM item=TreeView_GetFirstVisible(h);
    if(!item && TreeView_GetCount(h)!=0) return;
    LONG bottom=client.top; unsigned seen=0;
    while(item) {
        RECT row{};
        if(++seen>512 || !TreeView_GetItemRect(h,item,&row,FALSE)) return;
        bottom=(std::max)(bottom,row.bottom);
        if(bottom>=client.bottom) return;
        item=TreeView_GetNextVisible(h,item);
    }
    RECT blank{};
    if(!browser_blank::Trailing(client,bottom,blank)) return;
    HDC dc=GetDCEx(h,nullptr,DCX_CACHE|DCX_CLIPCHILDREN|DCX_CLIPSIBLINGS);
    if(!dc) return;
    if(FillRect(dc,&blank,panelBrush)) ++categoryBlankPaints;
    ReleaseDC(h,dc);
}
void PaintEmptyBrowserPreview(HWND h,const BrowserEmptyTargets& t) {
    // Native browser colour scheme remains in charge when an asset is selected.
    // A flat, near-white FULL frame and no selection are both required.
    if(!browserEmptyPreview || !nativeBrowser || !BrowserIdlePaint(h) ||
       t.assets!=1 || !t.asset || !OwnThread(t.asset) || ListView_GetSelectedCount(t.asset)!=0 ||
       GetWindow(h,GW_CHILD)) return;
    RECT r{}; if(!GetClientRect(h,&r)) return;
    const int width=r.right-r.left,height=r.bottom-r.top;
    if(width<=0 || height<=0 || static_cast<long long>(width)*height>4000000) return;
    HDC dc=GetDCEx(h,nullptr,DCX_CACHE|DCX_CLIPCHILDREN|DCX_CLIPSIBLINGS);
    if(!dc) return;
    ++previewBlankChecks;
    PaintDib dib(dc,width,height);
    if(dib.pixels && BitBlt(dib.dc,0,0,width,height,dc,r.left,r.top,SRCCOPY) && GdiFlush() &&
       browser_blank::FlatWhite(dib.pixels,static_cast<size_t>(width)*height)) {
        if(FillRect(dc,&r,panelBrush)) ++previewBlankPaints;
    }
    ReleaseDC(h,dc);
}
LRESULT CALLBACK BrowserBlankProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR role) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(h,BrowserBlankProc,id); return DefSubclassProc(h,msg,w,l); }
    const bool paint=msg==WM_PAINT && GetUpdateRect(h,nullptr,FALSE);
    const bool category=role==static_cast<DWORD_PTR>(BrowserBlankRole::Categories);
    if(paint && category) RepairCategoryColors(h);
    const auto result=DefSubclassProc(h,msg,w,l);
    if(paint && IsWindow(h)) {
        try {
            if(category) PaintCategoryBlank(h);
            else PaintEmptyBrowserPreview(h,GetBrowserEmptyTargets(GetAncestor(h,GA_ROOT)));
        } catch(...) { /* Preserve native rendering on failure. */ }
    }
    return result;
}
// Repair only the measured left/right/bottom margins between the asset list
// and its two wx hosts. Never draw inside a child (including its scrollbars).
void PaintAssetHostBorders(HWND host,HWND child) {
    if(!browserAssetBorders || !BrowserIdlePaint(host) || !IsWindowVisible(child) || GetParent(child)!=host) return;
    RECT client{}, inner{}, bands[3]{};
    const UINT dpi=GetDpiForWindow(host);
    const LONG limit=(std::max<LONG>)(1,MulDiv(12,dpi?static_cast<int>(dpi):96,96));
    if(!GetClientRect(host,&client) || !UiMapClientRect(host,child,inner) ||
       !browser_blank::Margins(client,inner,limit,bands)) { ++assetBorderSkips; return; }
    HDC dc=GetDCEx(host,nullptr,DCX_CACHE|DCX_CLIPCHILDREN|DCX_CLIPSIBLINGS);
    if(!dc) { ++assetBorderSkips; return; }
    const int saved=SaveDC(dc);
    if(saved) {
        bool safe=true;
        for(HWND c=GetWindow(host,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) {
            if(!IsWindowVisible(c)) continue;
            RECT r{};
            if(!UiMapClientRect(host,c,r) || ExcludeClipRect(dc,r.left,r.top,r.right,r.bottom)==ERROR) { safe=false; break; }
        }
        if(safe) for(const RECT& band:bands) {
            if(band.right>band.left && band.bottom>band.top && FillRect(dc,&band,panelBrush)) ++assetBorderPaints;
        }
        else ++assetBorderSkips;
        RestoreDC(dc,saved);
    } else ++assetBorderSkips;
    ReleaseDC(host,dc);
}
void RepairBrowserAssetBorders(HWND root,const BrowserEmptyTargets& t) {
    if(!browserAssetBorders || t.assets!=1 || !t.asset || !BrowserIdlePaint(root)) return;
    HWND host=GetParent(t.asset), outer=host?GetParent(host):nullptr;
    if(!host || !outer || common::Class(host)!=L"wxWindowNR" || common::Class(outer)!=L"wxWindowNR" ||
       GetDlgCtrlID(outer)!=407 || !OwnThread(host) || !OwnThread(outer)) return;
    PaintAssetHostBorders(host,t.asset);
    PaintAssetHostBorders(outer,host);
}
LRESULT CALLBACK BrowserBorderProc(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(h,BrowserBorderProc,id); return DefSubclassProc(h,msg,w,l); }
    const auto result=DefSubclassProc(h,msg,w,l);
    if(IsWindow(h) && (msg==WM_PAINT || msg==WM_SIZE || msg==WM_WINDOWPOSCHANGED || msg==WM_CAPTURECHANGED)) {
        try { HWND root=GetAncestor(h,GA_ROOT); if(BrowserRoot(root)) RepairBrowserAssetBorders(root,GetBrowserEmptyTargets(root)); } catch(...) {}
    }
    return result;
}
void RefreshBrowserEmptyAndBorders(HWND root) {
    if(!BrowserIdlePaint(root)) return;
    const auto t=GetBrowserEmptyTargets(root);
    DWORD_PTR data=0;
    if(browserEmptyCategories && t.tree && OwnThread(t.tree)) {
        if(!GetWindowSubclass(t.tree,BrowserBlankProc,browserBlankId,&data))
            SetWindowSubclass(t.tree,BrowserBlankProc,browserBlankId,static_cast<DWORD_PTR>(BrowserBlankRole::Categories));
        RepairCategoryColors(t.tree); PaintCategoryBlank(t.tree);
    }
    if(browserEmptyPreview && t.preview && OwnThread(t.preview)) {
        if(!GetWindowSubclass(t.preview,BrowserBlankProc,browserBlankId,&data))
            SetWindowSubclass(t.preview,BrowserBlankProc,browserBlankId,static_cast<DWORD_PTR>(BrowserBlankRole::Preview));
        PaintEmptyBrowserPreview(t.preview,t);
    }
    if(browserAssetBorders && t.assets==1 && t.asset) {
        HWND host=GetParent(t.asset), outer=host?GetParent(host):nullptr;
        if(host && outer && GetDlgCtrlID(outer)==407 && common::Class(host)==L"wxWindowNR" && common::Class(outer)==L"wxWindowNR" && OwnThread(host) && OwnThread(outer)) {
            for(HWND h:{host,outer}) if(!GetWindowSubclass(h,BrowserBorderProc,browserBorderId,&data))
                SetWindowSubclass(h,BrowserBorderProc,browserBorderId,0);
            RepairBrowserAssetBorders(root,t);
        }
    }
}
void RepairBrowserDockChrome(HWND root,bool horizontalOnly=false) {
    if(!browserDockHover || !dockPalette || !paintPanels || !panelBrush || !IsWindowVisible(root) ||
       !IsWindowEnabled(root) || IsIconic(root) || GetCapture()) return;
    HIGHCONTRASTW hc{}; hc.cbSize=sizeof(hc);
    if(!SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0) || (hc.dwFlags&HCF_HIGHCONTRASTON)) return;
    const auto layout=FindBrowserDockLayout(root);
    RECT client{}; if(!layout.hasCenter || !GetClientRect(root,&client)) { ++browserDockSkips; return; }
    const UINT dpi=GetDpiForWindow(root);
    const LONG sashLimit=std::max<LONG>(1,MulDiv(12,dpi?static_cast<int>(dpi):96,96));
    const LONG captionMin=std::max<LONG>(1,MulDiv(10,dpi?static_cast<int>(dpi):96,96));
    const LONG captionMax=std::max<LONG>(1,MulDiv(28,dpi?static_cast<int>(dpi):96,96));
    LONG captionHeight=0;
    // In the observed layout, the central pane begins at the top of the
    // dock area; each top side pane starts immediately below its caption.
    // Recover the caption height dynamically, with bounds, for DPI/layout.
    for(int i=0;i<layout.count;++i) {
        const auto& p=layout.panes[i]; if(p.center) continue;
        const RECT& r=p.rect;
        const LONG gap=r.right<=layout.center.left?layout.center.left-r.right:
                       r.left>=layout.center.right?r.left-layout.center.right:0;
        const LONG height=r.top-layout.center.top;
        if(gap>0 && gap<=sashLimit && height>=captionMin && height<=captionMax &&
           (!captionHeight || height<captionHeight)) captionHeight=height;
    }
    if(!captionHeight) { ++browserDockSkips; return; }
    HDC dc=GetDCEx(root,nullptr,DCX_CACHE|DCX_CLIPCHILDREN|DCX_CLIPSIBLINGS);
    if(!dc) { ++browserDockSkips; return; }
    const int saved=SaveDC(dc);
    if(saved) {
        bool safe=true;
        for(HWND c=GetWindow(root,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) {
            if(!IsWindowVisible(c)) continue;
            RECT r{};
            if(!UiMapClientRect(root,c,r) || ExcludeClipRect(dc,r.left,r.top,r.right,r.bottom)==ERROR) { safe=false; break; }
        }
        if(safe) {
            if(!horizontalOnly) {
            ++browserDockPasses;
            for(int i=0;i<layout.count;++i) {
                const auto& p=layout.panes[i]; if(p.center) continue;
                const RECT& r=p.rect;
                const bool left=r.right<=layout.center.left,right=r.left>=layout.center.right;
                const LONG gap=left?layout.center.left-r.right:right?r.left-layout.center.right:0;
                if(gap<=0 || gap>sashLimit || r.top-captionHeight<layout.center.top || r.bottom>layout.center.bottom+1) continue;
                const RECT header{r.left,r.top-captionHeight,r.right,r.top};
                FixBrowserDockRegion(root,dc,header,client,true);
                // The exposed vertical divider, between the side column and
                // center pane. Duplicate column strips are harmless: once
                // dark they contain no eligible light pixels.
                const RECT sash{left?r.right:layout.center.right,layout.center.top,
                                left?layout.center.left:r.left,layout.center.bottom};
                FixBrowserDockRegion(root,dc,sash,client,false);
                // The thick white seam can include both exposed sash pixels
                // and the asset host margins. Fill the proven sash only.
                if(browserAssetBorders && ExposedBrowserDockRect(root,sash) && FillRect(dc,&sash,panelBrush)) ++assetBorderPaints;
            }
            }
            if(browserHorizontalSashes) {
                const LONG tolerance=std::max<LONG>(1,MulDiv(2,dpi?static_cast<int>(dpi):96,96));
                PaintBrowserHorizontalSashes(root,dc,layout,client,captionHeight,sashLimit,tolerance);
            }
        } else ++browserDockSkips;
        RestoreDC(dc,saved);
    } else ++browserDockSkips;
    ReleaseDC(root,dc);
}
LRESULT CALLBACK BrowserDockHoverProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(hwnd,BrowserDockHoverProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    const LRESULT result=DefSubclassProc(hwnd,msg,w,l);
    // Modal item dialogs can cause a native disabled/reenabled chrome redraw.
    // Invalidate only the browser root; existing paint passes do the work.
    if(msg==WM_ENABLE && IsWindow(hwnd) && browserDockHover)
        RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_NOCHILDREN);
    // Never eat events, request capture, change layout, or repaint during a
    // drag. Native behavior completes first; restore chrome on release.
    if(IsWindow(hwnd) && (msg==WM_MOUSEMOVE || msg==WM_MOUSELEAVE || msg==WM_LBUTTONUP ||
       msg==WM_CAPTURECHANGED || msg==WM_CANCELMODE || msg==WM_PAINT || msg==WM_SIZE ||
       msg==WM_WINDOWPOSCHANGED || msg==WM_ACTIVATE || msg==WM_SETFOCUS || msg==WM_KILLFOCUS)) {
        try { RepairBrowserDockChrome(hwnd); } catch(...) { ++browserDockSkips; }
        if(browserAssetBorders && (msg==WM_LBUTTONUP || msg==WM_CAPTURECHANGED || msg==WM_SIZE || msg==WM_PAINT || msg==WM_MOUSEMOVE)) {
            try { if(!GetCapture()) RepairBrowserAssetBorders(hwnd,GetBrowserEmptyTargets(hwnd)); } catch(...) { ++assetBorderSkips; }
        }
    }
    return result;
}
BOOL CALLBACK InstallBrowserDockHover(HWND hwnd,LPARAM) {
    if(!browserDockHover || !dockPalette || !paintPanels || !OwnThread(hwnd) ||
       !IsWindowVisible(hwnd) || !BrowserRoot(hwnd) || common::Class(hwnd)!=L"wxWindowNR") return TRUE;
    DWORD_PTR data=0;
    if(!GetWindowSubclass(hwnd,BrowserDockHoverProc,browserDockHoverId,&data) &&
       SetWindowSubclass(hwnd,BrowserDockHoverProc,browserDockHoverId,0)) {
        ++browserDockInstalls;
        try { RepairBrowserDockChrome(hwnd); } catch(...) { ++browserDockSkips; }
    } else if(browserHorizontalSashes && GetWindowSubclass(hwnd,BrowserDockHoverProc,browserDockHoverId,&data)) {
        // Reuse the existing launcher pulse to catch deferred native redraws.
        // Do not run the old vertical/caption pass on this additional refresh.
        try { RepairBrowserDockChrome(hwnd,!browserAssetBorders); } catch(...) { ++browserHorizontalSkips; }
    }
    if(browserEmptyCategories || browserEmptyPreview || browserAssetBorders) {
        try { RefreshBrowserEmptyAndBorders(hwnd); } catch(...) { /* native fallback */ }
    }
    return TRUE;
}

BOOL CALLBACK PolishRoot(HWND hwnd,LPARAM) {
    if(!OwnThread(hwnd) || !IsWindowVisible(hwnd)) return TRUE;
    if(BrowserRoot(hwnd)) EnumChildWindows(hwnd,PolishChild,1);
    else if(RootTitle(hwnd,L"UI map") && GetAncestor(hwnd,GA_ROOT)==hwnd) {
        if(polishFrames) {
            DWORD_PTR data=0;
            if(!GetWindowSubclass(hwnd,PolishFrameProc,polishFrameId,&data) && SetWindowSubclass(hwnd,PolishFrameProc,polishFrameId,1)) {
                ++polishFrameInstalls; RedrawWindow(hwnd,nullptr,nullptr,RDW_INVALIDATE|RDW_FRAME);
            }
        }
        EnumChildWindows(hwnd,PolishChild,2);
        InstallUiMapFinalPolish(hwnd);
        InstallUiMapHorizontalSeam(hwnd);
    }
    return TRUE;
}
// Shared caption family covers every item type, including newly added types.
using common::FormRole;
FormRole RequestedForm(HWND hwnd) {
    HWND root=GetAncestor(hwnd,GA_ROOT); if(!root) return FormRole::None;
    auto cls=common::Class(root);
    if(cls!=L"wxWindowNR" && cls!=L"wxWindow" && cls!=L"#32770") return FormRole::None;
    wchar_t text[512]{}; if(!GetWindowTextW(root,text,512)) return FormRole::None;
    return common::ClassifyFormTitle(text);
}
bool FormEnabled(FormRole role) {
    return useColors && paintPanels && ((role==FormRole::Item && itemDialogs) ||
        (role==FormRole::Node && nodeDialogs) || (role==FormRole::Brush && brushDialog));
}
void ThemeWindow(HWND hwnd) {
    if (!IsWindow(hwnd) || !OwnThread(hwnd) || GetPropW(hwnd, appliedProp)) return;
    if(RootTitle(hwnd,L"Weather editor")) return;
    // The isolated form pass owns these dialogs; avoid the generic color handler
    // so application-provided axis colors can be read from the original brush.
    if((itemDialogs || nodeDialogs || brushDialog) && FormEnabled(RequestedForm(hwnd))) return;
    const auto cls = common::Class(hwnd);
    // Set marker before calling any reentrant window APIs. The marker belongs to this HWND, not the numerical handle.
    if (!SetPropW(hwnd, appliedProp, reinterpret_cast<HANDLE>(1))) return;
    const bool top = (GetWindowLongPtrW(hwnd,GWL_STYLE) & WS_CHILD) == 0;
    if (top && (cls == L"wxWindowNR" || cls == L"#32770") && GetWindowTextLengthW(hwnd) > 0) {
        BOOL yes = TRUE;
        DwmSetWindowAttribute(hwnd, static_cast<DWMWINDOWATTRIBUTE>(20), &yes, sizeof(yes));
        DwmSetWindowAttribute(hwnd, static_cast<DWMWINDOWATTRIBUTE>(35), &panel, sizeof(panel));
        DwmSetWindowAttribute(hwnd, static_cast<DWMWINDOWATTRIBUTE>(36), &foreground, sizeof(foreground));
    }
    const bool list = common::Equals(cls.c_str(),L"SysListView32");
    const bool tree = common::Equals(cls.c_str(),L"SysTreeView32");
    const bool edit = common::Equals(cls.c_str(),L"Edit");
    const bool combo = common::Equals(cls.c_str(),L"ComboBox");
    const bool button = common::Equals(cls.c_str(),L"Button");
    const bool lb = common::Equals(cls.c_str(),L"ListBox") || common::Equals(cls.c_str(),L"ComboLBox");
    const bool label = common::Equals(cls.c_str(),L"Static") && IsTextStatic(hwnd);
    const bool other = common::Equals(cls.c_str(),L"SysHeader32") || common::Equals(cls.c_str(),L"ToolbarWindow32") || common::Equals(cls.c_str(),L"SysTabControl32") || common::Equals(cls.c_str(),L"_wx_SysTabCtl32") || common::Equals(cls.c_str(),L"ScrollBar") || common::Equals(cls.c_str(),L"msctls_trackbar32") || common::Equals(cls.c_str(),L"msctls_statusbar32") || common::Equals(cls.c_str(),L"msctls_updown32");
    const bool toggle = button && ToggleKind(ButtonKind(hwnd));
    const bool preserveAsset = nativeBrowser && list && AssetList(hwnd);
    const bool previewCheck=previewToggle && toggle && GetDlgCtrlID(hwnd)==515 && RootTitle(hwnd,L"Content browser");
    if (allowWindow && !preserveAsset && (top || list || tree || edit || combo || button || lb || other)) {
        if (toggle && !previewCheck && !InMapOptions(hwnd)) {
            allowWindow(hwnd,false); SetWindowTheme(hwnd,L"",L"");
        } else {
            allowWindow(hwnd,true);
            if (!top) SetWindowTheme(hwnd, (edit || combo) ? L"DarkMode_CFD" : L"Explorer", nullptr);
        }
    }
    if(useColors && assetDraw && assetClassic && AssetList(hwnd)) {
        SetWindowTheme(hwnd,L"",L"");
    }
    if(useColors && collectionClassic && Collection(hwnd)) SetWindowTheme(hwnd,L"",L"");
    if(useColors && toolbarTheme && TargetToolbar(hwnd)) {
        SetWindowTheme(hwnd,L"",L"");
        SetPropW(hwnd,toolbarMarker,reinterpret_cast<HANDLE>(1));
        try { ResolveExtraToolbarIcons(hwnd); } catch(...) { /* keep legacy icon correction */ }
        HWND parent=GetParent(hwnd);
        if(parent && OwnThread(parent)) SetWindowSubclass(parent,ColorProc,subclassId,0);
        SetWindowSubclass(hwnd,ColorProc,subclassId,0);
        // Old post-paint is available only as an explicit rollback, never stacked on native paint.
        if(!toolbarNativePaint) SetWindowSubclass(hwnd,SurfaceProc,subclassId+4,static_cast<DWORD_PTR>(Surface::Chrome));
    }
    if(useColors && statusPalette && TargetStatus(hwnd)) {
        if(coordinateNativeStatus && common::IsEditorTitle(GetAncestor(hwnd,GA_ROOT))) {
            // wxMSW uses ExplorerStatusBar as the sub-ID, not Explorer as
            // the sub-app name. Native paint only: no postpaint screen copy.
            ++coordinateThemeAttempts;
            if(allowWindow) allowWindow(hwnd,true);
            if(SUCCEEDED(SetWindowTheme(hwnd,nullptr,L"ExplorerStatusBar"))) ++coordinateThemeAccepted;
        } else {
            SetWindowSubclass(hwnd,SurfaceProc,subclassId+4,static_cast<DWORD_PTR>(Surface::Chrome));
        }
    }
    if(useColors && collectionClassic && Collection(hwnd)) {
        SetWindowSubclass(hwnd,SurfaceProc,subclassId+4,static_cast<DWORD_PTR>(Surface::Collection));
    }
    if(paintPanels && dockPalette && BrowserRoot(hwnd)) {
        SetWindowSubclass(hwnd,SurfaceProc,subclassId+4,static_cast<DWORD_PTR>(Surface::Chrome));
    }
    if(paintPanels && cls==L"wxWindowNR" && RootTitle(hwnd,L"Content browser") &&
       ((blankPreview && GetDlgCtrlID(hwnd)==501)||((blankInfo||informationPalette||infoBlit) && GetDlgCtrlID(hwnd)==456)||
        (breadcrumbPalette && GetDlgCtrlID(hwnd)==5380))) {
        const int control=GetDlgCtrlID(hwnd);
        const bool informationTarget = control==456 && (informationPalette || infoBlit);
        auto kind=control==5380 ? Surface::Chrome : (informationTarget ? Surface::Information : Surface::Blank);
        SetWindowSubclass(hwnd,SurfaceProc,subclassId+4,static_cast<DWORD_PTR>(kind));
        InvalidateRect(hwnd,nullptr,TRUE);
    }
    if(menuBar && Windows11OrLater() && top && GetMenu(hwnd) && (BrowserRoot(hwnd)||common::IsEditorTitle(hwnd))) {
        SetWindowSubclass(hwnd,MenuProc,subclassId+5,0); DrawMenuBar(hwnd);
    }
    if (useColors && list && !preserveAsset) {
        ListView_SetBkColor(hwnd,panel); ListView_SetTextBkColor(hwnd,panel); ListView_SetTextColor(hwnd,foreground);
    }
    if (useColors && assetDraw && AssetList(hwnd)) {
        SetWindowSubclass(hwnd,AssetProc,subclassId+1,0);
        HWND parent=GetParent(hwnd);
        if (parent && OwnThread(parent)) SetWindowSubclass(parent,ColorProc,subclassId,0);
    }
    if (useColors && tagsBackground && cls == L"RICHEDIT50W" && RootTitle(hwnd,L"Content browser") &&
        (GetDlgCtrlID(hwnd)==5103 || GetDlgCtrlID(hwnd)==5104)) {
        bool empty=GetWindowTextLengthW(hwnd)==0;
        if (empty) SendMessageW(hwnd,EM_SETBKGNDCOLOR,FALSE,field);
        SetWindowSubclass(hwnd,TagsProc,subclassId+2,empty ? 1 : 0);
        InvalidateRect(hwnd,nullptr,TRUE);
    }
    if (useColors && toggle && (previewCheck || InMapOptions(hwnd)) && panelBrush && fieldBrush) {
        if(SetWindowSubclass(hwnd,ButtonPaintProc,subclassId+3,0) && previewCheck)
            SetPropW(hwnd,previewToggleMarker,reinterpret_cast<HANDLE>(1));
    }
    if (useColors && tree) { TreeView_SetBkColor(hwnd,panel); TreeView_SetTextColor(hwnd,foreground); }
    if (useColors && (edit || lb || label || toggle)) {
        HWND parent = GetParent(hwnd);
        if (parent && OwnThread(parent)) SetWindowSubclass(parent, ColorProc, subclassId, 0);
    }
    if (useColors && cls == L"#32770") SetWindowSubclass(hwnd, ColorProc, subclassId, 0);
    if(useColors && toolbarTheme && (toolbarTail || toolbarNativePaint) && TargetToolbar(hwnd)) InstallChrome(hwnd,ChromeRole::Toolbar);
    if(useColors && sliderChrome && cls==L"msctls_trackbar32" && GetDlgCtrlID(hwnd)==403 && RootTitle(hwnd,L"Content browser")) {
        HWND parent=GetParent(hwnd);
        if(parent && OwnThread(parent) && SetWindowSubclass(parent,ColorProc,subclassId,0) &&
           InstallChrome(hwnd,ChromeRole::Slider)) SetPropW(hwnd,sliderMarker,reinterpret_cast<HANDLE>(1));
    }
    if(useColors && thinSeparators && cls==L"Static" && (GetWindowLongPtrW(hwnd,GWL_STYLE)&SS_TYPEMASK)==SS_GRAYRECT && RootTitle(hwnd,L"Content browser")) {
        RECT r{}; const UINT dpi=GetDpiForWindow(hwnd); const int limit=MulDiv(4,dpi?static_cast<int>(dpi):96,96);
        if(GetWindowRect(hwnd,&r) && r.right>r.left && r.bottom>r.top &&
           (r.right-r.left<=limit || r.bottom-r.top<=limit) && InstallChrome(hwnd,ChromeRole::Separator)) {
            // Remove only the etched edge on a confirmed decorative separator, not on input controls.
            const LONG_PTR ex=GetWindowLongPtrW(hwnd,GWL_EXSTYLE);
            if(ex&WS_EX_STATICEDGE) { SetWindowLongPtrW(hwnd,GWL_EXSTYLE,ex&~WS_EX_STATICEDGE);
                SetWindowPos(hwnd,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED); }
        }
    }
    if(paintPanels && panelGutters && cls==L"wxWindowNR" && !top) {
        bool gutter=false;
        if(RootTitle(hwnd,L"Content browser")) {
            HWND child=GetDlgItem(hwnd,401);
            gutter=GetDlgCtrlID(hwnd)==407 || (child && GetParent(child)==hwnd && common::Class(child)==L"SysListView32");
            if(polishFrames) { HWND grid=GetDlgItem(hwnd,456); if(grid && GetParent(grid)==hwnd && common::Class(grid)==L"wxWindowNR") gutter=true; }
        } else if(RootTitle(hwnd,L"UI map")) {
            HWND child=GetDlgItem(hwnd,1001);
            gutter=child && GetParent(child)==hwnd && common::Class(child)==L"wxWindow";
            if(polishFrames) for(HWND c=GetWindow(hwnd,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) if(MapSettingsContainer(c)) { gutter=true; break; }
        }
        if(gutter) InstallChrome(hwnd,ChromeRole::Gutter);
    }
    if(!top && (nativeScrollbarTheme || nativeWxScrollbarTheme)) {
        const LONG_PTR style=GetWindowLongPtrW(hwnd,GWL_STYLE);
        const bool hasScroll=(style&(WS_VSCROLL|WS_HSCROLL))!=0;
        // Asset lists can acquire a scrollbar later, so theme the confirmed
        // asset-list hosts even when the style bit is not set at startup.
        const bool browser=RootTitle(hwnd,L"Content browser");
        const bool nativeTarget=nativeScrollbarTheme && browser &&
            (preserveAsset || AssetList(hwnd) || (lb && GetDlgCtrlID(hwnd)==101));
        const bool wxTarget=nativeWxScrollbarTheme && cls==L"wxWindowNR" && hasScroll &&
            ((browser && GetDlgCtrlID(hwnd)==456) || MapPanel(hwnd));
        if(nativeTarget || wxTarget) {
            const bool redirect=browserScrollbarRedirect && nativeTarget && preserveAsset && allowWindow &&
                SetPropW(hwnd,browserScrollMarker,reinterpret_cast<HANDLE>(1));
            if(redirect) { ++browserScrollTargets; InstallBrowserScrollRedirect(hwnd); }
            RequestNativeScrollbarTheme(hwnd);
            // If the theme request resolved a lazy import, try once more and
            // refresh the affected native theme only after successful installation.
            if(redirect && !browserScrollSlots && InstallBrowserScrollRedirect(hwnd))
                RequestNativeScrollbarTheme(hwnd);
        }
    }
    if(searchChrome && RootTitle(hwnd,L"Content browser") && (button||edit)) {
        const int id=GetDlgCtrlID(hwnd);
        if((button && (id==406||id==409||id==408)) || (edit && id==402)) {
            if(allowWindow) allowWindow(hwnd,true);
            if(SUCCEEDED(SetWindowTheme(hwnd,edit?L"DarkMode_CFD":L"DarkMode_Explorer",nullptr))) ++searchThemes;
        }
    }
    if(toolbarMasks && TargetToolbar(hwnd)) {
        const UINT messages[]={TB_GETIMAGELIST,TB_GETHOTIMAGELIST,TB_GETDISABLEDIMAGELIST};
        for(UINT message:messages) {
            auto images=reinterpret_cast<HIMAGELIST>(SendMessageW(hwnd,message,0,0));
            if(images && ImageList_GetBkColor(images)!=CLR_NONE) {ImageList_SetBkColor(images,CLR_NONE); ++maskLists;}
        }
    }
    if(infoBlit && cls==L"wxWindowNR" && GetDlgCtrlID(hwnd)==456 && RootTitle(hwnd,L"Content browser")) {
        if(SetPropW(hwnd,infoMarker,reinterpret_cast<HANDLE>(1))) {
            ++infoTargets;
            if(infoBlitSlots) InvalidateRect(hwnd,nullptr,TRUE);
        }
    }
    if(infoGdi && infoGdiSlots && cls==L"wxWindowNR" && GetDlgCtrlID(hwnd)==456 && RootTitle(hwnd,L"Content browser")) {
        if(SetWindowSubclass(hwnd,InfoSourceProc,subclassId+14,0)) InvalidateRect(hwnd,nullptr,TRUE);
    }
    const bool knownPanel = paintPanels && KnownPanel(hwnd);
    if (knownPanel) SetWindowSubclass(hwnd, ColorProc, subclassId, 0);
    if (knownPanel || (list && !preserveAsset) || tree || edit || combo || button || lb || label || other || cls == L"#32770")
        InvalidateRect(hwnd,nullptr,TRUE);
}

// Separate pass for the two newly requested editor windows. Roles are resolved
// outside paint callbacks, never via synchronous root-title queries from a subclass.
constexpr wchar_t extraDialogApplied[]=L"ETS2DarkMode.v0830.ExtraDialogApplied";
constexpr UINT_PTR extraDialogId=subclassId+30, extraTabId=subclassId+31;
enum class ExtraDialog : LPARAM { Find=1, Weather=2 };
LRESULT CALLBACK ExtraDialogProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR data) {
    if(msg==WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd,ExtraDialogProc,id);
        return DefSubclassProc(hwnd,msg,w,l);
    }
    // data bit 0: a confirmed form container; other parents only route colors.
    if((msg==WM_ERASEBKGND || msg==WM_CTLCOLORDLG) && w && (data&1) && panelBrush) {
        if(msg==WM_CTLCOLORDLG) return reinterpret_cast<LRESULT>(panelBrush);
        HDC dc=reinterpret_cast<HDC>(w); RECT r{}; int saved=SaveDC(dc);
        if(saved) {
            ExcludeChildren(hwnd,dc); GetClientRect(hwnd,&r); FillRect(dc,&r,panelBrush);
            RestoreDC(dc,saved); return 1;
        }
    }
    if((msg==WM_CTLCOLORSTATIC || msg==WM_CTLCOLOREDIT || msg==WM_CTLCOLORLISTBOX) && w && l) {
        HWND child=reinterpret_cast<HWND>(l);
        auto cls=common::Class(child);
        // Static labels on themed form parents only. A read-only native Edit
        // also sends WM_CTLCOLORSTATIC, so classify by actual child class.
        bool label=(data&1) && cls==L"Static" && IsTextStatic(child);
        bool edit=cls==L"Edit" || cls==L"ListBox" || cls==L"ComboLBox";
        if((label||edit) && panelBrush && fieldBrush) {
            HDC dc=reinterpret_cast<HDC>(w);
            SetTextColor(dc,IsWindowEnabled(child)?foreground:RGB(155,155,155));
            SetBkColor(dc,label?panel:field); ++dialogColorCalls;
            return reinterpret_cast<LRESULT>(label?panelBrush:fieldBrush);
        }
    }
    return DefSubclassProc(hwnd,msg,w,l);
}
bool ExtraTabSupported(HWND hwnd) {
    const auto style=GetWindowLongPtrW(hwnd,GWL_STYLE);
    if(style&(TCS_VERTICAL|TCS_BOTTOM|TCS_BUTTONS|TCS_MULTILINE|TCS_OWNERDRAWFIXED)) return false;
    if(SendMessageW(hwnd,TCM_GETIMAGELIST,0,0)) return false;
    auto count=SendMessageW(hwnd,TCM_GETITEMCOUNT,0,0);
    return count>0 && count<=32;
}
void PaintFindTabs(HWND hwnd,HDC dc) {
    int saved=SaveDC(dc); if(!saved) return;
    RECT client{}; GetClientRect(hwnd,&client); ExcludeChildren(hwnd,dc);
    // wx notebook pages may be siblings of the native tab control.
    for(HWND sib=GetWindow(GetParent(hwnd),GW_CHILD);sib;sib=GetWindow(sib,GW_HWNDNEXT)) {
        if(sib==hwnd || !(GetWindowLongPtrW(sib,GWL_STYLE)&WS_VISIBLE)) continue;
        RECT r{}; if(!GetWindowRect(sib,&r)) continue;
        MapWindowPoints(HWND_DESKTOP,hwnd,reinterpret_cast<POINT*>(&r),2);
        ExcludeClipRect(dc,r.left,r.top,r.right,r.bottom);
    }
    FillRect(dc,&client,panelBrush); SetBkMode(dc,TRANSPARENT);
    HFONT font=reinterpret_cast<HFONT>(SendMessageW(hwnd,WM_GETFONT,0,0));
    if(font) SelectObject(dc,font);
    auto selected=SendMessageW(hwnd,TCM_GETCURSEL,0,0);
    auto count=SendMessageW(hwnd,TCM_GETITEMCOUNT,0,0);
    for(int i=0;i<count && i<32;++i) {
        RECT r{}; wchar_t text[256]{}; TCITEMW item{};
        item.mask=TCIF_TEXT; item.pszText=text; item.cchTextMax=256;
        if(!SendMessageW(hwnd,TCM_GETITEMRECT,i,reinterpret_cast<LPARAM>(&r)) ||
           !SendMessageW(hwnd,TCM_GETITEMW,i,reinterpret_cast<LPARAM>(&item))) continue;
        FillRect(dc,&r,i==selected?fieldBrush:panelBrush);
        SetDCBrushColor(dc,RGB(80,80,80)); FrameRect(dc,&r,reinterpret_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        SetTextColor(dc,foreground); InflateRect(&r,-3,-1);
        DrawTextW(dc,text,-1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
        if(i==selected && GetFocus()==hwnd && !(SendMessageW(hwnd,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS)) DrawFocusRect(dc,&r);
    }
    RestoreDC(dc,saved); ++dialogTabPaints;
}
LRESULT CALLBACK FindTabProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(hwnd,FindTabProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    if((msg==WM_PAINT || msg==WM_ERASEBKGND || (msg==WM_PRINTCLIENT && w)) && panelBrush && fieldBrush && ExtraTabSupported(hwnd)) {
        if(msg==WM_ERASEBKGND) return 1;
        if(msg==WM_PRINTCLIENT) { PaintFindTabs(hwnd,reinterpret_cast<HDC>(w)); return 0; }
        PAINTSTRUCT ps{}; HDC dc=BeginPaint(hwnd,&ps); if(dc) PaintFindTabs(hwnd,dc); EndPaint(hwnd,&ps); return 0;
    }
    auto result=DefSubclassProc(hwnd,msg,w,l);
    switch(msg) {
        case TCM_SETCURSEL: case TCM_SETCURFOCUS: case WM_LBUTTONUP: case WM_KEYUP:
        case WM_SETFOCUS: case WM_KILLFOCUS: case WM_UPDATEUISTATE: InvalidateRect(hwnd,nullptr,FALSE); break;
    }
    return result;
}
bool IsNativeFormInput(const std::wstring& cls) {
    return cls==L"Edit" || cls==L"ComboBox" || cls==L"ListBox" || cls==L"Button" ||
           cls==L"SysTabControl32" || cls==L"_wx_SysTabCtl32" || cls==L"msctls_trackbar32" || cls==L"msctls_updown32";
}
bool HasNativeFormChildren(HWND hwnd) {
    for(HWND c=GetWindow(hwnd,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT))
        if(IsNativeFormInput(common::Class(c))) return true;
    return false;
}
void InstallExtraParent(HWND hwnd,bool fill) {
    if(!hwnd || !OwnThread(hwnd)) return;
    DWORD_PTR old=0;
    if(GetWindowSubclass(hwnd,ExtraDialogProc,extraDialogId,&old) && (old || !fill)) return;
    if(SetWindowSubclass(hwnd,ExtraDialogProc,extraDialogId,fill?1:0)) {
        ++dialogParents; InvalidateRect(hwnd,nullptr,TRUE);
    }
}
// Weather-only helpers. Do not edit the approved main toolbar or Find routines.
constexpr UINT_PTR weatherToolbarId=subclassId+32, weatherParentId=subclassId+33;
constexpr wchar_t weatherControlMarker[]=L"ETS2DarkMode.v0830.WeatherChrome";
// Only the confirmed toolbar, not the graph or property canvas, is painted here.
void FillWeatherToolbarGaps(HWND hwnd,HDC dc) {
    if(!dc || !panelBrush) return;
    RECT client{}; if(!GetClientRect(hwnd,&client)) return;
    LRESULT count=SendMessageW(hwnd,TB_BUTTONCOUNT,0,0);
    if(count<=0 || count>512) { ++weatherToolbarGapSkips; return; }
    int saved=SaveDC(dc); if(!saved) { ++weatherToolbarGapSkips; return; }
    bool ok=true;
    // Exclude actual children and visible sibling controls intersecting this bar.
    for(HWND c=GetWindow(hwnd,GW_CHILD); c; c=GetWindow(c,GW_HWNDNEXT)) {
        if(!(GetWindowLongPtrW(c,GWL_STYLE)&WS_VISIBLE)) continue;
        RECT r{}; if(!GetWindowRect(c,&r)) { ok=false; break; }
        MapWindowPoints(HWND_DESKTOP,hwnd,reinterpret_cast<POINT*>(&r),2);
        if(ExcludeClipRect(dc,r.left,r.top,r.right,r.bottom)==ERROR) { ok=false; break; }
    }
    for(HWND c=GetWindow(GetParent(hwnd),GW_CHILD);ok && c;c=GetWindow(c,GW_HWNDNEXT)) {
        if(c==hwnd || !(GetWindowLongPtrW(c,GWL_STYLE)&WS_VISIBLE)) continue;
        RECT r{}, overlap{}; if(!GetWindowRect(c,&r)) { ok=false; break; }
        MapWindowPoints(HWND_DESKTOP,hwnd,reinterpret_cast<POINT*>(&r),2);
        if(IntersectRect(&overlap,&r,&client) && ExcludeClipRect(dc,overlap.left,overlap.top,overlap.right,overlap.bottom)==ERROR) ok=false;
    }
    for(int i=0;ok && i<static_cast<int>(count);++i) {
        TBBUTTON b{}; RECT r{};
        if(!SendMessageW(hwnd,TB_GETBUTTON,i,reinterpret_cast<LPARAM>(&b))) { ok=false; break; }
        if((b.fsState&TBSTATE_HIDDEN) || (b.fsStyle&BTNS_SEP)) continue;
        if(!SendMessageW(hwnd,TB_GETITEMRECT,i,reinterpret_cast<LPARAM>(&r)) || r.right<=r.left || r.bottom<=r.top ||
            ExcludeClipRect(dc,r.left,r.top,r.right,r.bottom)==ERROR) { ok=false; break; }
    }
    if(ok && FillRect(dc,&client,panelBrush)) ++weatherToolbarGapFills;
    else ++weatherToolbarGapSkips;
    RestoreDC(dc,saved);
}
LRESULT CALLBACK WeatherToolbarProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(hwnd,WeatherToolbarProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    if((msg!=WM_PAINT && !(msg==WM_PRINTCLIENT && w)) || toolbarWxPaintWindow)
        return DefSubclassProc(hwnd,msg,w,l);
    bool realPaint=msg==WM_PAINT && IsWindowVisible(hwnd) && GetUpdateRect(hwnd,nullptr,FALSE);
    LRESULT result=0;
    {
        struct WeatherScope { explicit WeatherScope(HWND h) { toolbarWxPaintWindow=h; } ~WeatherScope() { toolbarWxPaintWindow=nullptr; } } scope(hwnd);
        ++weatherToolbarScopes;
        result=DefSubclassProc(hwnd,msg,w,l);
    }
    if(realPaint && IsWindow(hwnd) && IsWindowVisible(hwnd)) {
        HDC dc=GetDCEx(hwnd,nullptr,DCX_CACHE|DCX_CLIPCHILDREN|DCX_CLIPSIBLINGS);
        if(dc) { FillWeatherToolbarGaps(hwnd,dc); ReleaseDC(hwnd,dc); }
        else ++weatherToolbarGapSkips;
    }
    return result;
}
LRESULT CALLBACK WeatherControlParentProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(hwnd,WeatherControlParentProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    if((msg==WM_CTLCOLORSTATIC || msg==WM_CTLCOLOREDIT || msg==WM_CTLCOLORLISTBOX) && w && l && panelBrush && fieldBrush) {
        HWND child=reinterpret_cast<HWND>(l);
        if(GetPropW(child,weatherControlMarker)) {
            auto cls=common::Class(child);
            bool label=cls==L"Static" && IsTextStatic(child);
            bool input=cls==L"Edit" || cls==L"ListBox" || cls==L"ComboLBox";
            if(label || input) {
                HDC dc=reinterpret_cast<HDC>(w);
                SetTextColor(dc,IsWindowEnabled(child)?foreground:RGB(155,155,155));
                SetBkColor(dc,label?panel:field);
                return reinterpret_cast<LRESULT>(label?panelBrush:fieldBrush);
            }
        }
    }
    return DefSubclassProc(hwnd,msg,w,l);
}
// Only actual toolbar descendants, or native siblings fully inside its band.
// This rules out the weather property grid, graphs and all of their values.
bool InWeatherToolbar(HWND hwnd) {
    HWND root=GetAncestor(hwnd,GA_ROOT);
    for(HWND p=GetParent(hwnd);p && p!=root;p=GetParent(p)) {
        if(common::Class(p)==L"ToolbarWindow32") return GetDlgCtrlID(p)!=99;
    }
    RECT r{}; if(!GetWindowRect(hwnd,&r) || r.right<=r.left || r.bottom<=r.top) return false;
    HWND parent=GetParent(hwnd);
    for(HWND s=GetWindow(parent,GW_CHILD);s;s=GetWindow(s,GW_HWNDNEXT)) {
        if(s==hwnd || !IsWindowVisible(s) || common::Class(s)!=L"ToolbarWindow32" || GetDlgCtrlID(s)==99) continue;
        RECT bar{}; if(GetWindowRect(s,&bar) && r.left>=bar.left && r.right<=bar.right && r.top>=bar.top && r.bottom<=bar.bottom) return true;
    }
    return false;
}
void ThemeWeatherToolbarControl(HWND hwnd,const std::wstring& cls) {
    if(!InWeatherToolbar(hwnd)) return;
    bool label=cls==L"Static" && IsTextStatic(hwnd);
    bool input=cls==L"Edit" || cls==L"ComboBox" || cls==L"ListBox" || cls==L"Button" || cls==L"msctls_trackbar32" || cls==L"msctls_updown32";
    if(!label && !input) return;
    HWND parent=GetParent(hwnd);
    if(!parent || !OwnThread(parent) || !SetPropW(hwnd,weatherControlMarker,reinterpret_cast<HANDLE>(1))) return;
    if(!SetWindowSubclass(parent,WeatherControlParentProc,weatherParentId,0)) { RemovePropW(hwnd,weatherControlMarker); return; }
    if(allowWindow && input) allowWindow(hwnd,true);
    if(input) SetWindowTheme(hwnd,(cls==L"Edit" || cls==L"ComboBox")?L"DarkMode_CFD":L"DarkMode_Explorer",nullptr);
    if(cls==L"Button" && ToggleKind(ButtonKind(hwnd))) SetWindowSubclass(hwnd,ButtonPaintProc,subclassId+3,0);
    if(cls==L"msctls_trackbar32" && sliderChrome &&
       SetWindowSubclass(parent,ColorProc,subclassId,0) && InstallChrome(hwnd,ChromeRole::Slider))
        SetPropW(hwnd,sliderMarker,reinterpret_cast<HANDLE>(1));
    ++weatherChromeControls;
    InvalidateRect(hwnd,nullptr,TRUE);
}
BOOL CALLBACK ExtraDialogChild(HWND hwnd,LPARAM mode) {
    if(!OwnThread(hwnd) || GetPropW(hwnd,extraDialogApplied)) return TRUE;
    if(!SetPropW(hwnd,extraDialogApplied,reinterpret_cast<HANDLE>(1))) return TRUE;
    bool find=mode==static_cast<LPARAM>(ExtraDialog::Find);
    auto cls=common::Class(hwnd);
    const bool tab=cls==L"SysTabControl32" || cls==L"_wx_SysTabCtl32";
    if(find && (cls==L"wxWindowNR" || cls==L"wxWindow" || cls==L"#32770") && HasNativeFormChildren(hwnd))
        InstallExtraParent(hwnd,true);
    if(find && tab && ExtraTabSupported(hwnd) && SetWindowSubclass(hwnd,FindTabProc,extraTabId,0)) {
        ++dialogTabs; InvalidateRect(hwnd,nullptr,FALSE);
    }
    // Only standard controls. Weather custom property canvases, color swatches,
    // graph controls and unknown wx windows are deliberately not recolored.
    if(find && (IsNativeFormInput(cls) || (cls==L"Static" && IsTextStatic(hwnd)))) {
        HWND parent=GetParent(hwnd);
        InstallExtraParent(parent,HasNativeFormChildren(parent) || parent==GetAncestor(hwnd,GA_ROOT));
        if(cls==L"Edit" || cls==L"ComboBox" || cls==L"Button") {
            if(allowWindow) allowWindow(hwnd,true);
            SetWindowTheme(hwnd,cls==L"Edit" || cls==L"ComboBox"?L"DarkMode_CFD":L"DarkMode_Explorer",nullptr);
        }
        if(cls==L"Button" && ToggleKind(ButtonKind(hwnd))) SetWindowSubclass(hwnd,ButtonPaintProc,subclassId+3,0);
        InvalidateRect(hwnd,nullptr,TRUE);
    }
    if(!find && cls==L"ToolbarWindow32" && toolbarTheme && GetDlgCtrlID(hwnd)!=99) {
        // Reuse the native painter on this additional toolbar, without invoking
        // the main toolbar's ID-99 specific late-gap or extra-icon algorithms.
        SetWindowTheme(hwnd,L"",L"");
        if(SetPropW(hwnd,toolbarMarker,reinterpret_cast<HANDLE>(1))) {
            HWND parent=GetParent(hwnd);
            if(parent && OwnThread(parent)) SetWindowSubclass(parent,ColorProc,subclassId,0);
            SetWindowSubclass(hwnd,ColorProc,subclassId,0);
            InstallExtraParent(hwnd,true);
            InstallChrome(hwnd,ChromeRole::Toolbar); ++weatherToolbars;
            if(weatherToolbarRefine) SetWindowSubclass(hwnd,WeatherToolbarProc,weatherToolbarId,0);
            InvalidateRect(hwnd,nullptr,TRUE);
        }
    }
    if(!find && weatherToolbarRefine) ThemeWeatherToolbarControl(hwnd,cls);
    return TRUE;
}
BOOL CALLBACK ExtraDialogRoot(HWND hwnd,LPARAM) {
    if(!OwnThread(hwnd) || !IsWindowVisible(hwnd)) return TRUE;
    auto cls=common::Class(hwnd);
    if(cls!=L"wxWindowNR" && cls!=L"#32770" && cls!=L"wxWindow") return TRUE;
    wchar_t title[128]{}; if(!GetWindowTextW(hwnd,title,128)) return TRUE;
    bool find=findDialogTheme && common::Equals(title,L"Find");
    bool weather=weatherDialogChrome && common::Equals(title,L"Weather editor");
    if(!find && !weather) return TRUE;
    if(!GetPropW(hwnd,extraDialogApplied) && SetPropW(hwnd,extraDialogApplied,reinterpret_cast<HANDLE>(1))) {
        if(find) { ++findWindows; InstallExtraParent(hwnd,true); }
        if(weather) ++weatherWindows;
        if(weather && menuBar && GetMenu(hwnd) && Windows11OrLater()) {
            SetWindowSubclass(hwnd,MenuProc,subclassId+5,0); DrawMenuBar(hwnd);
        }
    }
    EnumChildWindows(hwnd,ExtraDialogChild,static_cast<LPARAM>(find?ExtraDialog::Find:ExtraDialog::Weather));
    return TRUE;
}

// v0.8.30: independent form pass, never a global color override.
constexpr UINT_PTR formParentId=subclassId+51, formToggleId=subclassId+52, modalLabelId=subclassId+53;
constexpr wchar_t formRootMarker[]=L"ETS2DarkMode.v0830.FormRoot";
constexpr wchar_t formControlMarker[]=L"ETS2DarkMode.v0830.FormControl";
constexpr wchar_t modalLabelMarker[]=L"ETS2DarkMode.v0830.ModalLabel";
constexpr wchar_t modalStateMarker[]=L"ETS2DarkMode.v0830.ModalState";

bool FormContainer(const std::wstring& cls) {
    return cls==L"wxWindowNR" || cls==L"wxWindow" || cls==L"#32770";
}
bool FormTextLabel(HWND hwnd) {
    if(common::Class(hwnd)!=L"Static" || !IsTextStatic(hwnd)) return false;
    return true;
}
bool Colored(COLORREF c) {
    const int r=GetRValue(c),g=GetGValue(c),b=GetBValue(c);
    return std::max({r,g,b})-std::min({r,g,b})>12;
}
LRESULT CALLBACK FormParentProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR fill) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(hwnd,FormParentProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    if(msg==WM_ERASEBKGND && w && fill && panelBrush) {
        HDC dc=reinterpret_cast<HDC>(w); RECT r{}; const int saved=SaveDC(dc);
        if(saved) { ExcludeChildren(hwnd,dc); GetClientRect(hwnd,&r); FillRect(dc,&r,panelBrush); RestoreDC(dc,saved); return 1; }
    }
    if(msg==WM_CTLCOLORDLG && w && fill && panelBrush) {
        SetBkColor(reinterpret_cast<HDC>(w),panel); SetTextColor(reinterpret_cast<HDC>(w),foreground);
        return reinterpret_cast<LRESULT>(panelBrush);
    }
    if((msg==WM_CTLCOLORSTATIC || msg==WM_CTLCOLOREDIT || msg==WM_CTLCOLORLISTBOX) && w && l && panelBrush && fieldBrush) {
        HWND child=reinterpret_cast<HWND>(l);
        if(GetPropW(child,formControlMarker)) {
            auto cls=common::Class(child);
            bool label=FormTextLabel(child);
            bool input=cls==L"Edit" || cls==L"ListBox" || cls==L"ComboLBox";
            if(label || input) {
                // Let the application supply its intended colors first. Preserve
                // axis fields, custom swatches, and patterned/unknown brushes.
                auto original=DefSubclassProc(hwnd,msg,w,l);
                HDC dc=reinterpret_cast<HDC>(w); LOGBRUSH lb{};
                if(Colored(GetBkColor(dc)) || (original &&
                    (GetObjectW(reinterpret_cast<HBRUSH>(original),sizeof(lb),&lb)!=sizeof(lb) ||
                     lb.lbStyle!=BS_SOLID || Colored(lb.lbColor)))) { ++formPreserved; return original; }
                SetBkColor(dc,label?panel:field);
                SetTextColor(dc,IsWindowEnabled(child)?foreground:RGB(155,155,155));
                ++formColors; return reinterpret_cast<LRESULT>(label?panelBrush:fieldBrush);
            }
        }
    }
    return DefSubclassProc(hwnd,msg,w,l);
}
void InstallFormParent(HWND hwnd,bool fill) {
    if(!hwnd || !OwnThread(hwnd)) return;
    DWORD_PTR old=0;
    if(GetWindowSubclass(hwnd,FormParentProc,formParentId,&old) && (old || !fill)) return;
    if(SetWindowSubclass(hwnd,FormParentProc,formParentId,fill?1:0)) {
        ++formParents; InvalidateRect(hwnd,nullptr,TRUE);
    }
}
BOOL CALLBACK FormChild(HWND hwnd,LPARAM param) {
    if(!OwnThread(hwnd)) return TRUE;
    const auto role=static_cast<FormRole>(param); const auto cls=common::Class(hwnd);
    const bool container=FormContainer(cls) && HasNativeFormChildren(hwnd);
    if(container) InstallFormParent(hwnd,true);
    if(GetPropW(hwnd,formControlMarker)) return TRUE;
    const bool label=FormTextLabel(hwnd), edit=cls==L"Edit", combo=cls==L"ComboBox", button=cls==L"Button";
    const bool list=cls==L"ListBox" || cls==L"ComboLBox", lv=cls==L"SysListView32", tree=cls==L"SysTreeView32";
    const bool tab=cls==L"SysTabControl32" || cls==L"_wx_SysTabCtl32";
    const bool slider=cls==L"msctls_trackbar32", spin=cls==L"msctls_updown32";
    if(!(label||edit||combo||button||list||lv||tree||tab||slider||spin)) return TRUE;
    if(!SetPropW(hwnd,formControlMarker,reinterpret_cast<HANDLE>(1))) return TRUE;
    HWND parent=GetParent(hwnd);
    InstallFormParent(parent,FormContainer(common::Class(parent)) && HasNativeFormChildren(parent));
    // Node edit fields use meaningful per-axis colors. Leave their native theme
    // untouched and only replace a neutral background in the parent callback.
    if((edit && role!=FormRole::Node) || combo || button || list || lv || tree || spin || slider) {
        if(allowWindow) { allowWindow(hwnd,true); SetWindowTheme(hwnd,(edit||combo)?L"DarkMode_CFD":L"DarkMode_Explorer",nullptr); }
    }
    if(button && ToggleKind(ButtonKind(hwnd)) && !(GetWindowLongPtrW(hwnd,GWL_STYLE)&(BS_ICON|BS_BITMAP)))
        SetWindowSubclass(hwnd,ButtonPaintProc,formToggleId,0);
    if(lv && !(GetWindowLongPtrW(hwnd,GWL_STYLE)&LVS_OWNERDRAWFIXED)) {
        ListView_SetBkColor(hwnd,panel); ListView_SetTextBkColor(hwnd,panel); ListView_SetTextColor(hwnd,foreground);
    }
    if(tree) { TreeView_SetBkColor(hwnd,panel); TreeView_SetTextColor(hwnd,foreground); }
    if(tab && ExtraTabSupported(hwnd)) SetWindowSubclass(hwnd,FindTabProc,extraTabId,0);
    // The brush material preview and other custom wx canvases have no native
    // form-child role and are deliberately left in their original colors.
    ++formControls; InvalidateRect(hwnd,nullptr,TRUE); return TRUE;
}
BOOL CALLBACK RequestedFormRoot(HWND hwnd,LPARAM) {
    if(!OwnThread(hwnd) || !IsWindowVisible(hwnd)) return TRUE;
    const auto role=RequestedForm(hwnd);
    if(role==FormRole::Node) nodeDialogVisible=true;
    if(!FormEnabled(role)) return TRUE;
    if(!GetPropW(hwnd,formRootMarker) && SetPropW(hwnd,formRootMarker,reinterpret_cast<HANDLE>(1))) {
        if(role==FormRole::Item) ++itemFormRoots;
        if(role==FormRole::Node) ++nodeFormRoots;
        if(role==FormRole::Brush) ++brushFormRoots;
        BOOL yes=TRUE;
        DwmSetWindowAttribute(hwnd,static_cast<DWMWINDOWATTRIBUTE>(20),&yes,sizeof(yes));
        DwmSetWindowAttribute(hwnd,static_cast<DWMWINDOWATTRIBUTE>(35),&panel,sizeof(panel));
        DwmSetWindowAttribute(hwnd,static_cast<DWMWINDOWATTRIBUTE>(36),&foreground,sizeof(foreground));
        InstallFormParent(hwnd,true);
    }
    EnumChildWindows(hwnd,FormChild,static_cast<LPARAM>(role));
    return TRUE;
}
// Disabled static labels only: retain all approved native toolbar rendering
// (including icon correction) and forward every enabled-state paint unchanged.
bool ModalLabelDisabled(HWND hwnd) {
    HWND toolbar=GetParent(hwnd), root=GetAncestor(hwnd,GA_ROOT);
    return nodeDialogVisible || !IsWindowEnabled(hwnd) || (toolbar && !IsWindowEnabled(toolbar)) || (root && !IsWindowEnabled(root));
}
void PaintModalLabel(HWND hwnd,HDC dc) {
    if(!dc) return;
    int saved=SaveDC(dc); if(!saved) return;
    RECT r{}; GetClientRect(hwnd,&r); FillRect(dc,&r,panelBrush);
    HFONT font=reinterpret_cast<HFONT>(SendMessageW(hwnd,WM_GETFONT,0,0));
    if(font) SelectObject(dc,font);
    wchar_t text[512]{}; GetWindowTextW(hwnd,text,512);
    SetTextColor(dc,RGB(165,165,165)); SetBkMode(dc,TRANSPARENT);
    const auto style=GetWindowLongPtrW(hwnd,GWL_STYLE);
    UINT flags=DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS;
    if((style&SS_TYPEMASK)==SS_CENTER) flags|=DT_CENTER;
    else if((style&SS_TYPEMASK)==SS_RIGHT) flags|=DT_RIGHT;
    if(style&SS_NOPREFIX) flags|=DT_NOPREFIX;
    if(SendMessageW(hwnd,WM_QUERYUISTATE,0,0)&UISF_HIDEACCEL) flags|=DT_HIDEPREFIX;
    DrawTextW(dc,text,-1,&r,flags); RestoreDC(dc,saved); ++modalLabelPaints;
}
LRESULT CALLBACK ModalLabelProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(hwnd,ModalLabelProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    if((msg==WM_PAINT || msg==WM_ERASEBKGND || (msg==WM_PRINTCLIENT && w)) && panelBrush && ModalLabelDisabled(hwnd)) {
        if(msg==WM_ERASEBKGND) return 1;
        if(msg==WM_PRINTCLIENT) { PaintModalLabel(hwnd,reinterpret_cast<HDC>(w)); return 0; }
        PAINTSTRUCT ps{}; HDC dc=BeginPaint(hwnd,&ps); if(dc) PaintModalLabel(hwnd,dc); EndPaint(hwnd,&ps); return 0;
    }
    auto result=DefSubclassProc(hwnd,msg,w,l);
    if(msg==WM_ENABLE || msg==WM_SETTEXT || msg==WM_SETFONT) InvalidateRect(hwnd,nullptr,FALSE);
    return result;
}
constexpr UINT_PTR modalOwnerId=subclassId+55;
LRESULT CALLBACK ModalOwnerProc(HWND hwnd,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR) {
    if(msg==WM_NCDESTROY) { RemoveWindowSubclass(hwnd,ModalOwnerProc,id); return DefSubclassProc(hwnd,msg,w,l); }
    const auto result=DefSubclassProc(hwnd,msg,w,l);
    if(msg==WM_ENABLE && IsWindow(hwnd) && modalToolbarLabels) {
        ++modalOwnerTransitions;
        HWND toolbar=GetDlgItem(hwnd,99);
        if(toolbar && GetParent(toolbar)==hwnd && common::Class(toolbar)==L"ToolbarWindow32") {
            for(HWND c=GetWindow(toolbar,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT))
                if(GetPropW(c,modalLabelMarker)) InvalidateRect(c,nullptr,FALSE);
        }
    }
    return result;
}
void RefreshModalToolbarLabels(HWND main) {
    if(!modalToolbarLabels || !useColors || !toolbarTheme) return;
    DWORD_PTR ownerData=0;
    if(!GetWindowSubclass(main,ModalOwnerProc,modalOwnerId,&ownerData))
        SetWindowSubclass(main,ModalOwnerProc,modalOwnerId,0);
    HWND toolbar=GetDlgItem(main,99);
    if(!toolbar || GetParent(toolbar)!=main || common::Class(toolbar)!=L"ToolbarWindow32") return;
    for(HWND c=GetWindow(toolbar,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT)) {
        if(!OwnThread(c) || !FormTextLabel(c)) continue;
        if(!GetPropW(c,modalLabelMarker)) {
            if(!SetWindowSubclass(c,ModalLabelProc,modalLabelId,0)) continue;
            SetPropW(c,modalLabelMarker,reinterpret_cast<HANDLE>(1)); ++modalLabelInstalls;
        }
        ULONG_PTR state=ModalLabelDisabled(c)?2u:1u;
        if(reinterpret_cast<ULONG_PTR>(GetPropW(c,modalStateMarker))!=state) {
            SetPropW(c,modalStateMarker,reinterpret_cast<HANDLE>(state));
            // No initial normal-state repaint: only enter/leave modal styling.
            if(state==2u || GetPropW(c,modalLabelMarker)==reinterpret_cast<HANDLE>(2)) InvalidateRect(c,nullptr,FALSE);
            SetPropW(c,modalLabelMarker,reinterpret_cast<HANDLE>(state));
        }
    }
}

BOOL CALLBACK Child(HWND hwnd, LPARAM) { ThemeWindow(hwnd); return TRUE; }
BOOL CALLBACK Top(HWND hwnd, LPARAM) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd,&pid);
    if (pid == GetCurrentProcessId()) { ThemeWindow(hwnd); EnumChildWindows(hwnd,Child,0); }
    return TRUE;
}
}

// A thread-specific documented Windows hook. No remote memory writes or global hooks.
extern "C" __declspec(dllexport) LRESULT CALLBACK ThemeHook(int code, WPARAM wp, LPARAM lp) {
    if (code >= 0 && lp && !inPulse) {
        const auto* msg = reinterpret_cast<const CWPSTRUCT*>(lp);
        // RegisterWindowMessage returns the same ID across processes in this session.
        static const UINT pulse = RegisterWindowMessageW(common::messageName);
        if (pulse && msg->message == pulse && msg->wParam == common::magic) {
            inPulse = true;
            try {
                if (HostIsGame() && common::IsEditorTitle(msg->hwnd)) {
                    std::call_once(initOnce, Initialize);
                    if (ready) {
                        static bool infoImportsAttempted=false;
                        if((infoGdi || infoBlit || (toolbarWxBackground && toolbarTheme && toolbarNativePaint && useColors)) && !infoImportsAttempted) { infoImportsAttempted=true; InstallInfoImports(); }
                        ThemeWindow(msg->hwnd);
                        EnumWindows(Top,0); // ThemeWindow enforces same-thread ownership.
                        if(browserScrollbarRedirect && browserScrollbarStartupRefresh && nativeScrollbarTheme)
                            EnumWindows(RefreshBrowserScrollRoot,0);
                        if(useColors && paintPanels && (findDialogTheme || weatherDialogChrome))
                            EnumWindows(ExtraDialogRoot,0);
                        nodeDialogVisible=false;
                        if(useColors && paintPanels && (itemDialogs || nodeDialogs || brushDialog || modalToolbarLabels))
                            EnumWindows(RequestedFormRoot,0);
                        RefreshModalToolbarLabels(msg->hwnd);
                        if(polishFrames || polishScrollbars || uiMapSplitterPolish || uiMapDividerPolish || uiMapHorizontalSeam) EnumWindows(PolishRoot,0);
                        if(browserDockHover) EnumWindows(InstallBrowserDockHover,0);
                        SavePaintStats();
                        SetPropW(msg->hwnd, common::ackProp, reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(msg->lParam)));
                    }
                }
            } catch (...) { /* Never propagate C++ exceptions through a window hook. */ }
            inPulse = false;
        }
    }
    return CallNextHookEx(nullptr,code,wp,lp);
}
BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) selfModule = module;
    return TRUE;
}
