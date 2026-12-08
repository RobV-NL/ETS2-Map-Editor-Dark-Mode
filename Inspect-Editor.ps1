# Read-only window inspection. No DLL injection, game writes, or admin rights.
$ErrorActionPreference = 'Stop'
if (-not ('ETS2WindowInspectionV03' -as [type])) {
Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Text;

public static class ETS2WindowInspectionV03 {
    private delegate bool EnumProc(IntPtr h, IntPtr param);
    [DllImport("user32.dll")] private static extern bool EnumWindows(EnumProc fn, IntPtr p);
    [DllImport("user32.dll")] private static extern bool EnumChildWindows(IntPtr h, EnumProc fn, IntPtr p);
    [DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] private static extern int GetWindowText(IntPtr h, StringBuilder s, int count);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] private static extern int GetClassName(IntPtr h, StringBuilder s, int count);
    [DllImport("user32.dll")] private static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] private static extern IntPtr GetParent(IntPtr h);
    [DllImport("user32.dll")] private static extern int GetDlgCtrlID(IntPtr h);
    [DllImport("user32.dll", EntryPoint="GetWindowLongW")] private static extern int GetWindowLong(IntPtr h, int index);
    [StructLayout(LayoutKind.Sequential)] private struct Rect { public int Left, Top, Right, Bottom; }
    [DllImport("user32.dll")] private static extern bool GetWindowRect(IntPtr h, out Rect r);
    private static string Title(IntPtr h) { var s = new StringBuilder(512); GetWindowText(h,s,s.Capacity); return s.ToString(); }
    private static string ClassName(IntPtr h) { var s = new StringBuilder(256); GetClassName(h,s,s.Capacity); return s.ToString(); }
    private static string Clean(string s) { return s.Replace('\r',' ').Replace('\n',' ').Replace('\t',' '); }
    public static string Capture() {
        var pids = new HashSet<uint>();
        foreach (Process p in Process.GetProcessesByName("eurotrucks2")) { using (p) { pids.Add((uint)p.Id); } }
        uint target = 0;
        EnumWindows(delegate(IntPtr h, IntPtr p) {
            uint pid; GetWindowThreadProcessId(h,out pid);
            if (pids.Contains(pid) && IsWindowVisible(h)) {
                string title = Title(h);
                title=title.Trim();
                if (title.StartsWith("*",StringComparison.Ordinal)) title=title.Substring(1).TrimStart();
                if (title.Equals("Map editor",StringComparison.OrdinalIgnoreCase) || title.StartsWith("Map editor ",StringComparison.OrdinalIgnoreCase) || title.StartsWith("Map editor-",StringComparison.OrdinalIgnoreCase)) { target=pid; return false; }
            }
            return true;
        },IntPtr.Zero);
        if (target == 0) return null;
        var report = new StringBuilder();
        report.AppendLine("ETS2 Map Editor v0.3 | READ-ONLY diagnostics | PID " + target);
        report.AppendLine("Top-level titles only; child input text intentionally omitted.");
        int count=0;
        EnumProc add = delegate(IntPtr h, IntPtr p) {
            uint pid; uint tid=GetWindowThreadProcessId(h,out pid);
            if (pid != target) return true;
            uint style=unchecked((uint)GetWindowLong(h,-16));
            uint exstyle=unchecked((uint)GetWindowLong(h,-20));
            Rect r; GetWindowRect(h,out r);
            string title=(style & 0x40000000u)==0 ? Clean(Title(h)) : "";
            report.AppendFormat("hwnd=0x{0:X} parent=0x{1:X} style=0x{2:X8} exstyle=0x{3:X8} tid={4} visible={5} id={6} rect={7},{8},{9},{10} class=\"{11}\" title=\"{12}\"\r\n",h.ToInt64(),GetParent(h).ToInt64(),style,exstyle,tid,IsWindowVisible(h)?1:0,GetDlgCtrlID(h),r.Left,r.Top,r.Right,r.Bottom,Clean(ClassName(h)),title);
            count++;
            return true;
        };
        EnumWindows(delegate(IntPtr h, IntPtr p) {
            uint pid; GetWindowThreadProcessId(h,out pid);
            if(pid==target){add(h,p);EnumChildWindows(h,add,p);}return true;
        },IntPtr.Zero);
        report.AppendLine("Total HWNDs: " + count);
        return report.ToString();
    }
}
'@
}
$report = [ETS2WindowInspectionV03]::Capture()
if (-not $report) {
    Write-Host 'No visible Map editor window found. Open the map editor and rerun this script.' -ForegroundColor Yellow
    exit 2
}
$directory = Join-Path $env:LOCALAPPDATA 'ETS2DarkMode'
New-Item -ItemType Directory -Force -Path $directory | Out-Null
$file = Join-Path $directory 'window-report-readonly.txt'
[System.IO.File]::WriteAllText($file, $report, (New-Object System.Text.UTF8Encoding($false)))
Write-Host "Report saved: $file" -ForegroundColor Green
Write-Host 'Review window titles before sharing. No game files or windows were modified.'
Start-Process explorer.exe -ArgumentList ('/select,"' + $file + '"')
