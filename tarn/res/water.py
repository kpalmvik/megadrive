"""How far each line of water is pushed sideways, from still water to just after a stroke."""

import math

LEVELS = 8
PHASES = 64


def waves(lines):
    table = []
    for level in range(LEVELS):
        for phase in range(PHASES):
            time = 2 * math.pi * phase / PHASES
            for line in range(lines):
                # Waves look closer together further away.
                wave = 11 * math.log(1 + line / 14)
                size = (level / (LEVELS - 1)) ** 1.4 * (3.5 + 8 * line / lines)
                table.append(round(size * (0.65 * math.sin(2.1 * wave - 2 * time) + 0.35 * math.sin(4.7 * wave + 3 * time))))
    return table
