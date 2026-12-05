# LegendBox - MSYS2 (C:\msys64) + Ninja build helper
# Usage: .\build-msys2.ps1 configure   /   .\build-msys2.ps1
$env:PATH = 'C:\Windows\System32;C:\Windows;C:\msys64\mingw64\bin;C:\msys64\usr\bin'
$env:MSYSTEM = 'MINGW64'
$env:MSYSTEM_PREFIX = 'C:/msys64/mingw64'
$env:MSYSTEM_CHOST = 'x86_64-w64-mingw32'

$CMAKE = 'C:\msys64\mingw64\bin\cmake.exe'
$NINJA = 'C:\msys64\mingw64\bin\ninja.exe'
$ROOT = $PSScriptRoot
$BUILD = Join-Path $ROOT 'build'

if ($args[0] -eq 'configure') {
    & $CMAKE -S $ROOT -B $BUILD -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=(Join-Path $BUILD 'artifacts') -DCMAKE_C_COMPILER='C:/msys64/mingw64/bin/gcc.exe' -DCMAKE_CXX_COMPILER='C:/msys64/mingw64/bin/g++.exe'
} else {
    & $NINJA -C $BUILD -j4
}
