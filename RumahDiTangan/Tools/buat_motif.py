"""Membuat motif tokoh: rajutan sweter, batik kawung, dan enamel blirik. Semuanya menyambung di tepi.

Jalankan: python Tools/buat_motif.py  (sekitar 3 detik)
Hasil: T_Rajut_D/N, T_Batik_D, T_Blirik_D di Tools/tekstur.
"""
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "tekstur")
N = 1024
rng = np.random.default_rng(88)
Y, X = np.mgrid[0:N, 0:N] / N
F = np.fft.fftfreq(N) * N
FX, FY = np.meshgrid(F, F)


def noise(low, high, seed):
    r = np.random.default_rng(seed)
    radius = np.hypot(FX, FY)
    gain = np.where((radius >= low) & (radius <= high), 1 / np.maximum(radius, 1) ** 1.1, 0)
    field = np.fft.ifft2(np.fft.fft2(r.standard_normal((N, N))) * gain).real
    return field / np.abs(field).max()


def ramp(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def rajut():
    # Tusuk datar: tiap kolom berisi dua kaki benang yang bertemu membentuk V.
    u, v = X * 40, Y * 52
    a = np.abs((u % 1) - 0.5) * 2
    row = (v + 0.62 * (1 - a) + 0.05 * noise(4, 40, 1)) % 1
    leg = np.sqrt(np.clip(1 - ((a - 0.5) / 0.52) ** 2, 0, 1))
    height = leg * np.sin(np.pi * row) ** 0.55
    ply = 0.5 + 0.5 * np.sin(2 * np.pi * (row * 2.0 + a * 1.3))
    tone = 0.62 + 0.46 * height + 0.06 * ply * height + 0.10 * noise(120, 480, 2) + 0.06 * noise(1, 8, 3)
    rough = 0.95 - 0.05 * height
    data = np.dstack([np.clip(np.repeat(tone[..., None], 3, 2) * 0.5, 0, 1), rough])
    Image.fromarray((data * 255).round().astype(np.uint8), "RGBA").save(os.path.join(OUT, "T_Rajut_D.png"))
    h = 3.4 * height + 0.35 * ply * height + 0.5 * noise(120, 480, 4)
    dx, dy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * 1.5, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * 1.5
    n = np.dstack([-dx, -dy, np.ones_like(dx)])
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    Image.fromarray(((n * 0.5 + 0.5) * 255).round().astype(np.uint8), "RGB").save(os.path.join(OUT, "T_Rajut_N.png"))


def batik(size=N, count=4):
    """Kawung: empat biji aren mengelilingi satu titik, warna sogan."""
    y, x = np.mgrid[0:size, 0:size] / size * count
    ground, cream, sogan, dark = (np.array(c, float) for c in ((58, 30, 20), (226, 196, 142), (150, 84, 36), (34, 18, 14)))
    img = np.broadcast_to(ground, (size, size, 3)).copy()

    def put(mask, color):
        img[:] = img * (1 - mask[..., None]) + color * mask[..., None]
    aa = 1.6 * count / size
    fx, fy = x % 1 - 0.5, y % 1 - 0.5
    p, q = (np.abs(fx) + np.abs(fy)) / np.sqrt(2), np.abs(np.abs(fx) - np.abs(fy)) / np.sqrt(2)
    oval = (np.hypot((p - 0.352) / 0.285, q / 0.150) - 1) * 0.150
    put(ramp(aa, -aa, oval), cream)
    put(ramp(aa, -aa, oval + 0.030) * ramp(-aa, aa, oval + 0.052), sogan)
    put(ramp(aa, -aa, np.maximum(np.abs(q) - 0.012, np.abs(p - 0.352) - 0.17)), dark)
    for k in (-1, 1):
        put(ramp(aa, -aa, np.hypot(p - 0.352, q - 0.055) - 0.017), dark)
    put(ramp(aa, -aa, np.hypot(fx, fy) - 0.040), sogan)
    ex, ey = (x + 0.5) % 1 - 0.5, y % 1 - 0.5
    for a, b in ((ex, ey), (fx, (y + 0.5) % 1 - 0.5)):
        put(ramp(aa, -aa, np.abs(np.hypot(a, b) - 0.062) - 0.013), cream)
        put(ramp(aa, -aa, np.hypot(a, b) - 0.022), sogan)
    # Retakan malam khas batik tulis, dan tenunan halus.
    s = size // N if size > N else 1
    crack = ramp(0.020, 0.0, np.abs(noise(3, 60, 7)[::1, ::1][:size, :size])) if size == N else 0
    img = img * (1 - 0.22 * crack[..., None]) + sogan * 0.22 * crack[..., None] if size == N else img
    img *= (0.94 + 0.06 * np.sin(np.arange(size) * np.pi / 2)[None, :, None]) * (1 + 0.05 * rng.standard_normal((size, size, 1)))
    return np.clip(img, 0, 255).astype(np.uint8)


def blirik():
    art = Image.new("RGB", (N, N), (18, 92, 66))
    d = ImageDraw.Draw(art)
    for _ in range(5200):
        x, y, r = rng.random() * N, rng.random() * N, rng.gamma(2.2, 1.15) + 0.8
        tone = int(rng.uniform(205, 246))
        w, h = r * rng.uniform(0.8, 1.3), r * rng.uniform(0.8, 1.3)
        for ox in (-N, 0, N):
            for oy in (-N, 0, N):
                if -20 < x + ox < N + 20 and -20 < y + oy < N + 20:
                    d.ellipse((x + ox - w, y + oy - h, x + ox + w, y + oy + h), fill=(tone, tone, tone - 14))
    px = np.asarray(art.filter(ImageFilter.GaussianBlur(0.7))).astype(float) * (1 + 0.10 * noise(1, 8, 9)[..., None])
    Image.fromarray(np.clip(px, 0, 255).astype(np.uint8)).save(os.path.join(OUT, "T_Blirik_D.png"))


def garis():
    """Topeng garis rajutan: putih = warna kedua. Letak jalurnya sama dengan stripe_uv di buat_tokoh.py."""
    wide, high = 256, 2048
    v, u = np.meshgrid(1 - (np.arange(high * 2) + 0.5) / (high * 2), (np.arange(wide * 2) + 0.5) / (wide * 2), indexing="ij")
    out = np.zeros_like(u)
    z = 22 + (v - 0.02) / 0.40 * 80
    zig = 2.0 * (np.abs(u - 0.5) * 4 - 1)
    torso = (np.abs(z - 73.6 - zig) < 1.45) | (np.abs(z - 80.4) < 1.0) | (np.abs(z - 66.8) < 1.0) | (np.abs(z - 43.0) < 1.45) | (np.abs(z - 39.6) < 0.9)
    out[v < 0.44] = torso[v < 0.44]
    s = -45 + (v - 0.46) / 0.30 * 53
    row = (v >= 0.44) & (v < 0.78)
    out[row] = ((np.abs(s + 9.5) < 1.65) | (np.abs(s + 15.5) < 1.65))[row]
    h = 4 + (v - 0.80) / 0.18 * 32
    out[v >= 0.78] = (np.sin(h * np.pi / 2.6) > 0)[v >= 0.78]
    small = out.reshape(high, 2, wide, 2).mean((1, 3))
    Image.fromarray((small * 255).round().astype(np.uint8)).convert("RGB").save(os.path.join(OUT, "T_Garis_D.png"))


if __name__ == "__main__":
    garis()
    rajut()
    Image.fromarray(batik()).save(os.path.join(OUT, "T_Batik_D.png"))
    blirik()
    print("MOTIF selesai")
