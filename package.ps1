# SPDX-FileCopyrightText: 2026 Zefyro-N
# SPDX-License-Identifier: MIT
# Build a Windows portable folder + zip for JiMiFightCpp.
# Output:
#   dist\JiMiFightCpp-v<Version>-win64-portable\
#   dist\JiMiFightCpp-v<Version>-win64-portable.zip
# Usage:
#   powershell -ExecutionPolicy Bypass -File .\package.ps1
#   powershell -ExecutionPolicy Bypass -File .\package.ps1 -Cmake "C:\path\to\cmake.exe"
param(
    [string]$Cmake = "",
    [string]$Version = "0.8.3"
)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $Root

if (-not $Cmake) {
    $found = Get-Command cmake -ErrorAction SilentlyContinue
    if ($found) { $Cmake = $found.Source }
}
$builtExe = Join-Path $Root "build\bin\Release\JiMiFightCpp.exe"
if ($Cmake) {
    & $Cmake --preset vs2026-x64
    if ($LASTEXITCODE -ne 0) { throw "CMake configure failed (exit $LASTEXITCODE)" }
    & $Cmake --build --preset release
    if ($LASTEXITCODE -ne 0) { throw "CMake build failed (exit $LASTEXITCODE)" }
} elseif (-not (Test-Path $builtExe)) {
    throw "cmake not found and no existing build. Pass -Cmake or run cmake --preset vs2026-x64 first."
}
if (-not (Test-Path $builtExe)) {
    throw "Release executable not found: $builtExe"
}

$Name = "JiMiFightCpp-v$Version-win64-portable"
$Dist = Join-Path $Root "dist"
$Stage = Join-Path $Dist $Name
if (Test-Path $Stage) { Remove-Item $Stage -Recurse -Force }
New-Item -ItemType Directory -Force -Path $Stage | Out-Null

Copy-Item $builtExe (Join-Path $Stage "JiMiFightCpp.exe")
$dlls = @(
    "sfml-audio-2.dll",
    "sfml-graphics-2.dll",
    "sfml-window-2.dll",
    "sfml-system-2.dll",
    "openal32.dll"
)
foreach ($dll in $dlls) {
    $src = Join-Path $Root "build\bin\Release\$dll"
    if (-not (Test-Path $src)) { $src = Join-Path $Root "third_party\SFML-2.6.1\bin\$dll" }
    if (-not (Test-Path $src)) { throw "Missing runtime DLL: $dll" }
    Copy-Item $src (Join-Path $Stage $dll)
}
Copy-Item (Join-Path $Root "assets") (Join-Path $Stage "assets") -Recurse
Copy-Item (Join-Path $Root "docs\README-portable.txt") (Join-Path $Stage "README.txt")
Copy-Item (Join-Path $Root "LICENSE") $Stage
Copy-Item (Join-Path $Root "AUTHORS") $Stage
New-Item -ItemType Directory -Force -Path (Join-Path $Stage "docs") | Out-Null
$gdd = Get-ChildItem (Join-Path $Root "docs") -Filter "*.md" | Select-Object -First 1
if ($gdd) { Copy-Item $gdd.FullName (Join-Path $Stage "docs") }

$Zip = Join-Path $Dist "$Name.zip"
if (Test-Path $Zip) { Remove-Item $Zip -Force }
Compress-Archive -Path $Stage -DestinationPath $Zip -Force

"portable folder: $Stage"
"portable zip   : $Zip"
Get-Item $Zip | Select-Object FullName, Length | Format-List
