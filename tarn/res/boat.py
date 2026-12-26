"""The boats, the lantern and what the oars do to the water."""

import math

from canvas import Canvas
from lake import dither

# Colour numbers. The reflections use the same tiles with a palette of their own.
OUTLINE, HULL_DARK, HULL, COAT_DARK, COAT, COAT_BAND, SKIN, HOOD, OAR = range(1, 10)
FLAME, GLOW, RING, RING_FAINT, SMUDGE, SMUDGE_FAINT = range(10, 16)

WIDTH, HEIGHT = 48, 32
KEEL = 31
BLADE_X, BLADE_WIDTH = 12, 24

# How far the rower leans back, and where the near and the far blade are.
REACH = (-4, (33, 36), (35, 17))
PULL = (0, (25, 37), (26, 18))
FINISH = (5, (15, 36), (9, 18))
GLIDE = (1, (29, 29), (33, 15))


def hands(lean):
    return 17 + lean * 0.8, 17


def oar(canvas, hand, rowlock, blade):
    canvas.line(*hand, *rowlock, OAR)
    canvas.line(*rowlock, *blade, OAR)
    x, y = blade
    canvas.line(x - 2, y, x + 2, y, OAR, 2)


def near_oar(canvas, lean, blade):
    oar(canvas, hands(lean), (22, 22), blade)


def boat(lean, near_blade, far_blade, old=False):
    """You, on your way to the right. A rower sits with their back to where they are going.
    The old rower has the same boat and the same coat, but the hood is down."""
    canvas = Canvas(WIDTH, HEIGHT)
    oar(canvas, hands(lean), (22, 20), far_blade)
    hips, shoulder = (24, 22), (24 + lean, 12)
    canvas.line(29, 23, 18, 22, COAT_DARK, 4)
    canvas.line(*hips, *shoulder, COAT, 9)
    canvas.line(hips[0] + 3, hips[1], shoulder[0] + 3, shoulder[1], COAT_DARK, 3)
    canvas.line(hips[0] - 3, hips[1] - 4, hips[0] + 4 + lean * 0.4, hips[1] - 5, COAT_BAND, 2)
    head = (shoulder[0] - 0.5, shoulder[1] - 6)
    if old:
        canvas.ellipse(head[0] + 1, head[1] + 4, 4, 2, HOOD)
        canvas.ellipse(head[0], head[1], 3.6, 4.2, SKIN)
        canvas.ellipse(head[0] + 1, head[1] - 2, 3.8, 3, COAT_BAND)
        canvas.box(head[0] + 1, head[1] - 2, 3, 5, COAT_BAND)
        canvas.box(head[0] - 4, head[1] + 2, 4, 3, COAT_BAND)
    else:
        canvas.ellipse(*head, 4.6, 4.8, HOOD)
        canvas.box(head[0] - 4, head[1] - 1, 2, 3, SKIN)
    canvas.line(shoulder[0] - 1, shoulder[1] + 1, *hands(lean), COAT_DARK, 3)
    for y in range(22, KEEL + 1):
        depth = (y - 22) / (KEEL - 22)
        left, right = 3 + 6 * depth**1.6, 45 - 9 * depth**1.4
        for x in range(round(left), round(right)):
            canvas.dot(x, y, HULL if y < 24 or (y < 27 and (x + y) % 2) else HULL_DARK)
        canvas.dot(left, y, OUTLINE)
        canvas.dot(right, y, OUTLINE)
    canvas.line(3, 21, 45, 21, HULL)
    canvas.box(41, 11, 1, 10, OUTLINE)
    canvas.box(40, 13, 4, 6, OUTLINE)
    canvas.box(41, 14, 2, 4, FLAME)
    canvas.dot(40, 15, GLOW)
    canvas.dot(43, 15, GLOW)
    near_oar(canvas, lean, near_blade)
    return canvas.rows


def rowing(old=False):
    """Reach forward, pull, finish the stroke, and hold the oars out of the water while the boat glides."""
    return [boat(*pose, old) for pose in (REACH, PULL, FINISH, GLIDE)]


def blades():
    """The part of the near oar that reaches below the keel, for the three poses where it's in the water."""
    pictures = []
    for lean, near_blade, _ in (REACH, PULL, FINISH):
        canvas = Canvas(WIDTH, HEIGHT + 8)
        near_oar(canvas, lean, near_blade)
        pictures.append([row[BLADE_X : BLADE_X + BLADE_WIDTH] for row in canvas.rows[HEIGHT:]])
    return pictures


FURTHER_AWAY = [
    "         ww             ",
    "         wss            ",
    "        hhh             ",
    "        ccc         o   ",
    "        ccb         f   ",
    "    kkkkcccckkkkkkkkkk  ",
    "     dddddddddddddddd   ",
    "      dddddddddddddd    ",
]
FAR_AWAY = [
    "                ",
    "                ",
    "                ",
    "     o          ",
    "     oo    f    ",
    "   dddddddddd   ",
    "    dddddddd    ",
    "                ",
]


def further_away():
    letters = {"w": COAT_BAND, "s": SKIN, "h": HOOD, "c": COAT, "b": COAT_BAND, "k": HULL, "d": HULL_DARK, "o": OUTLINE, "f": FLAME}
    pictures = []
    for rows in (FURTHER_AWAY, FAR_AWAY):
        canvas = Canvas(len(rows[0]), 8)
        canvas.text(0, 0, rows, letters)
        pictures.append(canvas.rows)
    return pictures


def sun():
    canvas = Canvas(32, 32)
    canvas.ellipse(16, 16, 14, 14, GLOW)
    canvas.ellipse(16, 16, 12.5, 12.5, FLAME)
    return canvas.rows


def smudge():
    """All the mist lets you see of the other boat: one colour, and no details."""
    canvas = Canvas(WIDTH, HEIGHT)
    canvas.rows = [[SMUDGE if colour else 0 for colour in row] for row in boat(*GLIDE)]
    return canvas.rows


def mist_patch():
    """Lies low on the water and follows the other boat. Dense in the middle, and ragged at the edges."""
    canvas = Canvas(64, 16)
    puffs = ((14, 11, 13, 4), (30, 9, 17, 6), (47, 11, 14, 4))
    for y in range(16):
        for x in range(64):
            density = max(1 - math.hypot((x - cx) / rx, (y - cy) / ry) for cx, cy, rx, ry in puffs)
            if density * 2.4 > dither(x, y):
                canvas.dot(x, y, SMUDGE_FAINT)
    return canvas.rows


def lantern_streak(broken, size=1):
    """A lantern in still water is a long streak of light. Ripples cut it into pieces."""
    canvas = Canvas(16, 32)
    for y in range(32):
        half = (2.4 - y * 0.05) * size
        middle = 8 + broken * 2.2 * math.sin(y * 1.3)
        if broken and y % (6 - broken) < broken:
            continue
        for x in range(16):
            distance = abs(x + 0.5 - middle)
            if distance < half * 0.5 and y < 22:
                canvas.dot(x, y, FLAME)
            elif distance < half and (y < 14 or (x + y) % 2):
                canvas.dot(x, y, GLOW)
    return canvas.rows


def glow():
    """What the mist lets through of a light far away."""
    canvas = Canvas(16, 8)
    for y in range(8):
        for x in range(16):
            if 1.3 * (1 - math.hypot((x - 7.5) / 8, (y - 4) / 4)) > dither(x, y):
                canvas.dot(x, y, SMUDGE_FAINT)
    return canvas.rows


def ring(radius):
    canvas = Canvas(32, 8)
    for i in range(160):
        angle = 2 * math.pi * i / 160
        x, y = 16 + radius * math.cos(angle), 4 + radius * 0.24 * math.sin(angle)
        if radius < 10 or i % 8 < 5:
            canvas.dot(x, y, RING if math.sin(angle) > 0 and radius < 12 else RING_FAINT)
    return canvas.rows


def jetty():
    canvas = Canvas(64, 24)
    canvas.box(0, 4, 60, 5, HULL)
    for x in range(0, 60, 6):
        canvas.box(x, 4, 1, 4, HULL_DARK)
    canvas.box(0, 8, 60, 2, HULL_DARK)
    for x in (6, 30, 54):
        canvas.box(x, 0, 3, 21, HULL_DARK)
        canvas.box(x, 0, 1, 18, HULL)
    return canvas.rows
