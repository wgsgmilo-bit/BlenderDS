#!/usr/bin/env python3
"""Makes the BlenderDS start sound: a short four note chime.

The file is 16 bit stereo PCM at 44100 Hz, the format the Home Menu
banner wants. The sound is original, it is not a Nintendo sound.
"""

import math
import struct
import sys

RATE = 44100
SECONDS = 1.5
NOTES = [(523.25, 0.00, 0.55), (659.25, 0.10, 0.55), (783.99, 0.20, 0.70), (1046.5, 0.32, 1.10)]


def build():
    n = int(RATE * SECONDS)
    out = []
    for i in range(n):
        t = i / RATE
        v = 0.0
        for freq, start, length in NOTES:
            if t < start:
                continue
            tt = t - start
            env = math.exp(-3.2 * tt / length) * min(1.0, tt * 120)
            v += math.sin(2 * math.pi * freq * tt) * env * 0.22
            v += math.sin(2 * math.pi * freq * 2 * tt) * env * 0.05
        v *= min(1.0, (n - i) / (RATE * 0.15))
        s = int(max(-1.0, min(1.0, v)) * 30000)
        out.append(struct.pack("<hh", s, s))
    return b"".join(out)


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "banner.wav"
    data = build()
    with open(path, "wb") as f:
        f.write(b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVEfmt ")
        f.write(struct.pack("<IHHIIHH", 16, 1, 2, RATE, RATE * 4, 4, 16))
        f.write(b"data" + struct.pack("<I", len(data)) + data)
    print("wrote", path)


if __name__ == "__main__":
    main()
