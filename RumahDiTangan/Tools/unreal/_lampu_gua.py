"""Menerapkan angka lentera gua dari level.py ke peta yang sudah ada, tanpa menyusun ulang seluruh peta."""
import re
import unreal

HERE = __import__("unreal").Paths.convert_relative_path_to_full(__import__("unreal").Paths.project_dir()) + "Tools/unreal/level.py"
text = open(HERE, encoding="utf-8").read()
block = text[text.index("# Terangnya tidak menumpuk"):]
rows = [tuple(float(n) for n in row.split(",")) for row in re.findall(r"\(([-\d., ]+)\)", block[:block.index('label="Gua_Lentera"')]) if row.count(",") == 5]
world = re.search(r'^MAP = "([^"]+)"', text, re.M).group(1)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(world)
lamps = [a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors() if a.get_actor_label().startswith("Gua_Lentera")]
lamps.sort(key=lambda a: a.get_actor_location().x)
rows.sort()
assert len(lamps) == len(rows), (len(lamps), len(rows))
for actor, (x, y, z, power, heat, reach) in zip(lamps, rows):
    for key, value in dict(use_inverse_squared_falloff=False, light_falloff_exponent=1.6, intensity=power, temperature=heat, attenuation_radius=reach).items():
        actor.light_component.set_editor_property(key, value)
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
f"lentera={len(lamps)}"
