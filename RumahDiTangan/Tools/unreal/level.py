"""Menyusun level dari nol: bagian dalam rumah, halaman Nenek, dan cahaya senja. Aman dijalankan ulang.

Jalankan di editor yang terbuka: python Tools/mcp/py.py Tools/unreal/level.py
Level selalu disusun ulang, jadi ubah skrip ini, bukan levelnya. Urutan lengkap: bahan.py, model.py, tokoh.py, level.py.
"""
import json
import math
import random
import sys

import unreal

sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Tools")
sys.modules.pop("denah", None)
import denah

MAP = "/Game/Maps/UjiMiring"
INTERIOR = unreal.Vector(50000, 0, -10000)  # samakan dengan HouseStateSubsystem.cpp
ATTIC = unreal.Vector(50000, 30000, -10000)
GIANT = unreal.Vector(*denah.RUANG_RAKSASA)
CELLAR = unreal.Vector(*denah.RUANG_GUDANG)
STAIRS = unreal.Vector(*denah.RUANG_TANGGA)
SPRING = unreal.Vector(*denah.RUANG_SUMBER)
HOUSE_X, GATE_X = 900.0, 2400.0
assets = unreal.EditorAssetLibrary
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
rng = random.Random(4)
V, R = unreal.Vector, unreal.Rotator
mesh_of = lambda name: assets.load_asset(f"/Game/Model/{name}")
material_of = lambda name: assets.load_asset(f"/Game/Material/{name}")


def ramp(a, b, x):
    t = min(max((x - a) / (b - a), 0), 1)
    return t * t * (3 - 2 * t)


def path_y(x):
    """Tengah jalan setapak. Samakan dengan buat_halaman.py."""
    return 26 * math.sin(x * 0.0042 + 0.6) * ramp(-300, 100, x) * ramp(2300, 1900, x)


def spawn(cls, location, rotation=None, label=None, outside=False):
    actor = actors.spawn_actor_from_class(cls, location, rotation or R(0, 0, 0))
    if label:
        actor.set_actor_label(label)
    if outside:
        actor.set_editor_property("tags", ["Luar"])
    return actor


def put(name, location, yaw=0.0, scale=1.0, label=None, outside=False, solid=True, material=None):
    actor = spawn(unreal.StaticMeshActor, location, R(0, 0, yaw), label or name[3:], outside)
    part = actor.static_mesh_component
    part.set_static_mesh(mesh_of(name) if name.startswith("SM_") else assets.load_asset(name))
    if material:
        part.set_material(0, material_of(material))
    if not solid:
        # Lewat profil: set_collision_enabled saja akan kembali ke bawaan model saat level dimuat.
        part.set_collision_profile_name("NoCollision")
    if name == "SM_Pijakan":
        # Tidak menahan badan, tetapi telapak kaki menapak di atasnya (URdtBody::FeelGround).
        part.set_collision_profile_name("Custom")
        part.set_collision_enabled(unreal.CollisionEnabled.QUERY_ONLY)
        part.set_collision_response_to_all_channels(unreal.CollisionResponseType.ECR_IGNORE)
        part.set_collision_response_to_channel(unreal.CollisionChannel.ECC_DESTRUCTIBLE, unreal.CollisionResponseType.ECR_BLOCK)
    if outside:
        # Bayangan daun tidak ikut bergoyang. Menghitungnya ulang setiap bingkai memakan 1 ms GPU lebih.
        part.set_editor_property("shadow_cache_invalidation_behavior", unreal.ShadowCacheInvalidationBehavior.RIGID)
    actor.set_actor_scale3d(V(*scale) if isinstance(scale, tuple) else V(scale, scale, scale))
    return actor


def part(actor, prop, name):
    actor.get_editor_property(prop).set_static_mesh(mesh_of(name))


def interior():
    inside = lambda x, y, z: INTERIOR + V(x, y, z)
    put("SM_Ruang", INTERIOR, label="Dalam_Ruang")
    # Atap dan fondasi hanya bingkai pandangan, tanpa bayangan. Atap disembunyikan oleh kamera Kirana saat ia melihat dari atas.
    for name in ("SM_AtapBuka", "SM_FondasiBuka"):
        frame = put(name, INTERIOR, label="Dalam_" + name[3:], solid=False)
        frame.static_mesh_component.set_editor_property("cast_shadow", False)
        frame.set_editor_property("tags", ["BingkaiAtap" if name == "SM_AtapBuka" else "Bingkai"])
    put("SM_Saklar", inside(600, -165, 120), label="Dalam_Saklar", solid=False)
    # Kulit tebal yang tak terlihat: menahan matahari dan memberi Lumen dinding yang rapat.
    for side in ("Belakang", "Depan", "Kiri", "Kanan", "Atas", "Lantai", "Lubang"):
        shell = put("SM_Kulit_" + side, INTERIOR, label="Dalam_Kulit_" + side, solid=False).static_mesh_component
        shell.set_visibility(False)
        shell.set_editor_property("cast_hidden_shadow", True)
        shell.set_editor_property("affect_indirect_lighting_while_hidden", True)

    cabinet = spawn(unreal.SlidingCabinet, INTERIOR, label="Dalam_Bufet")
    part(cabinet, "mesh", "SM_Bufet")
    part(cabinet, "beams", "SM_Balok")
    spawn(unreal.HouseKitchen, INTERIOR, label="Dalam_Dapur")
    for x in (-350, 400):
        lamp = spawn(unreal.HangingLamp, inside(x, -40, 320), label="Dalam_Lampu")
        part(lamp, "mesh", "SM_Lampu")

    # Perabot Nenek. Yang menggantung dan kursi goyang mengayun mengikuti kemiringan rumah.
    put("SM_Isi", INTERIOR, label="Dalam_Isi")
    for name, x, y, z, yaw in (("SM_GantungDaun", -505, -150, 320, 0), ("SM_GantungDaunB", -210, -205, 320, 90), ("SM_GantungBurung", -285, -120, 320, 15), ("SM_GantungBumbu", 480, -165, 320, 10),
                               ("SM_GantungDaunB", 575, 170, 320, 200), ("SM_KursiGoyang", -528, 150, 110, -62)):
        item = spawn(unreal.HangingLamp, inside(x, y, z), R(0, 0, yaw), "Dalam_" + name[3:])
        part(item, "mesh", name)
        item.mesh.set_editor_property("cast_shadow", True)
        for key in ("dim_intensity", "bright_intensity"):
            item.set_editor_property(key, 0.0)
        item.light.set_visibility(False)
        item.set_editor_property("rocks", name == "SM_KursiGoyang")
    # Kursi goyang hanya gambar, jadi yang menahan Kirana dan mainan adalah balok tak terlihat ini.
    block = put("/Engine/BasicShapes/Cube", inside(-528, 150, 45), -62, (0.56, 0.62, 0.9), "Dalam_KursiGoyang_Padat")
    block.set_actor_hidden_in_game(True)

    light, medium = unreal.HouseWeight.RINGAN, unreal.HouseWeight.SEDANG
    for name, weight, x, y, yaw, paint in (("SM_Toples", light, -480, -120, 0, None), ("SM_Toples", light, 330, -120, 0, None), ("SM_Toples", light, -360, -180, 0, None),
                                           ("SM_Apel", light, -400, 215, 0, None), ("SM_Apel", light, -330, -130, 0, None), ("SM_Apel", light, 420, 95, 0, None),
                                           ("SM_Benang", light, -440, 190, 0, None), ("SM_BenangB", light, -250, 100, 40, None), ("SM_Buku", light, -345, 165, 25, None),
                                           ("SM_Buku", light, -270, -175, -15, "MI_Cat_Hijau"), ("SM_Buku", light, 240, -90, 60, "MI_Cat_Biru"), ("SM_Cangkir", light, -300, 95, 120, None),
                                           ("SM_Cangkir", light, 285, 95, 30, None), ("SM_Mobil", light, -390, 120, 15, None), ("SM_Beruang", light, -300, 215, -20, None),
                                           ("SM_Kursi", medium, -240, -115, 200, None), ("SM_Kursi", medium, 250, 105, -70, None)):
        prop = spawn(unreal.HouseProp, inside(x, y, 2), R(0, 0, yaw), "Dalam_" + name[3:])
        part(prop, "mesh", name)
        if paint:
            prop.mesh.set_material(0, material_of(paint))
        prop.get_editor_property("house_gravity").set_editor_property("weight", weight)


def big(name, x=0.0, y=0.0, z=0.0, yaw=0.0, solid=True, scale=denah.BESAR):
    """Benda diam di ruang raksasa. Letaknya dalam cm rumah. Label Raksasa membuatnya ikut disembunyikan saat Kirana berukuran biasa."""
    actor = put(name, GIANT + V(x, y, z) * denah.BESAR, yaw, scale, "Raksasa_" + name[3:], solid=solid)
    actor.set_editor_property("tags", ["Raksasa"])
    return actor


def toy(name, where, yaw=0.0, scale=1.0, label="Mainan", outside=False, paint=None):
    """Mainan ringan yang bisa ditendang. Tidak pernah menghalangi jalan, dan ikut terpental saat rumahnya terguncang."""
    prop = spawn(unreal.HouseProp, where, R(0, 0, yaw), label + "_" + name[3:], outside)
    part(prop, "mesh", name)
    prop.set_actor_scale3d(V(scale, scale, scale))
    if paint:
        prop.mesh.set_material(0, material_of(paint))
    return prop


def giant_room():
    big("SM_Ruang")
    for side in ("Belakang", "Depan", "Kiri", "Kanan", "Atas", "Lantai", "Lubang"):
        shell = big("SM_Kulit_" + side, solid=False).static_mesh_component
        shell.set_visibility(False)
        shell.set_editor_property("cast_hidden_shadow", True)
        shell.set_editor_property("affect_indirect_lighting_while_hidden", True)
    for name in ("SM_AtapBuka", "SM_FondasiBuka"):
        big(name, solid=False).static_mesh_component.set_editor_property("cast_shadow", False)
    # Perabotnya hanya gambar. Yang menahan Kirana adalah balok tak terlihat dari denah, supaya kolongnya bisa dijelajahi.
    big("SM_Isi", solid=False)
    big("SM_Dapur", solid=False)
    big("SM_Raksasa")
    big("SM_Bufet", 50, 0, -90, solid=False)
    # Bufet yang menutup lubang: permukaannya rata lantai, celah tipis di kedua ujungnya ikut tertutup.
    for x0, y0, z0, x1, y1, z1 in denah.PADAT + ((322, -235, 0, 378, -177, 86), (-104, -60, -6, 204, 60, 0), (-556, 122, 0, -500, 178, 90)):
        wide = (x1 - x0, y1 - y0, z1 - z0)
        block = put("/Engine/BasicShapes/Cube", GIANT + V((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2) * denah.BESAR, 0, tuple(q * denah.BESAR / 100 for q in wide), "RaksasaPadat")
        block.set_actor_hidden_in_game(True)
        block.static_mesh_component.set_visibility(False)
        block.static_mesh_component.set_editor_property("affect_distance_field_lighting", False)
    big("SM_KursiGoyang", -528, 150, 110, -62, False)
    big("SM_Helm", -540, -196, denah.RAK[4], 20)
    big("SM_Celengan", *denah.CELENGAN)
    big("SM_BantalPantul", *denah.BANTAL[:2])
    big("SM_Beruang", -440, 224, 0, 190)
    big("SM_Apel", -232, 226, 0, 40)
    big("SM_Cangkir", -560, -52, 0, 30)
    big("SM_Buku", 330, 60, 0, 25)
    big("SM_Toples", 470, -60, 0, 0)
    big("SM_KotakFoto", *denah.KOTAK_FOTO, scale=1.0)
    for name, x, y, yaw in (("SM_Lampu", -350, -40, 0), ("SM_Lampu", 400, -40, 0), ("SM_GantungDaun", -505, -150, 0), ("SM_GantungBumbu", 480, -165, 10), ("SM_GantungDaunB", 575, 170, 200)):
        big(name, x, y, 320, yaw, False)
    # Pintu-pintu dan tungku yang sama dengan ruang biasa, supaya jelas ini ruangan yang tadi. Tutupnya dipipihkan supaya bisa dilangkahi.
    big("SM_LubangGudang", *denah.LUBANG_GUDANG, solid=False, scale=(denah.BESAR, denah.BESAR, 1.5))
    big("SM_TutupGudang", denah.LUBANG_GUDANG[0], denah.LUBANG_GUDANG[1] - 46, 0.9, solid=False, scale=(denah.BESAR, denah.BESAR, 1.5))
    big("SM_TungkuSup", *denah.TUNGKU, solid=False)
    big("SM_PintuLoteng", 270, 60, 319, solid=False)
    big("SM_TutupLoteng", 270, 28, 314, solid=False)
    # Kancing jahit Nenek yang tercecer. Untuk Kirana mungil besarnya sebesar bola, dan ikut meluncur saat rumahnya miring.
    for x, y, name, size, paint in ((-300, 40, "SM_Apel", 2.6, None), (-250, 118, "SM_Benang", 2.0, None), (-395, 20, "SM_BenangB", 1.8, None), (-120, 90, "SM_Benang", 2.2, None), (300, -20, "SM_Apel", 3.0, None), (275, 110, "SM_BenangB", 2.0, None)):
        toy(name, GIANT + V(x, y, 1) * denah.BESAR, 40, size, "Raksasa").set_editor_property("tags", ["Raksasa"])
    spawn(unreal.RdtGiantRoom, GIANT, label="Raksasa_Permainan")


def scatter(name, places, label, far, shadow=False):
    actor = spawn(unreal.RdtScatter, V(0, 0, 0), label="Tebar_" + label, outside=True)
    parts = actor.get_editor_property("parts")
    parts.set_static_mesh(mesh_of(name))
    parts.set_editor_property("cast_shadow", shadow)
    parts.set_editor_property("affect_distance_field_lighting", False)
    parts.set_editor_property("affect_dynamic_indirect_lighting", False)
    parts.set_cull_distances(int(far * 0.6), int(far))
    # Titik di lembah membawa tinggi tanahnya sendiri sebagai angka keempat.
    parts.add_instances([unreal.Transform(V(x, y, (high[0] if high else 0) - 0.5), R(0, 0, rng.uniform(0, 360)), V(s, s, s * rng.uniform(0.85, 1.2))) for x, y, s, *high in places], False, False)
    return len(places)


def on_house(x, y, margin=0):
    return abs(x - HOUSE_X) < 262 + margin and abs(y) < 612 + margin


def free_of_garden(x, y, margin=0.0):
    """Titik di kebun yang tidak tertutup jalan, bedeng, atau mainan."""
    round_ = lambda c, r: math.hypot(x - c[0], y - c[1]) > r + margin
    return denah.ke_cabang(x, y) > 48 + margin and not denah.di_bedeng(x, y) and round_(denah.SUMUR, 96) and round_(denah.KANDANG, 92) and round_(denah.AYUNAN, 60) and round_(denah.KARDUS, 74)


def garden():
    """Kebun samping: mainan lama Damar dan Kirana, ayam, dan kardus Oyen. Yang bergerak dipasang oleh RdtGarden."""
    x0, x1, y0, y1 = denah.KEBUN
    out = lambda name, spot, yaw=0.0, scale=1.0, solid=True: put(name, V(spot[0], spot[1], 0), yaw, scale, "Kebun_" + name[3:], True, solid)
    out("SM_PagarPintu", (denah.KEBUN_X, y0), 90)
    for i in range(8):
        out("SM_Pagar", (x0 + 150 + i * 300, y1), 90)
    for i in range(6):
        for x in (x0, x1):
            out("SM_Pagar", (x, y0 + 150 + i * 300), 0)
    out("SM_Pagar", (2480, y0), 90, (1, 0.5, 1))
    out("SM_RangkaAyun", denah.AYUNAN)
    out("SM_Sumur", denah.SUMUR)
    out("SM_Sepeda", denah.SEPEDA, 180, solid=False)
    out("SM_Kandang", denah.KANDANG, 180)
    out("SM_Orangan", denah.ORANGAN, -20, solid=False)
    out("SM_KameraTua", denah.KAMERA, -17)
    for spot in denah.BEDENG:
        out("SM_Bedeng", spot, rng.choice((0, 180)), solid=False)
    # Batu pijakan sampai ke tiap mainan.
    for (ax, ay), (bx, by) in denah.CABANG:
        long = math.hypot(bx - ax, by - ay)
        s = 70.0
        while s < long - 60:
            x, y = ax + (bx - ax) * s / long, ay + (by - ay) * s / long
            if abs(y - y0) > 40:
                out("SM_Pijakan", (x + rng.uniform(-12, 12), y + rng.uniform(-12, 12)), rng.uniform(0, 360), rng.uniform(0.75, 1.1), False)
            s += rng.uniform(62, 80)
    for name, x, y, s in (("SM_Pohon_B", 250, 2470, 1.1), ("SM_Pohon_A", 2465, 2475, 1.05), ("SM_Pohon_B", 245, 890, 0.8)):
        out(name, (x, y), rng.uniform(0, 360), s)
    for x, y, s in ((640, 1590, 1.0), (905, 1800, 0.85), (1500, 2330, 1.1), (1215, 2320, 0.95), (2330, 1240, 0.9), (1440, 850, 1.0), (1270, 850, 1.0), (1830, 2010, 0.9)):
        out("SM_Pot", (x, y), rng.uniform(0, 360), s)
    for i in range(26):
        side = rng.randrange(3)
        spot = (rng.uniform(260, 2450), y1 - rng.uniform(34, 60)) if side == 0 else (x0 + rng.uniform(34, 60), rng.uniform(950, 2450)) if side == 1 else (x1 - rng.uniform(34, 60), rng.uniform(950, 2450))
        out(rng.choice(("SM_Semak_A", "SM_Semak_B")), spot, rng.uniform(0, 360), rng.uniform(0.7, 1.15), False)
    for x, y, s in ((2420, 1700, 1.5), (330, 2050, 1.3), (1700, 2440, 1.2)):
        out(rng.choice(("SM_Batu_A", "SM_Batu_B")), (x, y), rng.uniform(0, 360), s, False)
    out("SM_Kursi", (1010, 1375), 150)
    spawn(unreal.RdtGarden, V(0, 0, 0), label="Kebun_Permainan", outside=True)


def wall(x0, y0, x1, y1):
    """Dinding tak terlihat setinggi 9 meter yang hanya menahan tokoh, bukan kamera atau cahaya."""
    block = put("/Engine/BasicShapes/Cube", V((x0 + x1) / 2, (y0 + y1) / 2, 150), 0, (max(0.2, abs(x1 - x0) / 100), max(0.2, abs(y1 - y0) / 100), 9), "Luar_Batas")
    block.static_mesh_component.set_visibility(False)
    block.set_actor_hidden_in_game(True)
    block.static_mesh_component.set_collision_profile_name("InvisibleWall")


def valley():
    """Lembah di selatan halaman, tempat Damar menjelajah tanpa rumah di kepalanya. Yang bergerak dipasang oleh RdtValley."""
    base, land = denah.DASAR, denah.tinggi_lembah
    out = lambda name, x, y, z=None, yaw=0.0, scale=1.0, solid=True: put(name, V(x, y, land(x, y) - 2 if z is None else z), yaw, scale, "Lembah_" + name[3:], True, solid)
    out("SM_Tunggul", *denah.TUNGGUL, 0)
    out("SM_PohonGagak", *denah.POHON_GAGAK, base)
    cliff = out("SM_Tebing", (denah.TEBING[0] + denah.TEBING[1]) / 2, denah.TEBING[2], base)
    # Retakannya lebih halus daripada bentuk kasar yang dipakai Lumen. Kalau ikut dihitung, tebingnya membayangi dirinya sendiri dan jadi hitam pekat.
    cliff.static_mesh_component.set_editor_property("affect_distance_field_lighting", False)
    out("SM_PulauBatu", *denah.PULAU[:2], base)
    out("SM_TiangLuncur", 620, -1420, base)
    out("SM_AirSungai", 0, 0, 0, solid=False)
    # Pagar tak terlihat: di belakang pagar halaman, dan di lereng lembah sebelum bibirnya.
    x0, x1, y0, y1 = denah.LEMBAH
    for a in ((-900, 772, 1185, 772), (1525, 772, 2400, 772), (-900, -772, 1185, -772), (1525, -772, x1 - 140, -772), (-912, -772, -912, -100), (-912, 100, -912, 772), (2412, -772, 2412, -260), (2412, 260, 2412, 772),
              # Di luar gerbang hanya ada jalan berkabut. Tanpa ini Damar bisa berjalan sampai ke bukit.
              (2412, -262, 2800, -262), (2412, 262, 2800, 262), (2800, -262, 2800, 262),
              (x0 + 150, y0 + 130, x0 + 150, -772), (x1 - 150, y0 + 130, x1 - 150, -772), (x0 + 150, y0 + 130, x1 - 150, y0 + 130)):
        wall(*a)
    # Celah sempit di belakang tebing dan di sisi kirinya ditutup rapat. Yang jatuh ke situ terjepit di antara batu dan dinding.
    wall(denah.TEBING[0] - 6, y0 + 120, denah.TEBING[1] + 6, denah.TEBING[2] - 238)
    for name, x, y, s in (("SM_Pohon_A", 430, -1130, 1.2), ("SM_Pohon_B", 2520, -1180, 1.15), ("SM_Pohon_A", 2470, -2640, 1.3), ("SM_Pohon_B", 520, -2720, 1.2), ("SM_Pohon_B", 640, -960, 0.85), ("SM_Pohon_A", 2560, -1640, 1.0)):
        out(name, x, y, None, rng.uniform(0, 360), s)
    for x in range(0, 2900, 190):
        x_, y_ = x + rng.uniform(-60, 60), -3330 - rng.uniform(0, 300)
        tree = (rng.choice(("SM_Pohon_A", "SM_Pohon_B")), x_, y_, land(x_, y_) - 10, rng.uniform(0, 360), rng.uniform(1.1, 1.7), False)
        # Jangan menaungi sawah titipan: tajuknya menutup layar Kirana waktu ia memegang layangan.
        if not denah.di_titip(tree[1], tree[2], 260):
            out(*tree)
    for y in range(-3200, -1000, 260):
        for x in (-120 - rng.uniform(0, 260), 2990 + rng.uniform(0, 260)):
            tree = (rng.choice(("SM_Pohon_A", "SM_Pohon_B")), x, y + rng.uniform(-70, 70), -10, rng.uniform(0, 360), rng.uniform(1.0, 1.6), False)
            # Jangan menaungi sawah titipan: tajuknya menutup layar Kirana waktu ia memegang layangan.
            if not denah.di_titip(tree[1], tree[2], 260):
                out(*tree)
    # Ujung sungai dan kolam ditutup batu besar. Tanpa ini Damar bisa memutar dan melewati teka-teki teratainya.
    for x0_, x1_ in ((x0 + 150, 372), (2420, x1 - 150)):
        wall(x0_, denah.SUNGAI_Y, x1_, denah.SUNGAI_Y)
        for k, x in enumerate(range(int(x0_) + 20, int(x1_) + 40, 62)):
            out("SM_Batu_B" if k % 2 else "SM_Batu_A", x, denah.SUNGAI_Y + (22 if k % 2 else -22), land(x, denah.SUNGAI_Y) - 14, 70.0 * k, 3.4 + 0.5 * (k % 3), False)
            out("SM_Semak_B" if k % 2 else "SM_Semak_A", x + 26, denah.SUNGAI_Y + (120 if k % 2 else -120), land(x + 26, denah.SUNGAI_Y + (120 if k % 2 else -120)) - 6, 50.0 * k, 1.5, False)
    # Tepi air: batu, semak, dan rumput tinggi.
    for i in range(46):
        x = rng.uniform(1230, 2620)
        y = denah.SUNGAI_Y + rng.choice((-1, 1)) * (denah.SUNGAI_LEBAR + rng.uniform(4, 26))
        if i % 3 == 0:
            a = rng.uniform(0, 2 * math.pi)
            x, y = denah.KOLAM[0] + math.cos(a) * (denah.KOLAM[2] + rng.uniform(4, 24)), denah.KOLAM[1] + math.sin(a) * (denah.KOLAM[2] + rng.uniform(4, 24))
        # Tempat melompat ke teratai dan ke batang kayu dibiarkan lapang.
        if abs(x - 1870) < 150 or abs(x - 1400) < 170:
            continue
        out(rng.choice(("SM_Batu_A", "SM_Batu_B", "SM_Semak_A", "SM_Semak_B")), x, y, None, rng.uniform(0, 360), rng.uniform(0.6, 1.2), False)
    for i in range(40):
        x, y = rng.uniform(300, 2600), rng.choice((rng.uniform(-1500, -960), rng.uniform(-3050, -2560)))
        if denah.ke_jalan_lembah(x, y) > 130 and not 1000 < x < 2060 or y > -1500 and denah.ke_jalan_lembah(x, y) > 160:
            out(rng.choice(("SM_Semak_A", "SM_Semak_B", "SM_Batu_A")), x, y, None, rng.uniform(0, 360), rng.uniform(0.7, 1.2), False)
    # Bekas tempat piknik Kakek dan Nenek.
    out("SM_Kursi", 2330, -2520, None, 130)
    out("SM_Pot", 2395, -2585, None, 0, 1.1)
    out("SM_Pot", 2270, -2440, None, 0, 0.9)
    for (ax, ay), (bx, by) in denah.CABANG_LEMBAH:
        long, s = math.hypot(bx - ax, by - ay), 40.0
        while s < long:
            x, y = ax + (bx - ax) * s / long, ay + (by - ay) * s / long
            if y < -700:
                step = out("SM_Pijakan", x + rng.uniform(-12, 12), y + rng.uniform(-12, 12), None, rng.uniform(0, 360), rng.uniform(0.75, 1.1), False)
                step.set_actor_location(V(x, y, land(x, y)), False, False)
                # Rebah mengikuti lereng jalan.
                step.set_actor_rotation(R(math.degrees(math.atan2(land(x, y - 20) - land(x, y + 20), 40)), 0, step.get_actor_rotation().yaw), False)
            s += rng.uniform(62, 80)
    grass, tall, flowers = [], [], []
    for i in range(int((x1 - x0) / 44)):
        for j in range(int((y1 - y0) / 44)):
            x, y = x0 + (i + rng.random()) * 44, y0 + (j + rng.random()) * 44
            if denah.sungai(x, y) > 0.1 or denah.ke_jalan_lembah(x, y) < 58 + rng.uniform(-8, 12) or 990 < x < 2060 and -3040 < y < -2790 or math.hypot(x - 2150, y + 1470) < 40:
                continue
            (tall if rng.random() < 0.45 else grass).append((x, y, rng.uniform(0.85, 1.35), land(x, y) - 1))
    for _ in range(26):
        cx, cy = rng.uniform(260, 2600), rng.uniform(-3080, -960)
        for _ in range(rng.randint(5, 12)):
            x, y = cx + rng.gauss(0, 44), cy + rng.gauss(0, 40)
            if denah.di_lembah(x, y) and denah.sungai(x, y) < 0.05 and denah.ke_jalan_lembah(x, y) > 66 and not (990 < x < 2060 and -3040 < y < -2790):
                flowers.append((x, y, rng.uniform(0.85, 1.3), land(x, y) - 1))
    total = scatter("SM_Rumput_B", grass, "Lembah_Pendek", 3200) + scatter("SM_Rumput_C", tall, "Lembah_Tinggi", 3600)
    for k, kind in enumerate("ABC"):
        total += scatter("SM_Bunga_" + kind, flowers[k::3], "Lembah_Bunga_" + kind, 3600)
    spawn(unreal.RdtValley, V(0, 0, 0), label="Lembah_Permainan")
    spawn(unreal.RdtCellar, V(0, 0, 0), label="Gudang_Permainan")
    return total


def attic():
    """Loteng: bengkel Kakek, dua kali lebih lapang daripada ruang bawah."""
    at = lambda x, y, z: ATTIC + V(x, y, z)
    for name in ("SM_Loteng", "SM_LotengIsi", "SM_LotengRak"):
        put(name, ATTIC, label="Loteng_" + name[3:])
    shell = put("SM_Kulit_Loteng", ATTIC, label="Loteng_Kulit", solid=False).static_mesh_component
    shell.set_visibility(False)
    shell.set_editor_property("cast_hidden_shadow", True)
    shell.set_editor_property("affect_indirect_lighting_while_hidden", True)
    for name, x, y, z, yaw in (("SM_KotakFoto", -840, -320, 0, 0), ("SM_GambarKrayon", -310, -420, 0, 0), ("SM_PerahuKertas", -20, -430, 26, 0), ("SM_Helm", 296, -476, 49, 0)):
        put(name, at(x, y, z), yaw, 1, "Loteng_" + name[3:], solid=name == "SM_KotakFoto")
    for name, x, y, yaw in (("SM_Cangkir", -480, 40, 30), ("SM_Buku", -420, -150, 70), ("SM_Buku", 90, 250, -20), ("SM_Benang", -180, 90, 0), ("SM_Apel", 420, 120, 0), ("SM_Mobil", 300, -60, 35), ("SM_Toples", 620, 190, 0), ("SM_Beruang", 760, -170, 150)):
        toy(name, at(x, y, 2), yaw, label="Loteng")
    for x, y, power in ((-560, 0, 26.0), (120, 60, 30.0), (720, 0, 22.0)):
        lamp = spawn(unreal.PointLight, at(x, y, 330), label="Loteng_Cahaya").light_component
        lamp.set_mobility(unreal.ComponentMobility.MOVABLE)
        set_all(lamp, intensity_units=unreal.LightUnits.CANDELAS, intensity=power, use_temperature=True, temperature=3700.0, attenuation_radius=900.0, source_radius=18.0, cast_shadows=False)


def cellar():
    """Gudang bawah: remang, diterangi lampu minyak dan satu jendela kecil. Yang bergerak dipasang oleh RdtCellar."""
    at = lambda x, y, z: CELLAR + V(x, y, z)
    for name in ("SM_Gudang", "SM_GudangIsi"):
        put(name, CELLAR, label="Gudang_" + name[3:])
    shell = put("SM_Kulit_Gudang", CELLAR, label="Gudang_Kulit", solid=False).static_mesh_component
    shell.set_visibility(False)
    shell.set_editor_property("cast_hidden_shadow", True)
    shell.set_editor_property("affect_indirect_lighting_while_hidden", True)
    for name, x, y, z, yaw in (("SM_Toples", -930, 160, 302, 0), ("SM_Apel", -1010, -80, 302, 0), ("SM_Apel", -960, 40, 302, 0), ("SM_Toples", 900, -200, 272, 0), ("SM_Cangkir", 960, 130, 272, 50), ("SM_Apel", 870, 60, 272, 0),
                               ("SM_Apel", -300, -200, 2, 0), ("SM_Benang", 150, 60, 2, 0), ("SM_Toples", -640, 150, 2, 0)):
        toy(name, at(x, y, z), yaw, label="Gudang")
    for x, y, z, power, heat, reach in ((-660, 440, 350, 10.0, 3400.0, 900.0), (660, 440, 350, 10.0, 3400.0, 900.0), (-1000, -60, 480, 6.0, 3800.0, 900.0),
                                        (0, -360, 470, 26.0, 3300.0, 1000.0), (980, -330, 500, 15.0, 6800.0, 760.0), (-300, 160, 330, 5.0, 3900.0, 800.0), (420, 160, 330, 5.0, 3900.0, 800.0)):
        lamp = spawn(unreal.PointLight, at(x, y, z), label="Gudang_Cahaya").light_component
        lamp.set_mobility(unreal.ComponentMobility.MOVABLE)
        set_all(lamp, intensity_units=unreal.LightUnits.CANDELAS, intensity=power, use_temperature=True, temperature=heat, attenuation_radius=reach, source_radius=18.0, cast_shadows=False)


def stairs():
    """Ruang tangga yang ambruk, di atas dapur. Yang bergerak di dalamnya dan barang Nenek di halaman dipasang oleh RdtStairs."""
    at = lambda x, y, z: STAIRS + V(x, y, z)
    put("SM_RuangTangga", STAIRS, label="Tangga_Ruang")
    put("SM_IsiTangga", STAIRS, label="Tangga_Isi", solid=False)
    shell = put("SM_Kulit_Tangga", STAIRS, label="Tangga_Kulit", solid=False).static_mesh_component
    shell.set_visibility(False)
    shell.set_editor_property("cast_hidden_shadow", True)
    shell.set_editor_property("affect_indirect_lighting_while_hidden", True)
    # Sore hangat dari jendela, lampu roda pedati, dan sedikit cahaya dapur dari lubang lantai.
    for x, y, z, power, heat, reach in ((-60, -250, 560, 30.0, 4300.0, 900.0), (-330, -60, 800, 16.0, 2700.0, 800.0), (-330, -60, 560, 10.0, 2700.0, 700.0),
                                        (480, 120, 520, 13.0, 3300.0, 850.0), (-390, 190, 60, 7.0, 2900.0, 420.0), (120, 200, 180, 14.0, 3400.0, 850.0), (440, -80, 990, 14.0, 3200.0, 700.0)):
        lamp = spawn(unreal.PointLight, at(x, y, z), label="Tangga_Cahaya").light_component
        lamp.set_mobility(unreal.ComponentMobility.MOVABLE)
        set_all(lamp, intensity_units=unreal.LightUnits.CANDELAS, intensity=power, use_temperature=True, temperature=heat, attenuation_radius=reach, source_radius=16.0, cast_shadows=False)
    spawn(unreal.RdtStairs, V(0, 0, 0), label="Tangga_Permainan")


def spring():
    """Gua Mata Air Kakek di bawah halaman. Yang bergerak, pintu tanahnya, dan tutup sumurnya dipasang oleh RdtSpring."""
    at = lambda x, y, z: SPRING + V(x, y, z)
    put("SM_Gua", SPRING, label="Gua_Batu", outside=True)
    put("SM_IsiGua", SPRING, label="Gua_Isi", outside=True)
    # Lentera Kakek yang hangat di tempat orang berhenti, jamur dan kristal yang dingin di antaranya. Wilayah kelelawar sengaja paling gelap.
    # Terangnya tidak menumpuk di dekat lampu. Dulu Damar berubah jadi kuning rata tiap lewat di depannya.
    for x, y, z, power, heat, reach in ((-182, 160, 160, 3.6, 3700.0, 760.0), (150, -30, 175, 1.9, 3700.0, 520.0), (1372, 190, 205, 3.6, 3700.0, 760.0), (1640, 200, 370, 3.2, 3700.0, 760.0),
                                        (2020, 0, 340, 1.9, 3700.0, 520.0), (2545, 0, 190, 2.2, 3700.0, 600.0), (2925, 120, 345, 3.4, 3700.0, 760.0)):
        lamp = spawn(unreal.PointLight, at(x, y, z), label="Gua_Lentera").light_component
        lamp.set_mobility(unreal.ComponentMobility.MOVABLE)
        set_all(lamp, use_inverse_squared_falloff=False, light_falloff_exponent=1.6, intensity=power, use_temperature=True, temperature=heat, attenuation_radius=reach, source_radius=8.0, cast_shadows=False)
    for x, y, z, power, color, reach in ((30, 480, 90, 9.0, (60, 235, 205), 620.0), (480, 440, 110, 8.0, (150, 105, 255), 640.0), (1040, 400, 100, 8.0, (60, 225, 205), 640.0), (1560, 450, 120, 14.0, (150, 105, 255), 760.0),
                                         (2050, 420, 110, 14.0, (60, 235, 205), 760.0), (2620, 470, 100, 12.0, (150, 105, 255), 700.0), (760, -190, 150, 5.0, (150, 105, 255), 480.0), (1900, -210, 520, 8.0, (60, 225, 205), 700.0),
                                         (2750, 480, 560, 16.0, (60, 225, 205), 760.0), (2750, 480, 900, 14.0, (150, 105, 255), 700.0), (2750, 420, 1200, 14.0, (60, 225, 205), 700.0),
                                         (2750, 480, 1560, 14.0, (150, 105, 255), 700.0), (2750, 440, 1920, 14.0, (60, 225, 205), 700.0), (2750, 480, 2280, 13.0, (150, 105, 255), 700.0)):
        lamp = spawn(unreal.PointLight, at(x, y, z), label="Gua_Nyala").light_component
        lamp.set_mobility(unreal.ComponentMobility.MOVABLE)
        set_all(lamp, intensity_units=unreal.LightUnits.CANDELAS, intensity=power, light_color=unreal.Color(r=color[0], g=color[1], b=color[2], a=255), attenuation_radius=reach, source_radius=40.0, cast_shadows=False)
    # Sore yang masuk lewat sela tutup sumur.
    sky = spawn(unreal.SpotLight, at(2750, 120, denah.SUMBER_SUMUR[2]), R(0, -90, 0), "Gua_Langit").light_component
    sky.set_mobility(unreal.ComponentMobility.MOVABLE)
    set_all(sky, intensity_units=unreal.LightUnits.CANDELAS, intensity=90.0, use_temperature=True, temperature=4600.0, attenuation_radius=1300.0, inner_cone_angle=12.0, outer_cone_angle=34.0, cast_shadows=False)
    # Di halaman: bingkai pintu tanah dan bibir sumur tua. Daun pintu, tutup sumur, dan airnya milik RdtSpring.
    put("SM_PintuTanah", V(*denah.SUMBER_PINTU, 0), label="Luar_PintuTanah", outside=True)
    put("SM_SumurTua", V(*denah.SUMBER_KELUAR, 0), label="Luar_SumurTua", outside=True)
    spawn(unreal.RdtSpring, V(0, 0, 0), label="Sumber_Permainan")


def hill():
    """Jalan ke atas bukit di luar gerbang. Dilihat dari dekat pada adegan penutup, jadi tidak boleh gundul."""
    own = random.Random(21)  # acakan sendiri, supaya halaman tidak ikut bergeser
    x0, x1, y0, y1 = denah.BUKIT
    with open(sys.path[0] + "/bukit.json") as file:
        table = json.load(file)

    def high(x, y):
        i, j = min(max((x - x0) / 50, 0), len(table) - 1.001), min(max((y - y0) / 50, 0), len(table[0]) - 1.001)
        a, b = int(i), int(j)
        return sum(table[a + p][b + q] * abs(1 - p - i + a) * abs(1 - q - j + b) for p in (0, 1) for q in (0, 1))

    def free(x, y, margin):
        return abs(y - path_y(x)) > margin and not denah.di_kebun(x, y, 40) and not denah.di_lembah(x, y)

    x = 2520.0
    while x < 5200:
        for k in (-1, 1) if own.random() < 0.5 else (0,):
            y = path_y(x) + k * own.uniform(26, 38)
            put("SM_Pijakan", V(x + own.uniform(-9, 9), y, high(x, y)), own.uniform(0, 360), own.uniform(0.8, 1.2), "Luar_Pijakan", True, False)
        x += own.uniform(66, 88)
    # Pagar kayu pendek dan semak di kedua sisi jalan, lalu pohon yang membingkai puncaknya.
    for i in range(26):
        x, side = 2560 + i * 104 + own.uniform(-30, 30), -1 if i % 2 else 1
        y = side * own.uniform(190, 330)
        if free(x, y, 150):
            put(own.choice(("SM_Semak_A", "SM_Semak_B")), V(x, y, high(x, y) - 3), own.uniform(0, 360), own.uniform(0.6, 1.05), "Luar_Semak", True, False)
    for i in range(16):
        x, side = 2750 + i * 165 + own.uniform(-50, 50), 1 if i % 2 else -1
        y = side * own.uniform(560, 1050)
        if free(x, y, 400):
            put(own.choice(("SM_Pohon_A", "SM_Pohon_B", "SM_Pohon_B")), V(x, y, high(x, y) - 10), own.uniform(0, 360), own.uniform(0.9, 1.45), "Luar_Pohon", True, False)
    for i in range(12):
        x, y = own.uniform(2600, 5100), own.choice((-1, 1)) * own.uniform(130, 420)
        if free(x, y, 120):
            put(own.choice(("SM_Batu_A", "SM_Batu_B")), V(x, y, high(x, y) - 4), own.uniform(0, 360), own.uniform(0.7, 1.5), "Luar_Batu", True, False)
    short, tall, long = [], [], []
    for i in range(int(2700 / 40)):
        for j in range(int(2000 / 40)):
            x, y = 2440 + (i + own.random()) * 40, -1000 + (j + own.random()) * 40
            # Halaman sudah menaburkan rumputnya sendiri sampai x 3400, tanpa tinggi lereng, di tanah yang masih datar.
            if x < 3300 or not free(x, y, 84 + own.uniform(-16, 18)):
                continue
            off = ramp(120, 420, abs(y))
            kind = long if own.random() < 0.12 + 0.3 * off else tall if own.random() < 0.6 else short
            kind.append((x, y, own.uniform(0.85, 1.35), high(x, y)))
    total = scatter("SM_Rumput_B", short, "Bukit_Pendek", 3200) + scatter("SM_Rumput_A", tall, "Bukit_Rumput", 3600) + scatter("SM_Rumput_C", long, "Bukit_Tinggi", 5200)
    flowers = {"A": [], "B": [], "C": []}
    for _ in range(38):
        kind, cx, cy = own.choice("AABBC"), own.uniform(2550, 5000), own.choice((-1, 1)) * own.uniform(125, 420)
        for _ in range(own.randint(6, 13)):
            x, y = cx + own.gauss(0, 46), cy + own.gauss(0, 34)
            if free(x, y, 96):
                flowers[kind].append((x, y, own.uniform(0.9, 1.4), high(x, y)))
    for kind, places in flowers.items():
        total += scatter("SM_Bunga_" + kind, places, "Bukit_Bunga_" + kind, 4200, True)
    return total


def summit():
    """Tujuan seluruh permainan: pohon baikan Kakek dengan lampionnya, dan tanah berpagar yang sudah disiapkan untuk rumah Nenek.

    Terlihat dari gerbang sejak awal. Lampion, daun jatuh, dan burungnya digerakkan oleh RdtHill.
    """
    own = random.Random(77)
    with open(sys.path[0] + "/bukit.json") as file:
        near = json.load(file)
    with open(sys.path[0] + "/puncak.json") as file:
        table = json.load(file)

    def high(x, y):
        rows, x0, y0, step = (table, 5000, -3000, 100) if x > 5250 else (near, denah.BUKIT[0], denah.BUKIT[2], 50)
        i, j = min(max((x - x0) / step, 0), len(rows) - 1.001), min(max((y - y0) / step, 0), len(rows[0]) - 1.001)
        a, b = int(i), int(j)
        return sum(rows[a + p][b + q] * abs(1 - p - i + a) * abs(1 - q - j + b) for p in (0, 1) for q in (0, 1))

    def plot(x, y, margin=0):
        x0, x1, y0, y1 = denah.PETAK
        return x0 - margin < x < x1 + margin and y0 - margin < y < y1 + margin

    tx, ty = denah.PUNCAK
    tree, size = V(tx, ty, high(tx, ty) - 14), 1.35
    put("SM_PohonLampion", tree, 0, size, "Luar_PohonPuncak", True)
    bench = V(8130, 330, high(8130, 330) - 2)
    put("SM_BangkuKakek", bench, 24, 1.15, "Bukit_Bangku", True)

    # Tiang lampion berselang-seling di kiri dan kanan jalan, dari gerbang sampai pohonnya. Urutannya dipakai cerita: menyala dari bawah ke atas.
    hooks = []
    for i in range(14):
        x, side = 2760 + i * 385, 1 if i % 2 else -1
        y = path_y(x) + side * 158
        spot = V(x, y, high(x, y) - 2)
        put("SM_TiangLampion", spot, -90 * side, 1.15, "Bukit_Tiang", True)
        hooks.append(spot + V(0, -side * 46 * 1.15, 206 * 1.15))
    # Umbul-umbul melintang di atas jalan menuju puncak.
    for x in (6320, 7080, 7820):
        half = 205
        for side in (-1, 1):
            put("SM_TiangLampion", V(x, side * half, high(x, side * half) - 2), 180 if side < 0 else 0, 1.5, "Bukit_TiangUmbul", True)
        put("SM_Umbul", V(x, 0, (high(x, -half) + high(x, half)) / 2 + 338), 90, half / 300, "Bukit_Umbul", True, False)
    # Lampion di pohon, digantung di bawah tepi mahkotanya.
    crown = []
    clumps = [((0, 0, 860), (400, 390, 270)), ((370, 130, 790), (300, 290, 215)), ((-60, 390, 830), (300, 290, 220)),
              ((-390, 90, 780), (300, 280, 205)), ((-250, -330, 820), (290, 280, 215)), ((230, -350, 800), (290, 270, 205))]
    for k, far in enumerate((540, 400, 560, 330, 480, 550, 360, 520, 420, 560, 340, 470)):
        a = math.tau * k / 12 + 0.2
        # Sisi bawah mahkota tepat di atas titik ini, supaya talinya benar-benar masuk ke daun. Kalau tidak ada daunnya, geser ke dalam.
        under = []
        while not under:
            x, y = math.cos(a) * far, math.sin(a) * far
            for (cx, cy, cz), (rx, ry, rz) in clumps:
                rest = 1 - ((x - cx) / rx) ** 2 - ((y - cy) / ry) ** 2
                if rest > 0.12:
                    under.append(cz - rz * math.sqrt(rest))
            far -= 20
        crown.append(tree + V(x * size, y * size, (min(under) + 34) * size))
    actor = spawn(unreal.RdtHill, tree, label="Bukit_Permainan", outside=True)
    set_all(actor, path_hooks=hooks, tree_hooks=crown)

    # Tanah untuk rumah Nenek: pagar pendek, gerbang kecil menghadap jalan, dan kotak surat yang sudah menunggu.
    x0, x1, y0, y1 = denah.PETAK
    wide, deep = (x1 - x0) / 3, (y1 - y0) / 2
    for i in range(3):
        cx = x0 + wide * (i + 0.5)
        for y in (y0, y1):
            if y == y1 and i == 1:
                continue
            put("SM_Pagar", V(cx, y, high(cx, y) - 6), 90, (1, wide / 300, 0.8), "Bukit_Pagar", True)
    for j in range(2):
        cy = y0 + deep * (j + 0.5)
        for x in (x0, x1):
            put("SM_Pagar", V(x, cy, high(x, cy) - 6), 0, (1, deep / 300, 0.8), "Bukit_Pagar", True)
    put("SM_KotakSurat", V(x0 + 380, y1 + 70, high(x0 + 380, y1 + 70)), 90, 1.1, "Bukit_KotakSurat", True)
    for x, y in ((x0 + 330, y1 - 40), (x1 - 330, y1 - 40), (8060, 470), (8230, 225)):
        put("SM_Pot", V(x, y, high(x, y)), own.uniform(0, 360), 1.3, "Bukit_Pot", True)
    for i in range(9):
        x = x0 + 60 + i * (x1 - x0 - 120) / 8
        put("SM_Pijakan", V(x, (y0 + y1) / 2 + own.uniform(-20, 20), high(x, (y0 + y1) / 2)), own.uniform(0, 360), 1.2, "Bukit_Pijakan", True, False)

    # Batu pijakan sampai ke bawah pohon, semak dan batu di tepinya.
    x = 5230.0
    while x < 8080:
        y = path_y(x) + own.uniform(-34, 34)
        put("SM_Pijakan", V(x, y, high(x, y)), own.uniform(0, 360), own.uniform(0.9, 1.3), "Bukit_Pijakan", True, False)
        x += own.uniform(84, 120)
    for i in range(46):
        x, side = own.uniform(5250, 9000), own.choice((-1, 1))
        y = side * own.uniform(230, 1500)
        if plot(x, y, 120) or math.hypot(x - tx, y - ty) < 520 or math.hypot(x - 8130, y - 330) < 260:
            continue
        name = own.choice(("SM_Semak_A", "SM_Semak_B", "SM_Semak_B", "SM_Batu_A", "SM_Batu_B"))
        put(name, V(x, y, high(x, y) - 4), own.uniform(0, 360), own.uniform(0.8, 1.7), "Bukit_Semak", True, False)
    # Hutan kecil membingkai kedua sisi, makin jauh makin rapat. Garis pandang dari gerbang ke pohonnya dibiarkan terbuka.
    for i in range(64):
        x, side = own.uniform(5400, 9900), own.choice((-1, 1))
        inner = 620 + 0.16 * (x - 5400)
        y = side * own.uniform(inner, 2900)
        if plot(x, y, 330) or math.hypot(x - tx, y - ty) < 1150:
            continue
        put(own.choice(("SM_Pohon_A", "SM_Pohon_A", "SM_Pohon_B")), V(x, y, high(x, y) - 12), own.uniform(0, 360), own.uniform(0.9, 1.6), "Bukit_Pohon", True, False)

    # Rumput, bunga, dan daun gugur. Bunganya paling rapat di dekat pohon, supaya puncaknya terasa dirawat.
    grass, tall = [], []
    for _ in range(5200):
        x, y = own.uniform(5250, 9150), own.gauss(0, 620)
        if abs(y) > 1900 or abs(y - path_y(x)) < 96 and x < tx or math.hypot(x - tx, y - ty) < 385:
            continue
        (tall if own.random() < 0.55 else grass).append((x, y, own.uniform(1.0, 1.7), high(x, y)))
    total = scatter("SM_Rumput_A", tall, "Puncak_Rumput", 9000) + scatter("SM_Rumput_C", grass, "Puncak_Tinggi", 9000)
    flowers = {"A": [], "B": [], "C": []}
    for i in range(64):
        kind = "ABC"[i % 3]
        if i < 26:
            a, far = own.uniform(0, math.tau), own.uniform(470, 900)
            cx, cy = tx + math.cos(a) * far, ty + math.sin(a) * far
        else:
            cx = own.uniform(5300, 8000)
            cy = path_y(cx) + own.choice((-1, 1)) * own.uniform(150, 420)
        for _ in range(own.randint(8, 15)):
            x, y = cx + own.gauss(0, 62), cy + own.gauss(0, 46)
            if abs(y - path_y(x)) > 104 and math.hypot(x - tx, y - ty) > 400:
                flowers[kind].append((x, y, own.uniform(1.3, 2.1), high(x, y)))
    for kind, places in flowers.items():
        total += scatter("SM_Bunga_" + kind, places, "Puncak_Bunga_" + kind, 9000)
    leaves = []
    for _ in range(520):
        a, far = own.uniform(0, math.tau), 160 + abs(own.gauss(0, 420))
        x, y = tx + math.cos(a) * far, ty + math.sin(a) * far
        leaves.append((x, y, own.uniform(0.9, 1.6), high(x, y) + 2.5))
    return total + scatter("SM_DaunJingga", leaves, "Puncak_Daun", 9000)


def yard():
    # Tanahnya menabrak dengan segitiganya sendiri, karena lembahnya turun di bawah nol.
    put("SM_Tanah", V(0, 0, 0), label="Luar_Tanah", outside=True)
    put("SM_Bekas", V(HOUSE_X, 0, 0), 90, label="Luar_Bekas", outside=True, solid=False)

    # Jalan setapak dari batu pijakan.
    x = -420.0
    while x < 2330:
        if not on_house(x, 0, 60):
            for k in (-1, 1) if rng.random() < 0.45 else (0,):
                put("SM_Pijakan", V(x + rng.uniform(-8, 8), path_y(x) + k * rng.uniform(26, 36), 0), rng.uniform(0, 360), rng.uniform(0.75, 1.1), "Luar_Pijakan", True, False)
        x += rng.uniform(62, 80)

    # Pagar keliling halaman dan gerbang kebun.
    for i in range(11):
        for side in (-1, 1):
            if i != 7:
                put("SM_Pagar", V(-745 + i * 300, side * 760, 0), 90, 1, "Luar_Pagar", True)
    put("SM_PagarPintu", V(denah.KEBUN_X, -760, 0), 90, 1, "Luar_PagarLembah", True)
    for y in (-690, -390, 390):
        put("SM_Pagar", V(GATE_X, y, 0), 0, 1, "Luar_Pagar", True)
    put("SM_Pagar", V(GATE_X, 650, 0), 0, (1, 0.73, 1), "Luar_Pagar", True)
    for y in (-610, -310, 310, 610):
        put("SM_Pagar", V(-900, y, 0), 0, 1, "Luar_Pagar", True)
    # Pintu pagar ke jalan kampung.
    put("SM_PagarPintu", V(-900, 0, 0), 0, 1, "Luar_PagarKampung", True)
    put("SM_Tiang", V(GATE_X, 0, 0), 0, 1, "Luar_Tiang", True)
    spawn(unreal.WaterGate, V(GATE_X, 0, 0), label="Luar_Gerbang", outside=True)

    # Barang pindahan dan jejak hidup Nenek. Yang kecil tercecer di jalan dan bisa ditendang Damar.
    for name, x, y, yaw, size in (("SM_Apel", 1880, 330, 0, 1.2), ("SM_Apel", 2060, 285, 0, 1.0), ("SM_Apel", 1800, 455, 0, 1.1), ("SM_Apel", 1930, 540, 0, 1.2), ("SM_Toples", 400, -300, 0, 1.0), ("SM_Buku", 250, 260, 30, 1.0), ("SM_Cangkir", 130, 300, 90, 1.0),
                                  ("SM_Beruang", 1240, 1500, 200, 1.1), ("SM_Mobil", 1700, 1260, 20, 1.4), ("SM_Benang", 1500, 1620, 0, 1.6), ("SM_BenangB", 1420, 380, 0, 1.4)):
        toy(name, V(x, y, 6), yaw, size, "Luar", True)
    put("SM_Kotak", V(330, -230, 0), 25, 1, "Luar_Kotak", True)
    put("SM_Kotak", V(190, 330, 0), -65, 1, "Luar_Kotak", True)
    put("SM_PapanJual", V(120, -255, 0), 205, 1, "Luar_PapanJual", True)
    put("SM_KotakSurat", V(-330, 175, 0), 80, 1, "Luar_KotakSurat", True)
    put("SM_Jemuran", V(1650, 480, 0), 12, 1, "Luar_Jemuran", True)
    for x, y, s in ((600, -205, 1.0), (600, 60, 1.1), (596, 430, 1.25), (2310, -205, 1.1), (1880, 270, 0.9)):
        put("SM_Pot", V(x, y, 0), rng.uniform(0, 360), s, "Luar_Pot", True)
    put("SM_Kursi", V(1480, -430, 0), 35, 1, "Luar_Kursi", True)
    for x, y, s in ((1500, -560, 1.6), (430, 620, 1.3), (2120, 520, 1.5), (-560, -560, 1.7), (1960, -640, 1.2)):
        put(rng.choice(("SM_Batu_A", "SM_Batu_B")), V(x, y, 0), rng.uniform(0, 360), s, "Luar_Batu", True, False)

    # Pohon: yang di dalam pagar memberi bayangan, yang di luar menutup kaki bukit.
    for name, x, y, s in (("SM_Pohon_A", 1980, -500, 1.15), ("SM_Pohon_B", 830, 560, 0.95), ("SM_Pohon_A", -520, 560, 1.05), ("SM_Pohon_B", 180, -640, 1.0)):
        put(name, V(x, y, 0), rng.uniform(0, 360), s, "Luar_Pohon", True)
    for i in range(30):
        x, side = -1000 + i * 155 + rng.uniform(-60, 60), rng.choice((-1, 1))
        y = side * rng.uniform(980, 1900)
        if denah.di_kebun(x, y, 260):
            y = rng.uniform(2660, 2750)
        if denah.di_lembah(x, y, 120):
            continue
        name, yaw, size = rng.choice(("SM_Pohon_A", "SM_Pohon_A", "SM_Pohon_B")), rng.uniform(0, 360), rng.uniform(1.0, 1.7)
        # Kampung dan sawahnya harus kelihatan dari halaman, jadi pohonnya dijarangkan.
        if i % 3 != 1 and not denah.di_kampung(x, y, 60) and not denah.di_titip(x, y, 170):
            put(name, V(x, y, -12), yaw, size, "Luar_Pohon", True, False)
    for i in range(12):
        a = math.radians(-62 + i * 11.3)
        name, x, yaw, size = rng.choice(("SM_Pohon_A", "SM_Pohon_B")), 2300 + math.cos(a) * rng.uniform(1300, 2000), rng.uniform(0, 360), rng.uniform(1.1, 1.8)
        # Garis pandang ke puncak bukit dibiarkan terbuka.
        if abs(math.sin(a) * 1700) > 520 and not denah.di_lembah(x, math.sin(a) * 1700, 80):
            put(name, V(x, math.sin(a) * 1700, -10), yaw, size, "Luar_Pohon", True, False)
    for i in range(34):
        x, side = rng.uniform(-850, 2350), rng.choice((-1, 1))
        if side > 0 and abs(x - denah.KEBUN_X) < 190:
            x -= 420
        if side < 0 and (abs(x - denah.KEBUN_X) < 190 or abs(x - denah.TUNGGUL[0]) < 130):
            x -= 520
        put(rng.choice(("SM_Semak_A", "SM_Semak_B")), V(x, side * rng.uniform(675, 715), 0), rng.uniform(0, 360), rng.uniform(0.7, 1.15), "Luar_Semak", True, False)
    for x, y, s in ((2330, 330, 0.9), (2470, -300, 1.0), (2480, 330, 1.05), (2330, -430, 0.8), (640, -640, 0.8)):
        put("SM_Semak_B", V(x, y, 0), rng.uniform(0, 360), s, "Luar_Semak", True, False)

    # Rumput: tebal di pinggir, tipis di jalan yang sering diinjak.
    short, tall, long = [], [], []
    step = 34
    for i in range(int(4300 / step)):
        for j in range(int(3890 / step)):
            x, y = -900 + (i + rng.random()) * step, -1150 + (j + rng.random()) * step
            off = abs(y - path_y(x))
            if denah.di_lembah(x, y) or denah.ke_jalan_lembah(x, y) < 52 + rng.uniform(-8, 12):
                continue
            if y > 760:
                if not denah.di_kebun(x, y, 150 if y < 1150 else 60) and y > 1150 or not free_of_garden(x, y, rng.uniform(0, 26)):
                    continue
            elif denah.ke_cabang(x, y) < 52 + rng.uniform(-8, 12):
                continue
            if off < 84 + rng.uniform(-14, 14) and x < 2420 or on_house(x, y, -4):
                continue
            edge = ramp(420, 720, abs(y)) if y < 760 else 0.25 + 0.75 * max(ramp(2300, 2520, y), ramp(420, 200, x), ramp(2320, 2520, x))
            # Bilangan acaknya tetap ditarik, supaya rumput di tempat lain tidak ikut bergeser.
            here = [] if denah.di_sumur(x, y, -28) or y < -772 and denah.di_titip(x, y, 14) else None
            if rng.random() < 0.10 + 0.25 * edge:
                kind = long if rng.random() < 0.25 + 0.5 * edge else tall
                (kind if here is None else here).append((x, y, rng.uniform(0.8, 1.25)))
            elif rng.random() < 0.92:
                kind = short if rng.random() < 0.62 else tall
                (kind if here is None else here).append((x, y, rng.uniform(0.75, 1.15)))
    # Bekas pot tempat catatan Nenek: tanahnya gundul, supaya daftarnya terbaca pada adegannya (lihat PlayTree di RdtStoryScenes.cpp).
    def di_bekas_pot(x, y):
        (ax, ay), (bx, by) = denah.CATATAN
        t = min(max(((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / ((bx - ax) ** 2 + (by - ay) ** 2), 0), 1)
        return math.hypot(x - ax - t * (bx - ax), y - ay - t * (by - ay)) < 40 + 22 * t

    short, tall, long = ([p for p in places if not di_bekas_pot(p[0], p[1])] for places in (short, tall, long))
    total = scatter("SM_Rumput_B", short, "Rumput_Pendek", 3200) + scatter("SM_Rumput_A", tall, "Rumput", 3600) + scatter("SM_Rumput_C", long, "Rumput_Tinggi", 5200)
    flowers = {"A": [], "B": [], "C": []}
    for _ in range(46):
        kind, cx = rng.choice("AABC"), rng.uniform(-800, 2350)
        cy = rng.choice((-1, 1)) * rng.uniform(150, 660)
        for _ in range(rng.randint(5, 13)):
            x, y = cx + rng.gauss(0, 42), cy + rng.gauss(0, 34)
            if not on_house(x, y, 12) and abs(y - path_y(x)) > 100 and denah.ke_cabang(x, y) > 62:
                size = rng.uniform(0.8, 1.25)
                if not denah.di_sumur(x, y, -20):
                    flowers[kind].append((x, y, size))
    # Kebun: bunga liar bergerombol di tepi pagar dan di sekeliling mainan.
    for _ in range(40):
        kind = rng.choice("AABBC")
        side = rng.randrange(4)
        cx = rng.uniform(260, 2460) if side < 2 else rng.choice((235, 2475))
        cy = 2490 if side == 0 else 860 if side == 1 else rng.uniform(900, 2440)
        for _ in range(rng.randint(6, 14)):
            x, y = cx + rng.gauss(0, 46), cy + rng.gauss(0, 34)
            if denah.di_kebun(x, y, -22) and free_of_garden(x, y, 14):
                flowers[kind].append((x, y, rng.uniform(0.85, 1.35)))
    for kind, places in flowers.items():
        places = [p for p in places if not di_bekas_pot(p[0], p[1])]
        total += scatter("SM_Bunga_" + kind, places, "Bunga_" + kind, 4200, True)
    return total


def village():
    """Kampung Lereng Jingga di luar pagar. Yang dekat pagar bisa didatangi di bagian Titipan Tetangga, sisanya pemandangan tanpa tabrakan. Yang bergerak dipasang oleh RdtVillage dan RdtTitip."""
    own = random.Random(145)
    with open(sys.path[0] + "/kampung.json") as file:
        table = json.load(file)
    with open(sys.path[0] + "/padi.json") as file:
        rice = json.load(file)

    def high(x, y):
        i, j = min(max((x + 7000) / 100, 0), len(table) - 1.001), min(max((y + 8000) / 100, 0), len(table[0]) - 1.001)
        a, b = int(i), int(j)
        return sum(table[a + p][b + q] * abs(1 - p - i + a) * abs(1 - q - j + b) for p in (0, 1) for q in (0, 1))

    def stand(name, x, y, yaw=0.0, scale=1.0, lift=0.0, shadow=True):
        actor = put(name, V(x, y, high(x, y) + lift), yaw, scale, "Kampung_" + name[3:], True, False)
        actor.static_mesh_component.set_editor_property("cast_shadow", shadow)
        return actor

    def off(x, y, yaw, ahead, side):
        """Titik di depan (ahead) dan di samping kanan (side) sebuah bangunan."""
        a = math.radians(yaw)
        return x + ahead * math.cos(a) - side * math.sin(a), y + ahead * math.sin(a) + side * math.cos(a)

    def sow(name, spots, far, shadow):
        """Benda yang sama di banyak tempat sebagai satu komponen: (x, y, arah, ukuran)."""
        actor = spawn(unreal.RdtScatter, V(0, 0, 0), label="Kampung_" + name[3:], outside=True)
        parts = actor.get_editor_property("parts")
        parts.set_static_mesh(mesh_of(name))
        parts.set_editor_property("cast_shadow", shadow)
        parts.set_editor_property("affect_distance_field_lighting", False)
        parts.set_cull_distances(int(far * 0.85), int(far))
        parts.add_instances([unreal.Transform(V(x, y, high(x, y) - 6), R(0, 0, yaw), V(s, s, s)) for x, y, yaw, s in spots], False, False)

    put("SM_Gapura", V(*denah.GAPURA, high(*denah.GAPURA)), 0, 1, "Kampung_Gapura", True, True)
    chimneys, palms, tall, banana, trees, bushes = [], [], [], [], [], []

    def home(kind, x, y, yaw, size):
        floor = max(high(*off(x, y, yaw, a * size, b * size)) for a in (-200, 0, 240) for b in (-260, 0, 260)) - (60 if kind == "B" else 6)
        put("SM_RumahWarga" + kind, V(x, y, floor), yaw, size, "Kampung_Rumah", True, False)
        cx, cy = off(x, y, yaw, -128 * size, 172 * size) if kind == "A" else off(x, y, yaw, -60 * size, -90 * size)
        chimneys.append(V(cx, cy, floor + (515 if kind == "A" else 470 if kind == "C" else 455) * size))
        # Halaman kecil di sekeliling rumahnya: pisang di belakang, kelapa di samping.
        for _ in range(2):
            banana.append((*off(x, y, yaw, own.uniform(-420, -330), own.uniform(-300, 300)), own.uniform(0, 360), own.uniform(0.9, 1.25)))
        side = own.choice((-1, 1))
        (palms if own.random() < 0.5 else tall).append((*off(x, y, yaw, own.uniform(-120, 160), side * own.uniform(440, 520)), own.uniform(0, 360), own.uniform(0.85, 1.1)))
        for _ in range(4):
            bushes.append((*off(x, y, yaw, own.uniform(300, 360), own.choice((-1, 1)) * own.uniform(120, 330)), own.uniform(0, 360), own.uniform(0.7, 1.1)))
        return floor

    for spec in denah.RUMAH_WARGA:
        home(*spec)
    # Bu Minah dan warungnya tepat di balik pagar.
    x, y, yaw = denah.BU_MINAH
    home("A", x, y, yaw, 1.0)
    wx, wy, turn = denah.TITIP_WARUNG
    put("SM_Warung", V(wx, wy, 4), turn, 1.0, "Kampung_Warung", True, True)
    put("SM_Jemuran", V(*off(x, y, yaw, 420, 330), high(*off(x, y, yaw, 420, 330))), yaw + 80, 1.1, "Kampung_Jemuran", True, False)
    for a, b in ((330, -330), (400, 40), (150, -330)):
        stand("SM_Pot", *off(x, y, yaw, a, b), own.uniform(0, 360), 1.2)

    # Balai dengan pelatarannya, umbul-umbul, dan pos ronda di dekat gapura.
    bx, by = denah.BALAI
    ground = max(high(bx + a, by + b) for a in (-380, 0, 380) for b in (-380, 0, 380))
    put("SM_Balai", V(bx - 260, by, ground), 0, 1, "Kampung_Balai", True, False)
    for side in (-1, 1):
        put("SM_TiangLampion", V(bx + 320, by + side * 330, high(bx + 320, by + side * 330) - 4), 90 * side, 1.7, "Kampung_TiangUmbul", True, False)
        put("SM_Umbul", V(bx + 320, by, ground + 330), 90, 1.08, "Kampung_Umbul", True, False)
    px, py = -1560.0, -230.0
    put("SM_PosRonda", V(px, py, high(px, py) + 16), 78, 1, "Kampung_PosRonda", True, True)
    print("lantai pos ronda", high(px, py) + 16)

    # Bagian Titipan Tetangga: pagar di tepi jalannya, sawah berlumpur dengan pematangnya, dan isi pos ronda. Letaknya sudah di koordinat dunia.
    put("SM_PagarJalur", V(0, 0, 0), 0, 1, "Titip_Pagar", True, False)
    put("SM_SawahTitip", V(0, 0, 0), 0, 1, "Titip_Sawah", True, True)
    put("SM_PalangRonda", V(-1862, 156, high(-1862, 156)), 164.8, 1, "Titip_Palang", True, True)
    put("SM_TikarRonda", V(*denah.TITIP_TIKAR, 118.8), 78, 1, "Titip_Tikar", True, False)
    put("SM_PapanJaga", V(-1576, -305.3, 195), 78, 1, "Titip_PapanJaga", True, False)
    with open(sys.path[0] + "/titip_padi.json") as file:
        scatter("SM_Padi", [(a, b, 0.85 + 0.2 * (i * 0.37 % 1), c) for i, (a, b, c) in enumerate(json.load(file))], "Titip_Padi", 9000)
    spawn(unreal.RdtTitip, V(0, 0, 0), label="Titip_Permainan", outside=True)

    # Tiang listrik mengikuti jalan. Kabelnya melendut dari tiang ke tiang.
    line = list(denah.JALAN_KAMPUNG)[1:]
    poles, rest = [], 0.0
    for (ax, ay), (cx, cy) in zip(line, line[1:]):
        long, turn = math.hypot(cx - ax, cy - ay), math.atan2(cy - ay, cx - ax)
        t = rest
        while t < long:
            poles.append((ax + math.cos(turn) * t - math.sin(turn) * 175, ay + math.sin(turn) * t + math.cos(turn) * 175, turn))
            t += 640.0
        rest = t - long
    tops = []
    for x, y, turn in poles:
        z = high(x, y)
        put("SM_TiangListrik", V(x, y, z), math.degrees(turn) + 180, 1, "Kampung_TiangListrik", True, False)
        tops.append(V(x, y, z + 591))
    for a, b in zip(tops, tops[1:]):
        way = b - a
        flat = math.hypot(way.x, way.y)
        cable = spawn(unreal.StaticMeshActor, a, R(0, math.degrees(math.atan2(way.z, flat)), math.degrees(math.atan2(way.y, way.x))), "Kampung_Kabel", True)
        part_ = cable.static_mesh_component
        part_.set_static_mesh(mesh_of("SM_Kabel"))
        part_.set_collision_profile_name("NoCollision")
        part_.set_editor_property("cast_shadow", False)
        cable.set_actor_scale3d(V(way.length() / 100, 1, 0.42))

    # Sawah: tiga lereng, padi hijau dan padi yang sudah menguning.
    for kind in "ABC":
        put("SM_Sawah" + kind, V(0, 0, 0), 0, 1, "Kampung_Sawah" + kind, True, False)
    for name, kind in (("SM_Padi", "hijau"), ("SM_PadiEmas", "emas")):
        scatter(name, [(x, y, own.uniform(0.92, 1.12), z) for x, y, z, k in rice if k == kind], name[3:], 11000)
    level_at = lambda x, y: max([z for a, b, z, _ in rice if math.hypot(a - x, b - y) < 420] or [high(x, y)])
    mills = []
    for x, y in ((420, 3640), (1980, 3420), (-1240, -2330), (-2100, -1750), (1300, -4420)):
        z = level_at(x, y)
        put("SM_KitiranTiang", V(x, y, z), 56.5, 1, "Kampung_Kitiran", True, False)
        mills.append(V(x, y, z + 352) + V(0.55, 0.83, 0) * -34)
    for x, y, yaw in ((1150, 3500, 200), (-1650, -1900, 70), (2100, -4200, 100)):
        put("SM_Orangan", V(x, y, level_at(x, y) - 4), yaw, 1.1, "Kampung_Orangan", True, False)
    for x, y in ((-700, 2350), (-560, 2480), (3350, 3150), (-3120, -1500), (-3260, -1330), (150, -3600)):
        stand("SM_Jerami", x, y, own.uniform(0, 360), own.uniform(0.9, 1.25))

    # Pohon di sela-selanya. Lereng jauh lebih rimbun, supaya kampungnya tidak berdiri di padang kosong.
    def clear(x, y, margin):
        return not (denah.di_kampung(x, y, margin) or denah.di_kebun(x, y, 260) or denah.di_lembah(x, y, 120) or (-940 < x < 5600 and abs(y) < 900) or (x > 2500 and abs(y) < 700 + 0.12 * (x - 2500)))
    for _ in range(420):
        x, y = own.uniform(-6800, 5200), own.uniform(-7400, 7400)
        far = max(-900 - x, y - 2760, -y - 3250, 0)
        if x > 3400 and abs(y) < 3000 or not clear(x, y, 70) or own.random() > 0.35 + 0.65 * min(1, far / 2600):
            continue
        roll = own.random()
        (palms if roll < 0.14 else tall if roll < 0.24 else banana if roll < 0.36 else trees).append((x, y, own.uniform(0, 360), own.uniform(0.9, 1.5)))
    for _ in range(150):
        x, y = own.uniform(-5600, 300), own.uniform(-1300, 2700)
        if clear(x, y, -120) and denah.ke_jalan_kampung(x, y) > 190:
            bushes.append((x, y, own.uniform(0, 360), own.uniform(0.7, 1.5)))
    # Kamera pembuka terbang di atas jalan kampung, jadi tidak boleh ada pohon tinggi di dekat jalurnya.
    def beside_film(x, y):
        """Jarak ke garis terbang kamera pembuka, lihat Village di RdtStoryScenes.cpp."""
        t = min(max((x + 4650) / 3500, 0), 1)
        return math.hypot(x + 4650 - 3500 * t, y + 330 - 320 * t)
    low = lambda spots: [spot for spot in spots if (denah.ke_jalan_kampung(spot[0], spot[1]) > 430 or spot[0] < -4900) and beside_film(spot[0], spot[1]) > 760]
    palms, tall, trees = low(palms), low(tall), low(trees)
    # Jalan dan sawah yang bisa didatangi dibiarkan lapang, juga dari daun yang menjuntai.
    open_ = lambda spots, margin: [spot for spot in spots if not denah.di_titip(spot[0], spot[1], margin)]
    palms, tall, trees, banana, bushes = open_(palms, 230), open_(tall, 230), open_(trees, 210), open_(banana, 130), open_(bushes, 62)
    sow("SM_Kelapa_B", palms, 16000, True)
    sow("SM_Kelapa_A", tall, 16000, True)
    sow("SM_Pisang", banana, 14000, True)
    sow("SM_Pohon_A", trees[::2], 16000, True)
    sow("SM_Pohon_B", [(x, y, yaw, s) for i, (x, y, yaw, s) in enumerate(trees[1::2])], 16000, True)
    sow("SM_Semak_A", bushes[::2], 9000, False)
    sow("SM_Semak_B", bushes[1::2], 9000, False)
    # Pagar kayu di tepi jalan yang menghadap halaman, dan rumput tinggi di antara gapura dan rumah pertama.
    grass = []
    for _ in range(1500):
        x, y = own.uniform(-3300, -930), own.uniform(-900, 1500)
        if denah.ke_jalan_kampung(x, y) > 130 and all(math.hypot(x - a, y - b) > 330 for _, a, b, _, _ in denah.RUMAH_WARGA) and math.hypot(x - denah.BU_MINAH[0], y - denah.BU_MINAH[1]) > 380 and not denah.di_titip(x, y, 16):
            grass.append((x, y, own.uniform(0.9, 1.5), high(x, y)))
    for _ in range(900):
        x, y = own.uniform(-900, 140), own.uniform(790, 2650)
        if math.hypot(x - denah.BU_MINAH[0], y - denah.BU_MINAH[1]) > 330 and not denah.di_titip(x, y, 16) and math.hypot(x + 803, y - 1141.6) > 190:
            grass.append((x, y, own.uniform(0.9, 1.4), high(x, y)))
    scatter("SM_Rumput_C", grass, "Kampung_Rumput", 5600)

    # Gunung jauh. Kakinya di bawah cakrawala, jadi hanya puncaknya yang mengintip di balik bukit.
    for name, x, y, z, yaw, size in (("SM_Gunung", -62000, 46000, -2500, 20, 1.0), ("SM_Pegunungan", 12000, 88000, -1800, 4, 1.15), ("SM_Pegunungan", -84000, -22000, -1500, 97, 1.0), ("SM_Pegunungan", 8000, -86000, -1800, 184, 1.1),
                                     ("SM_Pegunungan", 92000, 26000, -2600, 82, 0.9)):
        far = put(name, V(x, y, z), yaw, size, "Jauh_" + name[3:], True, False).static_mesh_component
        far.set_editor_property("cast_shadow", False)
        far.set_editor_property("affect_distance_field_lighting", False)

    actor = spawn(unreal.RdtVillage, V(-1000, 0, 0), label="Kampung_Hidup", outside=True)
    beasts = []
    for x, y, yaw in ((-760, 2620, 35), (-1080, 2780, -20), (-2500, -1040, 160), (3300, 3650, 250)):
        beasts.append(unreal.Transform(V(x, y, high(x, y) - 3), R(0, 0, yaw), V(1.15, 1.15, 1.15)))
    flyers = [V(x, y, high(x, y)) for x, y in ((-1500, 1150), (-1120, 1880), (-2450, 1350))]
    set_all(actor, chimneys=chimneys, mills=mills, flyers=flyers, buffaloes=beasts, dance=V(bx + 470, by - 40, high(bx + 470, by - 40)))
    return len(rice) + len(grass)


def story():
    house = spawn(unreal.HouseCarried, V(HOUSE_X, 0, 0), R(0, 0, 90), "Luar_Rumah")
    for prop, name in (("room", "SM_Ruang"), ("shell", "SM_RumahLuar"), ("cover", "SM_RumahTutup"), ("windows", "SM_RumahJendela"),
                       ("front_windows", "SM_RumahJendelaDepan"), ("beams", "SM_Balok"), ("mini_cabinet", "SM_Bufet")):
        part(house, prop, name)
    spawn(unreal.OutsideView, V(0, 0, 0), label="Dalam_Pemandangan")
    spawn(unreal.RdtPuffs, V(0, 0, 0), label="Kepulan")
    spawn(unreal.RdtLife, V(0, 0, 0), label="Kehidupan")
    for tag, location, yaw in (("Luar", V(-450, 0, 100), 0), ("Dalam", INTERIOR + V(-210, 160, 130), -90)):
        start = spawn(unreal.PlayerStart, location, R(0, -12, yaw), "Mulai_" + tag)
        start.set_editor_property("player_start_tag", tag)


def set_all(target, **values):
    for key, value in values.items():
        target.set_editor_property(key, value)


def grade(volume, **values):
    settings = volume.get_editor_property("settings")
    for key, value in values.items():
        settings.set_editor_property("override_" + key, True)
        settings.set_editor_property(key, value)
    volume.set_editor_property("settings", settings)


def light():
    movable = unreal.ComponentMobility.MOVABLE
    # Matahari senja di kiri belakang Damar: muka rumah terkena cahaya miring, dan sinarnya masuk lewat jendela belakang ruangan.
    sun = spawn(unreal.DirectionalLight, V(0, 0, 1200), R(0, -25, 57), "Matahari")
    part_ = sun.light_component
    part_.set_mobility(movable)
    set_all(part_, intensity=9.0, use_temperature=True, temperature=4900.0, atmosphere_sun_light=True, light_source_angle=1.1, indirect_lighting_intensity=1.25,
            volumetric_scattering_intensity=1.0)
    air = spawn(unreal.SkyAtmosphere, V(0, 0, 0), label="Langit").get_component_by_class(unreal.SkyAtmosphereComponent)
    set_all(air, mie_scattering_scale=0.008, mie_anisotropy=0.82, sky_luminance_factor=unreal.LinearColor(1.15, 1.1, 1.05, 1))
    sky = spawn(unreal.SkyLight, V(0, 0, 500), label="Cahaya_Langit").light_component
    sky.set_mobility(movable)
    set_all(sky, real_time_capture=True, intensity=1.7)
    cloud = spawn(unreal.VolumetricCloud, V(0, 0, 0), label="Awan").get_component_by_class(unreal.VolumetricCloudComponent)
    set_all(cloud, layer_bottom_altitude=3.2, layer_height=5.0, view_sample_count_scale=0.5, shadow_view_sample_count_scale=0.3,
            material=assets.load_asset("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst"))
    fog = spawn(unreal.ExponentialHeightFog, V(0, 0, 0), label="Kabut").component
    set_all(fog, fog_density=0.006, fog_height_falloff=0.12, start_distance=900.0, fog_max_opacity=0.75, directional_inscattering_exponent=9.0,
            directional_inscattering_start_distance=1500.0, directional_inscattering_luminance=unreal.LinearColor(0.9, 0.45, 0.16, 1))

    world = spawn(unreal.PostProcessVolume, V(0, 0, 0), label="Rasa_Luar")
    world.set_editor_property("unbound", True)
    exposure = dict(auto_exposure_method=unreal.AutoExposureMethod.AEM_HISTOGRAM, auto_exposure_speed_up=4.0, auto_exposure_speed_down=2.0)
    grade(world, **exposure, auto_exposure_min_brightness=0.0, auto_exposure_max_brightness=3.0, auto_exposure_bias=0.15,
          bloom_intensity=0.55, bloom_threshold=-1.0, vignette_intensity=0.28, motion_blur_amount=0.0, film_toe=0.5, film_slope=0.86,
          color_saturation=unreal.Vector4(1.0, 1.0, 1.0, 1.12), color_contrast=unreal.Vector4(1.0, 1.0, 1.0, 1.03),
          color_gain_shadows=unreal.Vector4(0.94, 0.98, 1.08, 1.0), color_gain_highlights=unreal.Vector4(1.05, 1.0, 0.94, 1.0),
          lumen_scene_lighting_quality=0.75, lumen_final_gather_quality=0.75, lumen_max_trace_distance=6000.0, ambient_occlusion_intensity=0.5,
          # Tempat teduh tetap terbaca di sebelah rumput yang silau, seperti mata yang menyesuaikan diri.
          local_exposure_shadow_contrast_scale=0.72, lumen_skylight_leaking=0.05)
    room = spawn(unreal.PostProcessVolume, INTERIOR + V(0, 0, 0), label="Rasa_Dalam")
    room.set_actor_scale3d(V(10, 10, 10))
    room.set_editor_property("priority", 1.0)
    grade(room, **exposure, auto_exposure_min_brightness=-2.0, auto_exposure_max_brightness=3.0, auto_exposure_bias=-0.35)
    top = spawn(unreal.PostProcessVolume, ATTIC, label="Rasa_Loteng")
    top.set_actor_scale3d(V(16, 12, 12))
    top.set_editor_property("priority", 1.0)
    grade(top, **exposure, auto_exposure_min_brightness=-2.0, auto_exposure_max_brightness=3.0, auto_exposure_bias=-0.2)
    deep = spawn(unreal.PostProcessVolume, CELLAR + V(0, 0, 300), label="Rasa_Gudang")
    deep.set_actor_scale3d(V(20, 14, 10))
    deep.set_editor_property("priority", 1.0)
    grade(deep, **exposure, auto_exposure_min_brightness=-2.0, auto_exposure_max_brightness=3.0, auto_exposure_bias=-0.3)
    flight = spawn(unreal.PostProcessVolume, STAIRS + V(0, 0, 540), label="Rasa_Tangga")
    flight.set_actor_scale3d(V(12, 9, 10))
    flight.set_editor_property("priority", 1.0)
    grade(flight, **exposure, auto_exposure_min_brightness=-2.0, auto_exposure_max_brightness=3.0, auto_exposure_bias=-0.25)
    under = spawn(unreal.PostProcessVolume, SPRING + V(1380, 160, 500), label="Rasa_Gua")
    under.set_actor_scale3d(V(19, 6, 12))
    under.set_editor_property("priority", 1.0)
    grade(under, **exposure, auto_exposure_min_brightness=-2.0, auto_exposure_max_brightness=2.0, auto_exposure_bias=-0.55)
    huge = spawn(unreal.PostProcessVolume, GIANT, label="Rasa_Raksasa")
    huge.set_actor_scale3d(V(80, 60, 70))
    huge.set_editor_property("priority", 1.0)
    grade(huge, **exposure, auto_exposure_min_brightness=-2.0, auto_exposure_max_brightness=3.0, auto_exposure_bias=-0.35)


if assets.does_asset_exist(MAP):
    levels.load_level(MAP)
    actors.destroy_actors([a for a in actors.get_all_level_actors() if a])
else:
    levels.new_level(MAP)
interior()
giant_room()
garden()
grass = yard() + valley() + hill() + summit()
attic()
cellar()
stairs()
spring()
story()
grass += village()
light()
levels.save_current_level()
f"aktor={len(actors.get_all_level_actors())} rumpun={grass}"
