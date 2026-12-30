"""Jalur talang tebing di rangkaian 1, dalam cm terhadap UHouseStateSubsystem::GutterOrigin. Satu-satunya sumber angkanya.

Dipakai buat_talang.py (modelnya) dan menulis Source/RumahDiTangan/RdtGutterTrack.inl: python Tools/jalur_talang.py
"""
import math
import os

import numpy as np

STEP = 50.0
# Tiap ruas dimulai di sebuah dudukan. Potongannya: ("lurus", panjang) atau ("belok", derajat, jari-jari); belok positif = ke kanan.
# Halangan: (jenis, letak sepanjang ruas, arah). Celah +1 = sisi kanan rumah harus turun.
START, HEADING, TOP = (0.0, 0.0), 0.0, 4600.0
RUAS = [
    {"nama": "Halaman", "laju": 560, "turun": 0.118, "lewat": 1,
     "potong": [("lurus", 1500), ("belok", 42, 1000), ("lurus", 500), ("belok", -84, 1000), ("lurus", 500), ("belok", 42, 1000), ("lurus", 2300), ("belok", 178, 720), ("lurus", 500)],
     "halang": [("celah", 1050, 1), ("celah", 5900, -1)], "sambung": [6950]},
    {"nama": "Tikungan bambu", "laju": 620, "turun": 0.130, "lewat": 2,
     "potong": [("lurus", 1300), ("belok", -48, 850), ("lurus", 350), ("belok", 96, 850), ("lurus", 350), ("belok", -48, 850), ("lurus", 2100), ("belok", -178, 720), ("lurus", 500)],
     "halang": [("celah", 1000, -1), ("celah", 5600, 1)], "sambung": [6650]},
    {"nama": "Sambungan bocor", "laju": 660, "turun": 0.135, "lewat": 3,
     "potong": [("lurus", 3300), ("belok", 46, 900), ("lurus", 900), ("belok", -46, 900), ("lurus", 1900), ("belok", 178, 760), ("lurus", 300)],
     "halang": [("celah", 850, 1), ("celah", 2950, -1), ("celah", 6560, 1)], "sambung": [1900, 7600]},
    {"nama": "Turun ke lembah", "laju": 640, "turun": 0.11, "lewat": 4,
     "potong": [("lurus", 900)], "halang": [], "sambung": []},
    # Pilihan: badan condong ke kanan masuk talang curam, ke kiri masuk pipa panjang.
    {"nama": "Talang curam", "laju": 880, "turun": 0.21, "lewat": -1,
     "potong": [("belok", 13, 1700), ("lurus", 1900), ("belok", -13, 1700), ("lurus", 2300)], "halang": [("celah", 1550, -1), ("celah", 4550, 1)], "sambung": [3050]},
    {"nama": "Pipa landai", "laju": 600, "turun": 0.0, "lewat": -1,
     "potong": [("belok", -60, 800), ("lurus", 500), ("belok", 110, 800), ("lurus", 300), ("belok", -110, 800), ("lurus", 300), ("belok", 60, 800), ("lurus", 1700)],
     "halang": [("celah", 7100, 1)], "sambung": [6150]},
]


def ruas(at, yaw, z, item, akhir=None):
    """Titik tiap 50 cm: x, y, z, lengkung (1/cm, positif = belok ke kanan)."""
    points, bends, x, y = [(at[0], at[1])], [], at[0], at[1]
    want = []
    for part in item["potong"]:
        long = part[1] if part[0] == "lurus" else abs(math.radians(part[1])) * part[2]
        curve = 0.0 if part[0] == "lurus" else math.copysign(1.0 / part[2], part[1])
        want.append((long, curve))
    total = sum(w[0] for w in want)
    count = max(2, round(total / STEP))
    step, edge, s = total / count, np.cumsum([w[0] for w in want]), 0.0
    for i in range(count):
        # Sumbu Y Unreal ke kanan dari X, jadi belok kanan menambah yaw.
        curve = want[min(int(np.searchsorted(edge, s + step / 2, side="right")), len(want) - 1)][1]
        yaw += curve * step / 2
        x, y = x + math.cos(yaw) * step, y + math.sin(yaw) * step
        yaw += curve * step / 2
        points.append((x, y))
        bends.append(curve)
        s += step
    bends.append(bends[-1])
    # Lengkungnya dihaluskan, supaya rumahnya tidak disentak di awal tikungan.
    soft = np.convolve(np.pad(bends, 4, mode="edge"), np.ones(9) / 9, mode="valid")
    s = np.arange(count + 1) * step
    fall = item["turun"] if akhir is None else (z - akhir) / total
    # Di dekat dudukan talangnya hampir datar: mereka berhenti karena itu, bukan karena sihir.
    ease = np.minimum(1.0, np.minimum(s / 500.0 + 0.35, (total - s) / 500.0 + 0.25))
    drop = np.concatenate([[0], np.cumsum((ease[1:] + ease[:-1]) / 2 * step)])
    height = z - drop * fall * total / drop[-1]
    return {"xyz": np.column_stack([points, height]), "lengkung": soft, "s": s, "total": total, "yaw": yaw}


def tikungan(track):
    """Tiang di sisi luar tiap tikungan yang cukup tajam: (letak, sisi luar). Sisi +1 = kanan."""
    found, bend, i = [], track["lengkung"], 0
    while i < len(bend):
        if abs(bend[i]) > 0.0008:
            j = i
            while j < len(bend) and bend[j] * bend[i] > 0 and abs(bend[j]) > 0.0008:
                j += 1
            long = track["s"][j - 1] - track["s"][i]
            if long > 380:
                marks = [0.62] if long < 1500 else [0.4, 0.8]
                found += [(track["s"][i] + long * m, -1 if bend[i] > 0 else 1) for m in marks]
            i = j
        i += 1
    return found


def semua():
    at, yaw, z, made = START, math.radians(HEADING), TOP, []
    for index, item in enumerate(RUAS):
        if index == 5:
            fork, last = made[3], made[4]
            made.append(ruas(tuple(fork["xyz"][-1][:2]), fork["yaw"], fork["xyz"][-1][2], item, last["xyz"][-1][2]))
        else:
            made.append(ruas(at, yaw, z, item))
            at, yaw, z = tuple(made[-1]["xyz"][-1][:2]), made[-1]["yaw"], made[-1]["xyz"][-1][2]
        gates = [("Slit", s, side) for _, s, side in item["halang"]] + [("Joint", s, 0) for s in item["sambung"]] + [("Post", s, side) for s, side in tikungan(made[-1])]
        made[-1]["halang"] = sorted(gates, key=lambda g: g[1])
    return made


def tulis(made):
    out = ["// Dibuat oleh Tools/jalur_talang.py. Jangan diubah tangan.", ""]
    for i, track in enumerate(made):
        out.append(f"static const FGutterPoint GutterPoints{i}[] = {{")
        rows = [f"{{{x:.1f}, {y:.1f}, {z:.1f}, {b * 1e5:.2f}}}" for (x, y, z), b in zip(track["xyz"], track["lengkung"])]
        out += ["\t" + ", ".join(rows[k:k + 6]) + "," for k in range(0, len(rows), 6)]
        out.append("};")
        out.append(f"static const FGutterGate GutterGates{i}[] = {{" + ", ".join(f"{{EGutterGate::{kind}, {s:.0f}.0, {side}}}" for kind, s, side in track["halang"]) + ("};" if track["halang"] else "{EGutterGate::None, 0.0, 0}};"))
    out.append("static const FGutterLeg GutterLegs[] = {")
    for i, (item, track) in enumerate(zip(RUAS, made)):
        out.append(f"\t{{GutterPoints{i}, {len(track['xyz'])}, GutterGates{i}, {len(track['halang'])}, {track['total']:.1f}, {item['laju']}.0, {item['lewat']}}},")
    out += ["};", ""]
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Source", "RumahDiTangan", "RdtGutterTrack.inl")
    with open(path, "w", encoding="utf-8", newline="\n") as file:
        file.write("\n".join(out))


if __name__ == "__main__":
    made = semua()
    tulis(made)
    for item, track in zip(RUAS, made):
        a, b = track["xyz"][0], track["xyz"][-1]
        gaps = [round(float((q[1] - p[1]) / item["laju"]), 1) for p, q in zip(track["halang"], track["halang"][1:])]
        print(f"{item['nama']:18} {track['total'] / 100:5.0f} m {track['total'] / item['laju']:5.1f} dtk  dari {a.round()} ke {b.round()} yaw {math.degrees(track['yaw']):.0f}  jeda {gaps}  {[(k[0], round(float(s)), d) for k, s, d in track['halang']]}")
