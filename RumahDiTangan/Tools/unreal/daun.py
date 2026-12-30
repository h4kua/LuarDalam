# Mengganti goyangan M_Daun di tempat, sesudah rumusnya di bahan.py berubah. Jalankan: PERENDER=1 BATAS=300 bash impor.sh daun.py
import re
import unreal

here = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Tools/unreal/bahan.py"
text = open(here, encoding="utf-8").read()
code = "".join(re.findall(r'"([^"]*)"', re.search(r"sway = g\.code\((.*?),\s+3, P=where", text, re.S).group(1)))
lib = unreal.MaterialEditingLibrary
mat = unreal.EditorAssetLibrary.load_asset("/Game/Material/M_Daun")
node = lib.get_material_property_input_node(mat, unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
node.set_editor_property("code", code)
lib.recompile_material(mat)
print("DAUN", unreal.EditorAssetLibrary.save_loaded_asset(mat), node.get_editor_property("code"))
