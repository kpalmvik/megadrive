"""How far each line of water is pushed sideways, for a whole cycle of the ripple."""

import math

PHASES = 128


def ripple(lines):
    """For each phase and line, the shift of the town's reflection and that of the fireworks."""
    table = []
    for phase in range(PHASES):
        time = 2 * math.pi * phase / PHASES
        for line in range(lines):
            nearness = line / lines
            # Waves look closer together further away.
            wave = 9 * math.log(1 + line / 7)
            size = 0.7 + 5.5 * nearness
            shift = size * (0.65 * math.sin(2.1 * wave - 2 * time) + 0.35 * math.sin(4.7 * wave + 3 * time))
            table += [round(0.6 * shift) & 0xFFFF, round(shift) & 0xFFFF]
    return table
