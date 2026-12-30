# Bahan kulit, kaus, celana, dan rambut kedua tokoh, tanpa menyentuh induk lain. Jalankan: PERENDER=1 bash impor.sh tokoh_rupa.py
exec(open(__import__("unreal").Paths.convert_relative_path_to_full(__import__("unreal").Paths.project_dir()) + "Tools/unreal/bahan.py", encoding="utf-8").read())
print("TEKSTUR", textures())
names = ("Baju_Damar", "Celana", "Celana_Kirana", "Kulit", "Rambut", "Jambul", "Sanggul", "Sandal_Hijau")
ITEMS = {name: ITEMS[name] for name in names}
# Induk yang sudah ada tidak disusun ulang: mengosongkannya bisa menjatuhkan editor. Hapus dulu asetnya kalau rumusnya berubah.
fresh_ones = {} if assets.does_asset_exist(f"{MAT}/M_KulitHidup") else alive()
made = {item[0]: fresh_ones.get(item[0]) or assets.load_asset(f"{MAT}/{item[0]}") for item in ITEMS.values()}
print("BAHAN TOKOH", instances(made))
for name in names:
    if assets.does_asset_exist(f"{MAT}/MR_{name}"):
        masked_twin(f"MR_{name}", assets.load_asset(f"{MAT}/MI_{name}"), f"{MAT}/MR_{name}")
print("SELESAI TOKOH")
