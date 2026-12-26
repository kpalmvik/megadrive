"""The forest lake. Everything is drawn the right way up, and the game turns it over in the water."""

import math
import random

from canvas import Canvas
from tiles import blank

WATERLINE = 56
WATER_LINES = 224 - WATERLINE
BANK_HEIGHT = 80
SEGMENT = 128
PLANE_WIDTH = 512

# Colour numbers. The same tiles are used in the mist and in the water, with a palette each.
SKY = [1, 2, 3, 4, 5]
HILL, HILL_HAZE, TREE_BACK, TREE_FRONT, TREE_EDGE, HOUSE, WINDOW, STAR, MOON, PAD = range(6, 16)
MIST_THICK, MIST_THIN = 1, 2

BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def dither(x, y):
    return (BAYER[y % 4][x % 4] + 0.5) / 16


def shade(x, y, position):
    """Picks one of the sky's five colours, with a pattern where two of them meet."""
    step = max(0, min(3.999, position * 4))
    return SKY[int(step) + (1 if step % 1 > dither(x, y) else 0)]


# The three darkest colours of the sky once more, for the parts where the northern lights will be. They
# look the same until the game gives them another colour, so nobody can see where the lights are waiting.
LIT = {SKY[2]: HILL_HAZE, SKY[3]: TREE_EDGE, SKY[4]: HOUSE}
LIGHTS_WIDTH = 328
LIGHTS_TOP, LIGHTS_BOTTOM = 48, 136


def northern_lights(x, y):
    """How strong they are. Each curtain has a sharp edge towards the horizon, and rays that fade the other way."""
    strongest = 0
    for start, swing, turns, phase, length in ((54, 11, 1.3, 0.4, 34), (86, 9, 1.7, 2.6, 30)):
        edge = start + swing * math.sin(2 * math.pi * turns * x / 320 + phase) + 4 * math.sin(2 * math.pi * 3.1 * x / 320 + phase * 2)
        if y < edge:
            continue
        ray = 0.62 + 0.25 * math.sin(x * 0.42 + 2 * math.sin(x * 0.045 + phase)) + 0.18 * math.sin(x * 0.17 + phase)
        fading = math.exp(-(y - edge) / (length * (0.6 + 0.6 * ray)))
        ends = min(1, x / 40, (LIGHTS_WIDTH - x) / 24, (LIGHTS_BOTTOM - y) / 30)
        strongest = max(strongest, 1.35 * ray * fading * ends)
    return strongest


def reflected_sky():
    """What the still water shows behind the bank: hills, then the sky, darker straight above you."""
    rows = [[shade(x, y, (y / WATER_LINES) ** 0.8) for x in range(PLANE_WIDTH)] for y in range(WATER_LINES)]
    canvas = Canvas(PLANE_WIDTH, WATER_LINES)
    canvas.rows = rows
    for x in range(PLANE_WIDTH):
        angle = 2 * math.pi * x / 256
        height = 27 + 9 * math.sin(angle + 1) + 5 * math.sin(2 * angle) + 2 * math.sin(5 * angle + 2)
        nearer = 15 + 6 * math.sin(angle * 2 + 4) + 3 * math.sin(3 * angle)
        for y in range(int(height)):
            canvas.dot(x, y, HILL)
    for y in range(LIGHTS_TOP, LIGHTS_BOTTOM):
        for x in range(LIGHTS_WIDTH):
            if rows[y][x] in LIT and northern_lights(x, y) > dither(x, y):
                rows[y][x] = LIT[rows[y][x]]
    rng = random.Random(5)
    for _ in range(34):
        canvas.dot(rng.randrange(PLANE_WIDTH), rng.randrange(66, WATER_LINES), STAR)
    moon_x, moon_y = 236, 120
    canvas.ellipse(moon_x, moon_y, 11, 11, MOON)
    for dx, dy, radius in ((-3, -3, 3), (4, 1, 2.4), (-2, 5, 2)):
        for y in range(-4, 5):
            for x in range(-4, 5):
                if math.hypot(x, y) < radius and (x + y) % 2:
                    canvas.dot(moon_x + dx + x, moon_y + dy + y, STAR)
    return canvas.rows


def spruce(canvas, x, height, spread, colour, seed):
    rng = random.Random(seed)
    top = BANK_HEIGHT - 4 - height
    for y in range(height):
        t = y / height
        branch = (y % 8) / 8
        half = spread * (0.12 + 0.88 * t) * (0.55 + 0.45 * branch) + rng.uniform(-0.4, 0.4)
        for dx in range(-round(half), round(half) + 1):
            edge = colour == TREE_FRONT and dx < -half * 0.35 and branch > 0.35 and dither(x + dx, y) > 0.55
            canvas.dot(x + dx, top + y, TREE_EDGE if edge else colour)


def birch(canvas, x, height, seed):
    rng = random.Random(seed)
    top = BANK_HEIGHT - 4 - height
    canvas.line(x, BANK_HEIGHT - 4, x + 1, top + 10, TREE_EDGE, 2)
    for _ in range(9):
        cx, cy = x + rng.uniform(-8, 8), top + rng.uniform(6, height * 0.6)
        canvas.ellipse(cx, cy, rng.uniform(4, 7), rng.uniform(4, 6), TREE_FRONT)
    for _ in range(40):
        canvas.dot(x + rng.uniform(-10, 4), top + rng.uniform(2, height * 0.6), TREE_EDGE)


def segment(seed, clearing=None):
    """A stretch of forest. Every stretch starts and ends in the middle of the same tree, so that they
    fit together in any order, mirrored or not."""
    rng = random.Random(seed)
    canvas = Canvas(SEGMENT, BANK_HEIGHT)
    free = lambda x: clearing is None or not clearing[0] < x < clearing[1]
    for x in range(10, SEGMENT - 6, 11):
        if free(x):
            spruce(canvas, x + rng.randint(-2, 2), rng.randint(44, 66), rng.randint(7, 10), TREE_BACK, rng.random())
    for x in (0, SEGMENT):
        spruce(canvas, x, 58, 10, TREE_BACK, 1)
    x = 16
    while x < SEGMENT - 14:
        if free(x):
            if rng.random() < 0.22:
                birch(canvas, x, rng.randint(34, 46), rng.random())
            else:
                spruce(canvas, x, rng.randint(26, 58), rng.randint(8, 13), TREE_FRONT, rng.random())
        x += rng.randint(13, 24)
    for x in range(SEGMENT):
        angle = 2 * math.pi * x / SEGMENT
        height = 6 + 1.6 * math.cos(3 * angle) + math.cos(7 * angle) + (dither(x, 1) * 2)
        canvas.box(x, BANK_HEIGHT - height, 1, height, TREE_FRONT)
    return canvas


def with_house():
    canvas = segment(3, clearing=(22, 104))
    base = BANK_HEIGHT - 5
    canvas.box(38, base - 22, 50, 22, HOUSE)
    canvas.polygon([(33, base - 21), (43, base - 38), (83, base - 38), (93, base - 21)], TREE_FRONT)
    for x in range(36, 90):
        if dither(x, 0) > 0.4:
            canvas.dot(x, base - 21, TREE_EDGE)
    canvas.box(73, base - 46, 6, 10, HOUSE)
    for x in (45, 70):
        canvas.box(x, base - 16, 9, 9, WINDOW)
        canvas.box(x + 4, base - 16, 1, 9, HOUSE)
        canvas.box(x, base - 12, 9, 1, HOUSE)
    canvas.box(59, base - 16, 7, 16, TREE_FRONT)
    return canvas


DEER = [
    "  t t           ",
    "  tt t          ",
    "   tt           ",
    "  ttt           ",
    " tttt           ",
    " t ttt          ",
    "    tttttttttt  ",
    "    ttttttttttt ",
    "    tttttttttt t",
    "    ttttttttt   ",
    "    tt    ttt   ",
    "    tt     tt   ",
    "    t t    t t  ",
    "    t t    t t  ",
    "    t t    t t  ",
    "    t t    t t  ",
]


def with_deer():
    canvas = segment(9, clearing=(28, 88))
    canvas.text(52, BANK_HEIGHT - 6 - len(DEER), DEER, {"t": TREE_FRONT})
    return canvas


def bank():
    """The whole shore, all the way round. It passes at half the speed of the boat, so it is half as long as the near water."""
    plain = [segment(seed).rows for seed in (21, 34, 47)]
    mirrored = [[row[::-1] for row in rows] for rows in plain]
    order = [plain[2], plain[0], mirrored[1], plain[1], with_house().rows, mirrored[0], with_deer().rows, mirrored[2], plain[0], mirrored[1],
             plain[2], mirrored[0], plain[1], mirrored[2], plain[0], mirrored[1]]
    # The northern lights need three of the colours, so the shore does without its finer details.
    simpler = {TREE_EDGE: TREE_FRONT, HOUSE: TREE_FRONT}
    return [[simpler.get(colour, colour) for part in order for colour in part[y]] for y in range(BANK_HEIGHT)]


def mist(height=WATERLINE):
    """Thin at the treetops and solid at the water. It repeats every 128 pixels."""
    rng = random.Random(4)
    waves = [(rng.randint(1, 4), rng.uniform(0.02, 0.16), rng.uniform(0, 7), rng.uniform(0.5, 1)) for _ in range(6)]
    rows = blank(PLANE_WIDTH, height)
    for y in range(height):
        for x in range(PLANE_WIDTH):
            cloud = sum(size * math.sin(2 * math.pi * x * turns / 128 + y * lean + start) for turns, lean, start, size in waves) / 4
            thickness = 0.02 + 1.25 * y / height + 0.22 * cloud
            if thickness > 0.35 + 0.65 * dither(x, y):
                rows[y][x] = MIST_THICK
            elif thickness > 0.1 + 0.6 * dither(x + 2, y + 1):
                rows[y][x] = MIST_THIN
    return rows


WATER_ROWS = 21
NEAR_ROW = 10  # the first water row that belongs to the near water
LILY_POND, HOUSE_BY_THE_WATER, DEER_BY_THE_WATER, SWANS = 260, 800, 1430, 2400
# Where the lilies in the pond are, in pixels from its middle, and from the waterline.
POND = [(42, 138), (66, 84), (4, 146), (96, 122), (22, 78), (124, 92), (150, 140)]
PADS = [(LILY_POND + x, y + 3) for x, y in POND] + [(20, 146), (420, 90), (436, 134), (500, 142), (622, 92), (668, 138), (742, 84), (770, 142), (884, 94), (960, 136), (1052, 88), (1090, 140), (1196, 128), (1262, 86), (1350, 142), (1420, 96), (1530, 132), (1640, 90), (1730, 140), (1816, 94)]
# The far side of the lake has the same pads once more. Whole tiles apart, so that they cost none.
PADS += [(x + 247 * 8, y) for x, y in PADS if 420 <= x]
NEAR_COLUMNS = 512  # a lap, in tiles. Every layer has to fit it, see comeRound() in main.c


def near_water():
    """What floats close to the boat. Sparse, so most of it is empty tiles."""
    canvas = Canvas(NEAR_COLUMNS * 8, (WATER_ROWS - NEAR_ROW) * 8)
    for x, y in PADS:
        for dx, dy, size in ((-3, 0, 7), (8, 3, 4)):
            left, top = x + dx, y + dy - NEAR_ROW * 8
            canvas.ellipse(left, top, size, 2, PAD)
            canvas.line(left, top - 1, left + size, top - 2, 0)
    return canvas.rows
