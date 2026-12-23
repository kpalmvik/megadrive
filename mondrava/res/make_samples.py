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

save("kick.wav", 0.20, kick, 1.0)
save("snare.wav", 0.18, snare, 0.95)
save("catch.wav", 0.42, catch, 0.55)
