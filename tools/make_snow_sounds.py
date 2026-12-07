import math
import random
import struct
import sys
import wave

RATE = 44100


def write(path, samples):
    with wave.open(path, "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(RATE)
        out.writeframes(b"".join(struct.pack("<h", int(max(-1.0, min(1.0, s)) * 32767)) for s in samples))


def lowpass(samples, amount):
    out, last = [], 0.0
    for s in samples:
        last += amount * (s - last)
        out.append(last)
    return out


def slide_hiss(seconds=1.0):
    n = int(seconds * RATE)
    noise = lowpass([random.uniform(-1, 1) for _ in range(n)], 0.25)
    fade = int(0.05 * RATE)
    return [noise[i] * 0.35 * min(1.0, i / fade, (n - i) / fade) for i in range(n)]


def snow_step(seed):
    random.seed(seed)
    n = int(0.18 * RATE)
    noise = lowpass([random.uniform(-1, 1) for _ in range(n)], 0.12 + seed * 0.03)
    return [noise[i] * 0.9 * math.exp(-i / (0.045 * RATE)) * min(1.0, i / 80.0) for i in range(n)]


def main():
    world, player = sys.argv[1], sys.argv[2]
    random.seed(1)
    write(f"{world}/ice_slide.wav", slide_hiss())
    for i in range(1, 5):
        write(f"{player}/step_ice_{i}.wav", snow_step(i))


if __name__ == "__main__":
    main()
