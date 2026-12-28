"""What glows or wakes up on the lake: the swirls behind the oars, the lilies, the fireflies and the swans."""

import math

from boat import COAT_BAND, FEATHER, FEATHER_SHADE, FLAME, GLOW, HOOD, OUTLINE, RING, RING_FAINT, SKIN
from canvas import Canvas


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


def firefly(brightness):
    canvas = Canvas(8, 8)
    for x, y in ((3, 2), (4, 2), (2, 3), (5, 3), (2, 4), (5, 4), (3, 5), (4, 5)) if brightness else ():
        canvas.dot(x, y, GLOW)
    canvas.box(3, 3, 2, 2, FLAME if brightness else GLOW)
    return canvas.rows


def swan(is_awake):
    """Sits on the last line of the picture, so that its reflection can begin right under it."""
    canvas = Canvas(24, 24)
    canvas.ellipse(10, 20, 9.5, 5, FEATHER)
    canvas.polygon([(0, 14), (6, 16), (3, 20)], FEATHER)
    canvas.line(5, 19, 13, 20, FEATHER_SHADE)
    canvas.line(4, 21, 12, 22, FEATHER_SHADE)
    canvas.box(3, 23, 14, 1, FEATHER_SHADE)
    if is_awake:
        bends = [(17, 18), (19, 15), (18, 12), (16, 9), (16, 6), (18, 4)]
        for (x0, y0), (x1, y1) in zip(bends, bends[1:]):
            canvas.line(x0, y0, x1, y1, FEATHER, 2.6)
        canvas.ellipse(19, 4, 2.6, 2.2, FEATHER)
        canvas.box(21, 4, 3, 1, GLOW)
        canvas.box(21, 5, 2, 1, GLOW)
        canvas.dot(20, 3, OUTLINE)
    else:
        canvas.line(17, 18, 17, 14, FEATHER, 2.6)
        canvas.ellipse(14, 13.5, 3.6, 2.2, FEATHER)
        canvas.line(9, 15, 13, 16, FEATHER_SHADE)
        canvas.box(10, 14, 2, 1, GLOW)
    return canvas.rows


def cygnet(is_awake):
    """A young swan is grey and has a shorter neck."""
    canvas = Canvas(16, 16)
    canvas.ellipse(7, 12.5, 6.5, 3.6, FEATHER_SHADE)
    canvas.polygon([(0, 9), (4, 10), (2, 13)], FEATHER_SHADE)
    canvas.line(4, 12, 9, 13, OUTLINE)
    if is_awake:
        canvas.line(11, 11, 12, 6, FEATHER_SHADE, 2)
        canvas.ellipse(12.5, 5, 2.2, 1.9, FEATHER_SHADE)
        canvas.dot(13, 4, OUTLINE)
        canvas.box(15, 5, 1, 1, HOOD)
    else:
        canvas.ellipse(9.5, 9, 2.6, 1.7, FEATHER_SHADE)
        canvas.line(6, 10, 8, 10, OUTLINE)
    return canvas.rows
