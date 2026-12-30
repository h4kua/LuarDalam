"""Mencari bongkah yang terbalik dalam-luarnya di semua model. Bongkah seperti itu tampak bolong dari luar.
Baris PUNGGUNG: sinar dari luar, dari atas dan samping, yang pertama kali mengenai punggung sebuah muka. Itu lubang yang terlihat pemain.
Pakai: blender -b -P periksa_model.py -- [nama model ...]   (tanpa nama = semua)"""
import glob
import os
import sys
from collections import Counter

import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

here = os.path.dirname(os.path.abspath(__file__))
names = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
share = [a for a in names if "/" in a and a.replace("/", "").isdigit()]
names = [a for a in names if a not in share]
files = sorted(glob.glob(here + "/model/SM_*.fbx")) if not names else [f"{here}/model/{n}.fbx" for n in names]
if share:
    i, n = map(int, share[0].split("/"))
    files = files[i::n]
# Ruangan memang dilihat dari dalam.
INSIDE = ("SM_Kulit_", "SM_Gua.", "SM_Ruang.", "SM_RuangTangga.")
# Daun dan kelopak bahannya dua sisi.
BOTH = ("Daun", "Bunga_")
# Sudah dilihat satu per satu: cekungan yang memang dilihat dari dalam, atau bidang yang memang menghadap ke bawah.
KNOWN = {("SM_KameraTua", "Kaca"), ("SM_Dapur", "Keramik"), ("SM_Loteng", "Papan"), ("SM_RumahTutup", "Kayu"), ("SM_AtapBuka", "Kayu"), ("SM_PiringGantung", "Cat_Biru")}
# Punggung yang memang menempel ke badan, ke dinding, atau baru terlihat dari sisi yang tidak pernah didatangi pemain.
HIDDEN = ("SM_Dapur", "SM_FondasiBuka", "SM_Gudang", "SM_Loteng", "SM_RumahLuar", "SM_RumahTutup", "SM_RumahJendela", "SM_PintuLoteng", "SM_OyenMata", "SM_Jago", "SM_Padi", "SM_Rumput_", "SM_Sinar", "SM_Isi",
          "SM_Sawah")
RAYS = 24


def backs(mesh, co, tri, face, mat):
    """Bagian sinar dari luar yang mendarat di punggung muka, per bahan."""
    tree = BVHTree.FromPolygons(co.tolist(), tri.tolist())
    # Kain dua sisi: tiap mukanya punya kembaran yang menghadap ke sebaliknya di tempat yang sama.
    _, same = np.unique(np.round(co, 4), axis=0, return_inverse=True)
    same = same.reshape(-1)
    keys = [tuple(sorted({int(same[i]) for i in item.vertices})) for item in mesh.polygons]
    twins = Counter(keys)
    mid, reach = (co.max(0) + co.min(0)) / 2, float(np.linalg.norm(co.max(0) - co.min(0))) / 2 + 0.01
    seen, wrong = 0, {}
    for up in (12, 35, 65):
        for turn in range(0, 360, 45):
            e, a = np.radians(up), np.radians(turn + 11)
            d = -np.array((np.cos(e) * np.cos(a), np.cos(e) * np.sin(a), np.sin(e)))
            side = np.cross(d, (0, 0, 1.0))
            side /= np.linalg.norm(side)
            top = np.cross(side, d)
            for u in np.linspace(-1, 1, RAYS):
                for v in np.linspace(-1, 1, RAYS):
                    hit, normal, index, _ = tree.ray_cast(Vector(mid - d * reach * 2 + side * u * reach + top * v * reach), Vector(d))
                    if hit is None:
                        continue
                    seen += 1
                    if normal.dot(Vector(d)) > 0.02 and twins[keys[face[index]]] < 2:
                        name = mesh.materials[mat[face[index]]].name.split(".")[0]
                        wrong[name] = wrong.get(name, 0) + 1
    return seen, wrong


bad = 0
for file in files:
    base = os.path.basename(file)
    if base.startswith(INSIDE):
        continue
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=file)
    for obj in list(bpy.data.objects):
        if obj.type != "MESH" or obj.name.startswith("UCX"):
            continue
        mesh = obj.data
        mesh.calc_loop_triangles()
        n = len(mesh.loop_triangles)
        tri = np.empty(n * 3, int)
        mesh.loop_triangles.foreach_get("vertices", tri)
        tri = tri.reshape(-1, 3)
        co = np.empty(len(mesh.vertices) * 3)
        mesh.vertices.foreach_get("co", co)
        co = co.reshape(-1, 3)
        face = np.empty(n, int)
        mesh.loop_triangles.foreach_get("polygon_index", face)
        mat = np.empty(len(mesh.polygons), int)
        mesh.polygons.foreach_get("material_index", mat)
        seen, wrong = backs(mesh, co, tri, face, mat)
        for name, count in wrong.items():
            if count > max(3, seen * 0.012) and not base.startswith(HIDDEN) and not name.startswith(BOTH) and (base[:-4], name) not in KNOWN:
                print(f"PUNGGUNG {base[:-4]:22} {name:16} {100 * count / seen:5.1f} persen dari yang terlihat")
        # Pulau: titik yang tersambung.
        _, same = np.unique(np.round(co, 5), axis=0, return_inverse=True)
        same = same.reshape(-1)
        label = np.arange(same.max() + 1)
        a = same[tri]
        while True:
            low = label[a].min(1)
            new = label.copy()
            for k in range(3):
                np.minimum.at(new, a[:, k], low)
            new = new[new]
            if (new == label).all():
                break
            label = new
        island = label[a[:, 0]]
        edges = np.sort(np.concatenate((a[:, [0, 1]], a[:, [1, 2]], a[:, [2, 0]])), axis=1)
        own = np.tile(island, 3)
        key, count = np.unique(np.column_stack((own, edges)), axis=0, return_counts=True)
        open_ = np.unique(key[count == 1, 0])
        p = co[tri]
        order, group = np.unique(island, return_inverse=True)
        # Volume dihitung dari tengah pulaunya sendiri, supaya yang terbuka pun terbaca arahnya.
        size = np.bincount(group)
        mid = np.column_stack([np.bincount(group, p.mean(1)[:, k]) / size for k in range(3)])
        q = p - mid[group][:, None, :]
        vol = np.bincount(group, np.einsum("ij,ij->i", q[:, 0], np.cross(q[:, 1], q[:, 2])) / 6)
        area = np.bincount(group, np.linalg.norm(np.cross(p[:, 1] - p[:, 0], p[:, 2] - p[:, 0]), axis=1) / 2)
        for k in np.nonzero((vol < -1e-9) & (np.abs(vol) > 0.02 * area ** 1.5) & (area > 4e-4))[0]:
            first = np.nonzero(group == k)[0][0]
            name = mesh.materials[mat[face[first]]].name.split(".")[0]
            if name.startswith(BOTH) or (base[:-4], name) in KNOWN:
                continue
            shut = order[k] not in open_
            bad += 1
            print(f"TERBALIK {base[:-4]:22} {name:16} {'tertutup' if shut else 'terbuka':9} luas {area[k] * 1e4:9.0f} cm2 di ({mid[k][0] * 100:.0f}, {-mid[k][1] * 100:.0f}, {mid[k][2] * 100:.0f})")
print(f"PERIKSA {len(files)} model, {bad} bongkah terbalik")
