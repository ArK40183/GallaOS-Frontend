#!/bin/sh
# Build the snapshot harness against the SDL stand-in and render all screens.
# usage: tests/run.sh <outdir>      (needs gcc; PNGs need python3 + Pillow)
set -e
here=$(cd "$(dirname "$0")" && pwd)
out=${1:-$here/out}
mkdir -p "$out"
gcc -std=gnu11 -O1 -Wall -Wextra -Wno-unused-parameter -DROMS_ROOT=\"/tmp/galla-test-roms\" \
	-I"$here/mock" -I"$here/../src" -o "$out/snapshot" "$here/snapshot.c" "$here/mock/sdl_mock.c" -lm -lpthread
"$out/snapshot" "$out"
# the /dev/fb0 path (changed-rows-only upscale) must always equal a full upscale of the canvas
gcc -std=gnu11 -O1 -w -DROMS_ROOT=\"/tmp/galla-test-roms\" \
	-I"$here/mock" -I"$here/../src" -o "$out/fbtest" "$here/fbtest.c" "$here/mock/sdl_mock.c" -lm -lpthread
"$out/fbtest"
# the on-screen keyboard's logic (typing, caret, shift, limits, callbacks)
gcc -std=gnu11 -O1 -Wall -Wextra -Wno-unused-parameter -DROMS_ROOT=\"/tmp/galla-test-roms\" \
	-I"$here/mock" -I"$here/../src" -o "$out/osk_test" "$here/osk_test.c" "$here/mock/sdl_mock.c" -lm -lpthread
"$out/osk_test"
# covers decode on a worker thread: the draw path must not wait for them
gcc -std=gnu11 -O1 -w -DROMS_ROOT=\"/tmp/galla-test-roms\" \
	-I"$here/mock" -I"$here/../src" -o "$out/cover_async_test" "$here/cover_async_test.c" "$here/mock/sdl_mock.c" -lm -lpthread
"$out/cover_async_test"
if python3 -c 'import PIL' 2>/dev/null; then
	python3 - "$out" <<'PY'
import sys, glob
from PIL import Image
for f in glob.glob(sys.argv[1] + "/*.ppm"):
    Image.open(f).save(f[:-4] + ".png")
PY
fi
