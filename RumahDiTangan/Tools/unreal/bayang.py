# Hanya bahan bayangan dan kain layar tancap. Dipisah supaya bahan lain tidak ikut dibuat ulang.
exec(open(__import__("unreal").Paths.convert_relative_path_to_full(__import__("unreal").Paths.project_dir()) + "Tools/unreal/bahan.py", encoding="utf-8").read())
shade()
ITEMS = {"Layar_Film": ITEMS["Layar_Film"]}
instances({"M_Dasar": assets.load_asset(f"{MAT}/M_Dasar")})
