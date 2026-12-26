"""Colours at each level of brightness, for the fireworks and for the town they light up.

The console stores 3 bits each of blue, green and red as 0000BBB0GGG0RRR0.
Colours here are (red, green, blue), 0-7.
"""

SKY = (0, 0, 2)

# How a glowing pixel cools. Level 31 is white hot, and 1 is almost out.
COOLING = {
    "red": [(1, (1, 0, 2)), (8, (3, 0, 1)), (18, (7, 0, 0)), (26, (7, 3, 1)), (31, (7, 7, 7))],
    "gold": [(1, (1, 0, 2)), (8, (3, 1, 0)), (18, (6, 3, 0)), (26, (7, 5, 1)), (31, (7, 7, 6))],
    "green": [(1, (0, 1, 2)), (8, (0, 3, 1)), (18, (1, 6, 1)), (26, (4, 7, 2)), (31, (7, 7, 7))],
    "blue": [(1, (0, 0, 3)), (8, (0, 1, 5)), (18, (1, 3, 7)), (26, (3, 6, 7)), (31, (7, 7, 7))],
    "violet": [(1, (1, 0, 3)), (8, (3, 0, 4)), (18, (6, 1, 7)), (26, (7, 4, 7)), (31, (7, 7, 7))],
    "silver": [(1, (1, 1, 2)), (8, (2, 2, 3)), (18, (5, 5, 6)), (24, (7, 7, 7)), (31, (7, 7, 7))],
    "red to blue": [(1, (0, 0, 3)), (9, (0, 1, 6)), (14, (3, 0, 5)), (19, (7, 0, 1)), (26, (7, 3, 1)), (31, (7, 7, 7))],
    "smoke": [(1, (0, 0, 2)), (4, (1, 1, 2)), (14, (2, 2, 3)), (22, (3, 3, 4)), (31, (4, 4, 4))],
    "gold to green": [(1, (0, 1, 2)), (9, (0, 4, 1)), (14, (3, 6, 0)), (20, (7, 5, 0)), (26, (7, 6, 2)), (31, (7, 7, 7))],
}

# Each scheme: how it cools, how its core cools and the colour it throws on the town.
SCHEMES = {
    "RED": ("red", "gold", (7, 2, 1)),
    "GOLD": ("gold", "silver", (7, 4, 1)),
    "GREEN": ("green", "violet", (2, 7, 2)),
    "BLUE": ("blue", "gold", (2, 4, 7)),
    "VIOLET": ("violet", "green", (6, 2, 7)),
    "SILVER": ("silver", "red", (6, 6, 7)),
    "RED_TO_BLUE": ("red to blue", "silver", (6, 2, 4)),
    "GREY": ("smoke", "smoke", (0, 0, 0)),
    "GOLD_TO_GREEN": ("gold to green", "red", (5, 6, 1)),
}

# The parts of the town that catch the light: their colour in the dark, how much of the light they
# take up, and how bright a burst has to be before it shows.
LIT_PARTS = {
    "SKY_GLOW": (SKY, 0.16, 11),
    "ROOFS": ((0, 0, 1), 1.0, 0),
    "WALLS": ((0, 0, 0), 0.6, 1),
    "SHOULDERS": ((0, 0, 1), 1.6, 0),
    "SMOKE": ((1, 1, 2), 0.55, 2),
}

TOWN = [
    SKY, (0, 0, 1), (0, 0, 0), (1, 0, 1), (7, 5, 1), (4, 2, 0), (3, 3, 4), (0, 0, 1),
    (0, 0, 1), (0, 0, 0), (0, 0, 0), (0, 0, 1), (1, 1, 2), (6, 3, 0), (7, 7, 7), (7, 5, 2),
]


def colour(rgb):
    red, green, blue = (max(0, min(7, round(c))) for c in rgb)
    return blue << 9 | green << 5 | red << 1


def mix(a, b, part):
    return [x + (y - x) * part for x, y in zip(a, b)]


def ramp(stops, levels=32):
    table = [colour(SKY)]
    for level in range(1, levels):
        (l0, c0), (l1, c1) = next(((a, b) for a, b in zip(stops, stops[1:]) if a[0] <= level <= b[0]))
        table.append(colour(mix(c0, c1, (level - l0) / (l1 - l0))))
    return table


def light_ramp(part, tint, levels=16):
    dark, takes, threshold = LIT_PARTS[part]
    if part == "SHOULDERS":
        # The crowd stands where the console halves the brightness, so it needs more light.
        tint = mix(tint, (7, 7, 7), 0.25)
    table = []
    for level in range(levels):
        strength = max(0, (level - threshold) / (levels - 1 - threshold)) ** 0.8 * takes
        table.append(colour([d + t * strength for d, t in zip(dark, tint)]))
    return table
