"""What glows on the lake: the light that waits for you, the swirls behind the oars, and the water lilies."""

import math

from boat import COAT_BAND, FLAME, GLOW, HOOD, RING, RING_FAINT, SKIN
from canvas import Canvas
from lake import dither


def wisp(size):
    canvas = Canvas(16, 16)
    for y in range(16):
        for x in range(16):
            distance = math.hypot(x - 7.5, y - 7.5) / size
            if distance < 0.42:
                canvas.dot(x, y, FLAME)
            elif distance < 0.62 or 1.25 * (1 - distance) > dither(x, y):
                canvas.dot(x, y, GLOW)
    return canvas.rows


def swirl(age):
    """Two arms that turn, spread and thin out. Age is 0 to 3."""
    canvas = Canvas(32, 16)
    radius = (5, 9, 13, 15.5)[age]
    for arm in (0, math.pi):
        for i in range(220):
            part = i / 220
            angle = arm + age * 0.9 + part * math.pi * 1.7
            distance = radius * (0.25 + 0.75 * part)
            if age == 3 and i % 14 > 6 or age == 2 and i % 20 > 14:
                continue
            x, y = 16 + distance * math.cos(angle), 8 + distance * 0.45 * math.sin(angle)
            canvas.dot(x, y, RING if age < 2 or part < 0.4 else RING_FAINT)
            if age < 2:
                canvas.dot(x + 1, y, RING if age == 0 else RING_FAINT)
    return canvas.rows


RIPPLE_RADII = (14, 22, 30)


def ripple(age):
    """The lower right quarter of a ring that spreads and thins out. The game mirrors it for the others. Age is 0 to 2."""
    canvas = Canvas(*((16, 8), (24, 8), (32, 16))[age])
    radius = RIPPLE_RADII[age]
    for i in range(121):
        if i % 24 >= (24, 18, 11)[age]:
            continue
        angle = i / 120 * math.pi / 2
        canvas.dot(radius * math.cos(angle), radius * 0.33 * math.sin(angle), RING if age == 0 else RING_FAINT)
    return canvas.rows


LILY = {
    "bud": [
        "                ",
        "                ",
        "                ",
        "       h        ",
        "      hhh       ",
        "      hsh       ",
        "       h        ",
        "                ",
    ],
    "opening": [
        "                ",
        "       w        ",
        "      wsw       ",
        "     wwsww      ",
        "     swgws      ",
        "     hswsh      ",
        "      hhh       ",
        "                ",
    ],
    "open": [
        "       w        ",
        "   w  www  w    ",
        "   ww wsw ww    ",
        "  s wwwgwww s   ",
        "  wwwwgfgwwww   ",
        "   swwwgwwws    ",
        "    sswwwss     ",
        "      hhh       ",
    ],
}


def lilies():
    pictures = []
    for rows in LILY.values():
        canvas = Canvas(16, 8)
        canvas.text(0, 0, rows, {"w": COAT_BAND, "s": SKIN, "h": HOOD, "g": GLOW, "f": FLAME})
        pictures.append(canvas.rows)
    return pictures
