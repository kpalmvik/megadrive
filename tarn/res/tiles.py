"""Cuts indexed pictures into 8x8 tiles, reusing tiles that are equal or mirrored."""

FLIP_X, FLIP_Y = 0x0800, 0x1000


class Tiles:
    def __init__(self):
        self.rows = []
        self.known = {}
        self.add([[0] * 8 for _ in range(8)])

    def copy(self):
        copy = Tiles()
        copy.rows, copy.known = list(self.rows), dict(self.known)
        return copy

    def add(self, tile):
        tile = tuple(map(tuple, tile))
        if tile not in self.known:
            index = len(self.rows)
            self.rows.append(tile)
            mirrored = tuple(row[::-1] for row in tile)
            for variant, flips in ((tile, 0), (mirrored, FLIP_X), (tile[::-1], FLIP_Y), (mirrored[::-1], FLIP_X | FLIP_Y)):
                self.known.setdefault(variant, index | flips)
        return self.known[tile]

    def add_picture(self, picture):
        """Returns one map entry per tile, row by row."""
        height, width = len(picture), len(picture[0])
        return [
            self.add([row[x : x + 8] for row in picture[y : y + 8]])
            for y in range(0, height, 8)
            for x in range(0, width, 8)
        ]

    def add_sprite(self, picture):
        """Sprites need their tiles in a row, each column downwards, so these are never shared."""
        first = len(self.rows)
        for x in range(0, len(picture[0]), 8):
            for y in range(0, len(picture), 8):
                self.rows.append(tuple(tuple(row[x : x + 8]) for row in picture[y : y + 8]))
        return first

    def add_strips(self, picture):
        """Cuts a sprite into strips, one tile high, that can be moved separately."""
        return [self.add_sprite(picture[y : y + 8]) for y in range(0, len(picture), 8)][0]


def blank(width, height, colour=0):
    return [[colour] * width for _ in range(height)]
