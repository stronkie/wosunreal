#!/usr/bin/env python3
"""Alive System sounds: ambience loops (birds, wind, night crickets, water, cave drips, room, snow wind),
bird calls and footsteps (grass, stone, wood, snow). Made from scratch (synthesis), no samples of others.
Writes Content/StronkieData/Sfx/*.wav (22.05 kHz mono 16-bit, loops are seamless).
Created By Mark Stronks, Stronkie Soft (c) 2026
"""
import os, wave
import numpy as np
from scipy.signal import butter, lfilter

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'Content', 'StronkieData', 'Sfx')
R = 22050
rng = np.random.default_rng(2026)


def bp(x, lo, hi, order=2):
    b, a = butter(order, [lo / (R / 2), hi / (R / 2)], 'band'); return lfilter(b, a, x)
def lp(x, f, order=2):
    b, a = butter(order, f / (R / 2), 'low'); return lfilter(b, a, x)
def hp(x, f, order=2):
    b, a = butter(order, f / (R / 2), 'high'); return lfilter(b, a, x)
def noise(sec): return rng.standard_normal(int(R * sec))
def smooth(sec, rate):
    """slow random curve 0..1"""
    n = int(R * sec); k = max(2, int(sec * rate) + 2)
    pts = rng.random(k); x = np.linspace(0, k - 1, n)
    return np.interp(x, np.arange(k), pts)


def loop(x, fade=1.5):
    """make a seamless loop: crossfade the tail into the head"""
    f = int(R * fade); head, tail = x[:f], x[-f:]
    w = np.linspace(0, 1, f)
    y = x[:-f].copy(); y[:f] = head * w + tail * (1 - w)
    return y


def save(name, x, peak=0.8):
    x = np.asarray(x, dtype=np.float64)
    m = np.max(np.abs(x)) or 1.0
    x = np.clip(x / m * peak, -1, 1)
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(R)
        w.writeframes((x * 32767).astype('<i2').tobytes())
    print(f'{name:16s} {len(x) / R:5.1f}s')


def chirp(f0, f1, sec, vib=0.0, harm=0.25):
    n = int(R * sec); tt = np.arange(n) / R
    f = np.geomspace(f0, f1, n) * (1 + vib * np.sin(2 * np.pi * 28 * tt))
    ph = 2 * np.pi * np.cumsum(f) / R
    e = np.sin(np.pi * np.arange(n) / n) ** 1.5
    return (np.sin(ph) + harm * np.sin(2 * ph)) * e


def bird_call(kind):
    if kind == 0:   # two-note whistle
        return np.concatenate([chirp(2600, 3300, 0.12), np.zeros(int(R * 0.06)), chirp(3300, 2500, 0.16)])
    if kind == 1:   # trill
        parts = []
        for i in range(rng.integers(5, 9)):
            parts += [chirp(4200 + 200 * (i % 2), 3800, 0.045, harm=0.1), np.zeros(int(R * 0.025))]
        return np.concatenate(parts)
    if kind == 2:   # rising song
        return np.concatenate([chirp(1800, 2400, 0.1), chirp(2400, 3600, 0.14, vib=0.03), chirp(3600, 3000, 0.12)])
    return np.concatenate([chirp(5000, 4000, 0.06), np.zeros(int(R * 0.04)), chirp(5000, 4000, 0.06), np.zeros(int(R * 0.04)), chirp(5200, 3600, 0.09)])


def place(dst, src, at, gain):
    i = int(at * R); j = min(len(dst), i + len(src)); dst[i:j] += src[:j - i] * gain


os.makedirs(OUT, exist_ok=True)

# ------------------------------------------------ wind (soft, outdoor)
sec = 24
w = lp(noise(sec + 1.5), 500) * (0.35 + 0.65 * smooth(sec + 1.5, 0.25)) + 0.25 * bp(noise(sec + 1.5), 600, 1400) * smooth(sec + 1.5, 0.4)
save('amb_wind', loop(w), 0.55)

# ------------------------------------------------ birds (day): soft air + calls
sec = 30
b = 0.12 * lp(noise(sec + 1.5), 300)
for k in range(26):
    call = bird_call(int(rng.integers(0, 4))) * rng.uniform(0.25, 1.0)
    call = call * (0.6 if rng.random() < 0.5 else 1.0)
    place(b, call, rng.uniform(0.2, sec - 1.5), rng.uniform(0.25, 0.9))
save('amb_birds', loop(b), 0.6)

# ------------------------------------------------ night: crickets + very soft air
sec = 20
n = 0.08 * lp(noise(sec + 1.5), 250)
tt = np.arange(len(n)) / R
for c in range(5):
    f = rng.uniform(3900, 5200); rate = rng.uniform(2.2, 3.4); duty = rng.uniform(0.25, 0.4)
    gate = ((tt * rate + rng.random()) % 1.0) < duty
    am = 0.5 + 0.5 * np.sign(np.sin(2 * np.pi * rng.uniform(26, 34) * tt))
    n += rng.uniform(0.15, 0.4) * np.sin(2 * np.pi * f * tt) * gate * am * smooth(sec + 1.5, 0.15)
save('amb_night', loop(lp(n, 7000)), 0.5)

# ------------------------------------------------ water: fountain / well trickle
sec = 14
wa = bp(noise(sec + 1.5), 700, 4200) * (0.5 + 0.5 * smooth(sec + 1.5, 3))
for k in range(160):
    f = rng.uniform(700, 2200); d = rng.uniform(0.015, 0.05)
    blip = chirp(f, f * 1.6, d, harm=0)
    place(wa, blip, rng.uniform(0, sec + 1.4), rng.uniform(0.1, 0.5))
save('amb_water', loop(wa), 0.5)

# ------------------------------------------------ cave: low air + drips with echo
sec = 22
cv = 0.25 * lp(noise(sec + 1.5), 160)
for k in range(18):
    f = rng.uniform(900, 1700); at = rng.uniform(0, sec)
    d = chirp(f, f * 1.5, 0.05, harm=0) * 0.9
    for e, g in ((0, 1.0), (0.11, 0.35), (0.23, 0.15)):
        if at + e < sec: place(cv, d, at + e, g)
save('amb_cave', loop(cv), 0.55)

# ------------------------------------------------ room: quiet indoor air (a little warm hum)
sec = 12
rt = np.arange(int(R * (sec + 1.5))) / R
rm = 0.4 * lp(noise(sec + 1.5), 220) + 0.05 * np.sin(2 * np.pi * 55 * rt)
save('amb_room', loop(rm), 0.3)

# ------------------------------------------------ snow wind (mountains): stronger, howling
sec = 24
sw = lp(noise(sec + 1.5), 700) * (0.4 + 0.6 * smooth(sec + 1.5, 0.3))
howl = np.zeros_like(sw)
f = 300 + 250 * smooth(sec + 1.5, 0.3); ph = 2 * np.pi * np.cumsum(f) / R
howl = np.sin(ph) * smooth(sec + 1.5, 0.2) ** 2
sw += 0.25 * bp(noise(sec + 1.5), 250, 900) * smooth(sec + 1.5, 0.5) + 0.12 * howl
save('amb_snow', loop(sw), 0.6)

# ------------------------------------------------ one-shot bird calls (for flocks flying past)
for i in range(3):
    save(f'bird_call{i + 1}', bird_call(i), 0.7)
save('bird_flap', bp(noise(0.5), 200, 1500) * np.abs(np.sin(np.linspace(0, 6 * np.pi, int(R * 0.5)))) * np.linspace(1, 0.2, int(R * 0.5)), 0.5)

# ------------------------------------------------ footsteps
def step(kind, i):
    sec = 0.22; n = int(R * sec); e = np.exp(-np.arange(n) / R * {'grass': 28, 'stone': 45, 'wood': 30, 'snow': 18}[kind])
    x = noise(sec)
    if kind == 'grass': s = bp(x, 1500, 6000) * e + 0.4 * lp(x, 300) * e
    elif kind == 'stone': s = bp(x, 400, 3000) * e + 0.6 * lp(x, 200) * e ** 2
    elif kind == 'wood':
        tt = np.arange(n) / R
        s = (0.6 * np.sin(2 * np.pi * rng.uniform(160, 200) * tt) + bp(x, 300, 1800)) * e
    else:   # snow crunch
        s = bp(x, 800, 5000) * e * (0.6 + 0.4 * (rng.random(n) < 0.25))
    return s * rng.uniform(0.8, 1.0)
for kind in ('grass', 'stone', 'wood', 'snow'):
    for i in range(3):
        save(f'step_{kind}{i + 1}', step(kind, i), 0.55)
