"""Record a game's music from the Genesis Plus GX emulator, one sound channel at a time.

    python3 tools/record_music.py [--press-start] CORE GAME.bin TUNE.vgm OUTPUT_DIR

Writes a WAV of the full mix and one per channel, then prints how loud each is
and whether the second pass of the loop sounds like the first. Nothing is
pressed, so the title music plays, unless --press-start begins the game first. CORE is the native libretro core, see the README.
"""
import array, ctypes as C, math, os, struct, subprocess, sys, wave
from concurrent.futures import ThreadPoolExecutor

CHANNELS = {"mix": "", **{f"fm{i + 1}": f"_md_channel_{i}_volume" for i in range(6)},
            **{f"psg{i + 1}": f"_psg_channel_{i}_volume" for i in range(4)}}
STARTUP_FRAMES = 120
PRESS_START_FRAMES = range(60, 64)
START_BUTTON = 3
VGM_FRAME = 735  # samples per 60 Hz frame at VGM's fixed 44100 Hz


class Variable(C.Structure):
    _fields_ = [("key", C.c_char_p), ("value", C.c_char_p)]


class Game(C.Structure):
    _fields_ = [("path", C.c_char_p), ("data", C.c_void_p), ("size", C.c_size_t), ("meta", C.c_char_p)]


class AvInfo(C.Structure):
    _fields_ = [("geometry", C.c_uint * 4), ("aspect", C.c_float), ("fps", C.c_double), ("rate", C.c_double)]


def record(core_path, rom_path, wav_path, solo, frames, press_start):
    core, pcm = C.CDLL(core_path), bytearray()
    frame = 0

    def environment(command, data):
        command &= 0xFFFF
        if command == 10:  # SET_PIXEL_FORMAT
            return True
        if command in (9, 31):  # GET_SYSTEM_DIRECTORY, GET_SAVE_DIRECTORY
            C.cast(data, C.POINTER(C.c_char_p))[0] = b"/nonexistent"
            return True
        if command == 15:  # GET_VARIABLE
            variable = C.cast(data, C.POINTER(Variable))[0]
            key = variable.key.decode()
            if "_channel_" in key and key.endswith("_volume"):
                variable.value = b"100" if key.endswith(solo) else b"0"
                return True
        return False

    def audio_batch(samples, count):
        pcm.extend(C.string_at(samples, count * 4))
        return count

    def input_state(port, device, index, button):
        return press_start and port == 0 and button == START_BUTTON and frame in PRESS_START_FRAMES

    callbacks = {
        "environment": C.CFUNCTYPE(C.c_bool, C.c_uint, C.c_void_p)(environment),
        "video_refresh": C.CFUNCTYPE(None, C.c_void_p, C.c_uint, C.c_uint, C.c_size_t)(lambda *_: None),
        "audio_sample": C.CFUNCTYPE(None, C.c_int16, C.c_int16)(lambda *_: None),
        "audio_sample_batch": C.CFUNCTYPE(C.c_size_t, C.c_void_p, C.c_size_t)(audio_batch),
        "input_poll": C.CFUNCTYPE(None)(lambda: None),
        "input_state": C.CFUNCTYPE(C.c_int16, C.c_uint, C.c_uint, C.c_uint, C.c_uint)(input_state),
    }
    for name, callback in callbacks.items():
        getattr(core, f"retro_set_{name}")(callback)
    core.retro_init()
    with open(rom_path, "rb") as f:
        rom = f.read()
    buffer = C.create_string_buffer(rom, len(rom))
    core.retro_load_game.restype = C.c_bool
    if not core.retro_load_game(C.byref(Game(rom_path.encode(), C.cast(buffer, C.c_void_p), len(rom), None))):
        sys.exit(f"The emulator could not load {rom_path}")
    info = AvInfo()
    core.retro_get_system_av_info(C.byref(info))
    for frame in range(frames):
        core.retro_run()
    with wave.open(wav_path, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(round(info.rate))
        w.writeframes(bytes(pcm))


def correlation(a, b):
    mean_a, mean_b = sum(a) / len(a), sum(b) / len(b)
    spread = math.sqrt(sum((x - mean_a) ** 2 for x in a) * sum((y - mean_b) ** 2 for y in b))
    return sum((x - mean_a) * (y - mean_b) for x, y in zip(a, b)) / spread if spread else 1.0


def smooth(values, width=6):
    return [sum(values[i:i + width]) / width for i in range(len(values) - width)]


def loop_match(values, first, loop):
    """Best match between the two passes, allowing a few frames of drift."""
    values = smooth(values)
    margin = 4
    span = min(loop, len(values) - first - loop - margin)
    return max(correlation(values[first:first + span], values[first + loop + lag:first + loop + lag + span])
               for lag in range(-margin, margin + 1))


def report(name, path, frames, intro, loop):
    with wave.open(path) as w:
        samples = array.array("h", w.readframes(w.getnframes()))
    mono = [left + right for left, right in zip(samples[0::2], samples[1::2])]
    per_frame = len(mono) / frames
    loudness, brightness = [], []
    for f in range(frames):
        block = mono[int(f * per_frame):int((f + 1) * per_frame)]
        loudness.append(math.sqrt(sum(x * x for x in block) / len(block)) / 2)
        signs = [x < 0 for x in block]
        brightness.append(sum(a != b for a, b in zip(signs, signs[1:])))
    peak = max(max(samples), -min(samples))
    if peak < 1000:
        return f"{name:5} silent"
    music = loudness[STARTUP_FRAMES:]
    rms = math.sqrt(sum(x * x for x in music) / len(music))
    first = STARTUP_FRAMES + intro
    return (f"{name:5} {20 * math.log10(rms / 32768):6.1f} dB  peak {peak:5}{'  CLIPPED' if peak >= 32767 else ''}"
            f"  loop match: loudness {loop_match(loudness, first, loop):.2f},"
            f" brightness {loop_match(brightness, first, loop):.2f}")


def main():
    arguments = sys.argv[1:]
    press_start = "--press-start" in arguments
    if press_start:
        arguments.remove("--press-start")

    if arguments[0] == "--one":
        core, rom, path, name, intro, loop = *arguments[1:5], *map(int, arguments[5:7])
        frames = STARTUP_FRAMES + intro + 2 * loop
        record(core, rom, path, CHANNELS[name], frames, press_start)
        print(report(name, path, frames, intro, loop))
        return

    core, rom, vgm, out = arguments
    with open(vgm, "rb") as f:
        header = f.read(0x40)
    total, loop = (struct.unpack_from("<I", header, offset)[0] / VGM_FRAME for offset in (0x18, 0x20))
    intro, loop = round(total - loop), round(loop)
    os.makedirs(out, exist_ok=True)
    print(f"intro {intro / 60:.1f} s, loop {loop / 60:.1f} s")

    # The core keeps global state, so every recording needs a process of its own.
    def run(name):
        command = [sys.executable, __file__, "--one", core, rom, os.path.join(out, f"{name}.wav"), name,
                   str(intro), str(loop), *(["--press-start"] if press_start else [])]
        return subprocess.run(command, check=True, capture_output=True, text=True).stdout.splitlines()[-1]

    with ThreadPoolExecutor(max(1, (os.cpu_count() or 2) - 2)) as pool:
        for line in pool.map(run, CHANNELS):
            print(line, flush=True)


main()
