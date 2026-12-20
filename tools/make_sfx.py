import math
import random
import struct
import wave
from pathlib import Path

RATE = 44100
OUT = Path("assets/audio")
OUT.mkdir(parents=True, exist_ok=True)


def write_wav(path: Path, samples: list[float], peak_db: float = -3.0) -> None:
    if not samples:
        return
    mean = sum(samples) / len(samples)
    centered = [s - mean for s in samples]
    mx = max(abs(s) for s in centered) or 1.0
    target = 10.0 ** (peak_db / 20.0)
    scale = target / mx
    pcm = bytearray()
    for s in centered:
        v = max(-1.0, min(1.0, s * scale))
        pcm += struct.pack("<h", int(round(v * 32767.0)))
    with wave.open(str(path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(RATE)
        wf.writeframes(pcm)


def make_coin_pickup() -> None:
    dur = 0.44
    n = int(RATE * dur)
    buf = [0.0] * n
    rng = random.Random(42)

    def add_coin_strike(start_s: float, f0: float, amp: float, decay: float) -> None:
        i0 = int(start_s * RATE)
        partials = [
            (1.0, 1.00, decay),
            (2.0, 0.36, decay * 1.4),
            (2.756, 0.24, decay * 2.1),
            (4.06, 0.11, decay * 2.8),
        ]
        for i in range(i0, n):
            t = (i - i0) / RATE
            attack = min(1.0, t / 0.0025)
            val = 0.0
            for ratio, pamp, pdec in partials:
                env = math.exp(-pdec * t)
                val += pamp * env * math.sin(2.0 * math.pi * f0 * ratio * t)
            if t < 0.008:
                clink = (rng.random() * 2.0 - 1.0) * math.exp(-420.0 * t) * 0.22
                val += clink
            buf[i] += amp * attack * val

    add_coin_strike(0.000, 1318.5, 0.72, 16.0)
    add_coin_strike(0.064, 1975.5, 1.00, 10.5)
    add_coin_strike(0.072, 2637.0, 0.28, 14.0)

    out = list(buf)
    for delay_ms, gain in ((72, 0.15), (148, 0.06)):
        d = int(RATE * delay_ms / 1000.0)
        for i in range(d, n):
            out[i] += buf[i - d] * gain

    fade_n = int(RATE * 0.025)
    for i in range(fade_n):
        out[n - 1 - i] *= i / fade_n

    write_wav(OUT / "coin_pickup.wav", out, peak_db=-4.0)


if __name__ == "__main__":
    make_coin_pickup()
    print("SFX generated cleanly.")
