import math
import random
import struct
import wave
from pathlib import Path

RATE = 44100
OUT = Path(__file__).resolve().parent.parent / "assets/audio"
OUT.mkdir(parents=True, exist_ok=True)


def write_wav(path: Path, samples: list[float], peak_db: float = -3.0) -> None:
    if not samples:
        return
    mean = sum(samples) / len(samples)
    centered = [s - mean for s in samples]
    mx = max(abs(s) for s in centered) or 1.0
    target = 10.0 ** (peak_db / 20.0)
    scale = target / mx
    fade_n = min(len(centered) // 8, int(RATE * 0.03))
    for idx in range(fade_n):
        centered[len(centered) - 1 - idx] *= idx / max(1, fade_n)
    pcm = bytearray()
    for sample in centered:
        clamped = max(-1.0, min(1.0, sample * scale))
        pcm += struct.pack("<h", int(round(clamped * 32767.0)))
    with wave.open(str(path), "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(RATE)
        wf.writeframes(pcm)


def lowpass(buf: list[float], cutoff_hz: float) -> list[float]:
    rc = 1.0 / (2.0 * math.pi * cutoff_hz)
    dt = 1.0 / RATE
    alpha = dt / (rc + dt)
    out = [0.0] * len(buf)
    acc = 0.0
    for idx, val in enumerate(buf):
        acc += alpha * (val - acc)
        out[idx] = acc
    return out


def add_reverb(buf: list[float], taps: list[tuple[int, float]]) -> list[float]:
    out = list(buf)
    n = len(buf)
    for delay_ms, gain in taps:
        d = int(RATE * delay_ms / 1000.0)
        for idx in range(d, n):
            out[idx] += buf[idx - d] * gain
    return out


def add_metal_ring(buf: list[float], start_s: float, base_hz: float, amp: float, decay: float) -> None:
    i0 = int(start_s * RATE)
    n = len(buf)
    ratios = ((1.0, 1.0, 1.0), (1.47, 0.55, 1.35), (2.19, 0.34, 1.9), (3.11, 0.18, 2.5))
    for idx in range(i0, n):
        t = (idx - i0) / RATE
        env_a = min(1.0, t / 0.004)
        val = 0.0
        for ratio, part_amp, dec_mul in ratios:
            val += part_amp * math.exp(-decay * dec_mul * t) * math.sin(2.0 * math.pi * base_hz * ratio * t)
        buf[idx] += amp * env_a * val


def add_sub_thump(buf: list[float], start_s: float, f_hi: float, f_lo: float, amp: float, decay: float) -> None:
    i0 = int(start_s * RATE)
    n = len(buf)
    phase = 0.0
    for idx in range(i0, n):
        t = (idx - i0) / RATE
        freq = f_lo + (f_hi - f_lo) * math.exp(-18.0 * t)
        phase += 2.0 * math.pi * freq / RATE
        env = min(1.0, t / 0.005) * math.exp(-decay * t)
        buf[idx] += amp * env * math.sin(phase)


def make_stomps() -> None:
    for variant, (seed, f_hi, f_lo, dur) in enumerate(((11, 96.0, 42.0, 0.46), (22, 88.0, 39.0, 0.48), (33, 102.0, 46.0, 0.44)), start=1):
        rng = random.Random(seed)
        n = int(RATE * dur)
        buf = [0.0] * n
        add_sub_thump(buf, 0.0, f_hi, f_lo, 1.0, 7.2)
        grit = [(rng.random() * 2.0 - 1.0) * math.exp(-26.0 * (i / RATE)) for i in range(n)]
        grit_lp = lowpass(grit, 1600.0)
        for i in range(n):
            buf[i] += grit_lp[i] * 0.48
        add_metal_ring(buf, 0.015, 520.0 + variant * 35.0, 0.14, 14.0)
        add_metal_ring(buf, 0.048, 790.0 - variant * 25.0, 0.09, 17.0)
        buf = add_reverb(buf, [(68, 0.22), (145, 0.10), (235, 0.05)])
        write_wav(OUT / f"boss_carno_stomp_0{variant}.wav", buf, peak_db=-2.5)


def make_blade_drags() -> None:
    for variant, (seed, dur) in enumerate(((41, 0.42), (52, 0.46)), start=1):
        rng = random.Random(seed)
        n = int(RATE * dur)
        raw = [rng.random() * 2.0 - 1.0 for _ in range(n)]
        lp = lowpass(raw, 3400.0)
        buf = [0.0] * n
        for i in range(n):
            t = i / RATE
            env = math.sin(math.pi * min(1.0, t / dur)) ** 0.7
            scrape = (raw[i] - lp[i] * 0.4) * env * 0.38
            chatter = math.sin(2.0 * math.pi * (920.0 + 180.0 * math.sin(28.0 * t)) * t) * env * 0.16
            buf[i] = scrape + chatter
        add_metal_ring(buf, 0.04, 1180.0 + variant * 90.0, 0.22, 11.0)
        add_metal_ring(buf, 0.19, 1520.0 - variant * 70.0, 0.16, 14.0)
        buf = add_reverb(buf, [(54, 0.18), (118, 0.08)])
        write_wav(OUT / f"boss_carno_blade_drag_0{variant}.wav", buf, peak_db=-4.5)


def make_wake() -> None:
    rng = random.Random(101)
    dur = 1.45
    n = int(RATE * dur)
    buf = [0.0] * n
    for crack_t in (0.04, 0.16, 0.28, 0.37):
        i0 = int(crack_t * RATE)
        for k in range(min(int(RATE * 0.08), n - i0)):
            t = k / RATE
            buf[i0 + k] += (rng.random() * 2.0 - 1.0) * math.exp(-55.0 * t) * 0.55
    for idx in range(int(0.25 * RATE), n):
        t = (idx - int(0.25 * RATE)) / RATE
        hiss_env = min(1.0, t / 0.18) * math.exp(-2.6 * t)
        buf[idx] += (rng.random() * 2.0 - 1.0) * hiss_env * 0.28
    for s_idx, sw_t in enumerate((0.52, 0.60, 0.67, 0.75, 0.84)):
        add_metal_ring(buf, sw_t, 640.0 + s_idx * 115.0, 0.22, 9.5)
    add_sub_thump(buf, 0.88, 120.0, 44.0, 0.95, 3.2)
    add_sub_thump(buf, 1.12, 95.0, 38.0, 0.85, 6.5)
    buf = add_reverb(buf, [(85, 0.26), (185, 0.14), (310, 0.07)])
    write_wav(OUT / "boss_carno_wake.wav", buf, peak_db=-3.0)


def make_charge() -> None:
    rng = random.Random(202)
    dur = 0.85
    n = int(RATE * dur)
    buf = [0.0] * n
    for i in range(n):
        t = i / RATE
        env = min(1.0, t / 0.12) * math.exp(-2.1 * t)
        growl = math.sin(2.0 * math.pi * (68.0 + 48.0 * t) * t) * 0.45
        rush = (rng.random() * 2.0 - 1.0) * 0.35
        buf[i] = (growl + rush) * env
    add_sub_thump(buf, 0.10, 110.0, 48.0, 0.8, 8.0)
    add_sub_thump(buf, 0.34, 105.0, 45.0, 0.85, 8.0)
    add_sub_thump(buf, 0.56, 130.0, 42.0, 0.95, 6.0)
    add_metal_ring(buf, 0.06, 860.0, 0.18, 10.0)
    buf = add_reverb(buf, [(64, 0.20), (140, 0.09)])
    write_wav(OUT / "boss_carno_charge.wav", buf, peak_db=-2.5)


def make_bite() -> None:
    rng_t = random.Random(301)
    n_t = int(RATE * 0.36)
    tele = [0.0] * n_t
    for i in range(n_t):
        t = i / RATE
        env = (t / 0.36) ** 1.3
        tele[i] = (math.sin(2.0 * math.pi * (140.0 + 260.0 * t) * t) * 0.28 + (rng_t.random() * 2.0 - 1.0) * 0.22) * env
    add_metal_ring(tele, 0.05, 980.0, 0.20, 12.0)
    write_wav(OUT / "boss_carno_bite_telegraph.wav", tele, peak_db=-4.0)

    rng_s = random.Random(302)
    n_s = int(RATE * 0.38)
    snap = [0.0] * n_s
    add_sub_thump(snap, 0.0, 145.0, 52.0, 0.95, 11.0)
    for i in range(n_s):
        t = i / RATE
        snap[i] += (rng_s.random() * 2.0 - 1.0) * math.exp(-42.0 * t) * 0.85
    add_metal_ring(snap, 0.005, 1420.0, 0.35, 18.0)
    snap = add_reverb(snap, [(52, 0.18), (115, 0.08)])
    write_wav(OUT / "boss_carno_bite_snap.wav", snap, peak_db=-2.5)


def make_tail_cleave() -> None:
    rng_t = random.Random(401)
    n_t = int(RATE * 0.44)
    tele = [0.0] * n_t
    for i in range(n_t):
        t = i / RATE
        env = (t / 0.44) ** 1.1
        tele[i] = (math.sin(2.0 * math.pi * (380.0 + 480.0 * t) * t) * 0.26 + (rng_t.random() * 2.0 - 1.0) * 0.24) * env
    add_metal_ring(tele, 0.08, 1240.0, 0.22, 8.0)
    write_wav(OUT / "boss_carno_tail_telegraph.wav", tele, peak_db=-4.0)

    rng_c = random.Random(402)
    n_c = int(RATE * 0.95)
    cleave = [0.0] * n_c
    for i in range(int(0.14 * RATE)):
        t = i / RATE
        cleave[i] += (rng_c.random() * 2.0 - 1.0) * (t / 0.14) * 0.45
    add_sub_thump(cleave, 0.12, 130.0, 34.0, 1.0, 4.4)
    for i in range(int(0.12 * RATE), n_c):
        t = (i - int(0.12 * RATE)) / RATE
        cleave[i] += (rng_c.random() * 2.0 - 1.0) * math.exp(-7.5 * t) * 0.50
    add_metal_ring(cleave, 0.12, 580.0, 0.36, 5.5)
    add_metal_ring(cleave, 0.13, 1190.0, 0.24, 7.5)
    cleave = add_reverb(cleave, [(78, 0.25), (170, 0.13), (290, 0.06)])
    write_wav(OUT / "boss_carno_tail_cleave.wav", cleave, peak_db=-2.0)


def make_roar() -> None:
    rng = random.Random(501)
    dur = 1.85
    n = int(RATE * dur)
    buf = [0.0] * n
    noise = [rng.random() * 2.0 - 1.0 for _ in range(n)]
    low_noise = lowpass(noise, 480.0)
    for i in range(n):
        t = i / RATE
        env = min(1.0, t / 0.18) * math.exp(-1.15 * max(0.0, t - 0.35))
        rumble = math.sin(2.0 * math.pi * (62.0 + 34.0 * math.exp(-1.5 * t)) * t) * 0.55
        pipe = math.sin(2.0 * math.pi * (195.0 + 18.0 * math.sin(14.0 * t)) * t) * 0.25
        vent = (noise[i] * 0.26 + low_noise[i] * 0.52)
        buf[i] = (rumble + pipe + vent) * env
    for s_idx, f0 in enumerate((480.0, 610.0, 745.0, 890.0)):
        add_metal_ring(buf, 0.16 + s_idx * 0.05, f0, 0.16, 3.2)
    buf = add_reverb(buf, [(95, 0.28), (210, 0.16), (350, 0.09)])
    write_wav(OUT / "boss_carno_roar.wav", buf, peak_db=-2.5)


def make_hit_stagger_death_tamed() -> None:
    rng = random.Random(601)
    n_h = int(RATE * 0.26)
    hit = [0.0] * n_h
    add_sub_thump(hit, 0.0, 140.0, 62.0, 0.75, 16.0)
    for i in range(n_h):
        t = i / RATE
        hit[i] += (rng.random() * 2.0 - 1.0) * math.exp(-36.0 * t) * 0.62
    add_metal_ring(hit, 0.004, 1680.0, 0.30, 22.0)
    write_wav(OUT / "boss_carno_hit.wav", hit, peak_db=-3.5)

    n_st = int(RATE * 0.68)
    stag = [0.0] * n_st
    add_sub_thump(stag, 0.0, 115.0, 46.0, 0.85, 6.5)
    for k, mt in enumerate((0.03, 0.11, 0.21, 0.33)):
        add_metal_ring(stag, mt, 560.0 + k * 140.0, 0.24, 10.0)
    for i in range(n_st):
        t = i / RATE
        stag[i] += (rng.random() * 2.0 - 1.0) * math.exp(-6.0 * t) * 0.36
    stag = add_reverb(stag, [(72, 0.22), (160, 0.10)])
    write_wav(OUT / "boss_carno_stagger.wav", stag, peak_db=-3.0)

    n_d = int(RATE * 2.20)
    death = [0.0] * n_d
    add_sub_thump(death, 0.14, 160.0, 42.0, 0.90, 4.0)
    add_sub_thump(death, 0.54, 120.0, 36.0, 0.95, 5.2)
    add_sub_thump(death, 0.78, 108.0, 32.0, 1.00, 3.6)
    for s_idx, sw_t in enumerate((1.02, 1.16, 1.29, 1.44, 1.62)):
        add_metal_ring(death, sw_t, 520.0 + s_idx * 175.0, 0.28, 6.5)
    for i in range(n_d):
        t = i / RATE
        hiss = math.exp(-1.4 * max(0.0, t - 0.2)) * (0.34 if t > 0.14 else 0.10)
        death[i] += (rng.random() * 2.0 - 1.0) * hiss
    death = add_reverb(death, [(95, 0.28), (220, 0.16), (380, 0.08)])
    write_wav(OUT / "boss_carno_death.wav", death, peak_db=-2.0)

    n_tm = int(RATE * 1.15)
    tamed = [0.0] * n_tm
    for i in range(n_tm):
        t = i / RATE
        env = min(1.0, t / 0.14) * math.exp(-1.9 * max(0.0, t - 0.30))
        whoosh = (rng.random() * 2.0 - 1.0) * 0.42
        ghost = math.sin(2.0 * math.pi * (82.0 + 25.0 * math.sin(8.0 * t)) * t) * 0.45
        tamed[i] = (whoosh + ghost) * env
    add_metal_ring(tamed, 0.04, 780.0, 0.26, 4.2)
    add_metal_ring(tamed, 0.18, 1170.0, 0.18, 5.5)
    tamed = add_reverb(tamed, [(88, 0.26), (195, 0.14), (320, 0.07)])
    write_wav(OUT / "boss_carno_tamed_charge.wav", tamed, peak_db=-2.5)


def main() -> None:
    make_stomps()
    make_blade_drags()
    make_wake()
    make_charge()
    make_bite()
    make_tail_cleave()
    make_roar()
    make_hit_stagger_death_tamed()
    print("Generated Carnotaurus boss SFX.")


if __name__ == "__main__":
    main()
