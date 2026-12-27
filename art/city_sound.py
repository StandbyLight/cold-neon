#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Standby Light
"""the city's own sound: assets/city.wav, car.wav and train.wav out of three recordings, all CC0 1.0, from Freesound's own MP3s of them (8 kHz, one channel)

  https://freesound.org/s/369891/  SpliceSound: a rooftop in Bushwick, Brooklyn, at night, with the M train        its calm (655 s), and the train (529 to 545 s)
  https://freesound.org/s/590763/  LeoGuimaray99: a city at night, from a window                                  what is above 500 Hz of it lies over Brooklyn's calm (174 s)
  https://freesound.org/s/44616/   markystar: an intersection in Shin-Nakano, Tokyo, at 11 PM                      one car (94 to 103 s)

  for each: ffmpeg -i X.mp3 -ac 2 -ar 16000 -f s16le X.raw;  python3 -I art/city_sound.py brooklyn.raw window.raw tokyo.raw
city.wav is a loop of 14 seconds without a seam. The firmware goes on from another place in it every few seconds, so there must be nothing in it that can be recognized: what stands out (a voice, a horn, a door) is
brought down to the noise around it. The car and the train come and go by themselves in their files, and are played once in a while (src/snd.c).
   python3 art/city_sound.py --check      what stands out of the loops as they are, in dB; test: under 5
"""
import sys, wave, numpy as np
from scipy.signal import butter, sosfiltfilt, resample_poly, stft, istft
from scipy.ndimage import uniform_filter
r = 8000


def out_(x):
    """how far each spot (75 ms, 45 Hz) is above what is usual at its pitch, dB"""
    f, t, Z = stft(x, r, nperseg=512, noverlap=416); P = np.abs(Z) ** 2
    return f, t, Z, 10 * np.log10(uniform_filter(P, (3, 7)) / np.median(uniform_filter(P, (3, 7)), axis=1, keepdims=True) + 1e-9)


def worst(x):
    """the loudest spots of each quarter of a second, 150 to 2500 Hz: noise by itself gives 3 to 4"""
    f, t, Z, D = out_(x); D = D[(f > 150) & (f < 2500)]; n = 21; k = D.shape[1] // n
    return np.array([np.sort(D[:, i * n:i * n + n].mean(1))[-8:].mean() for i in range(k)]), n * 96 / r


def part(p, a, b): x = np.fromfile(p, "<i2").reshape(-1, 2).mean(1)[int(a * 2 * r):int(b * 2 * r)] / 32768; return resample_poly(sosfiltfilt(butter(2, 70, "hp", fs=2 * r, output="sos"), x), 1, 2)


def tame(a, n=3, lim=2.5):
    for _ in range(n): f, t, Z, D = out_(a); a = istft(Z * uniform_filter(10 ** (-np.maximum(0, D - lim) / 20), (3, 5)), r, nperseg=512, noverlap=416)[1][:len(a)]
    return a


def loop(p, a, n):
    x = part(p, a - 1, a + n + 3); e = np.sqrt(np.convolve(x * x, np.ones(3 * r) / (3 * r), "same")) + 1e-9; x = tame(x / (e / np.median(e)) ** .7)[r:]; N, q = n * r, 2 * r
    t = np.sin(np.linspace(0, np.pi / 2, q)) ** 2; b = x[:N].copy(); b[:q] = np.sqrt(t) * x[:q] + np.sqrt(1 - t) * x[N:N + q]; return b


AT, WANT = (60, 100, 150, 220, 320, 450, 640, 900, 1300, 1800, 2500, 3900), (19, 21, 21, 22, 19, 21, 20, 16, 10, 1, -12, -48)      # Hz, dB: the tone it had up to 0.34; Brooklyn's is brought half way to it


def like(a):
    f = np.fft.rfftfreq(4096, 1 / r); P = np.mean([np.abs(np.fft.rfft(a[i:i + 4096] * np.hanning(4096))) ** 2 for i in range(0, len(a) - 4096, 2048)], 0); g = np.interp(np.log(np.maximum(f, 60)), np.log(AT), WANT) - 10 * np.log10(P)
    g = np.convolve(np.pad(g, 40, "edge"), np.ones(81) / 81, "valid"); g -= g[(f > 200) & (f < 2000)].mean(); F = np.fft.rfft(a); return np.fft.irfft(F * 10 ** (np.interp(np.fft.rfftfreq(len(a), 1 / r), f, np.clip(g * .5, -9, 9)) / 20), len(a))


def lev(x):
    """as the ear weighs it"""
    f = np.maximum(np.fft.rfftfreq(len(x), 1 / r), 1); f2 = f * f; g = 12194 ** 2 * f2 * f2 / ((f2 + 20.6 ** 2) * np.sqrt((f2 + 107.7 ** 2) * (f2 + 737.9 ** 2)) * (f2 + 12194 ** 2)); y = np.fft.irfft(np.fft.rfft(x) * g, len(x)); return np.sqrt((y * y).mean())


def save(n, x): w = wave.open(f"assets/{n}.wav", "wb"); w.setnchannels(1); w.setsampwidth(2); w.setframerate(r); w.writeframes((np.clip(x, -1, 1) * 32767).astype("<i2").tobytes()); w.close(); print(f"{n}: {len(x) / r:.1f} s, peak {abs(x).max():.2f}, level {lev(x):.4f}, loudest second {max(lev(x[i:i + r]) for i in range(0, len(x) - r + 1, r // 2)):.4f}")


if __name__ == "__main__":
    if sys.argv[1] == "--check":
        for p in ("assets/city.wav", "assets/rain.wav"):
            w = wave.open(p); x = np.frombuffer(w.readframes(1 << 30), "<i2") / 32768.; q = w.getframerate() // r; x = resample_poly(x, 1, q); e, s = worst(np.tile(x, 2)); i = int(e.argmax()); print(f"{p}: {len(x) / r:.0f} s, stands out most at {i * s % (len(x) / r):.1f} s: {e[i]:.1f} dB")
        sys.exit()
    brooklyn, window, tokyo = sys.argv[1:4]
    a, b = like(loop(brooklyn, 655, 14)), sosfiltfilt(butter(2, 500, "hp", fs=r, output="sos"), loop(window, 174, 14)); x = a / lev(a) + .7 * b / lev(b); save("city", x * 0.0690 / lev(x))
    for n, p, s, e, up, down in (("car", tokyo, 94, 103, 2, 3), ("train", brooklyn, 529, 545, 4, 6)):
        x = tame(part(p, s, e), 2, 5); k = np.arange(len(x)) / r; x = x * np.minimum(1, k / up) ** 1.5 * np.minimum(1, (k[-1] - k) / down) ** 1.5; save(n, x * .8 / abs(x).max())
