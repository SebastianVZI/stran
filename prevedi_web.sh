#!/usr/bin/env bash
# Zahteva aktiviran Emscripten SDK in izvorno kodo raylib 5.5.
# Uporaba: bash prevedi_web.sh /pot/do/raylib-5.5
set -euo pipefail
ROOT="$(cd -- "$(dirname -- "$0")" && pwd)"
RAYLIB="$(cd -- "${1:?Podaj pot do izvorne kode raylib 5.5.}" && pwd)"
command -v emcc >/dev/null
command -v em++ >/dev/null
make -C "$RAYLIB/src" clean PLATFORM=PLATFORM_WEB
make -C "$RAYLIB/src" PLATFORM=PLATFORM_WEB
cd "$ROOT/izvorna-koda"
em++ main.cpp -std=c++17 -Os -DPLATFORM_WEB -I"$RAYLIB/src" "$RAYLIB/src/libraylib.a" \
  -sUSE_GLFW=3 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576 \
  '-sEXPORTED_RUNTIME_METHODS=HEAPF32,FS,ccall,cwrap' \
  --preload-file assets@/assets -o "$ROOT/igra/orion.js"
cp spletna-lupina.html "$ROOT/igra/index.html"
