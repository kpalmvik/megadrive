"""The colour a glowing pixel has at each level of brightness, for each kind of firework.

The console stores 3 bits each of blue, green and red as 0000BBB0GGG0RRR0.
"""

SKY = (0, 0, 1)

# Level 1 is almost out and 31 is white hot. Colours are (red, green, blue), 0-7.
SCHEMES = {
    "RED": [(1, (1, 0, 1)), (9, (4, 0, 0)), (20, (7, 1, 0)), (27, (7, 4, 2)), (31, (7, 7, 7))],
}


def colour(rgb):
    red, green, blue = (max(0, min(7, round(c))) for c in rgb)
    return blue << 9 | green << 5 | red << 1


def ramp(stops, levels=32):
    table = [colour(SKY)]
    for level in range(1, levels):
        (l0, c0), (l1, c1) = next(((a, b) for a, b in zip(stops, stops[1:]) if a[0] <= level <= b[0]))
        part = (level - l0) / (l1 - l0)
        table.append(colour([a + (b - a) * part for a, b in zip(c0, c1)]))
    return table
