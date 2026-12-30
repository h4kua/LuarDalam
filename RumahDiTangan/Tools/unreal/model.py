"""Mengimpor semua model Blender yang berubah dan memasang bahannya.

Jalankan di editor yang terbuka: python Tools/mcp/py.py Tools/unreal/model.py
"""
import glob
import os

import unreal

HERE = __import__("unreal").Paths.convert_relative_path_to_full(__import__("unreal").Paths.project_dir()) + "Tools"
MODEL = "/Game/Model"
# Tumbuhan yang ditebar dan benda tembus pandang tidak memakai Nanite.
PLAIN = ("SM_DaunJingga", "SM_Sayap", "SM_Lampion", "SM_Rumput_", "SM_Bunga_", "SM_Toples", "SM_Kulit_", "SM_RumahJendela", "SM_Badan", "SM_Tanah", "SM_Bekas", "SM_Sinar", "SM_AirSungai", "SM_AirGua", "SM_AirSumur", "SM_KelelawarSayap", "SM_Kelelawar", "SM_MataRantai", "SM_AkarUjung", "SM_AirTalang", "SM_TalangTetes", "SM_Gerimis", "SM_AirTempuran", "SM_AirSungaiSetapak", "SM_AirSungaiGorong", "SM_AirSungaiLorong", "SM_AirBah", "SM_PancuranAir", "SM_IsiEmber", "SM_Pusaran", "SM_PeganganLicin", "SM_PeganganBatuLicin", "SM_JejakBasah", "SM_AirLembah", "SM_AirTerjunLembah")
assets = unreal.EditorAssetLibrary


def import_models():
    todo = []
    for file in sorted(glob.glob(HERE + "/model/SM_*.fbx")):
        name = os.path.splitext(os.path.basename(file))[0]
        asset = f"{HERE}/../Content/Model/{name}.uasset"
        if not os.path.exists(asset) or os.path.getmtime(asset) < os.path.getmtime(file):
            todo.append((file, name))
    tasks = []
    for file, name in todo:
        options = unreal.FbxImportUI()
        options.import_materials = options.import_textures = options.import_as_skeletal = False
        options.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
        data = options.static_mesh_import_data
        data.combine_meshes = True
        # Harus True: di Interchange opsi ini juga yang mengaktifkan bentuk tabrakan UCX_ dari Blender.
        data.auto_generate_collision = True
        data.generate_lightmap_u_vs = False
        data.normal_import_method = unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS
        data.build_nanite = not name.startswith(PLAIN)
        task = unreal.AssetImportTask()
        task.filename, task.destination_path = file, MODEL
        task.automated = task.replace_existing = True
        task.save = False
        task.options = options
        tasks.append(task)
    stat = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    # Impor ulang menambah bentuk tabrakan, bukan menggantinya. Yang lama dibuang dulu, supaya tidak ada kotak sisa yang menghadang jalan.
    for _, name in todo:
        if assets.does_asset_exist(f"{MODEL}/{name}"):
            stat.remove_collisions(assets.load_asset(f"{MODEL}/{name}"))
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

    lost, report = set(), []
    for _, name in todo:
        mesh = assets.load_asset(f"{MODEL}/{name}")
        if not mesh:
            raise RuntimeError(f"Impor gagal: {name}")
        for index, slot in enumerate(mesh.static_materials):
            path = "/Game/Material/M_Air" if str(slot.material_slot_name) == "M_Air" else f"/Game/Material/MI_{slot.material_slot_name}"
            if not assets.does_asset_exist(path):
                lost.add(f"{name}:{slot.material_slot_name}")
                continue
            mesh.set_material(index, assets.load_asset(path))
        if name.startswith("SM_Tanah"):
            # Lembahnya cekung, jadi tanah menabrak dengan segitiganya sendiri.
            mesh.get_editor_property("body_setup").set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        nanite = mesh.get_editor_property("nanite_settings")
        want = not name.startswith(PLAIN)
        if nanite.enabled != want:
            nanite.enabled = want
            stat.set_nanite_settings(mesh, nanite, True)
        assets.save_loaded_asset(mesh)
        box = mesh.get_bounding_box()
        size = box.max - box.min
        shapes = stat.get_convex_collision_count(mesh) + stat.get_simple_collision_count(mesh)
        report.append(f"{name} {size.x:.0f}x{size.y:.0f}x{size.z:.0f} tabrakan={shapes} segitiga={mesh.get_num_triangles(0)}")
    return "\n".join(report + ["HILANG " + ", ".join(sorted(lost))])


print(import_models())
