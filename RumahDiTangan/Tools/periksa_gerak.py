"""Mencari gerak yang janggal dari catatan -RdtJejak: kaki licin, sendi melompat, badan membeku, kamera menyentak, tokoh pindah tiba-tiba, dan jatuh yang tidak mengikuti gravitasi.
    python periksa_gerak.py <jejak.csv> [berapa kejadian terparah yang ditampilkan]"""
import sys
import numpy as np

COLS = "t who beat scene ground pose hold sit x y z yaw v vz flx fly flz frx fry frz hlx hly hlz hrx hry hrz hx hy hz px py pz cx cy cz pitch cyaw roll base".split()


def load(path):
    rows = [r for r in (line.rstrip("\n").split(",") for line in open(path, encoding="utf-8", errors="replace")) if len(r) == len(COLS)]
    out = {}
    for who in "DK":
        mine = [r for r in rows if r[1] == who]
        data = {c: np.array([r[i] for r in mine], dtype=object if c in ("who", "base") else float) for i, c in enumerate(COLS)}
        out[who] = data
    return out


def runs(mask, t, least):
    """Rentang waktu saat mask benar terus selama paling sedikit 'least' detik."""
    out, start = [], None
    for i, on in enumerate(list(mask) + [False]):
        if on and start is None:
            start = i
        if not on and start is not None:
            if t[i - 1] - t[start] >= least:
                out.append((start, i - 1))
            start = None
    return out


def show(title, found, top):
    print(f"\n== {title}: {len(found)}")
    for worst, text in sorted(found, key=lambda f: -f[0])[:top]:
        print("  ", text)


def turn(a):
    return (np.diff(a) + 180) % 360 - 180


def main():
    data, top = load(sys.argv[1]), int(sys.argv[2]) if len(sys.argv) > 2 else 8
    for who, d in data.items():
        t = d["t"]
        if len(t) < 10:
            continue
        dt = np.maximum(np.diff(t), 1e-3)
        name = "Damar" if who == "D" else "Kirana"
        play = (d["scene"] == 0)
        same = (d["scene"][1:] == d["scene"][:-1]) & (d["beat"][1:] == d["beat"][:-1]) & (d["base"][1:] == d["base"][:-1])
        print(f"\n######## {name}: {t[-1]:.0f} detik, {play.mean():.0%} main, diam total {np.mean((d['v'] < 5) & play):.0%}")
        at = lambda i: f"detik {t[i]:.1f} bagian {int(d['beat'][i])} pose {int(d['pose'][i])} pijakan {d['base'][i]}"

        # Pindah tiba-tiba: jarak satu bingkai jauh melebihi kecepatannya.
        move = np.sqrt(np.diff(d["x"]) ** 2 + np.diff(d["y"]) ** 2 + np.diff(d["z"]) ** 2)
        speed = np.sqrt(d["v"][1:] ** 2 + d["vz"][1:] ** 2)
        jump = move - speed * dt * 1.6
        show("pindah tiba-tiba di tengah main (cm)", [(jump[i], f"{jump[i]:.0f} cm, {at(i + 1)}") for i in np.where((jump > 45) & play[1:] & play[:-1] & same)[0]], top)

        # Kaki licin: telapak yang lebih rendah sedang menapak, tetapi bergeser terhadap pijakannya.
        slide = []
        fl, fr = (np.stack([d[k + a] for a in "xyz"], 1) for k in ("fl", "fr"))
        low = np.where(fl[:, 2] < fr[:, 2], 0, 1)
        feet = np.stack([fl, fr], 1)
        step = np.linalg.norm(np.diff(feet, axis=0)[:, :, :2], axis=2)
        lift = np.abs(np.diff(feet, axis=0)[:, :, 2])
        k = low[1:]
        idx = np.arange(len(k))
        planted = (low[1:] == low[:-1]) & (d["ground"][1:] == 1) & (d["ground"][:-1] == 1) & (lift[idx, k] < 0.6) & same & play[1:]
        rate = step[idx, k] / dt
        for lo, hi, label in ((-1, 8, "sedang diam"), (60, 9999, "sedang jalan")):
            now = planted & (d["v"][1:] > lo) & (d["v"][1:] < hi)
            if now.sum():
                print(f"   kaki tumpu {label}: median geser {np.median(rate[now]):.0f} cm/dtk, 95% {np.percentile(rate[now], 95):.0f}, laju badan median {np.median(d['v'][1:][now]):.0f}")
        still = planted & (d["v"][1:] < 8) & (rate > 45)
        for a, b in runs(still, t[1:], 0.12):
            far = step[idx, k][a:b + 1].sum()
            slide.append((far, f"{far:.0f} cm selama {t[b + 1] - t[a + 1]:.2f} dtk, {at(a + 1)}"))
        show("kaki bergeser padahal badan diam", slide, top)

        # Sendi melompat: tangan, kepala, atau panggul pindah jauh dalam satu bingkai lalu berhenti (terhadap badan).
        for key, limit in (("hl", 26), ("hr", 26), ("h", 14), ("p", 12)):
            spot = np.stack([d[key + a] for a in "xyz"], 1)
            size = np.linalg.norm(np.diff(spot, axis=0), axis=1)
            # Dibandingkan dengan bingkai sebelum dan sesudahnya: gerak cepat yang wajar punya tetangga yang juga cepat.
            near = np.maximum(np.r_[0, size[:-1]], np.r_[size[1:], 0])
            pops = np.where((size > limit) & (size > near * 2.2) & play[1:] & play[:-1])[0]
            show({"hl": "tangan kiri", "hr": "tangan kanan", "h": "kepala", "p": "panggul"}[key] + " melompat dalam satu bingkai", [(size[i], f"{size[i]:.0f} cm, {at(i + 1)}") for i in pops], top // 2)

        # Membeku: tidak ada satu tulang pun yang bergerak.
        bones = np.stack([d[k + a] for k in ("hl", "hr", "h", "p") for a in "xyz"], 1)
        calm = np.abs(np.diff(bones, axis=0)).max(1) < 0.05
        show("badan membeku lebih dari 1 detik", [(t[b] - t[a], f"{t[b] - t[a]:.1f} dtk, {at(a + 1)}, adegan {int(d['scene'][a + 1])}") for a, b in runs(calm, t[1:], 1.0)], top)

        # Jatuh bebas: percepatan ke bawah saat di udara, seharusnya mirip di semua lompatan.
        air = (d["ground"][1:] == 0) & (d["ground"][:-1] == 0) & play[1:] & same & (d["pose"][1:] < 0)
        fall = np.diff(d["vz"]) / dt
        good = air & (np.abs(fall) > 50)
        if good.sum() > 10:
            print(f"   gravitasi saat melayang: median {np.median(fall[good]):.0f} cm/dtk2, 5% {np.percentile(fall[good], 5):.0f}, 95% {np.percentile(fall[good], 95):.0f}")
        show("melayang lebih dari 1,6 detik", [(t[b] - t[a], f"{t[b] - t[a]:.1f} dtk, {at(a + 1)}") for a, b in runs((d["ground"] == 0) & play & (d["pose"] < 0), t, 1.6)], top)

        # Kamera: pusing datang dari putaran cepat, sentakan, dan gambar yang miring.
        yaw, pit = np.abs(turn(d["cyaw"])) / dt, np.abs(np.diff(d["pitch"])) / dt
        spin = np.hypot(yaw * np.cos(np.radians(d["pitch"][1:])), pit)
        eye = np.sqrt(np.diff(d["cx"]) ** 2 + np.diff(d["cy"]) ** 2 + np.diff(d["cz"]) ** 2)
        smooth = play[1:] & play[:-1] & same
        print(f"   kamera: putaran 95% {np.percentile(spin[smooth], 95):.0f} derajat/dtk, 99,5% {np.percentile(spin[smooth], 99.5):.0f}, miring terbesar {np.abs(d['roll'][play]).max():.1f} derajat")
        near = np.maximum(np.r_[0, eye[:-1]], np.r_[eye[1:], 0])
        show("kamera meloncat dalam satu bingkai", [(eye[i], f"{eye[i]:.0f} cm, {at(i + 1)}") for i in np.where((eye > 40) & (eye > near * 2.5) & smooth)[0]], top)
        near = np.maximum(np.r_[0, spin[:-1]], np.r_[spin[1:], 0])
        show("kamera menyentak putar", [(spin[i], f"{spin[i] * dt[i]:.0f} derajat, {at(i + 1)}") for i in np.where((spin * dt > 6) & (spin > near * 2.5) & smooth)[0]], top)
        fast = [(np.max(spin[a:b + 1]), f"{np.max(spin[a:b + 1]):.0f} derajat/dtk selama {t[b + 1] - t[a + 1]:.1f} dtk, {at(a + 1)}") for a, b in runs((spin > 150) & smooth, t[1:], 0.4)]
        show("kamera berputar cepat lebih dari 0,4 detik", fast, top)


main()
