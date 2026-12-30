# Bahan benda padat, penanda, layar tancap, dan semua turunannya. Jalankan: PERENDER=1 bash impor.sh poles.py
exec(open(__import__("unreal").Paths.convert_relative_path_to_full(__import__("unreal").Paths.project_dir()) + "Tools/unreal/bahan.py", encoding="utf-8").read())
made = {**solid(), "M_Penanda": marker()}
shade()
ITEMS = {name: item for name, item in ITEMS.items() if item[0] in made}
print("POLES", instances(made))
