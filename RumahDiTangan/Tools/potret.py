"""Memotret tokoh di Blender: lembar muka untuk kotak dialog, dan pratinjau seluruh badan.

Dipanggil oleh buat_tokoh.py. Hasil: tekstur/mentah/potret_<tokoh>[_alat]_<n>.png dan model/pratinjau_*.png
"""
import ast
import os
import re

import bpy
import numpy as np
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
RAW = os.path.join(HERE, "tekstur", "mentah")
os.makedirs(RAW, exist_ok=True)
MOODS = ("biasa", "marah", "kaget", "senang")
# Menyusul di baris keempat lembarnya, jadi urutan yang lama tidak bergeser.
LATE = ("sedih",)


def items():
    """Warna bahan dibaca dari daftar ITEMS di unreal/bahan.py, supaya potret selalu sama dengan game."""
    text = open(os.path.join(HERE, "unreal", "bahan.py"), encoding="utf-8").read()
    body = text[text.index("ITEMS = {") + 8:]
    body = body[:body.index("\n}\n") + 2]
    wood = ast.literal_eval(re.search(r"^WOOD = (\{.*\})", text, re.M).group(1))
    return eval(body, {"WOOD": wood})


def dress():
    table = items()
    for mat in bpy.data.materials:
        spec = table.get(mat.name)
        if spec is None:
            print("TANPA BAHAN", mat.name)
            continue
        base, texture, first, second, more = spec
        mat.use_nodes = True
        nodes, links = mat.node_tree.nodes, mat.node_tree.links
        nodes.clear()
        out = nodes.new("ShaderNodeOutputMaterial")
        skin = nodes.new("ShaderNodeBsdfPrincipled")
        links.new(skin.outputs[0], out.inputs[0])
        rough = {"Keramik": 0.25, "Logam": 0.35, "Rambut": 0.5, "Kulit": 0.5}.get(texture, 0.8)
        skin.inputs["Roughness"].default_value = min(1.0, rough * (more.get("Kasar", 1.0) if first else 1.0)) if first else more.get("Kasar", 0.6)
        if first is None:
            path = nodes.new("ShaderNodeTexImage")
            path.image = bpy.data.images.load(os.path.join(HERE, "tekstur", texture + ".png"), check_existing=True)
            uv = nodes.new("ShaderNodeUVMap")
            uv.uv_map = "UVMap"
            links.new(uv.outputs[0], path.inputs[0])
            links.new(path.outputs[0], skin.inputs["Base Color"])
            continue
        uv, split, mix = nodes.new("ShaderNodeUVMap"), nodes.new("ShaderNodeSeparateXYZ"), nodes.new("ShaderNodeMix")
        uv.uv_map = "Tanda"
        mix.data_type = "RGBA"
        links.new(uv.outputs[0], split.inputs[0])
        if base == "M_Rajut":
            stripes = nodes.new("ShaderNodeTexImage")
            stripes.image = bpy.data.images.load(os.path.join(HERE, "tekstur", "T_Garis_D.png"), check_existing=True)
            stripes.image.colorspace_settings.name = "Non-Color"
            links.new(uv.outputs[0], stripes.inputs[0])
            links.new(stripes.outputs[0], mix.inputs["Factor"])
        else:
            sharp = nodes.new("ShaderNodeMath")
            sharp.operation, sharp.use_clamp = "MULTIPLY_ADD", True
            steep = more.get("Tajam", 1.0)
            sharp.inputs[1].default_value, sharp.inputs[2].default_value = steep, 0.5 - 0.5 * steep
            links.new(split.outputs[1], sharp.inputs[0])
            links.new(sharp.outputs[0], mix.inputs["Factor"])
        mix.inputs[6].default_value, mix.inputs[7].default_value = (*first, 1), (*second, 1)
        links.new(mix.outputs[2], skin.inputs["Base Color"])
        if texture == "Kulit":
            skin.inputs["Subsurface Weight"].default_value = 0.12
            skin.inputs["Subsurface Radius"].default_value = (0.02, 0.008, 0.004)
        if mat.name == "Kilau":
            skin.inputs["Emission Color"].default_value = (1, 1, 1, 1)
            skin.inputs["Emission Strength"].default_value = 1.0


def light(name, where, to, power, size, color):
    data = bpy.data.lights.new(name, "AREA")
    data.energy, data.size, data.color = power, size, color
    obj = bpy.data.objects.new(name, data)
    bpy.context.scene.collection.objects.link(obj)
    obj.location = where
    obj.rotation_euler = (Vector(to) - Vector(where)).to_track_quat("-Z", "Y").to_euler()


def camera(where, to, lens):
    scene = bpy.context.scene
    obj = scene.camera
    if obj is None:
        obj = scene.camera = bpy.data.objects.new("Kamera", bpy.data.cameras.new("Kamera"))
        scene.collection.objects.link(obj)
    a, b = (Vector((p[0] / 100, -p[1] / 100, p[2] / 100)) for p in (where, to))
    obj.location = a
    obj.rotation_euler = (b - a).to_track_quat("-Z", "Y").to_euler()
    obj.data.lens = lens


def shoot(name, parts, faces, c, extra):
    scene = bpy.context.scene
    dress()
    scene.render.engine = "BLENDER_EEVEE"
    scene.eevee.taa_render_samples = 24
    scene.render.film_transparent = True
    scene.view_settings.view_transform = "Standard"
    scene.world = bpy.data.worlds.new("Dunia")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (0.75, 0.80, 1.0, 1)
    scene.world.node_tree.nodes["Background"].inputs[1].default_value = 0.55
    top = c[2] / 100
    light("Utama", (0.9, -1.8, top + 0.9), (0, 0, top), 42, 0.8, (1.0, 0.86, 0.68))
    light("Tepi", (-1.1, 1.2, top + 0.6), (0, 0, top), 50, 0.5, (1.0, 0.72, 0.42))
    light("Isi", (-1.4, -1.4, top - 0.2), (0, 0, top), 10, 1.2, (0.7, 0.8, 1.0))
    every = {obj: mood for mood, group in faces.items() for obj in group}
    lids = [obj for obj in parts if obj.name.startswith("kedip")]

    def show(mood, open_mouth, blink, tools):
        for obj, own in every.items():
            line = obj.name.startswith("muka_")
            obj.hide_render = own != mood or (not line and not open_mouth)
            if line:
                # Saat mulut terbuka hanya alisnya yang tetap tampil.
                for slot, mat in enumerate(obj.data.materials):
                    if mat.name.startswith(("Mulut", "Gigi_Luar")):
                        hide_faces(obj, slot, open_mouth)
        for obj in lids:
            obj.hide_render = not blink
        for obj in extra:
            obj.hide_render = not tools
    side = 1 if name == "damar" else -1
    # Damar menoleh ke kanan layar, Kirana ke kiri layar: keduanya menghadap ke kalimatnya.
    for tools in ([False, True] if extra else [False]):
        scene.render.resolution_x = scene.render.resolution_y = 384
        camera((side * 46 + c[0], c[1] + 150, c[2] + 6), (c[0], c[1], c[2] + (7 if name == "damar" else 2)), 58 if name == "damar" else 60)
        shots = [(m, o, False) for m in MOODS for o in (False, True)] + [(m, False, True) for m in MOODS] + [s for m in LATE for s in ((m, False, False), (m, True, False), (m, False, True))]
        shots += [("takut", False, False), ("takut", True, False)] if "takut" in faces else []
        for index, shot in enumerate(shots):
            show(*shot, tools)
            scene.render.filepath = os.path.join(RAW, f"potret_{name}{'_alat' if tools else ''}_{index:02d}.png")
            bpy.ops.render.render(write_still=True)
    show("biasa", False, False, bool(extra))
    scene.render.resolution_x, scene.render.resolution_y = 700, 1000
    for tag, where in (("depan", (120, 330, 150)), ("belakang", (-150, -330, 175))):
        camera(where, (0, 0, 84), 50)
        scene.render.filepath = os.path.join(HERE, "model", f"pratinjau_{name}_{tag}.png")
        bpy.ops.render.render(write_still=True)
    for obj in [*every, *lids, *extra]:
        obj.hide_render = False


def hide_faces(obj, slot, hidden):
    """Muka satu bahan ditiup jauh ke bawah selagi tidak dipakai."""
    mesh = obj.data
    if "asli" not in obj:
        obj["asli"] = 1
        flat = np.empty(len(mesh.vertices) * 3, dtype=np.float32)
        mesh.vertices.foreach_get("co", flat)
        STORE[obj.name] = flat
    flat = STORE[obj.name].copy().reshape(-1, 3)
    if hidden:
        for poly in mesh.polygons:
            if poly.material_index == slot:
                flat[list(poly.vertices), 2] -= 50
    mesh.vertices.foreach_set("co", flat.ravel())
    mesh.update()


STORE = {}
