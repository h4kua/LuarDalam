"""Membuat semua tekstur permukaan dengan sintesis, jadi tidak ada berkas dari luar yang perlu izin.

Jalankan: python Tools/buat_tekstur.py  (perlu numpy dan Pillow)

Setiap permukaan menghasilkan dua gambar yang bisa diulang tanpa sambungan:
  T_<nama>_D  RGB = pengali warna (0,5 = warna asli), A = kasar
  T_<nama>_N  peta normal
"""
import os
import sys

import numpy as np
from PIL import Image

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "tekstur")
os.makedirs(OUT, exist_ok=True)
N = 1024
# Nama di baris perintah = hanya itu yang ditulis ulang.
HANYA = set(sys.argv[1:])
rng = np.random.default_rng(11)
Y, X = np.mgrid[0:N, 0:N] / N
FX, FY = np.meshgrid(np.fft.fftfreq(N) * N, np.fft.fftfreq(N) * N)


def noise(low, high, stretch=(1, 1), seed=None):
    """Derau halus yang menyambung di tepi. low dan high = banyaknya gelombang di seluruh gambar."""
    r = np.random.default_rng(seed) if seed is not None else rng
    radius = np.hypot(FX * stretch[0], FY * stretch[1])
    gain = np.where((radius >= low) & (radius <= high), 1 / np.maximum(radius, 1) ** 1.1, 0)
    field = np.fft.ifft2(np.fft.fft2(r.standard_normal((N, N))) * gain).real
    return field / (np.abs(field).max() + 1e-9)


def sample(field, x, y):
    return field[(y * N).astype(int) % N, (x * N).astype(int) % N]


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def blur(field, size):
    return np.fft.ifft2(np.fft.fft2(field) * np.exp(-(FX ** 2 + FY ** 2) * (size / N) ** 2 * 20)).real


def cells(count, seed, jitter=0.9):
    """Jarak ke titik terdekat dan kedua, serta nomor selnya. Menyambung di tepi."""
    r = np.random.default_rng(seed)
    pts = (np.stack(np.meshgrid(np.arange(count), np.arange(count)), -1) + 0.5 + (r.random((count, count, 2)) - 0.5) * jitter) / count
    ix, iy = (X * count).astype(int), (Y * count).astype(int)
    best, second, which = np.full((N, N), 9.0), np.full((N, N), 9.0), np.zeros((N, N), int)
    for dy in (-2, -1, 0, 1, 2):
        for dx in (-2, -1, 0, 1, 2):
            jx, jy = (ix + dx) % count, (iy + dy) % count
            p = pts[jy, jx]
            ex, ey = np.abs(X - p[..., 0]), np.abs(Y - p[..., 1])
            d = np.hypot(np.minimum(ex, 1 - ex), np.minimum(ey, 1 - ey)) * count
            closer = d < best
            second = np.where(closer, best, np.minimum(second, np.where(d > best, d, second)))
            which = np.where(closer, jy * count + jx, which)
            best = np.minimum(best, d)
    return best, second, which


def hollow(height, size):
    """Cekungan negatif, tonjolan positif, kira-kira -1 sampai 1."""
    d = height - blur(height, size)
    return np.clip(d / (2.2 * d.std() + 1e-9), -1.4, 1.4)


def save(name, tone, rough, height, strength, tint=None, dirt=0.0):
    """tone = pengali terang (1 = warna asli). tint = geseran warna per kanal. dirt = kotoran di cekungan dan aus di tonjolan."""
    if HANYA and name not in HANYA:
        return
    if dirt:
        near, far = hollow(height, 5), hollow(height, 34)
        low = np.minimum(near, 0) * 0.55 + np.minimum(far, 0) * 0.45
        tone = tone * (1 + dirt * (1.25 * low + 0.45 * np.maximum(near, 0)))
        rough = rough - 0.18 * dirt * low
    rgb = np.repeat(tone[..., None], 3, 2)
    if tint is not None:
        rgb = rgb * tint
    data = np.dstack([np.clip(rgb * 0.5, 0, 1), np.clip(rough, 0.03, 1)])
    Image.fromarray((data * 255).round().astype(np.uint8), "RGBA").save(os.path.join(OUT, f"T_{name}_D.png"))
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * strength
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * strength
    normal = np.dstack([-dx, -dy, np.ones_like(dx)])
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    Image.fromarray(((normal * 0.5 + 0.5) * 255).round().astype(np.uint8), "RGB").save(os.path.join(OUT, f"T_{name}_N.png"))
    print(f"TEKSTUR {name} terang={tone.mean():.2f} kasar={rough.mean():.2f}")


def facets(count, seed, wobble, tilt=1.0):
    """Permukaan seperti dipahat: tiap sel satu bidang miring, garis selnya dibengkokkan supaya tidak terlihat sebagai jaring."""
    r = np.random.default_rng(seed)
    pts = (np.stack(np.meshgrid(np.arange(count), np.arange(count)), -1) + 0.5 + (r.random((count, count, 2)) - 0.5) * 0.95) / count
    lean, lift = r.normal(0, tilt, (count, count, 2)), r.random((count, count))
    px = (X + wobble * noise(1, 9, seed=seed + 1) + 0.12 * wobble * noise(20, 120, seed=seed + 3)) % 1.0
    py = (Y + wobble * noise(1, 9, seed=seed + 2) + 0.12 * wobble * noise(20, 120, seed=seed + 4)) % 1.0
    ix, iy = (px * count).astype(int) % count, (py * count).astype(int) % count
    top = np.full((N, N), -9.0)
    for dy in (-2, -1, 0, 1, 2):
        for dx in (-2, -1, 0, 1, 2):
            jx, jy = (ix + dx) % count, (iy + dy) % count
            p = pts[jy, jx]
            ex, ey = ((px - p[..., 0] + 0.5) % 1 - 0.5) * count, ((py - p[..., 1] + 0.5) % 1 - 0.5) * count
            top = np.maximum(top, lift[jy, jx] + (ex * lean[jy, jx, 0] + ey * lean[jy, jx, 1]) * 0.45 - 0.75 * (ex * ex + ey * ey))
    return top


def grain(seed, knots=5):
    """Serat kayu sepanjang sumbu X, membelok di sekitar mata kayu."""
    r = np.random.default_rng(seed)
    y = Y + 0.030 * noise(1, 5, (5, 1), seed)
    knot = np.zeros((N, N))
    for _ in range(knots):
        cx, cy, s = r.random(), r.random(), r.uniform(0.012, 0.03)
        dx, dy = (X - cx + 0.5) % 1 - 0.5, (Y - cy + 0.5) % 1 - 0.5
        g = np.exp(-(dx / (s * 3.2)) ** 2 - (dy / s) ** 2)
        y = y + g * dy * 0.75
        knot = np.maximum(knot, np.exp(-(dx / (s * 0.9)) ** 2 - (dy / (s * 0.55)) ** 2))
    # Tiap lingkar tahun terang di awal dan berakhir di garis gelap yang tajam. Lebarnya tidak sama.
    phase = (y * 19 + 2.6 * noise(1, 9, (6, 1), seed + 1) + 0.35 * noise(20, 90, (9, 1), seed + 5)) % 1.0
    rings = 1.0 - smooth(0.35, 0.93, phase) * (1 - smooth(0.95, 1.0, phase))
    fiber = noise(30, 420, (14, 1), seed + 2)
    pores = np.clip(noise(60, 500, (22, 1), seed + 3) - 0.28, 0, 1) * 2.2
    # Retak kering: sedikit, panjang, tipis.
    split = noise(3, 160, (26, 1), seed + 6)
    pores = np.maximum(pores, smooth(0.50, 0.62, split) * 0.9)
    return rings, fiber, pores, knot


# Kayu: serat, mata kayu, pori.
rings, fiber, pores, knot = grain(3)
tone = 0.90 + 0.13 * rings + 0.46 * fiber - 0.50 * pores - 0.55 * knot + 0.14 * noise(1, 6, seed=20)
warm = np.dstack([1 + 0.05 * rings, np.ones((N, N)), 1 - 0.09 * rings])
save("Kayu", tone, 0.56 - 0.10 * rings + 0.35 * pores + 0.10 * noise(2, 12, seed=21), 0.16 * rings + 0.5 * fiber - 1.0 * pores - 0.4 * knot, 1.9, warm, 0.30)

# Papan lantai: lima papan per 1 meter, ujungnya berselang, tepi aus.
boards = 5
row = (Y * boards).astype(int)
fy = Y * boards - row
shift = np.array([0.13, 0.62, 0.35, 0.86, 0.48])[row]
fx = (X + shift) % 1.0
seed_x = np.array([0.0, 0.31, 0.77, 0.12, 0.54])[row]
rings, fiber, pores, knot = (sample(f, X * 1.0 + seed_x, Y + seed_x * 3.1) for f in grain(8, 9))
gap = np.minimum(np.minimum(fy, 1 - fy) / boards, np.minimum(fx, 1 - fx)) * 100
seam, worn = smooth(0.0, 0.45, gap), smooth(0.2, 2.2, gap)
shade = np.array([1.0, 0.86, 1.08, 0.93, 1.03])[row]
scratch = np.clip(noise(40, 400, (1, 12), 31) - 0.42, 0, 1) * 1.4
tone = (0.92 + 0.11 * rings + 0.40 * fiber - 0.42 * pores - 0.5 * knot) * shade * (0.30 + 0.70 * seam) + 0.10 * (1 - worn) * seam + 0.25 * scratch
stain = smooth(0.1, 0.6, noise(1, 5, seed=33))
save("Papan", tone * (1 - 0.13 * stain), 0.46 + 0.22 * (1 - seam) + 0.25 * pores + 0.20 * scratch + 0.12 * noise(1, 9, seed=34), 2.6 * seam + 0.9 * worn + 0.08 * rings + 0.35 * fiber - 0.7 * pores, 2.4, dirt=0.22)

# Plester: ayunan roskam, retak rambut, noda.
trowel = noise(3, 26, (1, 1.8), 41)
grit = noise(80, 480, seed=42)
# Bekas sapuan yang saling menindih, lubang kecil, dan noda air yang turun. Retaknya sedikit dan berkelok.
swipe = facets(7, 43, 0.10, 0.5)
pit = np.clip(noise(50, 300, seed=47) - 0.42, 0, 1) * 3
crack = (1 - smooth(0.0, 0.007, np.abs(noise(2, 90, seed=44)))) * smooth(0.22, 0.5, noise(1, 5, seed=45))
drip = smooth(0.05, 0.5, noise(1, 60, (1, 9), 48))
tone = 0.98 + 0.10 * trowel + 0.08 * grit + 0.14 * noise(1, 5, seed=46) - 0.34 * crack - 0.07 * drip
save("Plester", tone, 0.86 + 0.08 * grit, 0.9 * trowel + 0.42 * swipe + 0.35 * grit - 0.9 * pit - 1.1 * crack, 1.7, dirt=0.16)

# Kertas dinding: garis tegak halus dan ranting berdaun yang berulang, seperti rumah nenek.
def motif():
    mask, vein = np.zeros((N, N)), np.zeros((N, N))
    for ox, oy, flip in ((0.25, 0.25, 1), (0.75, 0.75, -1)):
        dx, dy = (X - ox + 0.5) % 1 - 0.5, (Y - oy + 0.5) % 1 - 0.5
        stem = np.abs(dx - flip * 0.022 * np.sin(dy * 16)) < 0.0035
        mask = np.maximum(mask, stem & (np.abs(dy) < 0.19))
        for k in range(7):
            side = 1 if k % 2 else -1
            ly = -0.15 + k * 0.05
            lx = flip * 0.022 * np.sin(ly * 16) + side * 0.045
            a = side * 0.65
            u = (dx - lx) * np.cos(a) + (dy - ly) * np.sin(a)
            v = -(dx - lx) * np.sin(a) + (dy - ly) * np.cos(a)
            leaf = (u / 0.046) ** 2 + (np.abs(v) / (0.017 * (1 - 0.55 * np.clip(u * side / 0.046, -1, 1)))) ** 2 < 1
            mask = np.maximum(mask, leaf)
            vein = np.maximum(vein, leaf & (np.abs(v) < 0.0016))
        for k in range(5):
            a = 2 * np.pi * k / 5
            petal = ((dx - 0.018 * np.cos(a)) / 0.013) ** 2 + ((dy + 0.205 - 0.018 * np.sin(a)) / 0.013) ** 2 < 1
            mask = np.maximum(mask, petal * 0.75)
        vein = np.maximum(vein, np.hypot(dx, dy + 0.205) < 0.009)
    return blur(mask.astype(float), 0.7), blur(vein.astype(float), 0.5)


leafy, vein = motif()
stripe = smooth(0.42, 0.5, np.abs((X * 8) % 1 - 0.5))
weave = np.sin(X * N * np.pi / 3) * np.sin(Y * N * np.pi / 3)
aged = noise(1, 5, seed=52)
tone = 1.0 - 0.06 * stripe + 0.03 * weave + 0.07 * aged + 0.05 * noise(60, 400, seed=53)
tint = np.dstack([1 - 0.42 * leafy + 0.35 * vein, 1 - 0.20 * leafy + 0.22 * vein, 1 - 0.36 * leafy + 0.05 * vein])
save("Kertas", tone, 0.82 - 0.10 * leafy + 0.05 * aged, 0.7 * leafy - 0.4 * vein + 0.10 * weave + 0.3 * noise(2, 14, seed=54), 1.5, tint)

# Cat: hampir polos, bekas kuas, dan terkelupas sedikit sampai kayunya.
brush = noise(40, 420, (16, 1), 61)
chip = smooth(0.66, 0.70, noise(6, 60, seed=62) + 0.25 * noise(60, 300, seed=63))
tone = 1.0 + 0.09 * brush + 0.08 * noise(1, 6, seed=64)
tint = np.dstack([1 + 0.45 * chip, 1 + 0.12 * chip, 1 - 0.10 * chip])
save("Cat", tone, 0.42 + 0.12 * brush + 0.35 * chip, 0.55 * brush - 1.3 * chip, 1.3, tint, 0.16)

# Tanah liat untuk genteng dan pot.
pit = np.clip(noise(60, 420, seed=71) - 0.35, 0, 1) * 2
moss = smooth(0.25, 0.65, noise(3, 30, seed=72) + 0.35 * noise(40, 200, seed=73))
tone = 0.96 + 0.22 * noise(2, 30, seed=74) - 0.35 * pit + 0.10 * noise(50, 300, seed=75)
tint = np.dstack([1 - 0.48 * moss, 1 + 0.10 * moss, 1 - 0.18 * moss])
save("Tanah_Liat", tone, 0.80 + 0.12 * moss, 0.8 * noise(4, 60, seed=76) - pit + 0.8 * moss, 1.8, tint, 0.28)

# Batu alam.
# Bongkah besar, pecahan, lalu serpih. Tidak ada garis jaring, jadi cocok untuk tebing maupun satu batu kecil.
block, shard, chip_ = facets(5, 82, 0.09, 1.3), facets(11, 86, 0.06, 1.4), facets(29, 90, 0.03, 1.2)
layer = noise(4, 120, (5, 1), 94)
speck = noise(90, 500, seed=83)
rough_ = noise(3, 200, seed=84)
# Serpihnya hanya di sebagian tempat, sisanya muka batu yang licin.
broken = smooth(-0.10, 0.25, noise(1, 9, seed=95))
height = 2.4 * block + 0.95 * shard * (0.35 + 0.65 * broken) + 0.30 * chip_ * broken + 0.12 * layer + 0.22 * rough_ + 0.007 * speck
moss = smooth(0.16, 0.52, noise(2, 26, seed=85) + 0.22 * noise(40, 260, seed=96) - 0.16 * hollow(height, 24))
moss = moss * 0.75
tone = 0.98 + 0.16 * noise(1, 9, seed=97) + 0.10 * speck + 0.10 * layer + 0.08 * hollow(height, 90)
warm = noise(1, 12, seed=98)
tint = np.dstack([1 + 0.10 * warm - 0.24 * moss, 1 + 0.03 * warm + 0.01 * moss, 1 - 0.09 * warm - 0.38 * moss])
save("Batu", tone, 0.86 - 0.06 * layer + 0.08 * moss, height + 0.35 * moss * noise(60, 400, seed=99) * 0.3, 7.0, tint, 0.5)

# Rumput dari atas: ribuan helai pendek.
canvas, high = np.full((N, N), 0.45), np.zeros((N, N))
r = np.random.default_rng(91)
for _ in range(15000):
    x, y, a, long = r.random() * N, r.random() * N, r.normal(-np.pi / 2, 0.9), r.uniform(10, 34)
    steps = int(long)
    t = np.arange(steps) / steps
    px = (x + np.cos(a) * long * t + 5 * t * t * r.normal()).astype(int) % N
    py = (y + np.sin(a) * long * t).astype(int) % N
    light = r.uniform(0.6, 1.25)
    for k in (0, 1):
        canvas[py, (px + k) % N] = light * (0.55 + 0.6 * t)
        high[py, (px + k) % N] = t * light
patch = noise(1, 6, seed=92)
tint = np.dstack([1 + 0.12 * patch, 1 + 0.02 * patch, 1 - 0.06 * patch])
save("Rumput", 1.45 * canvas * (1 + 0.08 * patch), 0.88 - 0.12 * high, high, 1.6, tint)

# Tanah jalan setapak: kerikil di atas tanah padat.
pebble, stone = np.zeros((N, N)), np.zeros((N, N))
for count, amount, seed in ((74, 0.30, 101), (38, 0.12, 106), (19, 0.045, 109)):
    # Tiap kerikil punya ukuran sendiri, dan tepinya dibengkokkan supaya tidak bulat.
    f1, f2, which = cells(count, seed)
    r = np.random.default_rng(seed + 1)
    size = r.uniform(0.22, 0.42, count * count)[which] * (1 + 0.5 * noise(count, count * 3, seed=seed + 2))
    dome = smooth(size, size * 0.45, f1) * (r.random(count * count) < amount)[which]
    stone = np.where(dome > pebble, r.uniform(0.80, 1.22, count * count)[which], stone)
    pebble = np.maximum(pebble, dome)
clod = noise(3, 60, seed=104)
crumb = noise(60, 500, seed=105)
soil = 0.92 + 0.30 * clod + 0.30 * crumb
save("Tanah", soil * (1 - pebble) + stone * pebble, 0.95 - 0.15 * pebble, 0.75 * pebble + 1.1 * clod + 0.9 * crumb, 1.5, dirt=0.25)

# Kardus: gelombang di dalam kertas, serat, lipatan.
flute = np.sin(X * 2 * np.pi * 90)
fleck = np.clip(noise(120, 500, seed=111) - 0.4, 0, 1) * 1.6
tone = 0.99 + 0.035 * flute + 0.09 * noise(30, 300, (6, 1), 112) + 0.10 * noise(1, 8, seed=113) - 0.35 * fleck
save("Kardus", tone, 0.88 + 0.05 * flute, 0.20 * flute + 0.5 * noise(3, 30, seed=114), 1.2)

# Kain rajut.
u, v = X * 96, Y * 64
loop = np.abs(np.sin(np.pi * (u + 0.33 * np.abs((v % 1) * 2 - 1)))) * (0.55 + 0.45 * np.sin(np.pi * (v % 1)))
tone = 0.72 + 0.42 * loop + 0.12 * noise(80, 480, seed=121) + 0.08 * noise(1, 8, seed=122)
save("Kain", tone, 0.95 - 0.05 * loop, 1.7 * loop + 0.3 * noise(80, 480, seed=123), 1.8)

# Denim.
twill = 0.5 + 0.5 * np.sin(2 * np.pi * (X * 170 + Y * 170))
fade_ = noise(2, 16, seed=131)
tone = 0.88 + 0.24 * twill + 0.05 * fade_ + 0.22 * noise(60, 480, (1, 7), 132)
save("Denim", tone, 0.90 - 0.05 * twill, twill + 0.15 * fade_, 0.9)

# Bulu kucing.
strand = noise(40, 480, (1, 9), 141)
clump = noise(6, 60, (1, 3), 142)
save("Bulu", 0.96 + 0.42 * strand + 0.22 * clump, 0.92 - 0.10 * strand, 1.3 * strand + 1.2 * clump, 1.8)

# Kulit: hampir polos, pori sangat halus.
pore = noise(140, 500, seed=151)
blotch = noise(2, 14, seed=152)
tint = np.dstack([1 + 0.05 * blotch, 1 - 0.03 * blotch, 1 - 0.04 * blotch])
save("Kulit", 1.0 + 0.02 * pore, 0.52 + 0.05 * pore, 0.25 * pore, 0.5, tint)

# Pori: titik-titik halus dengan garis kulit tipis di antaranya, dan rona yang tidak rata.
near, second, _ = cells(46, 155)
pit = smooth(0.34, 0.05, near)
line_ = smooth(0.10, 0.0, second - near)
rona = noise(1, 7, seed=156)
tint = np.dstack([1 + 0.07 * rona, 1 - 0.05 * rona, 1 - 0.07 * rona])
save("Pori", 1.0 - 0.10 * pit - 0.035 * line_, 0.56 + 0.10 * pit - 0.07 * noise(30, 200, seed=157), -0.55 * pit - 0.22 * line_, 0.6, tint)

# Kusut: lipatan panjang yang patah-patah, seperti kaus yang seharian dipakai kerja.
pull_ = noise(2, 14, (1.0, 3.4), 166)
cross = noise(3, 18, (2.6, 1.0), 167)
crisp = lambda f: np.sign(f) * np.abs(f) ** 0.72
fold = crisp(pull_) + 0.55 * crisp(cross) * (0.5 + noise(1, 4, seed=165))
save("Kusut", 1.0 + 0.13 * fold, 0.9 + 0.0 * fold, 9.0 * fold, 1.4)

# Rambut.
strand = noise(20, 480, (1, 24), 161)
save("Rambut", 1.0 + 0.75 * strand, 0.42 - 0.12 * strand, 1.6 * strand, 1.6)

# Logam bergores dan keramik.
line = noise(60, 500, (30, 1), 171)
smudge = noise(2, 20, seed=172)
save("Logam", 1.0 + 0.10 * line + 0.05 * smudge, 0.30 + 0.12 * line + 0.14 * smudge, 0.4 * line, 0.7)
save("Keramik", 1.0 + 0.03 * smudge, 0.14 + 0.08 * smudge, 0.25 * noise(2, 12, seed=181), 0.6)

# Daun: urat dan bercak.
lamina = noise(2, 40, seed=191)
save("Daun", 0.95 + 0.30 * lamina + 0.12 * noise(80, 400, seed=192), 0.55 + 0.12 * lamina, 1.1 * lamina, 1.0)

# Riak air: hanya normal yang dipakai.
wave = noise(4, 40, seed=201)
save("Riak", np.ones((N, N)), np.full((N, N), 0.05), wave * 3 + 0.6 * noise(40, 160, seed=202), 2.0)


# Lukisan dan foto di dinding. Tiga gambar kecil dalam satu tekstur: foto keluarga, pemandangan, dan Oyen.
from PIL import ImageDraw, ImageFilter
S = 512
art = Image.new("RGB", (S * 3, S), (0, 0, 0))
draw = ImageDraw.Draw(art)


def person(x, foot, tall, skin, hair, shirt, bun=False, glasses=False, cap=None):
    head = tall * 0.21
    top = foot - tall
    draw.rounded_rectangle((x - head * 0.95, top + head * 1.75, x + head * 0.95, foot), head * 0.6, fill=shirt)
    if bun:
        draw.ellipse((x - head * 0.45, top - head * 0.55, x + head * 0.45, top + head * 0.35), fill=hair)
    draw.ellipse((x - head * 1.02, top - head * 0.08, x + head * 1.02, top + head * 1.9), fill=hair)
    draw.ellipse((x - head * 0.85, top + head * 0.25, x + head * 0.85, top + head * 1.95), fill=skin)
    if cap:
        draw.pieslice((x - head * 1.05, top - head * 0.15, x + head * 1.05, top + head * 1.6), 180, 360, fill=cap)
        draw.rounded_rectangle((x - head * 1.3, top + head * 0.62, x + head * 0.5, top + head * 0.82), 4, fill=cap)
    for s in (-1, 1):
        ex, ey = x + s * head * 0.36, top + head * 1.05
        draw.ellipse((ex - 4, ey - 5, ex + 4, ey + 5), fill=(40, 26, 22))
        if glasses:
            draw.ellipse((ex - 15, ey - 14, ex + 15, ey + 14), outline=(70, 50, 40), width=3)
    draw.arc((x - head * 0.4, top + head * 1.05, x + head * 0.4, top + head * 1.6), 20, 160, fill=(150, 60, 50), width=4)


draw.rectangle((0, 0, S, S), fill=(214, 190, 150))
draw.rectangle((0, S * 0.72, S, S), fill=(150, 128, 92))
person(256, 470, 360, (222, 176, 136), (200, 196, 190), (150, 74, 84), bun=True, glasses=True)
person(128, 486, 262, (214, 160, 116), (40, 28, 26), (70, 110, 165), cap=(52, 92, 160))
person(392, 490, 212, (216, 164, 122), (38, 26, 26), (222, 160, 70), bun=True)
o = S
for i in range(S):
    k = i / S
    draw.line((o, i, o + S, i), fill=(int(246 - 60 * k), int(196 - 20 * k), int(140 + 50 * k)))
draw.ellipse((o + 330, 90, o + 420, 180), fill=(255, 238, 190))
for base, color, f in ((300, (120, 142, 140), 1.3), (350, (92, 128, 100), 2.1), (410, (66, 104, 70), 1.7)):
    draw.polygon([(o, S)] + [(o + x, base + 34 * np.sin(x / S * 6.28 * f + base)) for x in range(0, S + 8, 8)] + [(o + S, S)], fill=color)
draw.polygon([(o + 150, 352), (o + 200, 306), (o + 250, 352)], fill=(168, 66, 44))
draw.rectangle((o + 160, 352, o + 240, 402), fill=(238, 220, 184))
draw.rectangle((o + 190, 368, o + 210, 402), fill=(110, 66, 40))
o = 2 * S
draw.rectangle((o, 0, o + S, S), fill=(112, 142, 138))
draw.ellipse((o + 96, 250, o + 416, 620), fill=(232, 140, 52))
draw.ellipse((o + 126, 110, o + 386, 350), fill=(238, 148, 58))
for s in (-1, 1):
    draw.polygon([(o + 256 + s * 118, 190), (o + 256 + s * 104, 62), (o + 256 + s * 34, 132)], fill=(238, 148, 58))
    draw.ellipse((o + 256 + s * 56 - 24, 196, o + 256 + s * 56 + 24, 250), fill=(246, 214, 90))
    draw.ellipse((o + 256 + s * 56 - 6, 198, o + 256 + s * 56 + 6, 248), fill=(24, 18, 16))
    for k in range(3):
        draw.line((o + 256 + s * 46, 282 + k * 9, o + 256 + s * 150, 268 + k * 18), fill=(250, 240, 226), width=3)
for k in range(3):
    draw.line((o + 226 + k * 30, 118, o + 232 + k * 24, 170), fill=(186, 92, 30), width=13)
draw.ellipse((o + 206, 262, o + 306, 326), fill=(250, 236, 216))
draw.polygon([(o + 244, 264), (o + 268, 264), (o + 256, 280)], fill=(206, 96, 96))
art = art.filter(ImageFilter.GaussianBlur(0.8))
pixels = np.asarray(art).astype(float)
pixels *= 1 + 0.05 * np.random.default_rng(5).standard_normal(pixels.shape[:2])[..., None]
Image.fromarray(np.clip(pixels, 0, 255).astype(np.uint8)).resize((1536, 512)).save(os.path.join(OUT, "T_Lukisan_D.png"))

# Papan "DIJUAL".
sign = Image.new("RGB", (512, 256), (236, 226, 204))
draw = ImageDraw.Draw(sign)
draw.rectangle((10, 10, 501, 245), outline=(176, 48, 36), width=10)
from PIL import ImageFont
# Tulisan tangan Nenek: huruf yang sama dengan catatannya, goyah, dan makin ke kanan makin turun. Akhir bab bertumpu pada kemiringan ini.
hand = lambda size: ImageFont.truetype(os.path.join(os.path.dirname(os.path.abspath(__file__)), "huruf", "F_PercaTebal.ttf"), size)


def tulis(text, left, top, drop, size, color):
    x = left
    for k, letter in enumerate(text):
        face = hand(size)
        tile = Image.new("L", (size * 2, size * 2), 0)
        ImageDraw.Draw(tile).text((size, size), letter, 255, face, anchor="mm")
        tile = tile.rotate(-9 - 4 * (k % 3) + 2 * (k % 2), Image.BICUBIC)
        wide = face.getlength(letter)
        sign.paste(color, (int(x + wide / 2 - size), int(top + drop * k - size)), tile)
        x += wide * 1.06


tulis("DIJUAL", 44, 80, 7, 112, (176, 48, 36))
tulis("rumah + kenangan", 92, 188, 1.6, 36, (92, 74, 60))
sign.save(os.path.join(OUT, "T_Papan_Jual_D.png"))
print("TEKSTUR lukisan dan papan jual")

# Jendela rumah dilihat dari luar: kamar hangat, gorden, kisi, dan Oyen di ambangnya.
W = 512
v, u = np.mgrid[0:W, 0:W] / W
views = []
for cat in (True, False):
    room = np.dstack([0.50 - 0.20 * v, 0.33 - 0.15 * v, 0.19 - 0.08 * v])
    room += np.exp(-((u - 0.5) ** 2 + (v - 0.30) ** 2) / 0.05)[..., None] * np.array((0.45, 0.30, 0.14))
    view = Image.fromarray((np.clip(room, 0, 1) * 255).astype(np.uint8))
    draw = ImageDraw.Draw(view)
    draw.rectangle((0, 430, W, W), fill=(58, 34, 22))
    if cat:
        draw.ellipse((284, 356, 404, 540), fill=(150, 78, 26))
        draw.ellipse((294, 280, 394, 376), fill=(176, 94, 32))
        for s in (-1, 1):
            draw.polygon([(344 + s * 48, 318), (344 + s * 42, 256), (344 + s * 12, 292)], fill=(176, 94, 32))
            draw.ellipse((344 + s * 22 - 8, 316, 344 + s * 22 + 8, 336), fill=(240, 212, 110))
            draw.ellipse((344 + s * 22 - 3, 317, 344 + s * 22 + 3, 335), fill=(20, 12, 10))
    else:
        draw.line((256, 0, 256, 120), fill=(40, 26, 20), width=5)
        draw.polygon([(196, 178), (316, 178), (280, 118), (232, 118)], fill=(150, 62, 34))
        draw.ellipse((236, 166, 276, 200), fill=(255, 232, 170))
        draw.polygon([(306, 420), (374, 420), (364, 480), (316, 480)], fill=(150, 72, 44))
        for k in range(11):
            a = -2.6 + k * 0.21
            draw.line((340, 424, 340 + 92 * np.cos(a), 424 + 104 * np.sin(a)), fill=(56, 92, 46), width=9)
    view = np.asarray(view.filter(ImageFilter.GaussianBlur(1.4))).astype(float) / 255
    # Gorden diikat di dua pertiga tinggi, melebar lagi di bawah.
    tie = 0.30 - 0.15 * np.exp(-((v - 0.66) / 0.20) ** 2) + 0.05 * np.exp(-(v / 0.12) ** 2)
    side = np.minimum(u, 1 - u)
    fold = 0.5 + 0.5 * np.sin(side / tie * 23 + 1.3 * np.sin(v * 5))
    cloth = np.array((0.80, 0.42, 0.27)) * (0.50 + 0.50 * fold[..., None])
    hang = smooth(0.006, -0.006, side - tie)[..., None]
    shade = 1 - 0.45 * np.exp(-np.maximum(side - tie, 0) / 0.035)[..., None]
    view = view * shade * (1 - hang) + cloth * hang
    band = smooth(0.022, 0.016, np.abs(v - 0.66))[..., None] * hang
    view = view * (1 - band) + np.array((0.90, 0.72, 0.36)) * band
    # Kisi kayu dan bayangannya.
    cross = np.minimum(np.abs(u - 0.5), np.abs(v - 0.5))
    edge = np.minimum(side, np.minimum(v, 1 - v))
    near = np.minimum(cross, edge)
    view *= 1 - 0.35 * np.exp(-np.maximum(near - 0.016, 0) / 0.018)[..., None]
    bar = smooth(0.0185, 0.0155, near)[..., None]
    view = view * (1 - bar) + np.array((0.86, 0.80, 0.70)) * (1.05 - 9 * np.minimum(near, 0.02)[..., None]) * bar
    views.append(view)
Image.fromarray((np.clip(np.hstack(views), 0, 1) * 255).astype(np.uint8)).save(os.path.join(OUT, "T_Jendela_D.png"))
print("TEKSTUR jendela")
