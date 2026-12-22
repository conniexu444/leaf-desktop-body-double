#!/bin/zsh
set -eu
cd "${0:a:h}/.."
export ZIG_GLOBAL_CACHE_DIR="${ZIG_GLOBAL_CACHE_DIR:-$PWD/build/zig-cache}"
"${ZIG:-build/wasm-tools/ziglang/zig}" c++ -target wasm32-freestanding -O3 -nostdlib -fno-exceptions -fno-rtti -Wl,--no-entry -Wl,--export=draw -Wl,--export=slot -s -o web/leaf.wasm Leaf/Scene.cpp tools/canvas.cpp
