# Hanya bahan yang belum ada, tanpa membangun ulang induknya (menyusun ulang induk bisa menjatuhkan editor). Jalankan: PERENDER=1 bash impor.sh bahan_baru.py, lalu impor modelnya.
# ULANG="Terpal,Besi" ikut menyetel ulang bahan yang sudah ada.
import os
exec(open(__import__("unreal").Paths.convert_relative_path_to_full(__import__("unreal").Paths.project_dir()) + "Tools/unreal/bahan.py", encoding="utf-8").read())
ITEMS = {name: item for name, item in ITEMS.items() if name in os.environ.get("ULANG", "").split(",") or not assets.does_asset_exist(f"{MAT}/MI_{name}")}
made = {item[0]: assets.load_asset(f"{MAT}/{item[0]}") for item in ITEMS.values()}
print("BAHAN BARU", sorted(ITEMS), instances(made) if ITEMS else 0)
