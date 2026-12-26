"""Mengekspor kerangka manekin ke FBX, sebagai dasar badan Damar dan Kirana di Blender."""
import os

import unreal

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "model", "badan")
for name in ("SKM_Manny_Simple", "SKM_Quinn_Simple"):
    task = unreal.AssetExportTask()
    task.object = unreal.load_asset(f"/Game/Characters/Mannequins/Meshes/{name}")
    task.filename = os.path.join(OUT, name + ".fbx")
    task.automated = task.replace_identical = True
    task.prompt = False
    task.exporter = unreal.SkeletalMeshExporterFBX()
    options = unreal.FbxExportOption()
    options.level_of_detail = False
    options.collision = False
    options.export_morph_targets = False
    task.options = options
    unreal.log(f"RDT_EKSPOR {name} {unreal.Exporter.run_asset_export_task(task)}")
