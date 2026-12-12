# SPDX-License-Identifier: GPL-3.0-or-later
# Input: SDL 2.32.10 official source archive. No driver or installation step.
param([string]$Archive)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$work = Join-Path $root 'build'
$version = '2.32.10'
$name = "SDL2-$version"
$expected = '5F5993C530F084535C65A6879E9B26AD441169B3E25D789D83287040A9CA5165'
$null = New-Item -ItemType Directory -Force $work
if (!$Archive) {
    $Archive = "$work/$name.tar.gz"
    if (!(Test-Path -LiteralPath $Archive)) {
        Invoke-WebRequest "https://github.com/libsdl-org/SDL/releases/download/release-$version/$name.tar.gz" -OutFile $Archive
    }
}
if ((Get-FileHash -LiteralPath $Archive).Hash -ne $expected) { throw 'Unexpected SDL source archive SHA-256' }
$src = Join-Path $work $name
$patch = "$root/sdl/direwolf4.patch"
$fingerprint = (Get-FileHash $patch).Hash
$stamp = "$src/.handlex-patch"
if (!(Test-Path $src)) {
    # Unused Android project links require symlink privileges on Windows.
    tar.exe -xf $Archive -C $work "--exclude=$name/android-project-ant"
    if ($LASTEXITCODE) { throw 'SDL extraction failed' }
    $oldCeiling = $env:GIT_CEILING_DIRECTORIES
    try {
        $env:GIT_CEILING_DIRECTORIES = $work
        git -C $src apply --whitespace=nowarn $patch
        if ($LASTEXITCODE -or !(Test-Path "$src/src/joystick/windows/SDL_direwolflink.h")) { throw 'SDL patch failed' }
        Set-Content $stamp $fingerprint -Encoding ascii
    } finally { $env:GIT_CEILING_DIRECTORIES = $oldCeiling }
} elseif (!(Test-Path $stamp) -or (Get-Content $stamp) -ne $fingerprint) {
    throw 'SDL sources are incomplete or the patch changed. Move build/ aside and run again.'
}
$build = Join-Path $work 'sdl'
$flags = "/O2 /Ob2 /DNDEBUG /experimental:deterministic /pathmap:$root=."
cmake -S $src -B $build -G 'Visual Studio 17 2022' -A x64 "-DCMAKE_C_FLAGS_RELEASE=$flags" -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST=OFF
if ($LASTEXITCODE) { throw 'SDL configure failed' }
cmake --build $build --config Release --target SDL2 --parallel 1
if ($LASTEXITCODE) { throw 'SDL build failed' }
