import math, os, random, struct, wave

RATE = 13300
HERE = os.path.dirname(os.path.abspath(__file__))
rng = random.Random(7)

def save(name, seconds, voice, gain):
    n = int(RATE * seconds)
    data = [voice(i / RATE) for i in range(n)]
    peak = max(map(abs, data))
    data = [s / peak * gain * min(1, (n - i) / 80) for i, s in enumerate(data)]
    with wave.open(os.path.join(HERE, name), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(s * 32767)) for s in data))

def kick(t):
    phase = 2 * math.pi * (48 * t + 130 / 32 * (1 - math.exp(-32 * t)))
    return math.sin(phase) * math.exp(-13 * t) + 0.25 * rng.uniform(-1, 1) * math.exp(-250 * t)

def snare(t):
    body = math.sin(2 * math.pi * 190 * t) + 0.6 * math.sin(2 * math.pi * 285 * t)
    return 0.55 * body * math.exp(-28 * t) + 0.9 * rng.uniform(-1, 1) * math.exp(-19 * t)

def catch(t):
    f, start = (1318.5, 0.07) if t >= 0.07 else (987.8, 0)
    tone = math.sin(2 * math.pi * f * t) + 0.3 * math.sin(4 * math.pi * f * t)
    return tone * (math.exp(-9 * (t - start)) if start else 1)

def drop(t, low, sweep, speed):
    return math.sin(2 * math.pi * (low * t + sweep / speed * (1 - math.exp(-speed * t))))

def tom_high(t):
    return drop(t, 130, 110, 22) * math.exp(-11 * t) + 0.3 * rng.uniform(-1, 1) * math.exp(-120 * t)

def tom_low(t):
    return drop(t, 82, 80, 20) * math.exp(-9 * t) + 0.3 * rng.uniform(-1, 1) * math.exp(-120 * t)

def taiko(t):
    skin = drop(t, 58, 70, 24) + 0.45 * drop(t, 97, 60, 24) * math.exp(-6 * t)
    return skin * math.exp(-6 * t) + 0.5 * rng.uniform(-1, 1) * math.exp(-70 * t)

def snare_big(t):
    body = math.sin(2 * math.pi * 175 * t) + 0.6 * math.sin(2 * math.pi * 262 * t)
    room = 0.45 * math.exp(-4 * t)
    return 0.8 * body * math.exp(-22 * t) + rng.uniform(-1, 1) * (0.7 * math.exp(-24 * t) + room)

def boost(t):
    # 220 Hz shooting up to 900, then sliding down as the boost runs out.
    cycles = 900 * t - 680 / 14 * (1 - math.exp(-14 * t)) - 700 * max(0, t - 0.55) ** 2
    phase = 2 * math.pi * cycles
    tone = math.sin(phase) + 0.4 * math.sin(2 * phase) + 0.2 * math.sin(3 * phase)
    air = 0.5 * rng.uniform(-1, 1) * min(1, t / 0.1)
    return (tone + air) * min(1, t / 0.01) * (1 - t) ** 0.8

def burst(t):
    # A cardboard box giving way: a dull thump and a few quick rips.
    rips = sum(math.exp(-90 * (t - at)) for at in (0, 0.035, 0.06, 0.1) if t >= at)
    return 0.8 * drop(t, 90, 160, 30) * math.exp(-18 * t) + 0.6 * rng.uniform(-1, 1) * rips

save("kick.wav", 0.20, kick, 1.0)
save("snare.wav", 0.18, snare, 0.95)
save("catch.wav", 0.42, catch, 0.55)
save("tom_high.wav", 0.24, tom_high, 1.0)
save("tom_low.wav", 0.30, tom_low, 1.0)
save("taiko.wav", 0.45, taiko, 1.0)
save("snare_big.wav", 0.26, snare_big, 1.0)
save("boost.wav", 1.0, boost, 0.55)
save("burst.wav", 0.22, burst, 0.6)
