# Mustard

Mustard is the SDL2 launcher (frontend) of GallaOS. This is its standalone source repository.

## Build

The launcher is built by the GallaOS Buildroot package. It requires SDL2 and SDL2_image.
The GallaOS build fetches this repository as a Buildroot Git package and compiles
`src/mustard-ui.c` for the target device.

## Contents

- `src/mustard-ui.c` — launcher implementation
- `src/mustard-icons.h` — icon definitions
- `src/mustard-pixel.h` — shared pixel font
- `src/mustard-osk.h` — OSK, the on-screen keyboard used by every text box (see below)
- `tests/` — host-side tests and SDL mocks
- `tools/` — frontend asset tooling

## OSK (on-screen keyboard)

Every text box in the launcher (game/folder rename, Wi-Fi password, SteamGridDB key) goes through one
keyboard, `src/mustard-osk.h`. It is a sheet docked to the bottom of the canvas, drawn with the launcher's
own palette so all colour themes apply. A screen opens it with a config struct and gets the text back in a
callback; the main loop routes input to it while `osk_active()` and draws it last with `osk_draw()`.

```c
osk_open(&(OskCfg){ .title = "Rename", .text = current, .maxlen = 100,
                    .flags = OSK_AUTOCAP, .done = on_name });
```

| Field / flag | Meaning |
| --- | --- |
| `title`, `hint` | heading and dim text beside it (e.g. the network name) |
| `text`, `maxlen`, `minlen` | initial text, limit in bytes (max 127), Done is blocked below `minlen` |
| `OSK_PASSWORD` | mask the text, keep trailing spaces, R2 shows/hides it |
| `OSK_AUTOCAP` | capital at the start of the text and of each word |
| `done(text, ud)`, `cancel(ud)` | called after the keyboard has closed and wiped its buffer |

Controls: D-pad moves, **A** types, **B** cancels, **X** deletes, **Y** letters/symbols, **Select**
shift (once, caps lock, off; on the symbol page it flips between the two symbol sets), **Start** done,
**L1/R1** move the caret.

Tests: `tests/run.sh <outdir>` also builds `tests/osk_test.c` (editing, UTF-8, limits, callbacks) and
renders the keyboard screens (`osk_*`, `wifi_password*`, `scraper_key_*`).
