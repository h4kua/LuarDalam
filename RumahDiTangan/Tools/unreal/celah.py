# Bahan ambang antar ruangan: gambar ruangan sebelah apa adanya, tanpa kena cahaya. Dipakai RdtCelah.cpp. Jalankan: bash impor.sh celah.py
import unreal
lib = unreal.MaterialEditingLibrary
assets = unreal.EditorAssetLibrary
PATH = "/Game/Material/M_Celah"
KOSONG = "/Game/Material/RT_Celah"
if not assets.does_asset_exist(KOSONG):
    blank = unreal.AssetToolsHelpers.get_asset_tools().create_asset("RT_Celah", "/Game/Material", unreal.TextureRenderTarget2D, unreal.TextureRenderTargetFactoryNew())
    blank.set_editor_property("size_x", 4)
    blank.set_editor_property("size_y", 4)
    blank.set_editor_property("render_target_format", unreal.TextureRenderTargetFormat.RTF_RGBA16F)
    assets.save_asset(KOSONG)
mat = assets.load_asset(PATH) if assets.does_asset_exist(PATH) else unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Celah", "/Game/Material", unreal.Material, unreal.MaterialFactoryNew())
lib.delete_all_material_expressions(mat)
mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("two_sided", True)
pic = lib.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -400, 0)
pic.set_editor_property("parameter_name", "Gambar")
pic.set_editor_property("texture", assets.load_asset(KOSONG))
pic.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
lib.connect_material_property(pic, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
lib.recompile_material(mat)
assets.save_asset(PATH)
print("CELAH selesai")
