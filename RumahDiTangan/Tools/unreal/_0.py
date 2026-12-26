# Dijalankan pertama sesudah editor dibuka: menunggu semua aset termuat sebelum bahan diubah.
import unreal
unreal.AssetRegistryHelpers.get_asset_registry().wait_for_completion()
names = [p for d in ("/Game/Material", "/Game/Tekstur", "/Game/Model") for p in unreal.EditorAssetLibrary.list_assets(d)]
len([unreal.EditorAssetLibrary.load_asset(p) for p in names])
