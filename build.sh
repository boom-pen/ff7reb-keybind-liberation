#!/usr/bin/env bash
# Builds dist/KeybindLiberation/, ready to copy into ue4ss/Mods/. Needs clang, lld and llvm; no Windows SDK.
set -euo pipefail
cd "$(dirname "$0")"

obj=build
mod=dist/KeybindLiberation
rm -rf "$obj" "$mod"
mkdir -p "$obj" "$mod/dlls"

llvm-dlltool -m i386:x86-64 -d src/kernel32.def -l "$obj/kernel32.lib"
clang --target=x86_64-pc-windows-msvc -std=c++17 -O2 -Wall -Wextra -Werror \
    -ffreestanding -fno-builtin -fno-exceptions -fno-rtti -fms-extensions -fasynchronous-unwind-tables \
    -c src/main.cpp -o "$obj/main.obj"
lld-link /nologo /dll /machine:x64 /nodefaultlib /entry:DllMain /Brepro \
    "/out:$mod/dlls/main.dll" "/implib:$obj/main.lib" "$obj/main.obj" "$obj/kernel32.lib"

: > "$mod/enabled.txt"
echo "Built $mod"
