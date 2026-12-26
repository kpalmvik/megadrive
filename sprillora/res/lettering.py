"""The title, written in the sky with a sparkler.

It works like the bursts, but the numbers follow the pen instead of the sparks. One palette only
has 14 steps, so the word is cut into three parts that each use their own.
"""

import math
import random

from bursts import CORE, STEPS, TWINKLE, WHITE_HOT, Shape, glow
from tiles import blank

COLUMNS, ROWS = 29, 9
WRITING_FRAMES = 200
FRAMES = 420

# Each letter is a path for the pen, in units of the height of an "o". The baseline is 0 and up is
# positive. The last number is how far to the right the next letter starts.
S = [(1.12, 1.95), (0.85, 2.2), (0.45, 2.12), (0.28, 1.72), (0.5, 1.32), (0.85, 1.0), (1.0, 0.55), (0.75, 0.08), (0.3, 0.0), (0.0, 0.3), (0.1, 0.55)]
P = [(0.0, 0.45), (0.2, 0.75), (0.32, 1.05), (0.28, 0.4), (0.18, -0.5), (0.12, -0.95), (0.22, -0.55), (0.38, 0.45), (0.62, 0.95), (0.95, 0.95), (1.05, 0.55), (0.85, 0.08), (0.52, 0.02), (0.42, 0.25), (0.8, 0.1), (1.15, 0.12)]
R = [(0.0, 0.12), (0.2, 0.55), (0.32, 1.12), (0.42, 0.92), (0.68, 0.9), (0.78, 0.8), (0.66, 0.35), (0.76, 0.03), (1.0, 0.12)]
I = [(0.0, 0.12), (0.22, 0.6), (0.36, 1.0), (0.28, 0.45), (0.34, 0.04), (0.6, 0.12)]
L = [(0.0, 0.12), (0.35, 0.8), (0.58, 1.65), (0.5, 2.15), (0.32, 2.0), (0.24, 1.2), (0.24, 0.35), (0.4, 0.0), (0.66, 0.12)]
O = [(0.0, 0.12), (0.12, 0.3), (0.3, 0.85), (0.62, 1.0), (0.36, 0.98), (0.12, 0.55), (0.3, 0.05), (0.7, 0.03), (0.95, 0.45), (0.78, 0.92), (0.62, 1.0), (0.8, 0.84), (1.12, 0.86)]
R_AFTER_O = [(0.0, 0.86), (0.16, 0.95), (0.28, 1.14), (0.4, 0.92), (0.66, 0.9), (0.76, 0.8), (0.64, 0.35), (0.74, 0.03), (0.98, 0.12)]
A = [(0.0, 0.12), (0.2, 0.5), (0.5, 0.95), (0.8, 0.95), (0.42, 0.95), (0.12, 0.5), (0.28, 0.03), (0.62, 0.12), (0.88, 0.95), (0.84, 0.35), (0.94, 0.03), (1.25, 0.1), (1.7, 0.45), (2.05, 0.95)]
WORD = [(S, 1.3), (P, 1.15), (R, 1.0), (I, 0.6), (L, 0.66), (L, 0.66), (O, 1.12), (R_AFTER_O, 0.98), (A, 0)]


def smooth(points, pieces=14):
    """A curve through all the points (Catmull-Rom)."""
    padded = [points[0], *points, points[-1]]
    for p0, p1, p2, p3 in zip(padded, padded[1:], padded[2:], padded[3:]):
        for i in range(pieces):
            t = i / pieces
            yield tuple(
                0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t**3)
                for a, b, c, d in zip(p0, p1, p2, p3)
            )
    yield points[-1]


def pen_path():
    """Where the pen is, in pixels, at even distances along the word."""
    size, left, baseline = 21.5, 5, 49
    strokes, x = [], 0
    for letter, width in WORD:
        points = [(x + px + 0.16 * py, py) for px, py in letter]
        if letter is S or letter is P:
            strokes.append(points)
        else:
            strokes[-1] = strokes[-1] + points[1:]
        x += width
    path = []
    for stroke in strokes:
        curve = [(left + px * size, baseline - py * size) for px, py in smooth(stroke)]
        for (x0, y0), (x1, y1) in zip(curve, curve[1:]):
            distance = math.hypot(x1 - x0, y1 - y0)
            for i in range(max(1, round(distance * 2))):
                part = i / max(1, round(distance * 2))
                path.append((x0 + (x1 - x0) * part, y0 + (y1 - y0) * part))
    return path


def write():
    """Returns the three parts and where the pen is in each frame."""
    rng = random.Random(8)
    width, height = COLUMNS * 8, ROWS * 8
    path = pen_path()
    when = [[None] * width for _ in range(height)]
    for i, (x, y) in enumerate(path):
        for dy in range(2):
            for dx in range(2):
                px, py = int(x + dx), int(y + dy)
                if 0 <= px < width and 0 <= py < height and when[py][px] is None:
                    when[py][px] = i / len(path)
    # The dot over the i, set down in passing.
    dot_x, dot_y, dot_time = next((x - 1, y - 10, i / len(path)) for i, (x, y) in enumerate(path) if x > 5 + 21.5 * 3.92 and y < 30)
    for dy in range(3):
        for dx in range(3):
            if (dx, dy) not in ((0, 0), (2, 2), (0, 2), (2, 0)):
                when[int(dot_y + dy)][int(dot_x + dx)] = dot_time

    picture = blank(width, height)
    parts, first_columns = [], (0, 10, 19, COLUMNS)
    for name, first, last in zip("ABC", first_columns, first_columns[1:]):
        times = [when[y][x] for y in range(height) for x in range(first * 8, last * 8) if when[y][x] is not None]
        begin, end = min(times), max(times)
        for y in range(height):
            for x in range(first * 8, last * 8):
                if when[y][x] is not None:
                    step = 1 + (when[y][x] - begin) / (end - begin) * (STEPS - 0.01)
                    picture[y][x] = max(1, min(STEPS, int(step + rng.uniform(-0.35, 0.35))))
        # Sparks that jump off the pen.
        for _ in range(46):
            y, x = rng.randrange(height), rng.randrange(first * 8, last * 8)
            close = any(when[ny][nx] is not None for ny in range(max(0, y - 4), min(height, y + 5)) for nx in range(max(0, x - 4), min(width, x + 5)))
            if close and not picture[y][x]:
                picture[y][x] = TWINKLE
        levels, light = [], []
        for frame in range(FRAMES):
            row = [0]
            for step in range(1, STEPS + 1):
                written = (begin + (end - begin) * (step - 1) / STEPS) * WRITING_FRAMES
                age = frame - written
                out = 330 + step * 3 + "ABC".index(name) * 14
                if age < 0:
                    row.append(0)
                elif age < 5:
                    row.append(WHITE_HOT)
                elif frame < out:
                    shimmer = 3 * math.sin(frame / 7 - step * 0.9 - "ABC".index(name) * 12.6)
                    row.append(round(max(22, 29 - age / 8) + min(1, age / 40) * shimmer))
                else:
                    row.append(glow(frame - out, 40, 0) * 22 // 28)
            sparkling = begin * WRITING_FRAMES + 6 < frame < 350
            row.append(rng.choice((0, 0, 10, 20, WHITE_HOT)) if sparkling else 0)
            levels.append(row)
            writing = begin * WRITING_FRAMES <= frame < end * WRITING_FRAMES
            light.append(7 + rng.randrange(3) if writing else 5 if frame < 330 else max(0, 5 - (frame - 330) // 12))
        levels[-1] = [0] * 16
        parts.append(Shape(f"TITLE_{name}", [row[first * 8 : last * 8] for row in picture], levels, light, 4, explodes=False))
    pen = [path[min(len(path) - 1, i * len(path) // WRITING_FRAMES)] for i in range(WRITING_FRAMES)]
    return parts, pen
