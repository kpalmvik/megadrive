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

def cut(t):
    snap = rng.uniform(-1, 1) * math.exp(-45 * t)
    twang = drop(t, 95, 520, 9) + 0.5 * drop(t, 190, 1040, 9)
    wobble = 1 + 0.5 * math.sin(2 * math.pi * 17 * t)
    return 1.2 * snap + 0.7 * twang * wobble * math.exp(-7 * t)

def thunk(t):
    return drop(t, 88, 160, 34) * math.exp(-17 * t) + 0.4 * rng.uniform(-1, 1) * math.exp(-160 * t)

def deliver(t):
    bell = math.sin(2 * math.pi * 1174.7 * t) + 0.4 * math.sin(2 * math.pi * 2 * 1174.7 * t)
    return thunk(t) + 0.45 * bell * math.exp(-14 * t)

def power(t):
    notes = [587.3, 784.0, 987.8, 1174.7, 1568.0]
    step = min(int(t / 0.055), len(notes) - 1)
    since = t - step * 0.055
    tone = math.sin(2 * math.pi * notes[step] * t) + 0.35 * math.sin(4 * math.pi * notes[step] * t)
    return tone * (math.exp(-9 * since) if step == len(notes) - 1 else 1)

def bounce(t):
    partials = [(1, 1.0, 9), (2.76, 0.7, 13), (5.4, 0.4, 20)]
    clang = sum(level * math.sin(2 * math.pi * 520 * ratio * t) * math.exp(-decay * t) for ratio, level, decay in partials)
    return clang + 0.5 * rng.uniform(-1, 1) * math.exp(-120 * t)

def crack(t):
    crunch = rng.uniform(-1, 1) * (math.exp(-60 * t) + 0.5 * math.exp(-60 * abs(t - 0.05)))
    return crunch + 0.6 * drop(t, 120, 300, 40) * math.exp(-25 * t)

def doorbell(t):
    ding, dong = [math.sin(2 * math.pi * f * t) + 0.35 * math.sin(6 * math.pi * f * t) * math.exp(-8 * t) for f in (659.3, 523.3)]
    return ding * math.exp(-5 * t) if t < 0.28 else dong * math.exp(-5 * (t - 0.28))

save("kick.wav", 0.20, kick, 1.0)
save("snare.wav", 0.18, snare, 0.95)
save("catch.wav", 0.42, catch, 0.55)
save("tom_high.wav", 0.24, tom_high, 1.0)
save("tom_low.wav", 0.30, tom_low, 1.0)
save("taiko.wav", 0.45, taiko, 1.0)
save("snare_big.wav", 0.26, snare_big, 1.0)
save("cut.wav", 0.50, cut, 0.8)
save("deliver.wav", 0.17, deliver, 0.8)
save("power.wav", 0.50, power, 0.55)
save("bounce.wav", 0.35, bounce, 0.8)
save("crack.wav", 0.18, crack, 0.8)
save("doorbell.wav", 0.75, doorbell, 0.55)
save("snare_ghost.wav", 0.08, snare, 0.3)
