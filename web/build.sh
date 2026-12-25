#!/bin/sh
# The site in build/site: docs/ and the firmware's own code as WebAssembly (clang and wasm-ld, LLVM 14 or later)
set -e
cd "$(dirname "$0")/.."
python3 tools/site.py --check
mkdir -p build/site
clang --target=wasm32 -O2 -ffreestanding -DCP_MONITOR -DCP_WIDE -nostdlib -Wall -Wno-misleading-indentation -Wno-missing-field-initializers -Isrc \
  -Wl,--no-entry -Wl,-z,stack-size=32768 -o build/carpincho.wasm src/engine.c src/synth.c src/ui.c src/out.c src/run.c src/web.c
cp -r docs/. build/site/
cp build/carpincho.wasm build/site/
ls -l build/carpincho.wasm
