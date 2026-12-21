# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 Zefyro-N
# Windows end-to-end smoke for the v0.6 control scheme:
#   launch exe -> Title (Enter) -> Select (Enter) -> Battle
#   -> P1 hold D (forward) -> P2 hold LEFT (forward) -> P1 tap J (claw)
#   -> P1 tap K (heavy) -> P1 hold W + tap K (slam) -> P1 hold S + tap J (feint)
# Sends real key events ONLY while the game window is the foreground window;
# saves PrintWindow screenshots; cleans up the processes it started.
# Usage: powershell -ExecutionPolicy Bypass -File .\tools\e2e_windows_input.ps1
param(
    [string]$Target = "cpp",       # "cpp" | path to an exe
    [string]$OutPrefix = "",
    [string]$ShotsDir = ""
)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
using System.Text;
public class JmiE2E {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr hWnd, StringBuilder sb, int n);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT r);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hWnd, IntPtr hdc, uint flags);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint mapType);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
}
"@
[JmiE2E]::SetProcessDPIAware() | Out-Null
$root = Split-Path -Parent $PSScriptRoot
if (-not $ShotsDir) { $ShotsDir = "D:\PI\work\shots\$(Get-Date -Format 'yyyy-MM-dd')" }
New-Item -ItemType Directory -Force -Path $ShotsDir | Out-Null
if (-not $OutPrefix) { $OutPrefix = "cpp" }
$titlePattern = "*Kimi Clash*"

function FgInfo {
    $h = [JmiE2E]::GetForegroundWindow()
    $sb = New-Object System.Text.StringBuilder 256
    [JmiE2E]::GetWindowText($h, $sb, 256) | Out-Null
    return @{ Hwnd = $h; Title = $sb.ToString() }
}
function SaveShot([IntPtr]$hwnd, [string]$name) {
    $r = New-Object JmiE2E+RECT
    [JmiE2E]::GetWindowRect($hwnd, [ref]$r) | Out-Null
    $w = $r.Right - $r.Left; $h = $r.Bottom - $r.Top
    $bmp = New-Object System.Drawing.Bitmap($w, $h)
    $g = [System.Drawing.Graphics]::FromImage($bmp); $hdc = $g.GetHdc()
    $ok = [JmiE2E]::PrintWindow($hwnd, $hdc, 2)
    $g.ReleaseHdc($hdc); $g.Dispose()
    $path = Join-Path $ShotsDir $name
    $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose()
    "shot: $path (ok=$ok ${w}x${h})"
}
function GuardForeground {
    $fg = FgInfo
    if ($fg.Title -notlike $titlePattern) { throw "ABORT: foreground window is '$($fg.Title)', not the game" }
}
function SendDown([byte]$vk, [bool]$ext = $false) {
    GuardForeground
    $scan = [byte]([JmiE2E]::MapVirtualKey($vk, 0))
    $flags = 0; if ($ext) { $flags = 1 }
    [JmiE2E]::keybd_event($vk, $scan, $flags, [UIntPtr]::Zero)
}
function SendUp([byte]$vk, [bool]$ext = $false) {
    GuardForeground
    $scan = [byte]([JmiE2E]::MapVirtualKey($vk, 0))
    $flags = 2; if ($ext) { $flags = 3 }
    [JmiE2E]::keybd_event($vk, $scan, $flags, [UIntPtr]::Zero)
}
function SendVk([byte]$vk, [int]$holdMs, [bool]$ext = $false) {
    GuardForeground
    $scan = [byte]([JmiE2E]::MapVirtualKey($vk, 0))
    $flags = 0; if ($ext) { $flags = 1 }
    [JmiE2E]::keybd_event($vk, $scan, $flags, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds $holdMs
    GuardForeground
    [JmiE2E]::keybd_event($vk, $scan, ($flags -bor 2), [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 90
}

$existing = @(Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowTitle -like $titlePattern -and $_.MainWindowHandle -ne 0 })
if ($existing.Count -gt 0) { "ABORT: a game window is already open (pid=$($existing[0].Id)); close it first"; exit 2 }
$beforePids = @(Get-Process -Name JiMiFight -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Id)

$exe = if ($Target -eq "cpp") { Join-Path $root "build\bin\Release\JiMiFightCpp.exe" } else { $Target }
if (-not (Test-Path $exe)) { "ABORT: exe not found: $exe"; exit 2 }
$proc = Start-Process -FilePath $exe -PassThru

try {
    Start-Sleep -Milliseconds 3200
    $game = Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowTitle -like $titlePattern -and $_.MainWindowHandle -ne 0 } | Select-Object -First 1
    if ($null -eq $game) { throw "FAIL: game window not found" }
    "window title: $($game.MainWindowTitle)"
    $fg = FgInfo
    "foreground  : '$($fg.Title)' is_game=$($fg.Hwnd -eq $game.MainWindowHandle)"
    SaveShot $game.MainWindowHandle "e2e_${OutPrefix}_1_title.png"

    SendVk 0x0D 80 $false            # Enter: Title -> Select
    Start-Sleep -Milliseconds 350
    SaveShot $game.MainWindowHandle "e2e_${OutPrefix}_2_select.png"
    SendVk 0x0D 80 $false            # Enter: Select both confirmed -> Battle
    Start-Sleep -Milliseconds 450
    SaveShot $game.MainWindowHandle "e2e_${OutPrefix}_3_battle_start.png"

    SendVk 0x44 300 $false           # P1 hold D (forward)
    SendVk 0x25 300 $true            # P2 hold LEFT (forward, extended key)
    Start-Sleep -Milliseconds 150
    SaveShot $game.MainWindowHandle "e2e_${OutPrefix}_4_after_move.png"

    SendVk 0x4A 60 $false            # P1 tap J (claw: fires on press)
    Start-Sleep -Milliseconds 110
    SaveShot $game.MainWindowHandle "e2e_${OutPrefix}_5_claw.png"
    Start-Sleep -Milliseconds 450

    SendVk 0x4B 60 $false            # P1 tap K (heavy)
    Start-Sleep -Milliseconds 260
    SaveShot $game.MainWindowHandle "e2e_${OutPrefix}_6_heavy.png"
    Start-Sleep -Milliseconds 450

    SendDown 0x57 $false             # P1 hold W (up modifier)
    Start-Sleep -Milliseconds 55
    SendVk 0x4B 50 $false            # + K -> slam
    SendUp 0x57 $false
    Start-Sleep -Milliseconds 360
    SaveShot $game.MainWindowHandle "e2e_${OutPrefix}_7_slam.png"
    Start-Sleep -Milliseconds 700

    SendDown 0x53 $false             # P1 hold S (down = guard / feint modifier)
    Start-Sleep -Milliseconds 45
    SendDown 0x4A $false             # + J -> feint
    Start-Sleep -Milliseconds 80
    SaveShot $game.MainWindowHandle "e2e_${OutPrefix}_8_feint.png"
    SendUp 0x4A $false
    SendUp 0x53 $false
    Start-Sleep -Milliseconds 250
    "e2e done"
}
finally {
    $targets = @(Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowTitle -like $titlePattern -and $beforePids -notcontains $_.Id })
    if ($proc -and -not $proc.HasExited) { $targets = @($targets) + $proc }
    $targets = @($targets | Sort-Object Id -Unique)
    $targets | ForEach-Object { Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue }
    Start-Sleep -Milliseconds 400
    "cleanup: removed $($targets.Count) process(es)"
}
