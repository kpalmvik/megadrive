"""The sea at first light. The sky is drawn once: upright above the horizon, upside down in the water."""

import math
import random

from canvas import Canvas
from lake import HILL, HILL_HAZE, PLANE_WIDTH, TREE_EDGE, WATER_LINES, dither, shade

CLOUD, CLOUD_BELLY = HILL_HAZE, HILL


def sky():
    """As a reflection: the horizon first, and straight up last."""
    canvas = Canvas(PLANE_WIDTH, WATER_LINES)
    canvas.rows = [[shade(x, y, (y / WATER_LINES) ** 0.75) for x in range(PLANE_WIDTH)] for y in range(WATER_LINES)]
    rng = random.Random(8)
    for middle, height, length, depth in ((70, 34, 58, 3), (150, 62, 80, 5), (262, 24, 66, 2.4), (330, 84, 74, 6), (430, 48, 64, 4), (490, 104, 60, 5), (215, 112, 70, 6)):
        for x in range(middle - length, middle + length):
            along = (x - middle) / length
            thick = depth * (1 - along**2) * (0.7 + 0.3 * math.sin(x / 7 + height) + 0.2 * math.sin(x / 3.1))
            for y in range(round(height - thick * 0.6), round(height + thick) + 1):
                if thick > 0.4 and thick / depth > dither(x, y) * 0.8:
                    canvas.dot(x % PLANE_WIDTH, y, CLOUD_BELLY if y < height else CLOUD)
    return canvas.rows


def glints():
    """Short dashes of light on the swell, longer and further apart when they are close."""
    canvas = Canvas(PLANE_WIDTH, WATER_LINES)
    rng = random.Random(3)
    y = 5
    while y < WATER_LINES - 2:
        nearness = y / WATER_LINES
        for _ in range(4):
            x, length = rng.randrange(PLANE_WIDTH), round(4 + 16 * nearness * rng.uniform(0.6, 1.3))
            for i in range(length):
                canvas.dot((x + i) % PLANE_WIDTH, y + (1 if abs(i - length / 2) < length / 5 else 0), TREE_EDGE)
        y += round(4 + 9 * nearness)
    return canvas.rows
