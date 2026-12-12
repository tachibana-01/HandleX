# SPDX-License-Identifier: GPL-3.0-or-later
# Build a fresh archive from an explicit list. Never harvest a running installation.
param(
    [Parameter(Mandatory)][string]$Qt,
    [Parameter(Mandatory)][string]$MinGW,
    [string]$Destination
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$build = "$root/build"
$Qt = (Resolve-Path -LiteralPath $Qt).Path
$MinGW = (Resolve-Path -LiteralPath $MinGW).Path
if (!$Destination) { $Destination = "$build/dist" }
$null = New-Item -Type Directory -Force $Destination
$version = (Get-Item "$build/app/HandleX.exe").VersionInfo.ProductVersion
if (!$version -or (Get-Item "$build/app/bin/antimicrox.exe").VersionInfo.ProductVersion -ne $version) {
    throw 'Build the matching launcher and application first'
}
$name = "HandleX-$version-windows-x64"
$stage = Join-Path $build "package-$([guid]::NewGuid().ToString('N'))"
$package = "$stage/$name"
$bin = "$package/runtime/HandleX/bin"
$data = "$package/runtime/HandleX/share/antimicrox"
$zip = "$Destination/$name.zip"
if (Test-Path -LiteralPath $zip) { throw "Already exists: $zip. Use another destination." }
$null = New-Item -Type Directory -Force "$bin/platforms","$data/translations","$package/licenses","$package/profiles","$package/layouts"
Copy-Item "$build/app/HandleX.exe" $package
Copy-Item "$build/app/bin/antimicrox.exe" "$bin/HandleX.exe"
Copy-Item "$build/sdl/Release/SDL2.dll" $bin
foreach ($dll in 'Core','Gui','Widgets','Network') {
    Copy-Item "$Qt/bin/Qt6$dll.dll" $bin
}
Copy-Item "$Qt/plugins/platforms/qwindows.dll" "$bin/platforms"
Set-Content "$bin/qt.conf" @('[Paths]', 'Prefix=.', 'Plugins=.') -Encoding ascii
foreach ($dll in 'libgcc_s_seh-1.dll','libstdc++-6.dll','libwinpthread-1.dll') {
    Copy-Item "$MinGW/bin/$dll" $bin
}
Copy-Item "$root/share/gamecontrollerdb_windows.txt" "$data/gamecontrollerdb.txt"
Copy-Item "$root/share/LICENSE_SDL_GameControllerDB" $data
foreach ($ts in (Get-ChildItem "$root/share/antimicrox/translations" -Filter 'antimicrox_*.ts')) {
    Copy-Item "$build/app/share/antimicrox/translations/$($ts.BaseName).qm" "$data/translations"
}
Copy-Item "$Qt/translations/qtbase_zh_CN.qm" "$data/translations"
Copy-Item "$root/LICENSE","$root/THIRD_PARTY.md","$root/README.md" $package
Copy-Item "$root/licenses/*.txt" "$package/licenses"
[System.IO.Compression.ZipFile]::CreateFromDirectory($stage,$zip)
Get-FileHash -LiteralPath $zip
