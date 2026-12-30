#!/bin/sh
# Requer git e mingw-w64 (x86_64-w64-mingw32-gcc)
set -e
cd "$(dirname "$0")"
[ -d minhook ] || git clone https://github.com/TsudaKageyu/minhook
git -C minhook checkout -q e1a9a8dc1cb777e789fe310bdf11928f86dbc81a
M=minhook/src
mkdir -p build
x86_64-w64-mingw32-gcc -O2 -s -shared -static -Iminhook/include -o build/dwmapi.dll src/main.c src/stubs.S src/dwmapi.def $M/buffer.c $M/hook.c $M/trampoline.c $M/hde/hde64.c -Wl,--disable-auto-import
