"""The harbour, its crowd and everything else that isn't a firework."""

import math
import random

from canvas import Canvas

WIDTH, HORIZON = 320, 136
CROWD_TOP, CROWD_HEIGHT = 176, 48

# Colour numbers in the town's palette. The game changes the ones that say light.
FAR, HOUSE, HOUSE_NEAR, WINDOW, WINDOW_DIM, STAR = 1, 2, 3, 4, 5, 6
LIGHT_LEFT, LIGHT_RIGHT, LIGHT_WALL = 7, 8, 9
PERSON, LIGHT_CROWD = 10, 11
SMOKE, EMBER, WHITE_HOT, LAMP = 12, 13, 14, 15


class Town:
    def __init__(self):
        self.rng = random.Random(11)
        self.canvas = Canvas(WIDTH, HORIZON)
        self.stars()
        self.far_shore()
        self.left_side()
        self.right_side()
        self.quays()

    def stars(self):
        for _ in range(46):
            self.canvas.dot(self.rng.randrange(WIDTH), self.rng.randrange(2, 100), STAR)

    def far_shore(self):
        for x in range(96, 226):
            hill = 5 + 3 * math.sin(x / 17) + 2 * math.sin(x / 7.3) - 4 * math.exp(-(((x - 166) / 26) ** 2))
            for y in range(HORIZON - max(1, round(hill)), HORIZON):
                self.canvas.dot(x, y, FAR)
        for x in (112, 119, 131, 203, 208, 216):
            self.canvas.dot(x, HORIZON - 2, WINDOW_DIM)

    def windows(self, x, y, columns, rows, dx, dy, size, lit, light):
        width, height = size
        for row in range(rows):
            for column in range(columns):
                left, top = x + column * dx, y + row * dy
                luck = self.rng.random()
                if luck < lit:
                    self.canvas.box(left, top, width, height, WINDOW if luck < lit * 0.6 else WINDOW_DIM)
                    if width >= 4:
                        self.canvas.box(left + width // 2, top, 1, height, HOUSE)
                else:
                    self.canvas.box(left, top, width, height, HOUSE)
                    # The glass reflects the fireworks.
                    self.canvas.line(left, top + height - 1, left + width - 1, top, LIGHT_WALL)

    def chimney(self, x, top, height, light):
        self.canvas.box(x, top, 4, height, HOUSE)
        self.canvas.box(x, top, 4, 1, light)

    def gable_house(self, x, width, eave, ridge, body, light, lit=0.3, window=(3, 5), gap=7, storey=11, steps=False):
        """The narrow end of a house, facing the water."""
        c, middle, facing = self.canvas, x + width / 2, 1 if light == LIGHT_LEFT else -1
        if steps:
            count = 5
            for i in range(count):
                inset = width * i / (2 * count)
                top = eave - (eave - ridge) * (i + 1) / count
                c.box(x + inset, top, width - 2 * inset, eave - top + 1, body)
            c.box(x, eave, width, HORIZON - eave, body)
            for i in range(count):
                inset = width * i / (2 * count)
                top = eave - (eave - ridge) * (i + 1) / count
                run = math.ceil(width / (2 * count))
                c.box(x + inset, top, run, 1, light)
                c.box(x + width - inset - run, top, run, 1, light)
        else:
            c.polygon([(x, HORIZON), (x, eave), (middle, ridge), (x + width, eave), (x + width, HORIZON)], body)
            for thickness in range(2):
                c.line(x - 1, eave + thickness, middle - 0.5, ridge + thickness, light)
                c.line(x + width, eave + thickness, middle - 0.5, ridge + thickness, light)
        edge = x + width - 1 if facing > 0 else x
        for y in range(round(eave) + 2, HORIZON):
            c.dot(edge, y, LIGHT_WALL)
            if y % 2:
                c.dot(edge - facing, y, LIGHT_WALL)
        columns = max(1, (width - 4) // gap)
        left = round(x + (width - (columns - 1) * gap - window[0]) / 2)
        self.windows(left, round(eave) + 5, columns, (HORIZON - 8 - round(eave)) // storey, gap, storey, window, lit, light)
        attic = round(ridge + (eave - ridge) * 0.6)
        c.box(middle - 1, attic, 2, 3, WINDOW_DIM if self.rng.random() < 0.4 else HOUSE)

    def long_house(self, x, width, eave, ridge, body, light, lit=0.3, window=(3, 4), gap=8, storey=11, slant=5):
        """The long side of a house, with rows of roof tiles that catch the light."""
        c = self.canvas
        c.box(x, eave, width, HORIZON - eave, body)
        c.polygon([(x - 1, eave + 1), (x + slant, ridge), (x + width - slant, ridge), (x + width + 1, eave + 1)], HOUSE)
        for y in range(ridge + 3, eave, 3):
            inset = slant * (eave - y) / (eave - ridge)
            for px in range(round(x + inset), round(x + width - inset)):
                if (px + y) % 4 != 0:
                    c.dot(px, y, LIGHT_WALL)
        c.box(x + slant, ridge, width - 2 * slant, 2, light)
        c.box(x - 1, eave, width + 2, 1, light)
        columns = (width - 4) // gap
        left = round(x + (width - (columns - 1) * gap - window[0]) / 2)
        self.windows(left, eave + 5, columns, (HORIZON - 8 - eave) // storey, gap, storey, window, lit, light)

    def church(self, x, light):
        c = self.canvas
        c.box(x, 62, 18, HORIZON - 62, HOUSE_NEAR)
        c.polygon([(x - 2, 63), (x + 5, 50), (x + 9, 16), (x + 13, 50), (x + 20, 63)], HOUSE)
        c.line(x + 9, 16, x + 12, 50, light, 1)
        c.line(x + 10, 24, x + 13, 50, light, 1)
        c.line(x + 13, 50, x + 19, 62, light, 2)
        c.box(x - 2, 62, 22, 1, light)
        for y in range(28, 62, 3):
            c.line(x + 9, y, x + 9 + (y - 14) // 9, y, LIGHT_WALL)
        c.box(x + 8, 7, 2, 10, HOUSE)
        c.box(x + 6, 10, 6, 1, HOUSE)
        c.dot(x + 9, 7, light)
        c.dot(x + 11, 10, light)
        c.ellipse(x + 9, 73, 4.5, 4.5, WINDOW_DIM)
        c.line(x + 9, 73, x + 9, 70, HOUSE)
        c.line(x + 9, 73, x + 11, 74, HOUSE)
        for y in range(64, HORIZON):
            c.dot(x + 17, y, LIGHT_WALL)
            c.dot(x + 16, y, LIGHT_WALL if y % 2 else HOUSE_NEAR)
        for top in (84, 104):
            c.box(x + 7, top, 4, 9, HOUSE)
            c.dot(x + 7, top, HOUSE_NEAR)
            c.dot(x + 10, top, HOUSE_NEAR)

    def left_side(self):
        self.church(52, LIGHT_LEFT)
        self.long_house(76, 34, 119, 109, HOUSE, LIGHT_LEFT, window=(2, 4), gap=6, storey=8)
        self.gable_house(64, 21, 108, 92, HOUSE_NEAR, LIGHT_LEFT, window=(2, 4), gap=6, storey=9)
        self.chimney(38, 78, 14, LIGHT_LEFT)
        self.long_house(28, 34, 100, 86, HOUSE_NEAR, LIGHT_LEFT, window=(3, 5), gap=8)
        self.chimney(8, 58, 16, LIGHT_LEFT)
        self.gable_house(-8, 38, 88, 60, HOUSE, LIGHT_LEFT, window=(4, 6), gap=9, storey=13)

    def right_side(self):
        self.long_house(211, 30, 121, 112, HOUSE, LIGHT_RIGHT, window=(2, 4), gap=6, storey=8)
        self.gable_house(236, 20, 110, 95, HOUSE_NEAR, LIGHT_RIGHT, window=(2, 4), gap=6, storey=9)
        self.gable_house(254, 24, 101, 80, HOUSE, LIGHT_RIGHT, window=(3, 5), gap=7, storey=11, steps=True)
        self.chimney(300, 72, 16, LIGHT_RIGHT)
        self.long_house(276, 36, 95, 80, HOUSE_NEAR, LIGHT_RIGHT, window=(3, 5), gap=9, storey=12, slant=6)
        self.gable_house(299, 30, 84, 58, HOUSE, LIGHT_RIGHT, window=(4, 6), gap=9, storey=13)

    def quays(self):
        for left, right, light in ((0, 116, LIGHT_LEFT), (206, WIDTH, LIGHT_RIGHT)):
            self.canvas.box(left, HORIZON - 3, right - left, 3, HOUSE)
            for x in range(left, right):
                if x % 3:
                    self.canvas.dot(x, HORIZON - 3, light)
        for x in (20, 60, 92, 114, 208, 232, 262, 298):
            self.canvas.box(x, HORIZON - 11, 1, 9, HOUSE)
            self.canvas.box(x - 1, HORIZON - 12, 3, 2, LAMP)


class Crowd:
    """People seen from behind. Their outlines catch the light from above."""

    def __init__(self, cheering):
        self.canvas = Canvas(WIDTH, CROWD_HEIGHT)
        self.cheering = cheering
        rng = random.Random(8)
        for x, style in zip(range(4, 330, 17), "hbeacehbdeaecbheadcbe"):
            self.person(x + rng.uniform(-3, 3), 20 + rng.uniform(-2, 3), 4.3, style)
        self.on_shoulders(76, 27, 0)
        self.on_shoulders(243, 28, 1)
        self.raised_arms(140, 31, 1)
        self.raised_arms(196, 32, 0)
        self.with_phone(288, 31)
        for x, style in zip((13, 45, 107, 169, 219, 266, 313), "aehpdba"):
            self.person(x, 31 + rng.uniform(-2, 2), 6.8, style)

    def layer(self, draw):
        """Draws one person and lights the pixels that have only sky above them."""
        mask = Canvas(WIDTH, CROWD_HEIGHT)
        draw(mask)
        for y in range(CROWD_HEIGHT):
            for x in range(WIDTH):
                if mask.rows[y][x]:
                    above = mask.rows[y - 1][x] if y else 0
                    higher = mask.rows[y - 2][x] if y > 1 else 0
                    lit = not above or (not higher and (x + y) % 2)
                    self.canvas.dot(x, y, LIGHT_CROWD if lit and mask.rows[y][x] == 1 else PERSON)

    def body(self, mask, x, y, size, style):
        mask.ellipse(x, y, size * 0.92, size * 1.08, 1)
        mask.box(x - size * 0.4, y + size * 0.7, size * 0.8, size * 0.8, 1)
        mask.ellipse(x, y + size * 2.6, size * 1.95, size * 1.25, 1)
        mask.box(x - size * 1.95, y + size * 2.6, size * 3.9, CROWD_HEIGHT, 1)
        if style == "a":  # a woolly hat with a bobble
            mask.ellipse(x, y - size * 1.25, size * 0.4, size * 0.4, 1)
        if style == "b":  # a bun
            mask.ellipse(x, y - size * 0.95, size * 0.5, size * 0.45, 1)
        if style == "c":  # long hair
            mask.box(x - size * 0.9, y, size * 1.9, size * 1.6, 1)
        if style == "d":  # a brimmed hat
            mask.ellipse(x, y - size * 0.35, size * 1.7, size * 0.35, 1)
        if style == "h":  # a hood
            mask.polygon([(x - size, y + size), (x - size * 0.5, y - size * 1.3), (x + size * 0.6, y - size * 1.2), (x + size, y + size)], 1)
        if style == "p":  # pigtails
            mask.ellipse(x - size * 1.15, y + size * 0.2, size * 0.4, size * 0.7, 1)
            mask.ellipse(x + size * 1.2, y + size * 0.2, size * 0.4, size * 0.7, 1)

    def person(self, x, y, size, style):
        self.layer(lambda mask: self.body(mask, x, y, size, style))

    def on_shoulders(self, x, y, seed):
        self.person(x, y, 6.2, "c" if seed else "e")

        def child(mask):
            mask.ellipse(x, y - 17, 3.7, 4.0, 1)
            mask.ellipse(x, y - 8, 4.6, 5.0, 1)
            mask.line(x - 4, y - 6, x - 5, y + 3, 1, 3)
            mask.line(x + 4, y - 6, x + 5, y + 3, 1, 3)
            if self.cheering:
                mask.line(x - 4, y - 11, x - 9, y - 20, 1, 2.4)
                mask.line(x + 4, y - 11, x + 9, y - 21, 1, 2.4)
            else:
                mask.line(x - 4, y - 10, x - 5, y - 4, 1, 2.4)
                mask.line(x + 4, y - 10, x + 5, y - 4, 1, 2.4)

        self.layer(child)

    def raised_arms(self, x, y, seed):
        self.person(x, y, 6.4, "a" if seed else "b")
        if self.cheering:
            hand = -16 if seed else -14

            def arms(mask):
                mask.line(x + 10, y + 13, x + 14, y - 1, 1, 4)
                mask.line(x + 14, y - 1, x + 11, y + hand, 1, 3.4)
                if seed:
                    mask.line(x - 10, y + 13, x - 14, y - 1, 1, 4)
                    mask.line(x - 14, y - 1, x - 12, y + hand, 1, 3.4)

            self.layer(arms)

    def with_phone(self, x, y):
        self.person(x, y, 6.2, "d")
        self.layer(lambda mask: mask.line(x + 10, y + 13, x + 13, y - 6, 1, 4))
        self.canvas.box(x + 10, y - 15, 6, 9, PERSON)
        self.canvas.box(x + 11, y - 14, 4, 7, WINDOW_DIM)


SHIP = [
    "        m               ",
    "        m               ",
    "        l               ",
    "       mm               ",
    "        m    kk         ",
    "        m    kk         ",
    "      kkkkkkkkkkk       ",
    "      kwkwkwkwkwk       ",
    "  kkkkkkkkkkkkkkkkkkk k ",
    "   kkkkkkkkkkkkkkkkkkk  ",
    "    kkkkkkkkkkkkkkkkk   ",
    "     kkkkkkkkkkkkkkk    ",
]


def ship():
    canvas = Canvas(24, 16)
    canvas.text(0, 4, SHIP, {"m": HOUSE_NEAR, "k": HOUSE, "w": WINDOW, "l": LAMP})
    return canvas.rows


def rocket():
    canvas = Canvas(8, 8)
    canvas.text(2, 1, [" ww ", "wwww", "wwww", " ww ", " ee "], {"w": WHITE_HOT, "e": EMBER})
    return canvas.rows


def trail(seed):
    rng = random.Random(seed)
    canvas = Canvas(8, 32)
    for y in range(32):
        for x in range(8):
            distance = abs(x - 3.5)
            if rng.random() < (1 - y / 32) ** 1.2 * max(0, 1.15 - distance / (1.2 + y / 14)):
                canvas.dot(x, y, WHITE_HOT if y < 5 and distance < 1 else EMBER)
    return canvas.rows


def rocket_reflection():
    canvas = Canvas(8, 8)
    canvas.text(2, 1, [" ee ", "e  e", " ee ", "    ", " ee "], {"e": EMBER})
    return canvas.rows


# In the last palette, sprite colour 14 isn't a colour. It tells the console to brighten what is behind.
BRIGHTEN = 14


def halo(size, radius):
    """A quarter of the glare around a new burst. The other three are mirrored."""
    rng = random.Random(3)
    canvas = Canvas(size, size)
    for y in range(size):
        for x in range(size):
            distance = math.hypot(size - 0.5 - x, size - 0.5 - y)
            if rng.random() < max(0, 1.1 - distance / radius) ** 1.3:
                canvas.dot(x, y, BRIGHTEN)
    return canvas.rows


def reflection(harbour, lines):
    """The harbour upside down. Further from the shore, more and more lines are open water."""
    rng = random.Random(2)
    rows = [list(row) for row in harbour[::-1][:lines]]
    solid = 16
    for y in range(solid, lines):
        for x in range(0, WIDTH, 16):
            if rng.random() < ((y - solid) / (lines - solid)) ** 0.8 * 1.15:
                rows[y][x : x + 16] = [0] * 16
    return rows


def sparkler(seed):
    """The end of the sparkler that writes the title."""
    rng = random.Random(seed)
    canvas = Canvas(16, 16)
    for _ in range(11):
        angle, length = rng.uniform(0, 2 * math.pi), rng.uniform(3, 7.5)
        canvas.line(7.5, 7.5, 7.5 + math.cos(angle) * length, 7.5 + math.sin(angle) * length, EMBER)
    canvas.ellipse(8, 8, 2.6, 2.6, WHITE_HOT)
    return canvas.rows


def spark(rows):
    canvas = Canvas(8, 8)
    canvas.text(3, 3, rows, {"w": WHITE_HOT, "e": EMBER})
    return canvas.rows


def puff(density):
    """Half a puff of smoke. The other half is mirrored."""
    rng = random.Random(19)
    canvas = Canvas(24, 32)
    clouds = ((23, 15, 12), (15, 18, 9), (18, 10, 8), (7, 19, 6))
    for y in range(32):
        for x in range(24):
            thickness = max(max(0, 1 - math.hypot(x - cx, y - cy) / r) for cx, cy, r in clouds)
            if rng.random() < density * thickness**0.7:
                canvas.dot(x, y, SMOKE)
    return canvas.rows
