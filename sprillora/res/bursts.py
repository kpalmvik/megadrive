"""Draws each firework once, fully expanded.

A pixel's colour number doesn't say what colour it is. It says when a spark passes it: 1 is first,
14 is last, and 15 is the tips that go on twinkling. The game then only changes the 15 colours.
"""

import math
import random
from dataclasses import dataclass, field

from tiles import blank

STEPS = 14
TWINKLE = 15
WHITE_HOT = 31
CORE = 32  # added to a level, it picks the colour scheme's other set of colours


@dataclass
class Shape:
    name: str
    picture: list
    levels: list  # for each frame, how brightly each of the 16 colours glows, 0-31, or 32-63 in the core
    light: list  # for each frame, how strongly the burst lights the town, 0-15
    centre_row: int  # the row of tiles where it bursts
    explodes: bool = True  # with a dazzling flash, embers and smoke


@dataclass
class Spark:
    """A glowing ember that is thrown out, braked by the air and pulled down."""

    vx: float
    vy: float
    drag: float
    gravity: float
    x: float = 0
    y: float = 0

    def at(self, t):
        braked = (1 - math.exp(-self.drag * t)) / self.drag
        fall = self.gravity / self.drag * (t - braked)
        return self.x + self.vx * braked, self.y + self.vy * braked + fall


def sphere(count, rng, speed, jitter=0.06):
    """Directions spread evenly over a ball, seen from the side. Only the right half is drawn."""
    for i in range(count):
        height = 1 - 2 * (i + 0.5) / count
        turn = i * math.pi * (3 - math.sqrt(5))
        radius = math.sqrt(1 - height * height)
        reach = speed * (1 + rng.uniform(-jitter, jitter))
        yield abs(math.cos(turn)) * radius * reach, height * reach


def trace(half, sparks, centre_y, moments, thickness=lambda step: 1, rng=None, density=lambda step: 1.0):
    """Follows each spark and writes the number of the current moment in every pixel it passes."""
    height, width = len(half), len(half[0])
    for spark in sparks:
        t = 0.0
        while t < moments[-1]:
            step = next(i for i, end in enumerate(moments, 1) if t < end)
            x, y = spark.at(t)
            if rng is None or rng.random() < density(step):
                size = thickness(step)
                for dy in range(size):
                    for dx in range(size):
                        px, py = int(x + dx), int(centre_y + y + dy)
                        if 0 <= px < width and 0 <= py < height and (half[py][px] == 0 or half[py][px] > step):
                            half[py][px] = step
            t += 0.12


def mirrored(half):
    return [row[::-1] + row for row in half]


def moments_for(spark, last, steps=STEPS):
    """Ends of the steps, so that each step is an equal part of the way out: close in time at first,
    then further and further apart."""
    fine = [last * i / 2000 for i in range(2001)]
    way = [0.0]
    for before, after in zip(fine, fine[1:]):
        (x0, y0), (x1, y1) = spark.at(before), spark.at(after)
        way.append(way[-1] + math.hypot(x1 - x0, y1 - y0))
    moments, k = [], 0
    for step in range(1, steps + 1):
        while k < 2000 and way[k] < way[-1] * step / steps:
            k += 1
        moments.append(fine[k])
    return moments


def glow(age, life, flash=2):
    """White at first, then cooling. 0 is out."""
    if age < 0 or age >= life:
        return 0
    if age < flash:
        return WHITE_HOT
    cooling = (age - flash) / (life - flash)
    return max(1, round(28 * (1 - cooling) ** 1.15))


def levels_table(frames, start, life, twinkle_from, twinkle_until, rng, flash=2):
    table = []
    for frame in range(frames):
        row = [0] + [glow(frame - start[i], life[i], flash) for i in range(STEPS)]
        twinkling = twinkle_from <= frame < twinkle_until
        row.append(rng.choice((0, 14, 24, WHITE_HOT)) if twinkling else 0)
        table.append(row)
    return table


def light_table(frames, strength, attack=2, fade=26):
    return [
        round(15 * strength) if frame < attack + 3 else max(0, round(15 * strength * math.exp(-(frame - attack - 3) / fade) - 0.4))
        for frame in range(frames)
    ]


def sprinkle_tips(half, sparks, centre_y, last, rng, spread=2.5, share=0.8):
    for spark in sparks:
        if rng.random() < share:
            x, y = spark.at(last)
            px, py = int(x + rng.uniform(-spread, spread)), int(centre_y + y + rng.uniform(-spread, spread))
            if 0 <= px < len(half[0]) and 0 <= py < len(half):
                half[py][px] = TWINKLE


def peony():
    """The classic: a ball of sparks."""
    rng = random.Random(4)
    size, centre_y, last = 128, 58, 46
    half = blank(size // 2, size)
    sparks = [Spark(vx, vy, 0.085, 0.018) for vx, vy in sphere(84, rng, 5.0)]
    moments = moments_for(Spark(5.0, 0, 0.085, 0.018), last)
    trace(half, sparks, centre_y, moments, lambda step: 2 if step == STEPS else 1, rng, lambda step: 1 if step < 8 else 0.6 if step < STEPS else 0.45)
    sprinkle_tips(half, sparks, centre_y, last, rng)
    start = [0] + [round(m) for m in moments[:-1]]
    life = [12 + round(0.42 * i * i) for i in range(STEPS)]
    return Shape("PEONY", mirrored(half), levels_table(124, start, life, 50, 108, rng), light_table(124, 1.0), centre_y // 8)


def salute():
    """The peony's tiles, burning twice as fast, so that the finale can fire more often."""
    rng = random.Random(12)
    slow = peony()
    start = [0, 0, 1, 1, 2, 3, 4, 5, 7, 9, 12, 15, 19, 24]
    life = [9 + round(0.23 * i * i) for i in range(STEPS)]
    return Shape("SALUTE", slow.picture, levels_table(74, start, life, 28, 68, rng), light_table(74, 1.0, fade=34), slow.centre_row)


def pompom():
    """A small one, for bursts far away and for filling gaps."""
    rng = random.Random(9)
    size, centre_y, last = 72, 34, 34
    half = blank(size // 2, size)
    sparks = [Spark(vx, vy, 0.11, 0.018) for vx, vy in sphere(46, rng, 3.65)]
    moments = moments_for(Spark(3.65, 0, 0.11, 0.018), last)
    trace(half, sparks, centre_y, moments, rng=rng, density=lambda step: 1 if step < 9 else 0.7)
    sprinkle_tips(half, sparks, centre_y, last, rng, spread=1.5)
    start = [0] + [round(m) for m in moments[:-1]]
    life = [9 + round(0.26 * i * i) for i in range(STEPS)]
    return Shape("POMPOM", mirrored(half), levels_table(84, start, life, 34, 76, rng), light_table(84, 0.7, fade=16), centre_y // 8)


def willow():
    """Slow embers that burn for so long that they draw their whole fall."""
    rng = random.Random(21)
    width, height, centre_y, last = 128, 136, 42, 120
    half = blank(width // 2, height)
    sparks = []
    for i in range(20):
        angle = math.radians(-88 + i * 8.6 + rng.uniform(-3, 3))
        speed = rng.uniform(3.1, 3.75) * (1 if i < 11 else 0.62)
        sparks.append(Spark(math.cos(angle) * speed, math.sin(angle) * speed, 0.062, 0.05 + rng.uniform(-0.005, 0.005)))
    moments = moments_for(sparks[7], last)
    trace(half, sparks, centre_y, moments, rng=rng, density=lambda step: 0.85 if step < 10 else 0.75)
    for spark in sparks:
        for _ in range(7):
            x, y = spark.at(rng.uniform(40, last))
            px, py = int(x + rng.uniform(-2, 2)), int(centre_y + y + rng.uniform(-1, 5))
            if 0 <= px < width // 2 and 0 <= py < height:
                half[py][px] = TWINKLE
    start = [0] + [round(m) for m in moments[:-1]]
    life = [44 + 6 * i for i in range(STEPS)]
    return Shape("WILLOW", mirrored(half), levels_table(220, start, life, 70, 200, rng), light_table(220, 0.8, fade=55), centre_y // 8)


def ring():
    """A tilted ring around a core of another colour. It looks the same upside down."""
    rng = random.Random(6)
    size, centre, last = 120, 60, 40
    picture = blank(size, size)
    tilt = math.radians(-24)
    reach = 1 - math.exp(-0.09 * last)

    def put(x, y, value):
        for px, py in ((int(centre + x), int(centre + y)), (int(centre - 1 - x), int(centre - 1 - y))):
            if 0 <= px < size and 0 <= py < size:
                picture[py][px] = value

    outer_steps = range(6, STEPS + 1)
    for i in range(34):
        turn = math.pi * i / 34
        a, b = math.cos(turn) * 57, math.sin(turn) * 21
        x, y = a * math.cos(tilt) - b * math.sin(tilt), a * math.sin(tilt) + b * math.cos(tilt)
        for d in range(24, 101):
            step = outer_steps[min(8, (d - 24) * 9 // 77)]
            if rng.random() < (0.75 if step < STEPS else 1):
                put(x * d / 100, y * d / 100, step)
                if step == STEPS:
                    put(x * d / 100 + 1, y * d / 100, step)
        if i % 2:
            put(x * 1.04 + rng.uniform(-1, 1), y * 1.04 + rng.uniform(-1, 1), TWINKLE)
    core = blank(size // 2, size)
    sparks = [Spark(vx, vy, 0.12, 0) for vx, vy in sphere(44, rng, 2.4)]
    trace(core, sparks, centre, moments_for(sparks[20], 26, 5), rng=rng, density=lambda step: 0.8)
    for y in range(size):
        for x in range(size // 2):
            if core[y][x]:
                put(x, y - centre, core[y][x])
    way = [0.24 + 0.76 * (i / 9) for i in range(9)]
    outer_start = [round(-math.log(1 - w * reach) / 0.09) for w in way]
    start = [0, 3, 7, 12, 18] + outer_start
    life = [48, 52, 58, 64, 70] + [7, 7, 8, 8, 9, 10, 13, 20, 62]
    levels = [[v + CORE if v and 1 <= i <= 5 else v for i, v in enumerate(row)] for row in levels_table(110, start, life, 44, 100, rng)]
    return Shape("RING", picture, levels, light_table(110, 0.9), centre // 8)


def palm():
    """A few heavy comets that leave thick trails."""
    rng = random.Random(13)
    width, height, centre_y, last = 128, 112, 50, 70
    half = blank(width // 2, height)
    sparks = [Spark(math.cos(a) * v, math.sin(a) * v, 0.07, 0.055) for a, v in ((-1.36, 3.9), (-0.86, 4.2), (-0.38, 4.35), (0.1, 4.0), (0.72, 3.0))]
    moments = moments_for(sparks[2], last)
    for _ in range(5):
        frayed = [Spark(s.vx * rng.uniform(0.97, 1.02), s.vy * rng.uniform(0.96, 1.02), s.drag, s.gravity) for s in sparks]
        trace(half, frayed, centre_y, moments, lambda step: 2 if step in (4, 5, 6, 13, 14) else 1, rng, lambda step: 0.8)
    for spark in sparks:
        for _ in range(26):
            t = last * rng.uniform(0.35, 1)
            x, y = spark.at(t)
            px, py = int(x + rng.gauss(0, 3)), int(centre_y + y + abs(rng.gauss(0, 6)))
            if 0 <= px < width // 2 and 0 <= py < height and not half[py][px]:
                half[py][px] = TWINKLE
    start = [0] + [round(m) for m in moments[:-1]]
    life = [26 + round(0.45 * i * i) for i in range(STEPS)]
    return Shape("PALM", mirrored(half), levels_table(160, start, life, 34, 140, rng), light_table(160, 0.85, fade=36), centre_y // 8)


def crossette():
    """Comets that each break into four."""
    rng = random.Random(17)
    size, centre, last = 128, 62, 26
    half = blank(size // 2, size)
    outward = [Spark(math.cos(a) * 3.6, math.sin(a) * 3.6, 0.08, 0.01) for a in (-1.571, -0.785, 0, 0.785, 1.571)]
    first = moments_for(outward[2], last, 6)
    trace(half, outward, centre, first, lambda step: 2)
    second = moments_for(Spark(1.75, 0, 0.075, 0), 32, 8)
    later = blank(size // 2, size)
    for spark in outward:
        x, y = spark.at(last)
        for quarter in range(4):
            angle = math.pi / 4 + quarter * math.pi / 2
            split = [Spark(math.cos(angle) * 1.75, math.sin(angle) * 1.75, 0.075, 0.012, x, y)]
            trace(later, split, centre, second, lambda step: 2 if step < 3 or step == 8 else 1)
    for y in range(size):
        for x in range(size // 2):
            if later[y][x]:
                half[y][x] = later[y][x] + 6
    start = [0] + [round(m) for m in first[:-1]] + [last + (0 if i == 0 else round(second[i - 1])) for i in range(8)]
    life = [16, 17, 18, 19, 20, 22] + [22, 25, 28, 32, 36, 41, 47, 54]
    levels = [[v + CORE if v and i <= 6 else v for i, v in enumerate(row)] for row in levels_table(116, start, life, 0, 0, rng)]
    light = [max(a, b) for a, b in zip(light_table(116, 0.6, fade=14), [0] * last + light_table(116 - last, 0.95))]
    return Shape("CROSSETTE", mirrored(half), levels, light, centre // 8)


def heart():
    """Sparks thrown out so that they form a heart, the way real shells do it."""
    rng = random.Random(1)
    width, height, centre_y = 112, 104, 50
    half = blank(width // 2, height)
    ends = []
    for i in range(27):
        t = math.pi * (i + 0.35) / 27
        ends.append((16 * math.sin(t) ** 3 * 3.1, -(13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)) * 2.9))
    for x, y in ends:
        for d in range(4, 101):
            step = 1 + min(STEPS - 1, (d - 4) * STEPS // 97)
            size = 2 if step == STEPS else 1
            for dy in range(size):
                for dx in range(size):
                    px, py = int(x * d / 100) + dx, int(centre_y + y * d / 100) + dy
                    if px < width // 2 and 0 <= py < height and (step > 11 or rng.random() < 0.62):
                        half[py][px] = step
    for x, y in ends[::2]:
        half[int(centre_y + y * 1.05)][min(width // 2 - 1, int(x * 1.06 + 1))] = TWINKLE
    start = [round(-math.log(1 - 0.975 * i / STEPS) / 0.085) for i in range(STEPS)]
    life = [7] * 9 + [9, 12, 17, 26, 78]
    return Shape("HEART", mirrored(half), levels_table(126, start, life, 50, 112, rng), light_table(126, 0.9), centre_y // 8)


def glitter():
    """A cloud of crackling stars. The numbers are scattered, so each number is a set of stars that
    flash together all over the cloud."""
    rng = random.Random(30)
    width, height, centre_y = 120, 112, 52
    half = blank(width // 2, height)
    for _ in range(430):
        angle, distance = rng.uniform(-math.pi / 2, math.pi / 2), 56 * rng.random() ** 0.55
        x, y = int(abs(math.cos(angle)) * distance), int(centre_y + math.sin(angle) * distance * 0.88)
        nearness = distance / 56
        number = max(1, min(TWINKLE, round(1 + 14 * nearness + rng.gauss(0, 3.5))))
        half[y][x] = number
        if rng.random() < 0.45 and x + 1 < width // 2:
            half[y][x + 1] = number
    frames, table = 130, []
    flashes = {i: sorted(rng.randrange(16 + i, 118) for _ in range(6)) for i in range(1, 16)}
    for frame in range(frames):
        row = [0]
        for i in range(1, 16):
            level = glow(frame - round(1.1 * i), 22, 2)
            for flash in flashes[i]:
                level = max(level, glow(frame - flash, 11, 2))
            row.append(level)
        table.append(row)
    light = [max(0, value - (frame % 5 == 0) - (frame % 3 == 0)) for frame, value in enumerate(light_table(frames, 0.85, fade=48))]
    return Shape("GLITTER", mirrored(half), table, light, centre_y // 8)


def fountain():
    """Comets from the raft, spread like a fan."""
    rng = random.Random(41)
    width, height, base, last = 176, 128, 127, 66
    half = blank(width // 2, height)
    sparks = [Spark(math.sin(a) * v, -math.cos(a) * v, 0.022, 0.052) for a, v in ((0.0, 4.75), (0.15, 4.6), (0.31, 4.4), (0.48, 4.0), (0.66, 3.5))]
    moments = moments_for(sparks[1], last)
    for _ in range(4):
        frayed = [Spark(s.vx * rng.uniform(0.96, 1.03), s.vy * rng.uniform(0.97, 1.01), s.drag, s.gravity) for s in sparks]
        trace(half, frayed, base, moments, lambda step: 2 if step > 11 else 1, rng, lambda step: 0.7)
    for spark in sparks:
        for _ in range(24):
            x, y = spark.at(rng.uniform(20, last))
            px, py = int(x + rng.gauss(0, 3)), int(base + y + abs(rng.gauss(0, 7)))
            if 0 <= px < width // 2 and 0 <= py < height and not half[py][px]:
                half[py][px] = TWINKLE
    start = [0] + [round(m) for m in moments[:-1]]
    life = [24 + 4 * i for i in range(STEPS)]
    return Shape("FOUNTAIN", mirrored(half), levels_table(130, start, life, 24, 120, rng), light_table(130, 0.75, fade=40), base // 8)


def smoke():
    """What is left after the finale: thin sheets of smoke, stretched by the wind. Here the numbers
    are how thick it is."""
    rng = random.Random(5)
    width, height = 128, 48

    def layer(step_x, step_y):
        points = {}

        def at(x, y):
            gx, gy, fx, fy = x // step_x, y // step_y, x % step_x / step_x, y % step_y / step_y
            fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
            corner = lambda cx, cy: points.setdefault((cx, cy), rng.random())
            top = corner(gx, gy) * (1 - fx) + corner(gx + 1, gy) * fx
            bottom = corner(gx, gy + 1) * (1 - fx) + corner(gx + 1, gy + 1) * fx
            return top * (1 - fy) + bottom * fy

        return at

    broad, middle, fine = layer(44, 13), layer(19, 6), layer(8, 3)
    picture = blank(width, height)
    for y in range(height):
        for x in range(width):
            edge = min(1, x / 30, (width - 1 - x) / 30, y / 12, (height - 1 - y) / 12)
            thickness = (0.55 * broad(x, y + x // 9) + 0.3 * middle(x, y + x // 9) + 0.15 * fine(x, y)) * edge - 0.3
            if rng.random() < 1.9 * thickness:
                picture[y][x] = max(1, min(STEPS, round(thickness * 34 + rng.uniform(-2, 2))))
    table = []
    for frame in range(400):
        row = [0]
        for i in range(1, 16):
            appears, leaves = 5 + (STEPS - i) * 4, 160 + i * 15
            strength = min(1, max(0, (frame - appears) / 50)) * min(1, max(0, (leaves - frame) / 90))
            row.append(round((9 + 0.6 * i) * strength))
        table.append(row)
    return Shape("SMOKE_CLOUD", picture, table, [0] * 400, 3, explodes=False)


def all_shapes():
    shapes = [peony(), salute(), pompom(), willow(), ring(), palm(), crossette(), heart(), glitter(), fountain(), smoke()]
    for shape in shapes:
        shape.levels[-1] = [0] * 16
    return shapes
