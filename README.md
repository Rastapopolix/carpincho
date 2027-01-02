# Carpincho, v0.1-dev

An instrument you steer, for the M-VAVE FM-1. One animal, one pond: across is the chord, near and far is the melody.

Part of **[the Tessera family](https://rastapopolix.github.io/)**, free instruments for the M-VAVE FM-1. Not sure which one? [Pick by what you want to do](https://rastapopolix.github.io/#pick).

By Theo Dainis. Coded by Claude; designed with love and an obsessive attention to detail.

GPL-3.0-only. On Tessera's platform (Theo Dainis), itself from Melodee (keremimo) and Felucca (Leo Kuroshita, Hügelton
Instruments).

**Inspired by** [mouse](https://norns.community/mouse) for monome norns, by cfd90, and through it by Laurie Spiegel's Music
Mouse (1986), whose idea it is to steer harmony with one pointer. No code from either.

**Status: a test build.** The whole firmware runs on a PC (`./test.sh`). A tap of SAVE
keeps it all in flash sector `0xF9000` (`CAR1`, `src/keep.c`), shared with Reel, Tessera MIDI, Achuma, Insular and Ferric: each overwrites
the others'. Carpincho asks before it writes over what isn't its own.

**Scenes** (GLO, GLO): eight whole ponds, `src/scene.c`, in the same sector after the pond's 1024 bytes (`CSC1`). SAVE + a white key keeps one, the key
alone brings it in on the bar. The main loop makes the next pond ready, the audio swaps it in (`src/run.c`). A swim is packed to a few bits a step, so eight
scenes with three 8-bar swims each fit. A scene leaves the tempo, the outputs and where you are alone.

    ./test.sh         the tests
    ./build.sh        the package, tessera/build/carpincho*.fwsc (toolchain and SDK as for Tessera)
    web/build.sh      the site, build/site (clang, wasm-ld)
    tools/screens.py  its pictures, drawn by the firmware's own code
    tools/site.py     its pages, from web/pages/
    tools/names.py    after adding a function or a variable in src/

`.github/workflows/build.yml` does all of it on every push. On `main` it also puts the site and the newest package live.

## Files
| | |
| --- | --- |
| `src/engine.c` | the pond: chord, melody, twin, wakes, yuzu |
| | TWIN on LATE: `late_step`, your path a bar ago. CALM (off): `calm_step`, birds that land when you stay, `perch` their notes, `sing` where they play |
| `src/synth.c` | the voices, the echo, the reverb, DIVE |
| `src/out.c`, `src/run.c` | FM-1, MIDI, crow, Just Friends, W/; PLAY and the clock (after Insular's) |
| `src/ui.c`, `src/draw.c` | the panel; the pictures |
| `src/setup.c`, `own.h`, `wires.c`, `menu.c` | the settings, HOME held; MIDI + CROW, MONITOR; crow's inputs. The same files as Insular's and Ferric's, but `menu.c`, its own rows |
| `src/keep.c`, `src/scene.c` | what SAVE keeps; the scenes |
| `app/app.c`, `app/device.c` | the FM-1: Tessera's `app_*` hooks; knob acceleration, lights, screen off, battery (the same in the four panel firmwares) |
| `src/web.c`, `docs/`, `web/` | the browser and the site |

The audio owns the engine and all output. The panel asks through `run_cmd`.

Identity `FM-1_227` ("CAR" on a phone's keys), USB bcdDevice `0x0801`.
