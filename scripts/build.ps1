# SPDX-License-Identifier: GPL-3.0-or-later
# Run in PowerShell 7, x64. The paths refer to Qt's MinGW kit and matching compiler.
param(
    [Parameter(Mandatory)][string]$Qt,
    [Parameter(Mandatory)][string]$MinGW,
    [string]$SdlArchive,
    [int]$Jobs = 6
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$Qt = (Resolve-Path -LiteralPath $Qt).Path
$MinGW = (Resolve-Path -LiteralPath $MinGW).Path
$work = "$root/build"
$b = "$work/app"
$sdk = "$work/sdk"
$sdl = "$work/SDL2-2.32.10"
$lib = "$work/sdl/Release"
$oldPath = $env:Path
foreach ($dir in $root,$Qt,$MinGW) {
    if ($dir -match '\s') { throw 'Use build and kit directories without spaces.' }
}
try {
    & "$PSScriptRoot/build-sdl.ps1" -Archive $SdlArchive
    $env:Path = "$MinGW/bin;$Qt/bin;$oldPath"
    $null = New-Item -ItemType Directory -Force "$sdk/include/SDL2",$b
    Copy-Item "$sdl/include/*.h" "$sdk/include/SDL2"
    gcc -O2 "-I$sdk/include/SDL2" -c "$sdl/src/main/windows/SDL_windows_main.c" -o "$sdk/main.o"
    if ($LASTEXITCODE) { throw 'SDLmain compile failed' }
    ar rcs "$sdk/libSDL2main.a" "$sdk/main.o"
    if ($LASTEXITCODE) { throw 'SDLmain archive failed' }

    $flags = '-O2 -DNDEBUG'
    foreach ($dir in $root,$Qt,$MinGW) {
        $flags += " -ffile-prefix-map=$($dir.Replace('\','/'))=."
        $flags += " -ffile-prefix-map=$dir=."
    }
    $config = @(
        '-G', 'Ninja', '-S', $root, '-B', $b, "-DCMAKE_PREFIX_PATH=$Qt",
        '-DCMAKE_BUILD_TYPE=Release', "-DCMAKE_CXX_FLAGS_RELEASE=$flags",
        '-DCMAKE_EXE_LINKER_FLAGS=-s', '-DPORTABLE_WIN=ON', '-DCHECK_FOR_UPDATES=OFF',
        "-DSDL2_INCLUDE_DIR=$sdk/include", "-DSDL2_LIBRARY=$lib/SDL2.dll",
        "-DSDL2MAIN_LIBRARY=$sdk/libSDL2main.a", "-DSDL2_DLL_LOCATION_DIR=$lib"
    )
    cmake @config
    if ($LASTEXITCODE) { throw 'HandleX configure failed' }
    cmake --build $b --target antimicrox updateqm --parallel $Jobs
    if ($LASTEXITCODE) { throw 'HandleX build failed' }
    windres -I "$root/src" -i "$root/src/antimicrox_windows_icon.rc" -o "$b/launcher-icon.o" -O coff
    if ($LASTEXITCODE) { throw 'Launcher resources failed' }
    g++ -std=c++17 -s -Os -static -mwindows -municode "$root/src/Launcher.cpp" "$b/launcher-icon.o" -o "$b/HandleX.exe"
    if ($LASTEXITCODE) { throw 'Launcher build failed' }
} finally {
    $env:Path = $oldPath
}
