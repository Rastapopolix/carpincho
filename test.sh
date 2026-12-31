#!/bin/sh
# the pond, the outputs and the clock alone, then the whole firmware on the PC (Linux: gcc, clang, Python with Pillow)
set -e
cd "$(dirname "$0")"; mkdir -p build
python3 tools/names.py --check
gcc -g -O1 -Wall -Wno-misleading-indentation -Isrc -Itests -fsanitize=address,undefined tests/test.c src/engine.c src/synth.c src/ui.c src/out.c src/run.c -o build/t
./build/t
gcc -g -O1 -w -Isrc -Itests -fsanitize=address,undefined tests/land_test.c src/engine.c src/synth.c src/out.c src/run.c -o build/land_test
./build/land_test
python3 tests/app_host.py tests/app_test.c build/app_test
./build/app_test
python3 tools/cheatsheet.py --check
python3 tools/screens.py > /dev/null                    # (the QR code is read back from these)
python3 tests/about_qr_test.py
