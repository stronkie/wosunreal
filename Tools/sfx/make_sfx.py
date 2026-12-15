#!/usr/bin/env python3
"""The kit's standard sound effects (menu, coin, jump, medal), made from scratch.
Writes Content/StronkieData/Sfx/*.wav (44.1 kHz, 16-bit). Our own sounds, no samples of others.
Created By Mark Stronks, Stronkie Soft (c) 2026
"""
import os, wave
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'Content', 'StronkieData', 'Sfx')
R = 44100
rng = np.random.default_rng(7)


def t(sec): return np.arange(int(R * sec)) / R


def env(n, a=0.004, d=0.2, curve=4.0):
    x = np.arange(n) / R
    e = np.minimum(1, x / max(a, 1e-4)) * np.exp(-curve * np.maximum(0, x - a) / max(d, 1e-4))
    return e


def bell(f, sec, d=0.25, partials=((1, 1), (2.76, 0.35), (5.4, 0.15), (8.93, 0.06))):
    x = t(sec); s = np.zeros_like(x)
    for m, a in partials:
        s += a * np.sin(2 * np.pi * f * m * x) * np.exp(-x * (4 + m) / (d * 6))
    return s * env(len(x), 0.002, d)


def brass(f, sec, a=0.03):
    x = t(sec); s = np.zeros_like(x)
    for k in range(1, 12):
        s += np.sin(2 * np.pi * f * k * x + 0.2 * k) / k * (0.85 ** k)
    vib = 1 + 0.004 * np.sin(2 * np.pi * 5.5 * x)
    s = np.interp(np.cumsum(vib) - 1, np.arange(len(s)), s)
    e = np.minimum(1, x / a) * np.where(x > sec - 0.08, np.maximum(0, (sec - x) / 0.08), 1)
    return s * e


def lowpass(s, cut):
    a = np.exp(-2 * np.pi * cut / R); y = np.zeros_like(s); p = 0.0
    for i, v in enumerate(s):
        p = (1 - a) * v + a * p; y[i] = p
    return y


def reverb(s, wet=0.22, room=0.78):
    out = np.concatenate([s, np.zeros(int(R * 0.6))])
    acc = np.zeros_like(out)
    for dl in (1557, 1617, 1491, 1422):
        buf = np.zeros_like(out)
        for i in range(dl, len(out)):
            buf[i] = out[i - dl] + room * buf[i - dl]
        acc += buf
    acc = lowpass(acc / 4, 5000)
    return out + wet * acc


def mix(*parts):
    n = max(len(p[1]) + int(p[0] * R) for p in parts)
    o = np.zeros(n)
    for start, s in parts:
        i = int(start * R); o[i:i + len(s)] += s
    return o


def save(name, s, peak=0.7):
    s = s / (np.max(np.abs(s)) + 1e-9) * peak
    fade = min(len(s), 400); s[-fade:] *= np.linspace(1, 0, fade)
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(R)
        w.writeframes((s * 32767).astype('<i2').tobytes())


os.makedirs(OUT, exist_ok=True)
# menu move: a soft wooden tick with a little pitch
x = t(0.07)
click = lowpass(rng.standard_normal(len(x)), 3000) * env(len(x), 0.0005, 0.012, 6)
save('menu_move', click * 0.6 + bell(1760, 0.07, 0.03) * 0.5, 0.45)
# menu select: two bright bells up
save('menu_select', reverb(mix((0, bell(1318.5, 0.35, 0.18)), (0.06, bell(1975.5, 0.45, 0.25))), 0.18), 0.6)
# menu back: two softer bells down
save('menu_back', reverb(mix((0, bell(1567.98, 0.25, 0.12)), (0.06, bell(1046.5, 0.35, 0.18)))), 0.5)
# coin: classic two-step coin, with bell partials and shimmer
c1 = bell(987.77, 0.09, 0.05, ((1, 1), (2, 0.3), (3, 0.15)))
c2 = bell(1318.5, 0.55, 0.32, ((1, 1), (2, 0.35), (3, 0.2), (4.2, 0.08)))
save('coin', reverb(mix((0, c1), (0.075, c2)), 0.2), 0.6)
# jump: a soft whoosh with a rising tone
x = t(0.22)
f = 260 + 380 * (x / x[-1]) ** 0.7
tone = np.sin(2 * np.pi * np.cumsum(f) / R) * env(len(x), 0.005, 0.09, 3)
air = lowpass(rng.standard_normal(len(x)), 1800) * env(len(x), 0.02, 0.08, 3) * 0.6
save('jump', tone * 0.7 + air, 0.42)
# medal: a little brass fanfare with bells on top
notes = [(0.0, 523.25, 0.16), (0.15, 659.25, 0.16), (0.3, 783.99, 0.16), (0.45, 1046.5, 0.7)]
fan = mix(*[(s0, brass(f0, d) * (1.0 if i < 3 else 1.2)) for i, (s0, f0, d) in enumerate(notes)],
          *[(s0, brass(f0 / 2, d) * 0.5) for (s0, f0, d) in notes],
          (0.45, bell(2093, 0.9, 0.5) * 0.8), (0.55, bell(2637, 0.8, 0.45) * 0.5))
save('medal', reverb(fan, 0.25), 0.7)
print('ok', sorted(os.listdir(OUT)))
