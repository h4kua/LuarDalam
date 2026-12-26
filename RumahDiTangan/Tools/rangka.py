"""Ukuran kerangka kartun Damar dan Kirana.

Dipakai oleh Blender (buat_tokoh.py) dan Unreal (unreal/tokoh.py), jadi hanya memakai Python biasa.
Arah semua tulang manekin tetap sama. Yang berubah hanya jarak tiap tulang dari induknya, supaya animasi manekin tetap bisa dipakai.
Ruang tokoh: Y+ depan, X+ kiri tokoh, Z atas, dalam cm.
"""
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
MANEKIN = {"damar": "SKM_Manny_Simple", "kirana": "SKM_Quinn_Simple"}
UKURAN = {
    # Kulkas berkaki pendek: badan dan bahu raksasa, kaki separuh, leher hampir hilang. Lengannya panjang supaya sampai memegang rumah di atas kepala.
    "damar": dict(paha=0.46, betis=0.46, pinggul=1.35, telapak=1.25, badan=1.06, leher=0.85, bahu=1.38, lengan=1.12, hasta=1.20, jari=1.30),
    # Bola wol bersepatu bot: badan dipendekkan, kaki sependek botnya.
    "kirana": dict(paha=0.36, betis=0.46, pinggul=0.95, telapak=1.0, badan=0.74, leher=0.62, bahu=1.0, lengan=0.80, hasta=0.80, jari=0.9),
}
MATA_KAKI = 8.2


def induk(name):
    """Tulang induk menurut nama manekin Unreal."""
    base, side = (name[:-2], name[-2:]) if name[-2:] in ("_l", "_r") else (name, "")
    fixed = {"pelvis": None, "spine_01": "pelvis", "neck_01": "spine_05", "neck_02": "neck_01", "head": "neck_02", "clavicle": "spine_05", "upperarm": "clavicle",
             "lowerarm": "upperarm", "hand": "lowerarm", "thigh": "pelvis", "calf": "thigh", "foot": "calf", "ball": "foot", "thumb_01": "hand"}
    if base in fixed:
        up = fixed[base]
        return up if up is None or up.startswith(("spine", "neck", "pelvis")) else up + side
    if base.startswith("spine_"):
        return f"spine_{int(base[-2:]) - 1:02d}"
    if "_twist_" in base:
        return base.split("_twist_")[0] + side
    if base.endswith("_metacarpal"):
        return "hand" + side
    finger, number = base.rsplit("_", 1) if base[-2:].isdigit() else (base, "")
    if finger in ("index", "middle", "ring", "pinky", "thumb"):
        return (f"{finger}_metacarpal" if number == "01" else f"{finger}_{int(number) - 1:02d}") + side
    return None


def faktor(name, u):
    base = name[:-2] if name[-2:] in ("_l", "_r") else name
    if base.startswith("spine"):
        return (1, 1, u["badan"])
    if base in ("neck_01", "neck_02", "head"):
        return (1, 1, u["leher"])
    if base == "upperarm":
        return (u["bahu"], 1, 1)
    if base == "thigh":
        return (u["pinggul"], 1, 1)
    if base == "ball":
        return (1, u["telapak"], 1)
    for key, names in (("paha", ("calf", "thigh_twist")), ("betis", ("foot", "calf_twist")), ("lengan", ("lowerarm", "upperarm_twist")), ("hasta", ("hand", "lowerarm_twist"))):
        if base == names[0] or base.startswith(names[1]):
            return (u[key],) * 3
    if "metacarpal" in base or base[-2:].isdigit():
        return (u["jari"],) * 3
    return (1, 1, 1)


def kerangka(who):
    """Letak baru semua tulang: nama ke [x, y, z]."""
    old = json.load(open(os.path.join(HERE, "model", "badan", MANEKIN[who] + ".json"), encoding="utf-8"))
    u, new = UKURAN[who], {"pelvis": list(old["pelvis"])}

    def place(name):
        if name not in new:
            up = induk(name)
            if up is None:
                new[name] = list(old[name])
            else:
                a, k = place(up), faktor(name, u)
                new[name] = [a[i] + (old[name][i] - old[up][i]) * k[i] for i in range(3)]
        return new[name]
    for name in old:
        place(name)
    # Turunkan seluruh badan sampai mata kaki kembali ke tinggi aslinya.
    drop = new["foot_l"][2] - MATA_KAKI
    for name in new:
        if name not in ("ik_foot_root", "ik_hand_root", "interaction", "center_of_mass"):
            new[name][2] -= drop
    for name, real in (("ik_foot_l", "foot_l"), ("ik_foot_r", "foot_r"), ("ik_hand_l", "hand_l"), ("ik_hand_r", "hand_r"), ("ik_hand_gun", "hand_r")):
        new[name] = list(new[real])
    return new


if __name__ == "__main__":
    for who in UKURAN:
        print(who, {k: [round(x, 1) for x in v] for k, v in kerangka(who).items() if k in ("pelvis", "spine_01", "spine_03", "spine_05", "neck_01", "head", "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "middle_03_l", "thumb_03_l", "thigh_l", "calf_l", "foot_l", "ball_l")})
