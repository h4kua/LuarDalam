exec(open(__import__("unreal").Paths.convert_relative_path_to_full(__import__("unreal").Paths.project_dir()) + "Tools/unreal/bahan.py", encoding="utf-8").read())
instances(parents())

shade()
mist()
