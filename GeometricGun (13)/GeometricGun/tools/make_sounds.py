#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Генератор звуков и музыки для игры Geometric Gun.
Все звуки синтезируются с нуля (без внешних файлов и без авторских прав):
волны (синус, квадрат, пила), шум, фильтры и огибающие.
Запуск:  python tools/make_sounds.py   (нужен numpy)
Результат: папка sounds/*.wav (22050 Гц, моно, 16 бит), которая встраивается в игру.
"""
import os
import wave
import numpy as np

SR = 22050
rng = np.random.default_rng(7)
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "sounds")


# ---------------------------------------------------------------- основы
def tt(d):
    return np.arange(int(SR * d)) / SR

def noise(d):
    return rng.uniform(-1.0, 1.0, int(SR * d))

def decay(d, k):
    return np.exp(-tt(d) * k)

def box_lp(x, k):                      # простой фильтр низких частот
    if k <= 1:
        return x
    return np.convolve(x, np.ones(k) / k, mode="same")

def hp(x, k):                          # фильтр высоких частот
    return x - box_lp(x, k)

def osc(kind, ph):
    if kind == "sine":
        return np.sin(2 * np.pi * ph)
    if kind == "square":
        return np.where(np.sin(2 * np.pi * ph) >= 0, 1.0, -1.0)
    if kind == "saw":
        return 2.0 * (ph % 1.0) - 1.0
    if kind == "tri":
        return 2.0 * np.abs(2.0 * (ph % 1.0) - 1.0) - 1.0
    raise ValueError(kind)

def sweep(f0, f1, d, kind="sine"):     # плавный переход частоты (экспоненциальный)
    u = tt(d) / d
    f = f0 * (f1 / f0) ** u
    return osc(kind, np.cumsum(f) / SR)

def sine(f, d):
    return np.sin(2 * np.pi * f * tt(d))

def fit(x, d):                          # привести длину к d секунд
    n = int(SR * d)
    if len(x) >= n:
        return x[:n]
    return np.pad(x, (0, n - len(x)))

def place(buf, x, start, gain=1.0):     # положить звук x в буфер buf с момента start (сек)
    s = int(SR * start)
    e = min(len(buf), s + len(x))
    if e > s:
        buf[s:e] += x[: e - s] * gain

def save(name, x, gain=0.9):
    x = np.asarray(x, dtype=np.float64)
    peak = np.max(np.abs(x))
    if peak > 0:
        x = x / peak * gain
    r = int(SR * 0.006)                 # короткое затухание в конце, чтобы не щёлкало
    if len(x) > r:
        x[-r:] *= np.linspace(1, 0, r)
    data = (np.clip(x, -1, 1) * 32767).astype("<i2")
    path = os.path.join(OUT, name + ".wav")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(data.tobytes())
    print("%-12s %5.2f c  %6.1f KB" % (name, len(x) / SR, os.path.getsize(path) / 1024))


# ---------------------------------------------------------------- звуковые эффекты
def pistol():
    d = 0.16
    body = box_lp(noise(d), 3) * decay(d, 35) * 0.7
    thump = sweep(260, 70, d) * decay(d, 28) * 0.9
    crack = hp(noise(d), 6) * decay(d, 90) * 0.6
    return body + thump + crack

def shotgun():
    d = 0.5
    body = box_lp(noise(d), 5) * decay(d, 8) * 0.9
    thump = sweep(160, 38, d) * decay(d, 10) * 1.1
    crack = hp(noise(d), 8) * decay(d, 60) * 0.7
    return body + thump + crack

def laser():
    d = 0.3
    x = (sweep(2400, 260, d) * 0.7 + sweep(4800, 520, d) * 0.25) * decay(d, 7)
    return x + hp(noise(d), 4) * decay(d, 25) * 0.1

def plasma():
    d = 0.55
    t = tt(d)
    whoomp = sweep(220, 70, d) * decay(d, 6)
    wob = sine(90, d) * (0.6 + 0.4 * np.sin(2 * np.pi * 14 * t)) * decay(d, 5)
    spark = fit(sweep(500, 1800, 0.25), d) * fit(decay(0.25, 12), d) * 0.35
    return whoomp + wob * 0.8 + spark

def explosion():
    d = 1.0
    body = box_lp(noise(d), 14) * decay(d, 3.5) * 1.0
    thump = sweep(110, 28, d) * decay(d, 3.5) * 1.2
    crackle = hp(noise(d), 5) * decay(d, 25) * 0.6
    return body + thump + crackle

def hit():
    d = 0.07
    return sweep(900, 350, d) * decay(d, 45) * 0.8 + hp(noise(d), 3) * decay(d, 60) * 0.3

def shield():
    d = 0.25
    ring = (sine(1500, d) + 0.6 * sine(2260, d) + 0.4 * sine(3050, d)) * decay(d, 16)
    return ring + hp(noise(d), 3) * decay(d, 80) * 0.5

def die():
    d = 0.25
    return sweep(520, 90, d, "square") * decay(d, 11) * 0.5 + box_lp(noise(d), 2) * decay(d, 30) * 0.5

def hurt():
    d = 0.35
    return sweep(200, 60, d) * decay(d, 9) + box_lp(noise(d), 6) * decay(d, 14) * 0.8

def pickup():
    buf = np.zeros(int(SR * 0.4))
    for i, f in enumerate([660, 830, 990, 1320]):
        n = osc("tri", np.cumsum(np.full(int(SR * 0.09), f)) / SR) * decay(0.09, 12)
        place(buf, n, i * 0.065, 0.9)
    return buf

def reload():
    buf = np.zeros(int(SR * 0.5))
    click1 = hp(noise(0.04), 6) * decay(0.04, 120) + sine(900, 0.04) * decay(0.04, 100) * 0.5
    click2 = fit(hp(noise(0.06), 6) * decay(0.06, 90) * 1.2, 0.1) + sweep(300, 120, 0.1) * decay(0.1, 30) * 0.8
    place(buf, click1, 0.0, 0.7)
    place(buf, click2, 0.2, 1.0)
    return buf

def enemy_shot():
    d = 0.12
    return sweep(1000, 480, d, "square") * decay(d, 22) * 0.5

def boss_land():
    d = 1.3
    body = box_lp(noise(d), 20) * decay(d, 3.0) * 0.9
    thump = sweep(80, 24, d) * decay(d, 2.6) * 1.3
    return body + thump + hp(noise(d), 6) * decay(d, 30) * 0.3

def boss_dash():
    d = 0.55
    u = tt(d) / d
    env = np.sin(np.pi * u) ** 2
    return (box_lp(noise(d), 6) * 0.9 + sweep(200, 900, d) * 0.2) * env

def laser_warn():
    d = 1.0
    t = tt(d)
    u = t / d
    return sweep(280, 1500, d) * (0.3 + 0.7 * u ** 2) * (0.8 + 0.2 * np.sin(2 * np.pi * 12 * t))

def laser_fire():
    d = 0.55
    t = tt(d)
    env = np.where(t < 0.25, 1.0, np.exp(-(t - 0.25) * 8))
    return (sweep(1800, 90, d, "saw") * 0.5 + box_lp(noise(d), 3) * 0.4) * env

def boss_ring():
    d = 0.5
    return sweep(240, 55, d) * decay(d, 7) + sweep(500, 1500, d) * decay(d, 10) * 0.3

def boss_roar():
    d = 1.6
    t = tt(d)
    f = 70.0 * (45.0 / 70.0) ** (t / d)
    growl = osc("saw", np.cumsum(f) / SR) * (0.6 + 0.4 * np.where(np.sin(2 * np.pi * 28 * t) > 0, 1.0, -1.0))
    env = np.minimum(1.0, t / 0.15) * np.exp(-t * 1.6)
    return (growl * 0.8 + box_lp(noise(d), 8) * 0.4) * env

def wave_start():
    d = 1.6
    buf = np.zeros(int(SR * d))
    for mult, amp, k in [(1, 1.0, 2.0), (2.01, 0.6, 2.5), (2.76, 0.5, 3.0), (4.1, 0.3, 4.0), (5.4, 0.2, 5.0)]:
        place(buf, sine(196 * mult, d) * decay(d, k), 0, amp)
    return buf

def ui_move():
    d = 0.04
    return sine(900, d) * decay(d, 90) * 0.6

def ui_click():
    d = 0.09
    return sweep(500, 1100, d) * decay(d, 30)

def victory():
    buf = np.zeros(int(SR * 2.2))
    for i, f in enumerate([523.25, 659.25, 783.99, 1046.5, 1318.5]):
        n = (osc("tri", np.cumsum(np.full(int(SR * 0.3), f)) / SR)) * decay(0.3, 6)
        place(buf, n, i * 0.14, 0.8)
    for f in (523.25, 659.25, 783.99, 1046.5):          # финальный аккорд
        place(buf, osc("tri", np.cumsum(np.full(int(SR * 1.4), f)) / SR) * decay(1.4, 2.2), 0.72, 0.35)
    return buf

def gameover():
    buf = np.zeros(int(SR * 2.4))
    for i, f in enumerate([392.0, 349.23, 311.13, 261.63]):
        place(buf, osc("tri", np.cumsum(np.full(int(SR * 0.5), f)) / SR) * decay(0.5, 4), i * 0.3, 0.8)
    place(buf, sine(130.8, 1.4) * decay(1.4, 2.0), 1.1, 0.9)
    return buf


# ---------------------------------------------------------------- музыка
def midi(m):
    return 440.0 * 2 ** ((m - 69) / 12.0)

def synth_note(kind, f, d, attack=0.005, decay_k=4.0, vib=0.0, lp=0):
    n = int(SR * d)
    t = np.arange(n) / SR
    fr = f * (1 + vib * np.sin(2 * np.pi * 5.5 * t)) if vib else np.full(n, f)
    x = osc(kind, np.cumsum(fr) / SR)
    env = np.exp(-t * decay_k)
    a = int(SR * attack)
    if a > 0:
        env[:a] *= np.linspace(0, 1, a)
    r = min(n, int(SR * 0.01))
    env[-r:] *= np.linspace(1, 0, r)
    x = x * env
    return box_lp(x, lp) if lp else x

def kick():
    return sweep(170, 45, 0.22) * decay(0.22, 16)

def snare():
    return box_lp(noise(0.18), 2) * decay(0.18, 20) * 0.7 + sine(190, 0.18) * decay(0.18, 25) * 0.5

def hat(loud=0.5):
    return hp(noise(0.06), 4) * decay(0.06, 70) * loud

def finish_loop(buf, total):
    """Хвост, который вылез за конец, подмешиваем в начало: музыка зацикливается без щелчка."""
    n = int(SR * total)
    loop = buf[:n].copy()
    tail = buf[n:]
    m = min(len(tail), n)
    loop[:m] += tail[:m]
    return np.tanh(loop * 1.1)

def music_game():
    bpm, bars = 124, 16
    step = 60.0 / bpm / 4
    total = bars * 16 * step
    buf = np.zeros(int(SR * total) + SR)
    prog = [(45, [57, 60, 64, 69]), (41, [53, 57, 60, 65]), (48, [60, 64, 67, 72]), (43, [59, 62, 67, 71])]
    arp = [0, 1, 2, 3, 2, 1, 2, 1, 0, 1, 2, 3, 2, 1, 3, 2]
    for bar in range(bars):
        root, tones = prog[bar % 4]
        t0 = bar * 16 * step
        for s in range(0, 16, 2):                                  # бас восьмыми
            f = midi(root + (12 if s in (6, 14) else 0))
            place(buf, synth_note("square", f, step * 1.8, decay_k=6, lp=6), t0 + s * step, 0.30)
        for s in range(16):                                        # арпеджио шестнадцатыми
            place(buf, synth_note("square", midi(tones[arp[s]]), step * 1.5, decay_k=9), t0 + s * step, 0.10)
        for m in tones[:3]:                                        # мягкий фон-аккорд
            place(buf, synth_note("tri", midi(m - 12), step * 16, attack=0.1, decay_k=0.3), t0, 0.07)
        for s in range(16):                                        # ударные
            if s % 4 == 0:
                place(buf, kick(), t0 + s * step, 0.55)
            if s in (4, 12):
                place(buf, snare(), t0 + s * step, 0.35)
            if s % 2 == 0:
                place(buf, hat(0.5 if s % 4 == 2 else 0.3), t0 + s * step, 0.25)
        if bar >= 8 and bar % 2 == 0:                              # во второй половине добавляется мелодия
            for i, deg in enumerate([3, 2, 1, 2, 3, 3, 3, 0]):
                place(buf, synth_note("square", midi(tones[deg] + 12), step * 3.5, decay_k=3, vib=0.01),
                      t0 + i * 2 * step, 0.11)
    return finish_loop(buf, total)

def music_boss():
    bpm, bars = 150, 16
    step = 60.0 / bpm / 4
    total = bars * 16 * step
    buf = np.zeros(int(SR * total) + SR)
    prog = [(38, [62, 65, 69, 74]), (46, [58, 62, 65, 70]), (43, [58, 62, 67, 70]), (45, [57, 61, 64, 69])]
    bass_pat = [1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1]
    arp = [0, 2, 1, 3, 0, 2, 1, 3, 2, 0, 3, 1, 2, 0, 3, 2]
    for bar in range(bars):
        root, tones = prog[bar % 4]
        t0 = bar * 16 * step
        for s in range(16):
            if bass_pat[s]:                                        # бас-насос
                f = midi(root + (12 if s in (3, 7, 11, 15) else 0))
                place(buf, synth_note("saw", f, step * 0.95, decay_k=7, lp=5), t0 + s * step, 0.32)
            place(buf, synth_note("saw", midi(tones[arp[s]]), step * 1.2, decay_k=10, lp=2), t0 + s * step, 0.085)
            if s % 4 == 0:
                place(buf, kick(), t0 + s * step, 0.65)
            if s in (6, 14):
                place(buf, kick(), t0 + s * step, 0.45)
            if s in (4, 12):
                place(buf, snare(), t0 + s * step, 0.45)
            if s % 2 == 0:
                place(buf, hat(0.5), t0 + s * step, 0.25)
        for m in tones[:3]:
            place(buf, synth_note("saw", midi(m - 12), step * 16, attack=0.05, decay_k=0.4, lp=8), t0, 0.05)
        if bar % 2 == 1:                                           # тревожная мелодия
            for i, deg in enumerate([3, 3, 2, 3, 0, 1, 2, 3]):
                place(buf, synth_note("square", midi(tones[deg] + 12), step * 1.8, decay_k=4, vib=0.015),
                      t0 + i * 2 * step, 0.10)
    return finish_loop(buf, total)

def music_menu():
    bpm, bars = 84, 8
    step = 60.0 / bpm / 4
    total = bars * 16 * step
    buf = np.zeros(int(SR * total) + SR)
    prog = [(45, [57, 60, 64, 69]), (41, [53, 57, 60, 65]), (48, [60, 64, 67, 72]), (43, [59, 62, 67, 71])]
    arp = [0, 2, 1, 3, 2, 1, 3, 2]
    for bar in range(bars):
        root, tones = prog[(bar // 2) % 4]
        t0 = bar * 16 * step
        for m in tones[:3]:                                        # мягкий пэд
            place(buf, synth_note("tri", midi(m - 12), step * 16, attack=0.35, decay_k=0.5), t0, 0.12)
        place(buf, synth_note("sine", midi(root - 12), step * 16, attack=0.05, decay_k=0.6), t0, 0.28)
        for i in range(8):                                         # колокольчики
            place(buf, synth_note("sine", midi(tones[arp[i]] + 12), step * 6, decay_k=2.2), t0 + i * 2 * step, 0.13)
    return finish_loop(buf, total)


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    sfx = {
        "pistol": pistol, "shotgun": shotgun, "laser": laser, "plasma": plasma,
        "explosion": explosion, "hit": hit, "shield": shield, "die": die, "hurt": hurt,
        "pickup": pickup, "reload": reload, "enemy_shot": enemy_shot,
        "boss_land": boss_land, "boss_dash": boss_dash, "laser_warn": laser_warn,
        "laser_fire": laser_fire, "boss_ring": boss_ring, "boss_roar": boss_roar,
        "wave_start": wave_start, "ui_move": ui_move, "ui_click": ui_click,
        "victory": victory, "gameover": gameover,
    }
    for name, fn in sfx.items():
        save(name, fn(), 0.85)
    save("music_menu", music_menu(), 0.8)
    save("music_game", music_game(), 0.8)
    save("music_boss", music_boss(), 0.8)
