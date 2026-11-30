import math
import struct
import sys
import wave

RATE = 44100
NOTES = [1318.5, 1661.2, 1975.5, 2637.0]
NOTE_GAP = 0.055
NOTE_LENGTH = 0.45
VOLUME = 0.32


def sample(t):
    value = 0.0
    for i, freq in enumerate(NOTES):
        start = i * NOTE_GAP
        if t < start:
            continue
        local = t - start
        envelope = math.exp(-local * 7.0) * min(1.0, local * 400.0)
        value += envelope * (math.sin(2 * math.pi * freq * local) + 0.3 * math.sin(4 * math.pi * freq * local))
    return value * VOLUME / len(NOTES) * 2.0


def main():
    length = NOTE_GAP * len(NOTES) + NOTE_LENGTH
    frames = b"".join(struct.pack("<h", int(max(-1.0, min(1.0, sample(n / RATE))) * 32767))
                      for n in range(int(length * RATE)))
    with wave.open(sys.argv[1], "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(RATE)
        out.writeframes(frames)


if __name__ == "__main__":
    main()
