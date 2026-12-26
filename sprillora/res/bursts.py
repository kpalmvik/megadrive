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


@dataclass
class Shape:
    name: str
    picture: list
    levels: list  # for each frame, how brightly each of the 16 colours glows, 0-31
    light: list  # for each frame, how strongly the burst lights the town, 0-15
    centre_row: int  # the row of tiles where it bursts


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
    rng = random.Random(4)
    size, centre_y, last = 128, 58, 46
    half = blank(size // 2, size)
    sparks = [Spark(vx, vy, 0.085, 0.018) for vx, vy in sphere(84, rng, 5.0)]
    moments = moments_for(Spark(5.0, 0, 0.085, 0.018), last)
    trace(half, sparks, centre_y, moments, lambda step: 2 if step == STEPS else 1, rng, lambda step: 1 if step < 8 else 0.6 if step < STEPS else 0.45)
    sprinkle_tips(half, sparks, centre_y, last, rng)
    start = [0] + [round(m) for m in moments[:-1]]
    life = [12 + round(0.42 * i * i) for i in range(STEPS)]
    frames = 124
    return Shape("PEONY", mirrored(half), levels_table(frames, start, life, 50, 108, rng), light_table(frames, 1.0), centre_y // 8)


def all_shapes():
    return [peony()]
