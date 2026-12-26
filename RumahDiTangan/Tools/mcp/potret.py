"""Memotret level dari beberapa sudut lewat editor yang terbuka, lalu menyusunnya jadi satu lembar.

python potret.py [nama ...] [--jeda detik] [--besar]   -> Tools/mcp/potret/<nama>.png dan lembar.png
"""
import base64
import io
import json
import os
import sys
import time

import ue
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "potret")
os.makedirs(OUT, exist_ok=True)
I = (50000, 0, -10000)
# nama: (letak, (pitch, yaw), sudut pandang)
VIEWS = {
    "mulai": ((-800, 60, 235), (-8, 0)), "rumah": ((-60, -420, 170), (2, 24)), "gerbang": ((1650, 60, 230), (-7, 0)), "kebun": ((1500, -300, 160), (-6, 35)),
    "atas": ((-900, -1500, 1500), (-32, 42)), "belakang": ((2250, 200, 210), (-4, 172)), "tanah": ((60, 120, 60), (-22, 20)), "jemuran": ((1300, 150, 150), (2, 45)),
    "dalam": ((I[0] - 560, 200, I[2] + 190), (-12, -28)), "dalam2": ((I[0] + 520, 200, I[2] + 190), (-12, -152)), "dalam3": ((I[0] - 210, 215, I[2] + 165), (-12, -90)),
    "dapur": ((I[0] + 230, 60, I[2] + 160), (-10, -12)),
}
RUN = ("editor_toolset.toolsets.python_scripting.PythonScriptingTools", "execute_python")
SHOT = ("SceneCaptureToolset.SceneCaptureToolset", "CaptureEditorViewport")


def python(u, code):
    r = u.call(*RUN, {"script": {"content": code, "language": "Python"}})
    if r.get("isError"):
        raise RuntimeError(r["content"][0]["text"])
    return r


def main():
    args = sys.argv[1:]
    wait = float(args[args.index("--jeda") + 1]) if "--jeda" in args else 1.2
    names = [a for a in args if a in VIEWS] or list(VIEWS)
    u = ue.Unreal()
    python(u, "import unreal\nl = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)\nl.editor_set_viewport_realtime(True)\nl.editor_set_game_view(True)")
    shots = []
    for name in names:
        (x, y, z), (pitch, yaw) = VIEWS[name]
        python(u, f"import unreal\nunreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).set_level_viewport_camera_info(unreal.Vector({x}, {y}, {z}), unreal.Rotator(0, {pitch}, {yaw}))")
        time.sleep(wait)
        r = u.call(*SHOT)
        data = [p for p in r["content"] if p["type"] == "image"]
        if not data:
            print(name, r["content"][0]["text"][:600])
            continue
        image = Image.open(io.BytesIO(base64.b64decode(data[0]["data"]))).convert("RGB")
        image.save(os.path.join(OUT, name + ".png"))
        shots.append(image)
    if shots:
        w, h = shots[0].size
        columns = 1 if "--besar" in args else 2
        sheet = Image.new("RGB", (w * columns, h * ((len(shots) + columns - 1) // columns)))
        for i, image in enumerate(shots):
            sheet.paste(image.resize((w, h)), (w * (i % columns), h * (i // columns)))
        sheet.save(os.path.join(OUT, "lembar.png"))
        print(len(shots), "potret", shots[0].size)


main()
