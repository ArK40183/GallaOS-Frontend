#!/usr/bin/env python3
"""Generates src/mustard-pixel.h: the launcher's built-in pixel font and icons.

  gen-pixel-assets.py <out mustard-pixel.h> [preview.png]

Font: 5x7 caps/digits, 5x5 x-height lowercase with 2-row descenders, stored as
9 rows of 5 bits per glyph (bit 4 = leftmost pixel). Icons: 16x16, 2 bits per
pixel (0 clear, 1 white, 2 shade, 3 dark outline/detail).
Run with Pillow installed to also get a preview sheet.
"""
import math
import sys

# ---------------------------------------------------------------- font ----
# rows are listed from the top of the 9-row cell. Caps sit on rows 0-6,
# lowercase x-height on rows 2-6, descenders on rows 7-8.
def g(*rows, top=0):
    rows = [r.replace('.', '0').replace('#', '1') for r in rows]
    cell = ['00000'] * top + rows
    cell += ['00000'] * (9 - len(cell))
    assert len(cell) == 9 and all(len(r) == 5 for r in cell), rows
    return cell

F = {}
F[' '] = g()
F['!'] = g("..#..", "..#..", "..#..", "..#..", "..#..", ".....", "..#..")
F['"'] = g(".#.#.", ".#.#.", ".....")
F['#'] = g(".#.#.", "#####", ".#.#.", ".#.#.", ".#.#.", "#####", ".#.#.")
F['$'] = g("..#..", ".####", "#.#..", ".###.", "..#.#", "####.", "..#..")
F['%'] = g("##..#", "##..#", "...#.", "..#..", ".#...", "#..##", "#..##")
F['&'] = g(".##..", "#..#.", "#.#..", ".#...", "#.#.#", "#..#.", ".##.#")
F["'"] = g("..#..", "..#..", ".#...")
F['('] = g("...#.", "..#..", ".#...", ".#...", ".#...", "..#..", "...#.")
F[')'] = g(".#...", "..#..", "...#.", "...#.", "...#.", "..#..", ".#...")
F['*'] = g(".....", "#.#.#", ".###.", "#####", ".###.", "#.#.#")
F['+'] = g(".....", "..#..", "..#..", "#####", "..#..", "..#..")
F[','] = g("..##.", "..##.", "..#..", ".#...", top=5)
F['-'] = g(".....", ".....", ".....", "#####", top=0)
F['.'] = g("..##.", "..##.", top=5)
F['/'] = g("....#", "...#.", "...#.", "..#..", ".#...", ".#...", "#....")
for i, rows in enumerate([
    (".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###."),
    ("..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."),
    (".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"),
    (".###.", "#...#", "....#", "..##.", "....#", "#...#", ".###."),
    ("...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#."),
    ("#####", "#....", "####.", "....#", "....#", "#...#", ".###."),
    ("..##.", ".#...", "#....", "####.", "#...#", "#...#", ".###."),
    ("#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..."),
    (".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."),
    (".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.."),
]):
    F[str(i)] = g(*rows)
F[':'] = g(".....", ".....", "..##.", "..##.", ".....", "..##.", "..##.")
F[';'] = g(".....", ".....", "..##.", "..##.", ".....", "..##.", "..#..", ".#...")
F['<'] = g("...#.", "..#..", ".#...", "#....", ".#...", "..#..", "...#.")
F['='] = g(".....", ".....", "#####", ".....", "#####")
F['>'] = g(".#...", "..#..", "...#.", "....#", "...#.", "..#..", ".#...")
F['?'] = g(".###.", "#...#", "....#", "...#.", "..#..", ".....", "..#..")
F['@'] = g(".###.", "#...#", "#.###", "#.#.#", "#.###", "#....", ".###.")
caps = {
    'A': (".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"),
    'B': ("####.", "#...#", "#...#", "####.", "#...#", "#...#", "####."),
    'C': (".###.", "#...#", "#....", "#....", "#....", "#...#", ".###."),
    'D': ("####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####."),
    'E': ("#####", "#....", "#....", "####.", "#....", "#....", "#####"),
    'F': ("#####", "#....", "#....", "####.", "#....", "#....", "#...."),
    'G': (".###.", "#...#", "#....", "#.###", "#...#", "#...#", ".####"),
    'H': ("#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"),
    'I': (".###.", "..#..", "..#..", "..#..", "..#..", "..#..", ".###."),
    'J': ("..###", "...#.", "...#.", "...#.", "...#.", "#..#.", ".##.."),
    'K': ("#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#"),
    'L': ("#....", "#....", "#....", "#....", "#....", "#....", "#####"),
    'M': ("#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"),
    'N': ("#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#"),
    'O': (".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."),
    'P': ("####.", "#...#", "#...#", "####.", "#....", "#....", "#...."),
    'Q': (".###.", "#...#", "#...#", "#...#", "#.#.#", "#..#.", ".##.#"),
    'R': ("####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"),
    'S': (".####", "#....", "#....", ".###.", "....#", "....#", "####."),
    'T': ("#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."),
    'U': ("#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."),
    'V': ("#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#.."),
    'W': ("#...#", "#...#", "#...#", "#.#.#", "#.#.#", "##.##", "#...#"),
    'X': ("#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#"),
    'Y': ("#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.."),
    'Z': ("#####", "....#", "...#.", "..#..", ".#...", "#....", "#####"),
}
for k, v in caps.items():
    F[k] = g(*v)
F['['] = g(".###.", ".#...", ".#...", ".#...", ".#...", ".#...", ".###.")
F['\\'] = g("#....", ".#...", ".#...", "..#..", "...#.", "...#.", "....#")
F[']'] = g(".###.", "...#.", "...#.", "...#.", "...#.", "...#.", ".###.")
F['^'] = g("..#..", ".#.#.", "#...#")
F['_'] = g("#####", top=7)
F['`'] = g(".#...", "..#..", "...#.")
low = {   # (rows, first_row)
    'a': ((".###.", "....#", ".####", "#...#", ".####"), 2),
    'b': (("#....", "#....", "####.", "#...#", "#...#", "#...#", "####."), 0),
    'c': ((".###.", "#...#", "#....", "#...#", ".###."), 2),
    'd': (("....#", "....#", ".####", "#...#", "#...#", "#...#", ".####"), 0),
    'e': ((".###.", "#...#", "#####", "#....", ".###."), 2),
    'f': (("..##.", ".#...", "####.", ".#...", ".#...", ".#...", ".#..."), 0),
    'g': ((".####", "#...#", "#...#", "#...#", ".####", "....#", ".###."), 2),
    'h': (("#....", "#....", "####.", "#...#", "#...#", "#...#", "#...#"), 0),
    'i': (("..#..", ".....", ".##..", "..#..", "..#..", "..#..", ".###."), 0),
    'j': (("...#.", ".....", "..##.", "...#.", "...#.", "...#.", "...#.", "#..#.", ".##.."), 0),
    'k': (("#....", "#....", "#..#.", "#.#..", "##...", "#.#..", "#..#."), 0),
    'l': ((".##..", "..#..", "..#..", "..#..", "..#..", "..#..", ".###."), 0),
    'm': (("##.#.", "#.#.#", "#.#.#", "#...#", "#...#"), 2),
    'n': (("####.", "#...#", "#...#", "#...#", "#...#"), 2),
    'o': ((".###.", "#...#", "#...#", "#...#", ".###."), 2),
    'p': (("####.", "#...#", "#...#", "#...#", "####.", "#....", "#...."), 2),
    'q': ((".####", "#...#", "#...#", "#...#", ".####", "....#", "....#"), 2),
    'r': (("#.##.", "##..#", "#....", "#....", "#...."), 2),
    's': ((".####", "#....", ".###.", "....#", "####."), 2),
    't': ((".#...", "####.", ".#...", ".#...", ".#...", "..##."), 1),
    'u': (("#...#", "#...#", "#...#", "#...#", ".####"), 2),
    'v': (("#...#", "#...#", "#...#", ".#.#.", "..#.."), 2),
    'w': (("#...#", "#...#", "#...#", "#.#.#", ".#.#."), 2),
    'x': (("#...#", ".#.#.", "..#..", ".#.#.", "#...#"), 2),
    'y': (("#...#", "#...#", "#...#", ".####", "....#", "#...#", ".###."), 2),
    'z': (("#####", "...#.", "..#..", ".#...", "#####"), 2),
}
for k, (rows, top) in low.items():
    F[k] = g(*rows, top=top)
F['{'] = g("..##.", ".#...", ".#...", "#....", ".#...", ".#...", "..##.")
F['|'] = g(*["..#.."] * 9)
F['}'] = g(".##..", "...#.", "...#.", "....#", "...#.", "...#.", ".##..")
F['~'] = g(".....", ".....", ".##.#", "#.##.")

ASCII = [chr(c) for c in range(32, 127)]
CUSTOM = {   # glyph indices 95.. (see GLYPH_* in mustard-ui.c)
    'star':  g("..#..", "..#..", "#####", ".###.", ".###.", "##.##", "#...#"),
    'up':    g(".....", ".....", "..#..", ".###.", "#####"),
    'down':  g(".....", ".....", "#####", ".###.", "..#.."),
    'left':  g("...#.", "..##.", ".###.", "####.", ".###.", "..##.", "...#."),
    'right': g(".#...", ".##..", ".###.", ".####", ".###.", ".##..", ".#..."),
    'dot':   g(".....", ".....", ".###.", ".###.", ".###."),
}
glyphs = [F[c] for c in ASCII] + list(CUSTOM.values())

# --------------------------------------------------------------- icons ----
N = 16

def blank():
    return [[0] * N for _ in range(N)]

def put(im, x, y, v=1):
    if 0 <= x < N and 0 <= y < N:
        im[y][x] = v

def rect(im, x0, y0, x1, y1, v=1):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            put(im, x, y, v)

def disc(im, cx, cy, r0, r1=0.0, v=1, a0=None, a1=None):
    """pixels whose centre lies in the ring r1 < d <= r0; optional angle window
    (degrees, clockwise from +x) a0..a1 that is *excluded*"""
    for y in range(N):
        for x in range(N):
            dx, dy = x + 0.5 - cx, y + 0.5 - cy
            d = math.hypot(dx, dy)
            if not (r1 < d <= r0):
                continue
            if a0 is not None:
                a = math.degrees(math.atan2(dy, dx)) % 360
                if a0 <= a <= a1:
                    continue
            put(im, x, y, v)

def poly(im, pts, v=1):
    for y in range(N):
        for x in range(N):
            px, py = x + 0.5, y + 0.5
            inside = False
            j = len(pts) - 1
            for i in range(len(pts)):
                xi, yi = pts[i]
                xj, yj = pts[j]
                if (yi > py) != (yj > py) and px < (xj - xi) * (py - yi) / (yj - yi) + xi:
                    inside = not inside
                j = i
            if inside:
                put(im, x, y, v)

def finish(im):
    """bottom-edge shading + 1px dark outline around everything"""
    out = [row[:] for row in im]
    for y in range(N):
        for x in range(N):
            if im[y][x] == 1 and (y + 1 >= N or im[y + 1][x] == 0):
                out[y][x] = 2
    for y in range(N):
        for x in range(N):
            if im[y][x]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < N and 0 <= ny < N and im[ny][nx]:
                    out[y][x] = 3
                    break
    return out

def icon_explore():          # handheld game pad
    im = blank()
    rect(im, 2, 4, 13, 10)
    rect(im, 1, 5, 14, 9)
    rect(im, 2, 11, 5, 12)
    rect(im, 10, 11, 13, 12)
    # d-pad and two buttons, drawn dark on the white body
    for x, y in ((4, 6), (3, 7), (4, 7), (5, 7), (4, 8)):
        put(im, x, y, 4)
    put(im, 10, 8, 4); put(im, 11, 8, 4)
    put(im, 11, 6, 4); put(im, 12, 6, 4)
    return im

def icon_star():
    im = blank()
    pts = []
    for i in range(10):
        r = 7.3 if i % 2 == 0 else 3.1
        a = math.radians(-90 + i * 36)
        pts.append((8 + r * math.cos(a), 8.4 + r * math.sin(a)))
    poly(im, pts)
    return im

def icon_history():
    im = blank()
    disc(im, 8, 8.5, 6.6, 4.4, a0=195, a1=250)
    # arrow head in the gap, pointing counter-clockwise
    poly(im, [(2.6, 5.4), (6.6, 0.6), (7.4, 6.2)])
    for x, y in ((8, 5), (8, 6), (8, 7), (8, 8), (9, 8), (10, 8), (11, 8)):
        put(im, x, y, 1)
    return im

def icon_apps():
    im = blank()
    rect(im, 1, 1, 6, 6)
    rect(im, 9, 1, 14, 6)
    rect(im, 1, 9, 6, 14)
    rect(im, 9, 9, 14, 14)
    for x, y in ((1, 1), (14, 1), (1, 14), (14, 14)):      # soft corners
        put(im, x, y, 0)
    return im

def icon_info():
    im = blank()
    disc(im, 8, 8, 7.4)
    for p in ((7, 3), (8, 3), (7, 4), (8, 4)):
        put(im, p[0], p[1], 4)
    rect(im, 7, 6, 8, 11, 4)
    rect(im, 6, 6, 6, 6, 4)
    rect(im, 5, 11, 10, 11, 4)
    rect(im, 6, 6, 7, 6, 4)
    return im

def icon_gear():
    im = blank()
    cx = cy = 8
    for y in range(N):
        for x in range(N):
            dx, dy = x + 0.5 - cx, y + 0.5 - cy
            d = math.hypot(dx, dy)
            a = math.degrees(math.atan2(dy, dx)) % 360
            tooth = min(abs((a - k * 45 + 180) % 360 - 180) for k in range(8)) <= 14
            if d <= 5.3 or (tooth and d <= 7.5):
                put(im, x, y, 1)
    disc(im, cx, cy, 2.6, 0, v=4)
    return im

def icon_reboot():
    im = blank()
    disc(im, 8, 8.5, 6.6, 4.4, a0=285, a1=345)
    # arrow head in the gap, pointing clockwise
    poly(im, [(13.4, 6.0), (10.2, 0.6), (8.6, 6.2)])
    return im

def icon_power():
    im = blank()
    disc(im, 8, 9, 6.6, 4.4, a0=240, a1=300)
    rect(im, 7, 1, 8, 8)
    return im

ICONS = [icon_explore, icon_star, icon_history, icon_apps,
         icon_info, icon_gear, icon_reboot, icon_power]
ICON_NAMES = ["EXPLORE", "STAR", "HISTORY", "APPS", "INFO", "GEAR", "REBOOT", "POWER"]

def build_icon(fn):
    im = fn()
    # value 4 = "detail" pixels drawn dark on top of the white body
    base = [[1 if v else 0 for v in row] for row in im]
    out = finish(base)
    for y in range(N):
        for x in range(N):
            if im[y][x] == 4:
                out[y][x] = 3
    return out

icons = [build_icon(f) for f in ICONS]

# ------------------------------------------------------------- emit -------
def emit(path):
    o = []
    o.append("/* generated by tools/gen-pixel-assets.py - do not edit by hand */")
    o.append("#ifndef MUSTARD_PIXEL_H\n#define MUSTARD_PIXEL_H\n")
    o.append("#define PXF_W 5\n#define PXF_H 9\n#define PXF_ADV 6\n#define PXF_LINE 10")
    o.append("#define PXF_CAP 7")
    o.append("#define PXF_NGLYPH %d" % len(glyphs))
    names = list(CUSTOM.keys())
    for i, n in enumerate(names):
        o.append("#define GLYPH_%s %d" % (n.upper(), len(ASCII) + i))
    o.append("/* glyphs with 1px gaps between stems: bold smear would fill them in */")
    o.append("#define PXF_NOSMEAR(g) ((g) == 'm' - 32 || (g) == 'w' - 32)")
    o.append("\n/* 9 rows per glyph, bit 4 = leftmost pixel. Glyph 0 is ' ' (ASCII 32). */")
    o.append("static const unsigned char px_font[PXF_NGLYPH][PXF_H] = {")
    for i, gl in enumerate(glyphs):
        label = ASCII[i] if i < len(ASCII) else names[i - len(ASCII)]
        o.append("\t{ %s }, /* %s */" % (", ".join("0x%02x" % int(r, 2) for r in gl),
                                         label.replace('\\', 'backslash').replace('*/', '* /')))
    o.append("};\n")
    o.append("enum { ICON_EXPLORE, ICON_STAR, ICON_HISTORY, ICON_APPS,\n"
             "       ICON_INFO, ICON_GEAR, ICON_REBOOT, ICON_POWER, ICON_COUNT };\n")
    o.append("/* 16x16, 2 bits per pixel, row-major, leftmost pixel in the top bits:\n"
             " * 0 clear, 1 white, 2 shade, 3 dark outline/detail */")
    o.append("static const unsigned int px_icon[ICON_COUNT][16] = {")
    for name, im in zip(ICON_NAMES, icons):
        rows = []
        for row in im:
            v = 0
            for p in row:
                v = (v << 2) | p
            rows.append("0x%08x" % v)
        o.append("\t{ /* %s */" % name)
        for i in range(0, 16, 4):
            o.append("\t\t" + ", ".join(rows[i:i + 4]) + ",")
        o.append("\t},")
    o.append("};\n\n#endif")
    open(path, "w").write("\n".join(o) + "\n")

def preview(path):
    from PIL import Image
    S = 8
    sheet = Image.new("RGB", (max(16 * 7 * 3 + 16, 8 * 54 + 16), 8 + 7 * 33 + 10 + 2 * 54 + 8), (20, 2, 6))
    px = sheet.load()
    # font sheet
    for gi, gl in enumerate(glyphs):
        cx, cy = (gi % 16) * 7 * 3 + 8, (gi // 16) * 11 * 3 + 8
        for y, r in enumerate(gl):
            for x, b in enumerate(r):
                if b == '1':
                    for dy in range(3):
                        for dx in range(3):
                            px[cx + x * 3 + dx, cy + y * 3 + dy] = (255, 240, 240)
    pal_bg = [(230, 40, 50), (70, 10, 18)]
    pal = {1: (255, 245, 245), 2: (255, 170, 176), 3: (110, 8, 18)}
    oy = 8 + 7 * 33 + 10
    for bi, bg in enumerate(pal_bg):
        for ii, im in enumerate(icons):
            ox = 8 + ii * 16 * 3 + ii * 6
            for y in range(N):
                for x in range(N):
                    for dy in range(3):
                        for dx in range(3):
                            c = pal.get(im[y][x], bg)
                            px[ox + x * 3 + dx, oy + bi * 54 + y * 3 + dy] = c
    sheet = sheet.resize((sheet.width * 2, sheet.height * 2), Image.NEAREST)
    sheet.save(path)

if __name__ == "__main__":
    emit(sys.argv[1])
    if len(sys.argv) > 2:
        preview(sys.argv[2])
