"""Mengubah badan buatan sendiri menjadi tokoh berkerangka.

Kerangkanya manekin Unreal yang panjang tulangnya diganti menurut rangka.py. Bobot tulangnya dari model/bobot_*.bin,
yang ditulis buat_tokoh.py dan dicocokkan lewat letak tiap titik.
Jalankan di editor yang terbuka: python Tools/mcp/py.py Tools/unreal/tokoh.py
"""
import array
import importlib
import json
import sys

import unreal

TOOLS = __import__("unreal").Paths.convert_relative_path_to_full(__import__("unreal").Paths.project_dir()) + "Tools"
if TOOLS not in sys.path:
    sys.path.insert(0, TOOLS)
import rangka

importlib.reload(rangka)
assets = unreal.EditorAssetLibrary
bones = unreal.GeometryScript_BoneWeights
copies = unreal.GeometryScript_AssetUtils
query = unreal.GeometryScript_MeshQueries
OUT = "/Game/Tokoh"


def frame(who, source_name):
    """Salinan manekin yang hanya dipakai kerangkanya: arah tulang sama, panjangnya kartun."""
    path = f"{OUT}/Acuan_{who}"
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    mesh = assets.duplicate_asset(f"/Game/Characters/Mannequins/Meshes/{source_name}", path)
    edit = unreal.SkeletonModifier()
    if not edit.set_skeletal_mesh(mesh):
        raise RuntimeError(f"kerangka {who} tidak bisa dibuka")
    new = rangka.kerangka(who)
    names = [str(n) for n in edit.get_all_bone_names()]
    old = {n: edit.get_bone_transform(n, True) for n in names}
    place = {n: unreal.Vector(*new[n]) if n in new else old[n].translation for n in names}
    moved = []
    for name in names:
        local = edit.get_bone_transform(name, False)
        up = str(edit.get_parent_name(name))
        if up in old:
            local.translation = unreal.MathLibrary.quat_unrotate_vector(old[up].rotation, place[name] - place[up])
        moved.append(local)
    if not (edit.set_bones_transforms(names, moved, True) and edit.commit_skeleton_to_skeletal_mesh()):
        raise RuntimeError(f"kerangka {who} gagal diubah")
    check = unreal.SkeletonModifier()
    check.set_skeletal_mesh(mesh)
    off = max((check.get_bone_transform(n, True).translation - place[n]).length() for n in names)
    if off > 0.05:
        raise RuntimeError(f"kerangka {who} meleset {off:.2f} cm")
    return mesh


def table(who):
    """Bobot tulang per titik, dicari lewat letaknya yang dibulatkan."""
    with open(f"{TOOLS}/model/bobot_{who}.bin", "rb") as file:
        head = json.loads(file.readline())
        n = head["titik"]
        spot, which, value = array.array("f"), array.array("B"), array.array("f")
        spot.frombytes(file.read(12 * n))
        which.frombytes(file.read(4 * n))
        value.frombytes(file.read(16 * n))
    found = {}
    for i in range(n):
        key = (round(spot[3 * i] * 20), round(spot[3 * i + 1] * 20), round(spot[3 * i + 2] * 20))
        found.setdefault(key, i)
    return head["tulang"], found, which, value


CLOTH = ["Baju_Damar", "Baju_Kirana", "Celana", "Celana_Kirana"]


def dress(who, body_name, out_name):
    source = assets.load_asset(f"/Game/Characters/Mannequins/Meshes/{rangka.MANEKIN[who]}")
    body = assets.load_asset(f"/Game/Model/{body_name}")
    lod = unreal.GeometryScriptMeshReadLOD()
    old, new = unreal.DynamicMesh(), unreal.DynamicMesh()
    copies.copy_mesh_from_skeletal_mesh(frame(who, rangka.MANEKIN[who]), old, unreal.GeometryScriptCopyMeshFromAssetOptions(), lod)
    copies.copy_mesh_from_static_mesh_v2(body, new, unreal.GeometryScriptCopyMeshFromAssetOptions(), lod, use_section_materials=False)
    bones.copy_bones_from_mesh(old, new, unreal.GeometryScriptCopyBonesFromMeshOptions())
    bones.mesh_create_bone_weights(new, True)
    index = {str(b.name): b.index for b in bones.get_all_bones_info(new)[1]}
    names, found, which, value = table(who)
    number = [index[n] for n in names]
    count, missing = query.get_vertex_count(new), 0
    near = [(a, b, c) for a in (0, -1, 1) for b in (0, -1, 1) for c in (0, -1, 1)]
    ready = {}
    for v in range(count):
        p = query.get_vertex_position(new, v)
        p = p[0] if isinstance(p, tuple) else p
        x, y, z = round(p.x * 20), round(p.y * 20), round(p.z * 20)
        i = next((found[k] for k in ((x + a, y + b, z + c) for a, b, c in near) if k in found), None)
        if i is None:
            missing += 1
            continue
        key = tuple((which[4 * i + k], round(value[4 * i + k], 2)) for k in range(4) if value[4 * i + k] > 0.01)
        if key not in ready:
            ready[key] = [unreal.GeometryScriptBoneWeight(number[b], w) for b, w in key]
        bones.set_vertex_bone_weights(new, v, ready[key])
    if missing:
        raise RuntimeError(f"{out_name}: {missing} dari {count} titik tidak punya bobot. Impor ulang {body_name} dulu.")

    path = f"{OUT}/{out_name}"
    if assets.does_asset_exist(path):
        assets.delete_asset(path)
    make = unreal.GeometryScriptCreateNewSkeletalMeshAssetOptions()
    make.materials = {slot.material_slot_name: slot.material_interface for slot in body.static_materials}
    make.use_mesh_bone_proportions = True
    result = unreal.GeometryScript_NewAssetUtils.create_new_skeletal_mesh_asset_from_mesh(new, source.skeleton, path, make)
    mesh = assets.load_asset(path)
    if not mesh:
        raise RuntimeError(f"{out_name} gagal dibuat: {result}")
    # Kirana mungil dan sosok yang jauh memakai bentuk yang lebih hemat.
    unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem).regenerate_lod(mesh, 4, True, False)
    if not unreal.RdtBody.prepare_cloth(mesh, CLOTH):
        raise RuntimeError(f"{out_name}: tidak ada bagian kain, periksa CLOTH")
    assets.save_loaded_asset(mesh)
    assets.delete_asset(f"{OUT}/Acuan_{who}")
    return f"{out_name}: {count} titik, {len(ready)} campuran bobot, bahan {[str(m.material_slot_name) for m in mesh.materials]}"


RESULT = [dress("damar", "SM_BadanDamar", "SK_Damar"), dress("kirana", "SM_BadanKirana", "SK_Kirana")]
RESULT
