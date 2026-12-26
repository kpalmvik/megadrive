"""A few drawing tools for pictures where each pixel is a colour number."""

import math

from tiles import blank


class Canvas:
    def __init__(self, width, height):
        self.width, self.height = width, height
        self.rows = blank(width, height)

    def dot(self, x, y, colour):
        x, y = int(x), int(y)
        if 0 <= x < self.width and 0 <= y < self.height:
            self.rows[y][x] = colour

    def box(self, x, y, width, height, colour):
        for py in range(int(y), int(y + height)):
            for px in range(int(x), int(x + width)):
                self.dot(px, py, colour)

    def polygon(self, corners, colour):
        for y in range(math.floor(min(c[1] for c in corners)), math.ceil(max(c[1] for c in corners)) + 1):
            crossings = []
            for (x0, y0), (x1, y1) in zip(corners, corners[1:] + corners[:1]):
                if min(y0, y1) <= y + 0.5 < max(y0, y1):
                    crossings.append(x0 + (y + 0.5 - y0) * (x1 - x0) / (y1 - y0))
            crossings.sort()
            for left, right in zip(crossings[::2], crossings[1::2]):
                for x in range(round(left), round(right)):
                    self.dot(x, y, colour)

    def ellipse(self, cx, cy, rx, ry, colour):
        for y in range(math.floor(cy - ry), math.ceil(cy + ry) + 1):
            for x in range(math.floor(cx - rx), math.ceil(cx + rx) + 1):
                if ((x + 0.5 - cx) / rx) ** 2 + ((y + 0.5 - cy) / ry) ** 2 <= 1:
                    self.dot(x, y, colour)

    def line(self, x0, y0, x1, y1, colour, thickness=1):
        steps = max(1, round(max(abs(x1 - x0), abs(y1 - y0)) * 2))
        for i in range(steps + 1):
            x, y = x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps
            if thickness == 1:
                self.dot(round(x), round(y), colour)
            else:
                self.ellipse(x + 0.5, y + 0.5, thickness / 2, thickness / 2, colour)

    def text(self, x, y, rows, colours):
        """Draws from letters, for pictures small enough to place each pixel by hand."""
        for dy, row in enumerate(rows):
            for dx, letter in enumerate(row):
                if letter in colours:
                    self.dot(x + dx, y + dy, colours[letter])
