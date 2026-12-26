"""Mencari bongkah yang terbalik dalam-luarnya di semua model. Bongkah seperti itu tampak bolong dari luar.
Pakai: blender -b -P periksa_model.py -- [nama model ...]   (tanpa nama = semua)"""
import glob
import os
import sys

import bpy
import numpy as np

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
KNOWN = {("SM_KameraTua", "Kaca"), ("SM_Dapur", "Keramik"), ("SM_Loteng", "Papan"), ("SM_RumahTutup", "Kayu"), ("SM_AtapBuka", "Kayu")}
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
