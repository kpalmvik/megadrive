#!/usr/bin/env python3
"""Makes the sounds as 16-bit mono WAV files at 13300 Hz, the sound driver's own rate."""

import math
import random
import struct
import wave
from pathlib import Path

RATE = 13300
HERE = Path(__file__).parent
TURN = 2 * math.pi


def save(name, samples, level):
    peak = max(abs(s) for s in samples)
    fade = int(0.02 * RATE)
    for i in range(fade):
        samples[-1 - i] *= i / fade
    with wave.open(str(HERE / name), "wb") as file:
        file.setnchannels(1)
        file.setsampwidth(2)
        file.setframerate(RATE)
        file.writeframes(b"".join(struct.pack("<h", round(32000 * level * s / peak)) for s in samples))
    print(f"{name}: {len(samples) / RATE:.2f} s")


def times(seconds):
    return [i / RATE for i in range(int(seconds * RATE))]


def low_pass(samples, cutoff):
    """cutoff is a function of time, in Hz."""
    out, value = [], 0.0
    for i, sample in enumerate(samples):
        value += (1 - math.exp(-TURN * cutoff(i / RATE) / RATE)) * (sample - value)
        out.append(value)
    return out


def resonator(samples, frequency, width):
    """Lets one band through, like a vocal tract or cupped hands."""
    r = math.exp(-math.pi * width / RATE)
    a1, a2 = 2 * r * math.cos(TURN * frequency / RATE), -r * r
    out, y1, y2 = [], 0.0, 0.0
    for sample in samples:
        y = (1 - r) * sample + a1 * y1 + a2 * y2
        out.append(y)
        y1, y2 = y, y1
    return out


def noise(rng, count):
    return [rng.uniform(-1, 1) for _ in range(count)]


def with_echoes(samples, echoes):
    """The bang comes back from the houses and across the water, duller each time."""
    out = list(samples)
    for delay, strength, cutoff in echoes:
        dull = low_pass(samples, lambda t: cutoff)
        offset = int(delay * RATE)
        for i in range(offset, len(out)):
            out[i] += strength * dull[i - offset]
    return out


def boom(rng, seconds, deepest, decay, crack):
    ts = times(seconds)
    rumble = low_pass(low_pass(noise(rng, len(ts)), lambda t: 150 + 2600 * math.exp(-18 * t)), lambda t: 260 + 3000 * math.exp(-14 * t))
    phase, thump = 0.0, []
    for t in ts:
        phase += TURN * (deepest + 130 * math.exp(-22 * t)) / RATE
        thump.append(math.sin(phase) * math.exp(-decay * 1.25 * t))
    dry = [
        # Squashing the peaks adds overtones, so that small speakers can play it too.
        math.tanh(2.2 * (t_ + 4.5 * r * math.exp(-decay * t)) + crack * rng.uniform(-1, 1) * math.exp(-110 * t))
        for t, t_, r in zip(ts, thump, rumble)
    ]
    return with_echoes(dry, [(0.19, 0.30, 900), (0.37, 0.24, 600), (0.61, 0.16, 420)])


def whistle(rng):
    ts, out, phase = times(0.95), [], 0.0
    hiss = resonator(noise(rng, len(ts)), 3400, 1500)
    for t, h in zip(ts, hiss):
        part = t / 0.95
        phase += TURN * (1500 + 900 * math.sin(math.pi * min(1, part * 1.15)) + 26 * math.sin(TURN * 21 * t)) / RATE
        swell = min(1, t / 0.05) * (1 - part) ** 0.8
        launch = math.exp(-30 * t)
        out.append(swell * (0.45 * math.sin(phase) + 1.6 * h) + 2.4 * launch * h + 0.8 * launch * math.sin(TURN * 85 * t))
    return out


def crackle(rng):
    ts = times(1.5)
    out = [0.0] * len(ts)
    t = 0.02
    while t < 1.35:
        size = rng.uniform(0.25, 1) * math.sin(math.pi * min(1, t / 1.4)) ** 0.5
        ring, start = rng.uniform(1800, 4600), int(t * RATE)
        for i in range(min(150, len(out) - start)):
            age = i / RATE
            out[start + i] += size * math.exp(-420 * age) * (rng.uniform(-1, 1) + 0.6 * math.sin(TURN * ring * age))
        t += rng.expovariate(62 * math.sin(math.pi * min(0.97, 0.12 + t / 1.6)))
    return with_echoes(out, [(0.21, 0.22, 1500)])


def sparkler(rng):
    seconds = 3.6
    hiss = resonator(noise(rng, int(seconds * RATE)), 4200, 2500)
    out = [3 * h * min(1, i / 1500) * (1 - i / len(hiss)) ** 0.6 for i, h in enumerate(hiss)]
    t = 0.05
    while t < seconds - 0.3:
        size, start = rng.uniform(0.2, 0.9), int(t * RATE)
        for i in range(90):
            out[start + i] += size * math.exp(-900 * i / RATE) * rng.uniform(-1, 1)
        t += rng.expovariate(38)
    return out


def voices(rng, seconds, count, pitch, formants, breath, swell):
    """Many people making the same sound, each at their own pitch and moment."""
    ts = times(seconds)
    throat = [breath * rng.uniform(-1, 1) for _ in ts]
    for _ in range(count):
        base, late, wobble, phase = rng.choice((118, 140, 205, 235, 262, 310)) * rng.uniform(0.92, 1.08), rng.uniform(0, 0.16), rng.uniform(4, 6.5), rng.random()
        for i, t in enumerate(ts):
            if t > late:
                phase += base * pitch((t - late) / seconds) * (1 + 0.012 * math.sin(TURN * wobble * t)) / RATE
                throat[i] += (1 - 2 * (phase % 1)) * min(1, (t - late) / 0.12) / count * 3
    mouth = [0.0] * len(ts)
    for frequency, width, strength in formants:
        for i, s in enumerate(resonator(throat, frequency, width)):
            mouth[i] += strength * s
    return [s * swell(t / seconds) for t, s in zip(ts, mouth)]


def ooh(rng):
    return voices(rng, 1.5, 16, lambda p: 1.12 - 0.3 * p, [(360, 90, 1), (760, 110, 0.5), (2400, 300, 0.08)], 0.25, lambda p: math.sin(math.pi * p**0.7) ** 1.2)


def cheer(rng):
    seconds = 3.2
    shout = voices(rng, seconds, 18, lambda p: 1.25 + 0.2 * math.sin(6 * p) - 0.25 * p, [(700, 130, 1), (1150, 150, 0.7), (2600, 300, 0.25)], 0.5, lambda p: math.sin(math.pi * p**0.45) ** 1.1)
    claps = [0.0] * len(shout)
    for _ in range(26):
        t, pace, tone = rng.uniform(0, 0.5), rng.uniform(0.16, 0.25), rng.uniform(900, 1900)
        while t < seconds - 0.1:
            start, size = int(t * RATE), rng.uniform(0.5, 1) * math.sin(math.pi * (t / seconds) ** 0.6)
            for i in range(180):
                age = i / RATE
                claps[start + i] += size * math.exp(-300 * age) * (rng.uniform(-1, 1) + 0.5 * math.sin(TURN * tone * age))
            t += pace * rng.uniform(0.9, 1.1)
    peak_shout, peak_clap = max(map(abs, shout)), max(map(abs, claps))
    return [0.6 * s / peak_shout + 0.75 * c / peak_clap for s, c in zip(shout, claps)]


save("boom_big.wav", boom(random.Random(1), 1.7, 44, 3.4, 1.6), 1.0)
save("boom_small.wav", boom(random.Random(2), 1.0, 62, 6.5, 1.2), 0.75)
save("whistle.wav", whistle(random.Random(3)), 0.4)
save("crackle.wav", crackle(random.Random(4)), 0.6)
save("ooh.wav", ooh(random.Random(5)), 0.42)
save("cheer.wav", cheer(random.Random(6)), 0.6)
save("sparkler.wav", sparkler(random.Random(7)), 0.4)
