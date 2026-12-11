# GallaOS Frontend

Standalone source repository for the GallaOS SDL2 launcher.

## Build

The launcher is built by the GallaOS Buildroot package. It requires SDL2 and SDL2_image.
The GallaOS build fetches this repository as a Buildroot Git package and compiles
`src/galla-ui.c` for the target device.

## Contents

- `src/galla-ui.c` — launcher implementation
- `src/galla-icons.h` — icon definitions
- `src/galla-pixel.h` — shared pixel font
- `tests/` — host-side tests and SDL mocks
- `tools/` — frontend asset tooling
