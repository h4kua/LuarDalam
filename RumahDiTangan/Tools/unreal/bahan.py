"""Mengimpor tekstur dan suara, lalu membuat semua bahan (material). Aman dijalankan ulang.

Jalankan di editor yang terbuka: python Tools/mcp/py.py Tools/unreal/bahan.py

Warna di sini linear. Tekstur _D hanya pengali di sekitar 0,5, jadi satu tekstur kayu bisa dipakai untuk banyak warna.
UV1 dari bentuk.py: U = tepi yang aus, V = campuran ke warna kedua.
"""
import glob
import os

import unreal

HERE = __import__("unreal").Paths.convert_relative_path_to_full(__import__("unreal").Paths.project_dir()) + "Tools"
TEX, MAT, SND = "/Game/Tekstur", "/Game/Material", "/Game/Suara"
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
P = unreal.MaterialProperty
PICTURES = ("T_Lukisan_D", "T_Papan_Jual_D", "T_Papan_Kampung_D", "T_Titip_D", "T_Tulisan_D", "T_Jendela_D", "T_Karpet_D", "T_Isi_D", "T_Batik_D", "T_Blirik_D")


def import_files(files, path):
    tasks = []
    for file in files:
        task = unreal.AssetImportTask()
        task.filename, task.destination_path = file, path
        task.automated = task.replace_existing = task.save = True
        tasks.append(task)
    tools.import_asset_tasks(tasks)


def fresh(files, path):
    """Hanya berkas yang lebih baru daripada asetnya."""
    out = []
    for file in files:
        name = os.path.splitext(os.path.basename(file))[0]
        asset = f"{unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())}{path[6:]}/{name}.uasset"
        if not os.path.exists(asset) or os.path.getmtime(asset) < os.path.getmtime(file):
            out.append(file)
    return out


def textures():
    files = fresh(sorted(glob.glob(HERE + "/tekstur/T_*.png")), TEX)
    import_files(files, TEX)
    for file in files:
        name = os.path.splitext(os.path.basename(file))[0]
        item = assets.load_asset(f"{TEX}/{name}")
        normal = name.endswith("_N")
        if name.startswith("T_UI_"):
            # Gambar layar: tanpa kompresi dan tanpa mip, supaya jahitannya tetap tajam.
            item.set_editor_property("srgb", True)
            item.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
            item.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
            item.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
            item.set_editor_property("never_stream", True)
            assets.save_loaded_asset(item)
            continue
        item.set_editor_property("srgb", name in PICTURES)
        item.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP if normal else unreal.TextureCompressionSettings.TC_BC7)
        item.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP if normal else unreal.TextureGroup.TEXTUREGROUP_WORLD)
        assets.save_loaded_asset(item)
    return len(files)


def fonts():
    """Huruf Perca dari buat_huruf.py. RdtHUD.cpp merangkai ketiganya menjadi satu UFont."""
    files = fresh(sorted(glob.glob(HERE + "/huruf/F_*.ttf")), "/Game/Huruf")
    tasks = []
    for file in files:
        task = unreal.AssetImportTask()
        task.filename, task.destination_path = file, "/Game/Huruf"
        task.automated = task.replace_existing = task.save = True
        task.factory = unreal.FontFileImportFactory()
        tasks.append(task)
    tools.import_asset_tasks(tasks)
    return [str(type(assets.load_asset(f"/Game/Huruf/{os.path.splitext(os.path.basename(f))[0]}")).__name__) for f in files]


LOOPS = {"S_" + name for name in ("air", "tumpah", "lagu", "geser", "kincir", "mendidih", "terbang", "alam_halaman", "alam_hujan", "alam_sungai", "alam_lembah", "alam_loteng", "alam_gudang", "alam_raksasa", "alam_langit",
                                  "ruangan", "lori", "deras", "alam_gua", "lagu_gua", "lagu_rumah", "lagu_lembah", "lagu_dapur", "lagu_langit", "lagu_kebun", "lagu_oyen")}


def sounds():
    files = fresh(sorted(glob.glob(HERE + "/suara/S_*.wav")), SND)
    import_files(files, SND)
    for file in files:
        name = os.path.splitext(os.path.basename(file))[0]
        item = assets.load_asset(f"{SND}/{name}")
        item.set_editor_property("looping", name in LOOPS)
        assets.save_loaded_asset(item)
    return len(files)


class Graph:
    """Penulisan simpul bahan yang ringkas. Setiap nilai adalah (simpul, nama keluaran)."""

    def __init__(self, name, **settings):
        path = f"{MAT}/{name}"
        if assets.does_asset_exist(path):
            self.mat = assets.load_asset(path)
            lib.delete_all_material_expressions(self.mat)
        else:
            self.mat = tools.create_asset(name, MAT, unreal.Material, unreal.MaterialFactoryNew())
        for flag in ("used_with_skeletal_mesh", "used_with_instanced_static_meshes", "used_with_nanite"):
            self.mat.set_editor_property(flag, True)
        for key, value in settings.items():
            self.mat.set_editor_property(key, value)
        self.count = 0

    def node(self, cls, inputs=None, **settings):
        self.count += 1
        item = lib.create_material_expression(self.mat, cls, -2400 + (self.count // 12) * 260, (self.count % 12) * 170)
        for key, value in settings.items():
            item.set_editor_property(key, value)
        for pin, source in (inputs or {}).items():
            source = self.value(source)
            if not lib.connect_material_expressions(source[0], source[1], item, pin):
                raise RuntimeError(f"{self.mat.get_name()}: {cls.__name__}.{pin} tidak tersambung")
        return (item, "")

    def value(self, v):
        if isinstance(v, (int, float)):
            return self.node(unreal.MaterialExpressionConstant, r=float(v))
        if isinstance(v, tuple) and isinstance(v[0], (int, float)):
            return self.node(unreal.MaterialExpressionConstant3Vector, constant=unreal.LinearColor(*v, 1))
        return v

    def mul(self, a, b): return self.node(unreal.MaterialExpressionMultiply, {"A": a, "B": b})
    def add(self, a, b): return self.node(unreal.MaterialExpressionAdd, {"A": a, "B": b})
    def lerp(self, a, b, t): return self.node(unreal.MaterialExpressionLinearInterpolate, {"A": a, "B": b, "Alpha": t})
    def sat(self, a): return self.node(unreal.MaterialExpressionSaturate, {"": a})
    def scalar(self, name, value): return self.node(unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=float(value))
    def color(self, name, rgb): return self.node(unreal.MaterialExpressionVectorParameter, parameter_name=name, default_value=unreal.LinearColor(*rgb, 1))
    def uv(self, index=0): return self.node(unreal.MaterialExpressionTextureCoordinate, coordinate_index=index)
    def fresnel(self, power): return self.node(unreal.MaterialExpressionFresnel, exponent=float(power), base_reflect_fraction=0.0)
    def part(self, a, pins):
        return self.node(unreal.MaterialExpressionComponentMask, {"": a}, r="r" in pins, g="g" in pins, b="b" in pins, a=False)

    def tex(self, name, texture, uv, normal=False, picture=False):
        kind = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if picture else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
        return self.node(unreal.MaterialExpressionTextureSampleParameter2D, {"UVs": uv}, parameter_name=name, texture=assets.load_asset(f"{TEX}/{texture}"), sampler_type=kind)[0]

    def code(self, text, size, **inputs):
        pins = []
        for name in inputs:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        kind = {1: unreal.CustomMaterialOutputType.CMOT_FLOAT1, 2: unreal.CustomMaterialOutputType.CMOT_FLOAT2, 3: unreal.CustomMaterialOutputType.CMOT_FLOAT3}[size]
        item = lib.create_material_expression(self.mat, unreal.MaterialExpressionCustom, -400, self.count * 60)
        item.set_editor_property("inputs", pins)
        item.set_editor_property("output_type", kind)
        item.set_editor_property("code", text)
        for name, source in inputs.items():
            source = self.value(source)
            if not lib.connect_material_expressions(source[0], source[1], item, name):
                raise RuntimeError(f"{self.mat.get_name()}: masukan {name} tidak tersambung")
        return (item, "")

    def out(self, prop, source):
        source = self.value(source)
        if not lib.connect_material_property(source[0], source[1], prop):
            raise RuntimeError(f"{self.mat.get_name()}: {prop} tidak tersambung")

    def done(self):
        lib.recompile_material(self.mat)
        assets.save_loaded_asset(self.mat)
        return self.mat


def surface(g, foliage=False, stripes=False):
    """Bagian yang sama untuk semua permukaan padat."""
    uv = g.mul(g.uv(0), g.scalar("Skala", 1.0))
    detail, normal = g.tex("Detail", "T_Plester_D", uv), g.tex("Normal", "T_Plester_N", uv, normal=True)
    # Bercak besar supaya ulangan tekstur tidak kelihatan.
    wide = g.tex("Detail", "T_Plester_D", g.mul(uv, 0.173))
    mark = g.uv(1)
    # Unreal membalik V saat mengimpor FBX.
    mix, worn = g.node(unreal.MaterialExpressionOneMinus, {"": g.part(mark, "g")}), g.part(mark, "r")
    if stripes:
        # Garis dari gambar, bukan dari titik jala: tetap tajam di jala yang hemat dan dari jauh.
        mix = (g.tex("Garis", "T_Garis_D", mark), "R")
    else:
        # Tajam lebih dari 1 = warna kedua disimpan sebagai jarak ke tepinya, lalu ditajamkan di sini.
        mix = g.code("return saturate((M - 0.5) * K + 0.5);", 1, M=mix, K=g.scalar("Tajam", 1.0))
    tone = g.lerp((1.0, 1.0, 1.0), g.mul((detail, ""), 2.0), g.scalar("Kuat_Detail", 1.0))
    base = g.mul(g.lerp(g.color("Warna", (0.5, 0.5, 0.5)), g.color("Warna2", (0.4, 0.4, 0.4)), mix), tone)
    base = g.mul(base, g.lerp((1.0, 1.0, 1.0), g.mul((wide, ""), 2.0), g.scalar("Bercak", 0.35)))
    rub = g.sat(g.mul(g.mul(worn, (detail, "R")), g.mul(g.scalar("Aus", 0.0), 2.0)))
    base = g.lerp(base, g.color("Warna_Aus", (0.7, 0.6, 0.45)), rub)
    if not foliage:
        fuzz = g.mul(g.fresnel(3.0), g.scalar("Bulu", 0.0))
        base = g.add(base, g.mul(base, fuzz))
    rough = g.sat(g.add(g.mul((detail, "A"), g.scalar("Kasar", 1.0)), g.mul(rub, 0.15)))
    strength = g.scalar("Kuat_Normal", 1.0)
    bump = g.code("return normalize(float3(N.xy * K, N.z));", 3, N=(normal, ""), K=strength)
    return base, rough, bump, mix


def clear_view(g):
    """Damar versi raksasa (20 kali) memudar di dekat kamera, supaya tangan dan rambutnya tidak pernah menutupi Kirana.

    Jarinya juga tidak boleh tampak menembus dinding, jadi yang berada di dalam ruangan dihilangkan, baik di kamar biasa
    maupun di ruang raksasa. Hanya berlaku di instans MR_ yang bertopeng. Bahan padat mengabaikan topeng ini, jadi tidak ada biayanya.
    """
    big = g.node(unreal.MaterialExpressionTransform, {"": (1.0, 0.0, 0.0)}, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL,
                 transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    return g.code("float n = frac(52.9829189 * frac(dot(Parameters.SvPosition.xy + 5.588238 * View.StateFrameIndexMod8, float2(0.06711056, 0.00583715))));"
                  "if (H < 0.999 && D < 260.0 && H <= n) return 0.0;"
                  "if (N > 0.0) return smoothstep(N * 0.5, N, D) > n ? 1.0 : 0.0;"
                  "if (length(B) < 10.0) return 1.0;"
                  "float3 a = P - float3(50000.0, 0.0, -10000.0), b = (P - float3(50000.0, 60000.0, -10000.0)) * 0.1;"
                  "float3 q = length(a) < length(b) ? a : b;"
                  "if (abs(q.x) < 604.0 && abs(q.y) < 254.0 && q.z > -4.0 && q.z < 324.0) return 0.0;"
                  "return K < 0.5 || smoothstep(480.0, 640.0, D) > n ? 1.0 : 0.0;",
                  1, B=big, K=g.scalar("Pudar", 1.0), N=g.scalar("Dekat", 0.0), H=g.scalar("Hadir", 1.0), D=g.node(unreal.MaterialExpressionPixelDepth), P=g.node(unreal.MaterialExpressionWorldPosition))


def solid():
    """M_Dasar dan M_Muncul, bahan semua benda padat."""
    out = {}
    for name, masked in (("M_Dasar", False), ("M_Muncul", True)):
        settings = {"blend_mode": unreal.BlendMode.BLEND_MASKED, "two_sided": True} if masked else {}
        g = Graph(name, **settings)
        base, rough, bump, _ = surface(g)
        # Sisi yang menghadap ke bawah selalu lebih gelap, yang menghadap ke atas sedikit berdebu. Tanpa ini semua sisi terlihat sama rata.
        up = g.part(g.node(unreal.MaterialExpressionVertexNormalWS), "b")
        base = g.mul(base, g.code("float d = saturate(U * 0.5 + 0.5); return lerp(0.74, 1.05, smoothstep(0.0, 0.85, d)) * lerp(float3(0.97, 0.99, 1.04), float3(1.02, 1.0, 0.97), d);", 3, U=up))
        g.out(P.MP_BASE_COLOR, base)
        g.out(P.MP_ROUGHNESS, rough)
        g.out(P.MP_NORMAL, bump)
        g.out(P.MP_METALLIC, g.scalar("Logam", 0.0))
        g.out(P.MP_SPECULAR, g.scalar("Kilap", 0.5))
        g.out(P.MP_EMISSIVE_COLOR, g.mul(g.scalar("Nyala", 0.0), g.color("Warna_Nyala", (1.0, 0.55, 0.18))))
        g.out(P.MP_OPACITY_MASK, g.mul(clear_view(g), g.scalar("Tampil", 1.0)) if masked else clear_view(g))
        out[name] = g.done()
    return out


def alive():
    """M_Baju dan M_KulitHidup: kaus, celana, dan kulit kedua tokoh.

    Jala tokohnya dipahat, jadi UV-nya melar. Serat, kusut, dan porinya diambil dari tiga arah menurut letak titik di pose diam,
    jadi rapat di mana-mana dan ikut bergerak bersama badannya.
    """
    out = {}
    for name, skin in (("M_Baju", False), ("M_KulitHidup", True)):
        g = Graph(name, **({"shading_model": unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE} if skin else {}))
        pin = lambda what: g.node(unreal.MaterialExpressionVertexInterpolator, {"": g.node(what)})
        where, face = pin(unreal.MaterialExpressionPreSkinnedPosition), pin(unreal.MaterialExpressionPreSkinnedNormal)
        side = lambda size: g.code("float3 a = abs(N); return (a.y > a.x && a.y > a.z ? P.xz : a.x > a.z ? P.yz : P.xy) / S;", 2, P=where, N=face, S=size)
        fine, wide = side(g.scalar("Rapat", 14.0)), side(g.scalar("Lebar", 62.0))
        thread, thread_n = g.tex("Detail", "T_Kain_D", fine), g.tex("Normal", "T_Kain_N", fine, normal=True)
        crease, crease_n = g.tex("Kusut", "T_Kusut_D", wide), g.tex("Kusut_N", "T_Kusut_N", wide, normal=True)
        mark = g.uv(1)
        mix = g.code("return saturate((M - 0.5) * K + 0.5);", 1, M=g.node(unreal.MaterialExpressionOneMinus, {"": g.part(mark, "g")}), K=g.scalar("Tajam", 1.0))
        base = g.lerp(g.color("Warna", (0.5, 0.5, 0.5)), g.color("Warna2", (0.4, 0.4, 0.4)), mix)
        base = g.mul(base, g.lerp((1.0, 1.0, 1.0), g.mul((thread, ""), 2.0), g.scalar("Kuat_Detail", 0.8)))
        base = g.mul(base, g.lerp((1.0, 1.0, 1.0), g.mul((crease, ""), 2.0), g.scalar("Kuat_Kusut", 0.7)))
        up = g.part(g.node(unreal.MaterialExpressionVertexNormalWS), "b")
        base = g.mul(base, g.code("return lerp(0.80, 1.05, smoothstep(0.0, 0.85, saturate(U * 0.5 + 0.5)));", 1, U=up))
        base = g.add(base, g.mul(base, g.mul(g.fresnel(3.0), g.scalar("Bulu", 0.6))))
        g.out(P.MP_BASE_COLOR, base)
        g.out(P.MP_ROUGHNESS, g.sat(g.mul((thread, "A"), g.scalar("Kasar", 1.0))))
        g.out(P.MP_SPECULAR, 0.35 if skin else 0.25)
        g.out(P.MP_NORMAL, g.code("return normalize(float3(A.xy * K + B.xy * W, 1.0));", 3, A=(thread_n, ""), B=(crease_n, ""), K=g.scalar("Kuat_Normal", 0.6), W=g.scalar("Kuat_Lipat", 0.5)))
        if skin:
            g.out(P.MP_OPACITY, 1.0)
        g.out(P.MP_OPACITY_MASK, clear_view(g))
        out[name] = g.done()
    return out


def parents():
    out = solid()
    out.update(alive())
    out["M_Penanda"] = marker()

    g = Graph("M_Rajut")
    base, rough, bump, _ = surface(g, stripes=True)
    g.out(P.MP_BASE_COLOR, base)
    g.out(P.MP_ROUGHNESS, rough)
    g.out(P.MP_NORMAL, bump)
    out["M_Rajut"] = g.done()

    # Rambut yang hidup. Makin jauh dari kepala makin ikut terayun.
    # Dipakai rambut kempes Damar dan sanggul Kirana. Nilainya diisi tiap saat oleh URdtBody::PlaceHair.
    g = Graph("M_Jambul")
    base, rough, bump, _ = surface(g)
    g.out(P.MP_BASE_COLOR, base)
    g.out(P.MP_ROUGHNESS, rough)
    g.out(P.MP_NORMAL, bump)
    alive = g.code("float far = saturate((length(P - A.xyz) - I * S) / (J * S)); return G.xyz * far * sqrt(far);",
                   3, P=g.node(unreal.MaterialExpressionWorldPosition), A=g.color("Pusat", (0, 0, 0)), G=g.color("Goyang", (0, 0, 0)),
                   S=g.scalar("Besar", 1.0), I=g.scalar("Inti", 21.0), J=g.scalar("Jauh", 15.0))
    g.out(P.MP_WORLD_POSITION_OFFSET, alive)
    g.out(P.MP_OPACITY_MASK, clear_view(g))
    out["M_Jambul"] = g.done()

    g = Graph("M_Kulit", shading_model=unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE)
    base, rough, bump, _ = surface(g)
    g.out(P.MP_BASE_COLOR, base)
    g.out(P.MP_ROUGHNESS, rough)
    g.out(P.MP_NORMAL, bump)
    g.out(P.MP_SPECULAR, 0.35)
    g.out(P.MP_OPACITY, 1.0)
    g.out(P.MP_OPACITY_MASK, clear_view(g))
    out["M_Kulit"] = g.done()

    g = Graph("M_Daun", shading_model=unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE, two_sided=True)
    base, rough, bump, tip = surface(g, True)
    g.out(P.MP_BASE_COLOR, base)
    g.out(P.MP_SUBSURFACE_COLOR, g.mul(base, g.color("Tembus", (0.9, 1.0, 0.35))))
    g.out(P.MP_ROUGHNESS, rough)
    g.out(P.MP_NORMAL, bump)
    g.out(P.MP_SPECULAR, 0.25)
    where = g.node(unreal.MaterialExpressionWorldPosition)
    # Rumput yang nyaris menempel di kamera dibenamkan. Satu helai saja bisa menutup separuh layar.
    sway = g.code("float a = Time * 1.7 + P.x * 0.006 + P.y * 0.004; float b = Time * 4.3 + P.x * 0.05 + P.y * 0.03;"
                  "return float3(sin(a) + 0.35 * sin(b), 0.6 * cos(a * 0.8) + 0.3 * sin(b * 1.2), 0) * T * T * K - float3(0, 0, K > 0 ? 70 * (1 - smoothstep(70, 130, length(P - DFHackToFloat(ResolvedView.WorldCameraOrigin)))) : 0);",
                  3, P=where, Time=g.node(unreal.MaterialExpressionTime), T=tip, K=g.scalar("Angin", 0.0))
    g.out(P.MP_WORLD_POSITION_OFFSET, sway)
    # Dipakai instans MD_ dan MS_ saja: daun di depan kamera menipis. Lihat ARdtGarden::ThinLeaves.
    g.out(P.MP_OPACITY_MASK, g.code("float n = frac(52.9829189 * frac(dot(Parameters.SvPosition.xy + 5.588238 * View.StateFrameIndexMod8, float2(0.06711056, 0.00583715))));"
                                    "return smoothstep(N * 0.5, N, D) > n ? 1.0 : 0.0;", 1, N=g.scalar("Dekat", 520.0), D=g.node(unreal.MaterialExpressionPixelDepth)))
    out["M_Daun"] = g.done()

    # Halaman: rumput dan tanah bercampur menurut jalan setapak.
    g = Graph("M_Halaman")
    uv = g.mul(g.uv(0), 0.42)
    grass, soil = g.tex("Rumput", "T_Rumput_D", uv), g.tex("Tanah", "T_Tanah_D", uv)
    grass_n, soil_n = g.tex("Rumput_N", "T_Rumput_N", uv, True), g.tex("Tanah_N", "T_Tanah_N", uv, True)
    big = g.tex("Bercak", "T_Batu_D", g.mul(g.uv(0), 0.021))
    path = g.node(unreal.MaterialExpressionOneMinus, {"": g.part(g.uv(1), "g")})
    blend = g.code("return smoothstep(0.38, 0.62, T + (H - 0.5) * 0.55 * (1 - abs(2 * T - 1)));", 1, T=path, H=(soil, "R"))
    # Dinding tanah yang tegak: teksturnya diambil dari samping, dan tidak berumput. Dari atas ia melar jadi garis-garis.
    face = g.node(unreal.MaterialExpressionVertexNormalWS)
    flank = g.code("return (abs(N.x) > abs(N.y) ? P.yz : P.xz) * 0.0042;", 2, N=face, P=g.node(unreal.MaterialExpressionWorldPosition))
    steep = g.code("return smoothstep(0.80, 0.58, N.z);", 1, N=face)
    wall, wall_n = g.tex("Tanah", "T_Tanah_D", flank), g.tex("Tanah_N", "T_Tanah_N", flank, True)
    green = g.mul(g.lerp(g.color("Hijau", (0.115, 0.185, 0.030)), g.color("Hijau2", (0.235, 0.235, 0.050)), g.sat(g.code("return (B - 0.36) * 3.2;", 1, B=(big, "R")))), g.mul((grass, ""), 2.0))
    brown = g.mul(g.color("Coklat", (0.205, 0.145, 0.092)), g.mul(g.lerp((soil, ""), (wall, ""), steep), 2.0))
    blend = g.node(unreal.MaterialExpressionMax, {"A": blend, "B": steep})
    g.out(P.MP_BASE_COLOR, g.lerp(green, brown, blend))
    g.out(P.MP_ROUGHNESS, g.lerp((grass, "A"), (soil, "A"), blend))
    g.out(P.MP_NORMAL, g.node(unreal.MaterialExpressionNormalize, {"VectorInput": g.lerp((grass_n, ""), g.lerp((soil_n, ""), (wall_n, ""), steep), blend)}))
    g.out(P.MP_SPECULAR, 0.25)
    out["M_Halaman"] = g.done()

    g = Graph("M_Gambar")
    pic = g.tex("Gambar", "T_Lukisan_D", g.uv(0), picture=True)
    g.out(P.MP_BASE_COLOR, g.mul((pic, ""), g.scalar("Terang", 0.85)))
    g.out(P.MP_ROUGHNESS, g.scalar("Kasar", 0.6))
    # Anyaman untuk karpet. Kuat_Normal 0 berarti kertas atau kanvas yang rata.
    weave = g.tex("Anyaman", "T_Kain_N", g.code("return UV * float2(5, 2) * S;", 2, UV=g.uv(0), S=g.scalar("Ulang", 1.0)), normal=True)
    g.out(P.MP_NORMAL, g.code("return normalize(float3(N.xy * K, 1));", 3, N=(weave, ""), K=g.scalar("Kuat_Normal", 0.0)))
    g.out(P.MP_OPACITY_MASK, clear_view(g))
    out["M_Gambar"] = g.done()

    # Jendela dari luar: kaca mengilap di depan gambar kamar yang bisa menyala.
    g = Graph("M_Jendela")
    pic = g.tex("Gambar", "T_Jendela_D", g.uv(0), picture=True)
    g.out(P.MP_BASE_COLOR, g.mul((pic, ""), 0.55))
    g.out(P.MP_ROUGHNESS, 0.10)
    g.out(P.MP_SPECULAR, 0.8)
    g.out(P.MP_EMISSIVE_COLOR, g.mul(g.mul(g.mul((pic, ""), (pic, "")), g.color("Warna_Nyala", (2.4, 2.0, 1.5))), g.scalar("Nyala", 0.3)))
    out["M_Jendela"] = g.done()

    # Air: jernih dari atas, memantul di tepi, beriak pelan.
    glass = {"blend_mode": unreal.BlendMode.BLEND_TRANSLUCENT, "two_sided": True, "translucency_lighting_mode": unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING}
    g = Graph("M_Air", **glass)
    time = g.node(unreal.MaterialExpressionTime)
    flow = lambda size, x, y: g.code("return UV * S + frac(T * float2(%g, %g));" % (x, y), 2, UV=g.uv(0), S=size, T=time)
    a, c = g.tex("Riak", "T_Riak_N", flow(1.3, 0.05, 0.08), True), g.tex("Riak", "T_Riak_N", flow(2.9, -0.09, 0.05), True)
    rim = g.fresnel(4.0)
    g.out(P.MP_NORMAL, g.code("return normalize(float3((A.xy + B.xy) * 0.55, 1));", 3, A=(a, ""), B=(c, "")))
    g.out(P.MP_BASE_COLOR, g.lerp((0.035, 0.20, 0.24), (0.55, 0.75, 0.80), rim))
    g.out(P.MP_ROUGHNESS, 0.04)
    g.out(P.MP_SPECULAR, 0.6)
    g.out(P.MP_OPACITY, g.lerp(0.62, 0.95, rim))
    out["M_Air"] = g.done()

    g = Graph("M_Toples", **glass)
    rim = g.fresnel(2.6)
    g.out(P.MP_BASE_COLOR, (0.55, 0.72, 0.72))
    g.out(P.MP_ROUGHNESS, 0.05)
    g.out(P.MP_SPECULAR, 0.7)
    g.out(P.MP_OPACITY, g.lerp(0.10, 0.75, rim))
    out["M_Toples"] = g.done()

    # Debu: bola yang tepinya memudar, jadi terlihat seperti kepulan.
    g = Graph("M_Debu", blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, translucency_lighting_mode=unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    g.out(P.MP_BASE_COLOR, g.color("Warna", (0.62, 0.50, 0.36)))
    g.out(P.MP_ROUGHNESS, 1.0)
    soft = g.node(unreal.MaterialExpressionOneMinus, {"": g.fresnel(1.0)})
    g.out(P.MP_OPACITY, g.node(unreal.MaterialExpressionDepthFade, {"Opacity": g.mul(g.mul(soft, soft), 0.55), "FadeDistance": 20.0}))
    out["M_Debu"] = g.done()

    # Sinar dari kaca pembesar Kakek: kerucut tipis di udara, dan kolam cahaya yang memudar ke tepi.
    glow = dict(blend_mode=unreal.BlendMode.BLEND_ADDITIVE, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    g = Graph("M_Sinar", **glow)
    lit = lambda k: g.code("return C * K / max(E, 1e-6);", 3, C=g.color("Warna", (1.0, 0.70, 0.28)), K=k, E=g.node(unreal.MaterialExpressionEyeAdaptation))
    # Tepinya larut, terang di pangkal dan habis sebelum tanah, dan hilang di dekat kamera. Pemain sering berdiri tepat di dalamnya.
    here = g.node(unreal.MaterialExpressionTransformPosition, {"": g.node(unreal.MaterialExpressionWorldPosition)}, transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
                  transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    soft = g.code("float u = saturate(L.x * 0.01); return pow(saturate(1.0 - F), 2.2) * (0.12 + 0.88 * pow(1.0 - u, 1.2)) * smoothstep(1.0, 0.9, u) * smoothstep(0.0, 0.05, u) * smoothstep(260.0, 900.0, D) * (0.82 + 0.18 * sin(atan2(L.y, L.z) * 5.0 + T * 0.5) * sin(u * 11.0 - T * 0.35)) * 0.62;", 1,
                  T=g.node(unreal.MaterialExpressionTime), F=g.fresnel(1.0), L=here, D=g.node(unreal.MaterialExpressionPixelDepth))
    g.out(P.MP_EMISSIVE_COLOR, lit(g.node(unreal.MaterialExpressionDepthFade, {"Opacity": soft, "FadeDistance": 60.0})))
    out["M_Sinar"] = g.done()
    g = Graph("M_SinarAlas", **glow)
    away = g.node(unreal.MaterialExpressionSubtract, {"A": g.node(unreal.MaterialExpressionWorldPosition), "B": g.node(unreal.MaterialExpressionObjectPositionWS)})
    # Gundukan cahaya yang larut ke tepi, tanpa cincin. Hilang di dekat kamera, karena kilau di jendela memakai bahan yang sama.
    ring = g.code("float d = saturate(length(V) / max(R * 0.70, 1.0)); float k = 1.0 - d * d; return k * k * k * 0.42 * smoothstep(60.0, 260.0, D);", 1, V=away, R=g.node(unreal.MaterialExpressionObjectRadius), D=g.node(unreal.MaterialExpressionPixelDepth))
    lit = g.code("return C * K / max(E, 1e-6);", 3, C=g.color("Warna", (1.0, 0.74, 0.30)), K=ring, E=g.node(unreal.MaterialExpressionEyeAdaptation))
    g.out(P.MP_EMISSIVE_COLOR, lit)
    out["M_SinarAlas"] = g.done()
    return out


# nama: (induk, tekstur, warna, warna2, {parameter lain})
WOOD = {"Aus": 0.8, "Warna_Aus": (0.62, 0.42, 0.24)}
ITEMS = {
    "Papan": ("M_Dasar", "Papan", (0.40, 0.215, 0.105), (0.29, 0.145, 0.065), {**WOOD, "Skala": 0.5, "Kasar": 0.85}),
    "Kayu": ("M_Dasar", "Kayu", (0.205, 0.095, 0.043), (0.14, 0.060, 0.026), {**WOOD, "Warna_Aus": (0.42, 0.24, 0.12)}),
    "Kayu_Muda": ("M_Dasar", "Kayu", (0.50, 0.30, 0.145), (0.40, 0.225, 0.10), WOOD),
    "Kulit_Kayu": ("M_Dasar", "Kayu", (0.17, 0.105, 0.066), (0.12, 0.075, 0.045), {"Skala": 0.8, "Kuat_Normal": 2.2, "Kasar": 1.5}),
    "Batu": ("M_Dasar", "Batu", (0.36, 0.33, 0.285), (0.165, 0.180, 0.095), {"Skala": 0.7, "Aus": 0.3}),
    "Batu_Gelap": ("M_Dasar", "Batu", (0.150, 0.130, 0.115), (0.10, 0.11, 0.06), {"Skala": 0.6}),
    "Batu_Gua": ("M_Dasar", "Batu", (0.200, 0.172, 0.150), (0.105, 0.118, 0.088), {"Skala": 0.55, "Aus": 0.25}),
    "Tanah": ("M_Dasar", "Tanah", (0.200, 0.135, 0.080), (0.155, 0.105, 0.062), {"Skala": 0.6}),
    "Tanah_Gelap": ("M_Dasar", "Tanah", (0.085, 0.052, 0.034), (0.06, 0.04, 0.03), {"Skala": 0.6}),
    "Plester": ("M_Dasar", "Plester", (0.72, 0.585, 0.395), (0.60, 0.45, 0.28), {"Skala": 0.5}),
    "Kertas": ("M_Dasar", "Kertas", (0.62, 0.46, 0.265), (0.50, 0.36, 0.20), {"Skala": 1.1}),
    "Cat_Hijau": ("M_Dasar", "Cat", (0.105, 0.27, 0.185), (0.08, 0.21, 0.14), WOOD),
    "Cat_Biru": ("M_Dasar", "Cat", (0.10, 0.235, 0.345), (0.07, 0.18, 0.27), WOOD),
    "Cat_Merah": ("M_Dasar", "Cat", (0.46, 0.060, 0.030), (0.36, 0.04, 0.02), WOOD),
    "Cat_Putih": ("M_Dasar", "Cat", (0.74, 0.68, 0.565), (0.62, 0.55, 0.43), {**WOOD, "Aus": 0.6}),
    "Bufet": ("M_Dasar", "Cat", (0.045, 0.200, 0.205), (0.03, 0.15, 0.15), WOOD),
    "Bufet_Pintu": ("M_Dasar", "Cat", (0.085, 0.300, 0.285), (0.06, 0.24, 0.23), WOOD),
    "Logam": ("M_Dasar", "Logam", (0.72, 0.50, 0.24), (0.5, 0.36, 0.2), {"Logam": 1.0}),
    "Putih": ("M_Dasar", "Keramik", (0.78, 0.74, 0.66), (0.7, 0.66, 0.58), {"Kasar": 2.4}),
    "Hitam": ("M_Dasar", "Logam", (0.022, 0.019, 0.018), (0.02, 0.02, 0.02), {}),
    "Gorden": ("M_Dasar", "Kain", (0.56, 0.22, 0.115), (0.42, 0.15, 0.08), {"Bulu": 0.8, "Skala": 1.5}),
    "Kain_Merah": ("M_Dasar", "Kain", (0.50, 0.075, 0.045), (0.4, 0.05, 0.03), {"Bulu": 0.8, "Skala": 1.5}),
    "Kain_Putih": ("M_Dasar", "Kain", (0.76, 0.70, 0.58), (0.6, 0.52, 0.4), {"Bulu": 0.4, "Skala": 1.5}),
    "Genteng": ("M_Dasar", "Tanah_Liat", (0.46, 0.135, 0.055), (0.31, 0.085, 0.040), {"Aus": 0.4, "Warna_Aus": (0.62, 0.30, 0.17)}),
    "Bata": ("M_Dasar", "Tanah_Liat", (0.42, 0.15, 0.080), (0.32, 0.11, 0.06), {"Aus": 0.3}),
    "Kaca": ("M_Dasar", "Keramik", (0.055, 0.075, 0.085), (0.05, 0.07, 0.08), {"Kasar": 0.6, "Kilap": 0.8}),
    "Kue": ("M_Dasar", "Kardus", (0.56, 0.30, 0.10), (0.4, 0.2, 0.07), {}),
    "Lampu": ("M_Dasar", "Keramik", (1.0, 0.75, 0.45), (1, 0.7, 0.4), {"Nyala": 40.0}),
    "Keramik": ("M_Dasar", "Keramik", (0.80, 0.77, 0.70), (0.7, 0.67, 0.6), {}),
    "Ubin": ("M_Dasar", "Keramik", (0.42, 0.60, 0.57), (0.70, 0.68, 0.58), {"Kasar": 1.4}),
    "Jepit": ("M_Dasar", "Keramik", (0.82, 0.21, 0.19), (0.7, 0.15, 0.15), {"Kasar": 2.0}),
    "Apel": ("M_Dasar", "Keramik", (0.56, 0.030, 0.018), (0.55, 0.32, 0.05), {"Kasar": 2.0}),
    "Kardus": ("M_Dasar", "Kardus", (0.47, 0.295, 0.155), (0.38, 0.23, 0.12), {"Aus": 0.4, "Warna_Aus": (0.6, 0.42, 0.26)}),
    "Lakban": ("M_Dasar", "Keramik", (0.55, 0.40, 0.21), (0.5, 0.36, 0.2), {"Kasar": 1.8}),
    "Kaleng": ("M_Dasar", "Logam", (0.60, 0.075, 0.040), (0.5, 0.05, 0.03), {"Logam": 0.35}),
    "Baju_Damar": ("M_Baju", "Kain", (0.120, 0.265, 0.440), (0.045, 0.105, 0.215), {"Bulu": 0.7, "Tajam": 14.0}),
    "Baju_Kirana": ("M_Rajut", "Rajut", (0.80, 0.370, 0.045), (0.86, 0.710, 0.470), {"Bulu": 0.9, "Bercak": 0.08}),
    "Celana": ("M_Baju", "Denim", (0.235, 0.165, 0.085), (0.18, 0.12, 0.06), {"Bulu": 0.6, "Rapat": 26.0, "Kuat_Kusut": 0.9}),
    "Celana_Kirana": ("M_Baju", "Denim", (0.040, 0.100, 0.115), (0.03, 0.08, 0.09), {"Bulu": 0.8, "Rapat": 24.0, "Kuat_Kusut": 0.9}),
    "Batik": ("M_Gambar", "T_Batik_D", None, None, {"Kasar": 0.9, "Terang": 0.95, "Kuat_Normal": 0.35}),
    "Blirik": ("M_Gambar", "T_Blirik_D", None, None, {"Kasar": 0.22, "Terang": 0.95}),
    "Sandal_Biru": ("M_Dasar", "Keramik", (0.025, 0.190, 0.560), (0.02, 0.15, 0.45), {"Kasar": 2.4}),
    "Sandal_Hijau": ("M_Dasar", "Keramik", (0.060, 0.235, 0.115), (0.045, 0.18, 0.085), {"Kasar": 2.4}),
    "Bot": ("M_Dasar", "Keramik", (0.520, 0.040, 0.026), (0.4, 0.03, 0.02), {"Kasar": 1.2}),
    "Kaus_Kaki": ("M_Rajut", "Rajut", (0.76, 0.680, 0.540), (0.050, 0.270, 0.270), {"Bulu": 0.6}),
    # Pak Jago: seng yang dicat warna ayam kampung.
    "Jago_Badan": ("M_Dasar", "Keramik", (0.300, 0.050, 0.018), (0.20, 0.03, 0.012), {"Kasar": 1.7}),
    "Jago_Dada": ("M_Dasar", "Keramik", (0.620, 0.150, 0.022), (0.45, 0.09, 0.015), {"Kasar": 1.7}),
    "Jago_Leher": ("M_Dasar", "Keramik", (0.860, 0.400, 0.045), (0.70, 0.27, 0.03), {"Kasar": 1.6}),
    "Jago_Ekor": ("M_Dasar", "Keramik", (0.012, 0.120, 0.085), (0.01, 0.07, 0.06), {"Kasar": 1.1}),
    "Jago_Ekor_Biru": ("M_Dasar", "Keramik", (0.020, 0.075, 0.180), (0.015, 0.05, 0.12), {"Kasar": 1.1}),
    "Jago_Jengger": ("M_Dasar", "Keramik", (0.680, 0.030, 0.028), (0.5, 0.02, 0.02), {"Kasar": 1.4}),
    "Jago_Paruh": ("M_Dasar", "Keramik", (0.880, 0.480, 0.040), (0.7, 0.36, 0.03), {"Kasar": 1.5}),
    "Sarung_Tua": ("M_Dasar", "Kain", (0.055, 0.115, 0.260), (0.04, 0.08, 0.19), {"Bulu": 0.7, "Skala": 1.5}),
    "Sarung_Muda": ("M_Dasar", "Kain", (0.660, 0.620, 0.520), (0.5, 0.47, 0.4), {"Bulu": 0.6, "Skala": 1.5}),
    "Meteran": ("M_Dasar", "Kertas", (0.880, 0.540, 0.035), (0.8, 0.48, 0.03), {"Kasar": 0.8, "Kuat_Detail": 0.4}),
    "Rafia": ("M_Dasar", "Keramik", (0.780, 0.085, 0.230), (0.7, 0.07, 0.2), {"Kasar": 1.8}),
    "Kasur": ("M_Dasar", "Kain", (0.74, 0.660, 0.510), (0.060, 0.130, 0.330), {"Bulu": 0.4, "Skala": 1.5}),
    "Bintik": ("M_Kulit", "Kulit", (0.36, 0.155, 0.080), (0.36, 0.155, 0.08), {"Bercak": 0.0}),
    "Luka": ("M_Dasar", "Kain", (0.84, 0.620, 0.410), (0.8, 0.58, 0.38), {"Skala": 2.0}),
    "Iris_Terang": ("M_Dasar", "Keramik", (0.460, 0.210, 0.055), (0.4, 0.18, 0.05), {"Kasar": 0.6}),
    "Gigi": ("M_Muncul", "Keramik", (0.86, 0.820, 0.740), (0.8, 0.76, 0.68), {}),
    "Gigi_Luar": ("M_Muncul", "Keramik", (0.86, 0.820, 0.740), (0.8, 0.76, 0.68), {}),
    "Rambut": ("M_Dasar", "Rambut", (0.052, 0.027, 0.017), (0.09, 0.045, 0.025), {"Bulu": 0.9, "Skala": 3.6, "Kuat_Normal": 0.55, "Kuat_Detail": 0.75, "Kasar": 1.35}),
    "Jambul": ("M_Jambul", "Rambut", (0.052, 0.027, 0.017), (0.09, 0.045, 0.025), {"Bulu": 0.9, "Skala": 3.6, "Kuat_Normal": 0.55, "Kuat_Detail": 0.75, "Kasar": 1.35}),
    "Sanggul": ("M_Jambul", "Rambut", (0.052, 0.027, 0.017), (0.09, 0.045, 0.025), {"Bulu": 1.1, "Skala": 4.0, "Kuat_Normal": 0.8, "Kasar": 1.5, "Inti": 15.0, "Jauh": 26.0}),
    "Iris": ("M_Dasar", "Keramik", (0.150, 0.058, 0.018), (0.30, 0.13, 0.04), {"Kasar": 0.6}),
    "Mata": ("M_Dasar", "Keramik", (0.86, 0.83, 0.78), (0.8, 0.77, 0.7), {"Kasar": 0.8}),
    "Kilau": ("M_Dasar", "Keramik", (1.0, 1.0, 1.0), (1, 1, 1), {}),
    "Mata_Tidur": ("M_Dasar", "Bulu", (0.050, 0.022, 0.012), (0.05, 0.02, 0.01), {}),
    "Mata_Oyen": ("M_Dasar", "Keramik", (0.62, 0.50, 0.055), (0.5, 0.4, 0.05), {"Kasar": 0.5}),
    "Oyen": ("M_Dasar", "Bulu", (0.72, 0.275, 0.050), (0.42, 0.120, 0.020), {"Bulu": 1.2, "Skala": 1.0}),
    "Bulu_Putih": ("M_Dasar", "Bulu", (0.80, 0.70, 0.56), (0.7, 0.6, 0.46), {"Bulu": 0.8}),
    "Hidung": ("M_Dasar", "Keramik", (0.62, 0.21, 0.17), (0.5, 0.16, 0.13), {"Kasar": 2.4}),
    "Percik": ("M_Dasar", "Keramik", (0.36, 0.62, 0.68), (0.3, 0.55, 0.6), {"Kasar": 0.5, "Kilap": 0.8}),
    "Kulit": ("M_KulitHidup", "Pori", (0.60, 0.330, 0.200), (0.62, 0.23, 0.135), {"Rapat": 11.0, "Lebar": 38.0, "Kuat_Normal": 0.45, "Kuat_Lipat": 0.05, "Kuat_Kusut": 0.22, "Kuat_Detail": 0.8, "Bulu": 0.35}),
    "Mulut": ("M_Muncul", "Kulit", (0.33, 0.075, 0.055), (0.3, 0.07, 0.05), {}),
    "Alis": ("M_Muncul", "Rambut", (0.052, 0.027, 0.017), (0.09, 0.045, 0.025), {"Bulu": 0.6, "Skala": 2.0}),
    "Alis_Marah": ("M_Muncul", "Rambut", (0.052, 0.027, 0.017), (0.09, 0.045, 0.025), {"Bulu": 0.6, "Skala": 2.0}),
    "Mulut_Marah": ("M_Muncul", "Kulit", (0.33, 0.075, 0.055), (0.3, 0.07, 0.05), {}),
    "Alis_Kaget": ("M_Muncul", "Rambut", (0.052, 0.027, 0.017), (0.09, 0.045, 0.025), {"Bulu": 0.6, "Skala": 2.0}),
    "Mulut_Kaget": ("M_Muncul", "Kulit", (0.33, 0.075, 0.055), (0.3, 0.07, 0.05), {}),
    "Alis_Senang": ("M_Muncul", "Rambut", (0.052, 0.027, 0.017), (0.09, 0.045, 0.025), {"Bulu": 0.6, "Skala": 2.0}),
    "Mulut_Senang": ("M_Muncul", "Kulit", (0.33, 0.075, 0.055), (0.3, 0.07, 0.05), {}),
    "Alis_Sedih": ("M_Muncul", "Rambut", (0.052, 0.027, 0.017), (0.09, 0.045, 0.025), {"Bulu": 0.6, "Skala": 2.0}),
    "Mulut_Sedih": ("M_Muncul", "Kulit", (0.33, 0.075, 0.055), (0.3, 0.07, 0.05), {}),
    "Alis_Takut": ("M_Muncul", "Rambut", (0.052, 0.027, 0.017), (0.09, 0.045, 0.025), {"Bulu": 0.6, "Skala": 2.0}),
    "Mulut_Takut": ("M_Muncul", "Kulit", (0.33, 0.075, 0.055), (0.3, 0.07, 0.05), {}),
    "Melotot": ("M_Muncul", "Keramik", (0.86, 0.83, 0.78), (0.8, 0.77, 0.7), {"Kasar": 0.8}),
    "Melotot_Hitam": ("M_Muncul", "Kulit", (0.022, 0.019, 0.018), (0.02, 0.02, 0.02), {}),
    "Karung": ("M_Dasar", "Kain", (0.60, 0.47, 0.29), (0.42, 0.31, 0.18), {"Skala": 2.4, "Bulu": 0.6}),
    # Warga kampung: mulutnya jala biasa, jadi tidak memakai bahan yang dimunculkan lewat kode.
    "Mulut_Warga": ("M_Dasar", "Kulit", (0.33, 0.075, 0.055), (0.3, 0.07, 0.05), {"Kasar": 1.2}),
    "Mulut_Dalam": ("M_Dasar", "Kulit", (0.090, 0.012, 0.012), (0.46, 0.10, 0.09), {"Kasar": 1.0}),
    "Hitam_Kain": ("M_Dasar", "Kain", (0.020, 0.018, 0.020), (0.03, 0.028, 0.03), {"Bulu": 1.0, "Skala": 2.0}),
    "Mulut_Buka": ("M_Muncul", "Kulit", (0.13, 0.018, 0.018), (0.1, 0.01, 0.01), {}),
    "Kedip": ("M_Muncul", "Kulit", (0.56, 0.300, 0.180), (0.56, 0.3, 0.18), {"Bercak": 0.0}),
    "Kedip_Garis": ("M_Muncul", "Kulit", (0.030, 0.014, 0.010), (0.03, 0.014, 0.01), {}),
    "Daun": ("M_Daun", "Daun", (0.095, 0.205, 0.035), (0.21, 0.31, 0.055), {}),
    "Daun_Gelap": ("M_Dasar", "Daun", (0.030, 0.052, 0.013), (0.03, 0.05, 0.013), {"Kasar": 1.6, "Kuat_Normal": 2.5}),
    "Daun_Pohon": ("M_Daun", "Daun", (0.085, 0.165, 0.028), (0.300, 0.350, 0.055), {}),
    "Daun_Jingga": ("M_Daun", "Daun", (0.42, 0.130, 0.022), (0.74, 0.350, 0.050), {"Tembus": (1.0, 0.6, 0.2)}),
    "Daun_Semak": ("M_Daun", "Daun", (0.060, 0.135, 0.032), (0.185, 0.270, 0.060), {}),
    "Rumput_Bilah": ("M_Daun", "Daun", (0.075, 0.125, 0.022), (0.330, 0.340, 0.075), {"Angin": 5.0, "Kasar": 1.1}),
    "Bunga_Merah": ("M_Daun", "Daun", (0.72, 0.090, 0.070), (0.80, 0.17, 0.12), {"Tembus": (1, 0.5, 0.4)}),
    "Bunga_Kuning": ("M_Daun", "Daun", (0.85, 0.52, 0.050), (0.9, 0.62, 0.1), {"Tembus": (1, 0.8, 0.3)}),
    "Bunga_Putih": ("M_Daun", "Daun", (0.85, 0.80, 0.70), (0.9, 0.86, 0.78), {"Tembus": (1, 1, 0.9)}),
    "Bunga_Ungu": ("M_Daun", "Daun", (0.34, 0.17, 0.62), (0.46, 0.27, 0.74), {"Tembus": (0.8, 0.6, 1)}),
    "Kaca_Toples": ("M_Toples", None, None, None, {}),
    "Rumput": ("M_Halaman", None, None, None, {}),
    "Debu": ("M_Debu", None, None, None, {}),
    "Penanda": ("M_Penanda", None, None, None, {}),
    "Sinar": ("M_Sinar", None, None, None, {}),
    "SinarAlas": ("M_SinarAlas", None, None, None, {}),
    "Kain_Biru": ("M_Dasar", "Kain", (0.085, 0.175, 0.340), (0.06, 0.13, 0.27), {"Bulu": 0.8, "Skala": 1.5, "Bercak": 0.1}),
    # Terpal plastik: licin dan tanpa bulu, supaya tidak bergaris kalau dilihat dari pinggir.
    "Kulit_Kodok": ("M_Dasar", "Kulit", (0.105, 0.150, 0.045), (0.060, 0.075, 0.022), {"Kasar": 0.55, "Bercak": 0.9}),
    "Bulu_Pipit": ("M_Dasar", "Kain", (0.190, 0.105, 0.050), (0.075, 0.040, 0.022), {"Bercak": 0.8}),
    "Kulit_Cicak": ("M_Dasar", "Kulit", (0.330, 0.235, 0.150), (0.200, 0.140, 0.090), {"Bercak": 0.6}),
    "Terpal": ("M_Dasar", "Keramik", (0.070, 0.165, 0.345), (0.05, 0.12, 0.27), {"Kasar": 3.0, "Bercak": 0.10}),
    "Kain_Hijau": ("M_Dasar", "Kain", (0.170, 0.290, 0.160), (0.12, 0.22, 0.12), {"Bulu": 0.8, "Skala": 1.5, "Bercak": 0.1}),
    "Rotan": ("M_Dasar", "Kayu", (0.560, 0.335, 0.140), (0.42, 0.235, 0.09), {**WOOD, "Skala": 1.6}),
    "Besi": ("M_Dasar", "Logam", (0.060, 0.056, 0.055), (0.05, 0.046, 0.045), {"Logam": 0.6, "Kasar": 1.7}),
    "Layar": ("M_Dasar", "Keramik", (0.030, 0.042, 0.038), (0.03, 0.04, 0.036), {"Kasar": 0.5, "Kilap": 0.8}),
    "Boneka": ("M_Dasar", "Bulu", (0.480, 0.275, 0.125), (0.36, 0.195, 0.08), {"Bulu": 1.2, "Skala": 1.4}),
    "Bara": ("M_Dasar", "Tanah_Liat", (0.90, 0.20, 0.03), (0.45, 0.06, 0.01), {"Nyala": 2.2, "Warna_Nyala": (1.0, 0.17, 0.02)}),
    # Gudang, sup, dan balon.
    "Kain_Emas": ("M_Dasar", "Kain", (0.72, 0.40, 0.075), (0.58, 0.29, 0.04), {"Bulu": 0.7, "Skala": 1.5}),
    "Daun_Terang": ("M_Dasar", "Kain", (0.20, 0.42, 0.075), (0.13, 0.31, 0.05), {"Bulu": 0.3, "Skala": 1.2}),
    "Bambu": ("M_Dasar", "Kayu", (0.58, 0.43, 0.17), (0.46, 0.32, 0.11), {"Skala": 0.7, "Kasar": 0.8}),
    # Lumut basah di pegangan yang licin.
    "Lumut": ("M_Dasar", "Rumput", (0.085, 0.190, 0.040), (0.045, 0.115, 0.030), {"Skala": 2.6, "Kasar": 0.42, "Bercak": 0.7, "Bulu": 0.4}),
    # Pelepah gedebok: hijau kecokelatan, licin karena basah, dan urat memanjangnya dari kayu.
    "Batang_Pisang": ("M_Dasar", "Kayu", (0.235, 0.270, 0.085), (0.150, 0.110, 0.045), {"Skala": 1.3, "Kasar": 0.55, "Bercak": 0.35}),
    "Gedebok_Muda": ("M_Dasar", "Kayu", (0.640, 0.660, 0.390), (0.52, 0.50, 0.26), {"Skala": 2.0, "Kasar": 0.7}),
    "Pisang": ("M_Dasar", "Keramik", (0.86, 0.50, 0.035), (0.62, 0.40, 0.05), {"Kasar": 1.6}),
    "Jeruk": ("M_Dasar", "Keramik", (0.80, 0.26, 0.020), (0.74, 0.34, 0.03), {"Kasar": 2.2}),
    "Kuah": ("M_Dasar", "Keramik", (0.70, 0.36, 0.07), (0.62, 0.28, 0.05), {"Kasar": 0.9}),
    "Jendela_Senja": ("M_Dasar", "Keramik", (1.0, 0.75, 0.45), (1, 0.7, 0.4), {"Nyala": 9.0, "Warna_Nyala": (1.0, 0.60, 0.24)}),
    "Layar_Film": ("M_Dasar", "Kain", (0.78, 0.74, 0.66), (0.62, 0.57, 0.48), {"Bulu": 0.3, "Skala": 0.5, "Bercak": 0.35, "Nyala": 1.5, "Warna_Nyala": (1.0, 0.90, 0.72)}),
    "Nyala_Toska": ("M_Dasar", "Kain", (0.06, 0.52, 0.46), (0.04, 0.38, 0.40), {"Bulu": 0.6, "Nyala": 0.55, "Warna_Nyala": (0.05, 0.85, 0.72)}),
    "Nyala_Ungu": ("M_Dasar", "Kain", (0.38, 0.14, 0.56), (0.28, 0.10, 0.45), {"Bulu": 0.6, "Nyala": 0.6, "Warna_Nyala": (0.55, 0.18, 0.95)}),
    "Nyala_Merah": ("M_Dasar", "Kain", (0.62, 0.085, 0.055), (0.5, 0.06, 0.04), {"Bulu": 0.6, "Nyala": 0.12, "Warna_Nyala": (1.0, 0.12, 0.06)}),
    "Nyala_Kuning": ("M_Dasar", "Kain", (0.74, 0.45, 0.06), (0.6, 0.34, 0.04), {"Bulu": 0.6, "Nyala": 0.12, "Warna_Nyala": (1.0, 0.62, 0.08)}),
    "Nyala_Biru": ("M_Dasar", "Kain", (0.07, 0.24, 0.62), (0.05, 0.17, 0.5), {"Bulu": 0.6, "Nyala": 0.12, "Warna_Nyala": (0.10, 0.42, 1.0)}),
    "Nyala_Api": ("M_Dasar", "Keramik", (1.0, 0.42, 0.06), (1, 0.3, 0.03), {"Nyala": 9.0, "Warna_Nyala": (1.0, 0.36, 0.05)}),
    "Nyala_Putih": ("M_Dasar", "Keramik", (0.85, 0.92, 1.0), (0.8, 0.9, 1.0), {"Nyala": 16.0, "Warna_Nyala": (0.72, 0.86, 1.0)}),
    "Nyala_Wangi": ("M_Dasar", "Kain", (0.95, 0.70, 0.36), (0.9, 0.6, 0.28), {"Bulu": 1.0, "Nyala": 1.1, "Warna_Nyala": (1.0, 0.62, 0.26)}),
    "Lampion_Nyala": ("M_Dasar", "Kertas", (1.0, 0.56, 0.20), (0.95, 0.45, 0.12), {"Nyala": 1.9, "Warna_Nyala": (1.0, 0.44, 0.10)}),
    "Lampion_Padam": ("M_Dasar", "Kertas", (0.46, 0.33, 0.22), (0.36, 0.25, 0.16), {"Kasar": 0.9}),
    "Lampu_Kecil": ("M_Dasar", "Keramik", (1.0, 0.75, 0.45), (1, 0.7, 0.4), {"Nyala": 26.0}),
    # Kampung di luar pagar.
    "Sawah_Air": ("M_Dasar", "Keramik", (0.115, 0.120, 0.080), (0.075, 0.088, 0.060), {"Kasar": 0.22, "Kilap": 0.9, "Skala": 0.25}),
    "Rumput_Galengan": ("M_Dasar", "Rumput", (0.165, 0.225, 0.050), (0.240, 0.250, 0.065), {"Skala": 1.1, "Kasar": 1.2, "Bercak": 0.6}),
    "Padi": ("M_Daun", "Daun", (0.090, 0.185, 0.022), (0.360, 0.460, 0.070), {"Angin": 7.0, "Kasar": 1.1}),
    "Padi_Emas": ("M_Daun", "Daun", (0.230, 0.200, 0.030), (0.780, 0.500, 0.085), {"Angin": 7.0, "Kasar": 1.1, "Tembus": (1.0, 0.75, 0.3)}),
    "Jerami": ("M_Dasar", "Kayu", (0.62, 0.44, 0.17), (0.46, 0.31, 0.10), {"Skala": 2.2, "Kasar": 1.5}),
    "Kerbau": ("M_Dasar", "Kulit", (0.105, 0.085, 0.078), (0.075, 0.060, 0.055), {"Kasar": 1.3}),
    "Gunung": ("M_Dasar", "Tanah", (0.050, 0.092, 0.080), (0.038, 0.070, 0.066), {"Skala": 0.004, "Kasar": 1.6}),
    "Gunung_Atas": ("M_Dasar", "Tanah", (0.115, 0.100, 0.098), (0.080, 0.075, 0.078), {"Skala": 0.004, "Kasar": 1.6}),
    "Asap": ("M_Debu", None, None, None, {"Warna": (0.62, 0.58, 0.55)}),
    "Awan": ("M_Debu", None, None, None, {"Warna": (0.86, 0.90, 0.97)}),
    "Titip": ("M_Gambar", "T_Titip_D", None, None, {"Kasar": 0.8}),
    "Papan_Kampung": ("M_Gambar", "T_Papan_Kampung_D", None, None, {"Kasar": 0.8}),
    "Karpet": ("M_Gambar", "T_Karpet_D", None, None, {"Kasar": 0.96, "Terang": 0.95, "Kuat_Normal": 0.9}),
    "Isi": ("M_Gambar", "T_Isi_D", None, None, {"Kasar": 0.55, "Terang": 0.9}),
    "Jendela": ("M_Jendela", "T_Jendela_D", None, None, {}),
    "Lukisan": ("M_Gambar", "T_Lukisan_D", None, None, {"Kasar": 0.35}),
    "Papan_Jual": ("M_Gambar", "T_Papan_Jual_D", None, None, {}),
    "Tulisan": ("M_Gambar", "T_Tulisan_D", None, None, {"Kasar": 0.8, "Terang": 0.7}),
}


def mist():
    """M_Kabut: kabut sore di bagian Sup, sebagai langkah pascaolah.

    Kabut tinggi bawaan ikut memenuhi ruangan di dalam rumah karena letaknya jauh di bawah tanah. Yang ini memakai jarak:
    di ruang utama baru mulai setelah dinding, jadi hanya pemandangan di balik jendela yang memutih.
    """
    path = f"{MAT}/M_Kabut"
    mat = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset("M_Kabut", MAT, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    mat.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_DOF)
    g = Graph("M_Kabut")
    seen = g.node(unreal.MaterialExpressionSceneTexture, scene_texture_id=unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    depth = g.node(unreal.MaterialExpressionSceneTexture, scene_texture_id=unreal.SceneTextureId.PPI_SCENE_DEPTH)
    glow = g.node(unreal.MaterialExpressionEyeAdaptationInverse, {"LightValueInput": g.color("Warna", (1.05, 0.97, 0.85))})
    g.out(P.MP_EMISSIVE_COLOR, g.code(
        "bool inside = Cam.x > 25000.0;"
        "if (inside && Cam.y > 15000.0) return S;"
        "float d = max(0.0, D - (inside ? 1500.0 : 420.0));"
        "float a = (1.0 - exp(-d / 620.0)) * 0.965 * T;"
        "return lerp(S, C, a);",
        3, S=g.part((seen[0], "Color"), "rgb"), D=g.part((depth[0], "Color"), "r"), C=glow, T=g.scalar("Tebal", 0.0), Cam=g.node(unreal.MaterialExpressionCameraPositionWS)))
    g.done()


def marker():
    """M_Penanda: lingkaran tanda di tanah. Tepinya cincin yang jelas, tengahnya tipis dengan riak yang menyempit, jadi rumput di bawahnya tetap terlihat."""
    g = Graph("M_Penanda", blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    seen = g.node(unreal.MaterialExpressionEyeAdaptation)
    away = g.node(unreal.MaterialExpressionTransformPosition, {"": g.node(unreal.MaterialExpressionWorldPosition)}, transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD,
                  transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL)
    # Tabung bawaan Unreal berjari-jari 50 cm sebelum diperbesar.
    ring = g.code("float d = length(L.xy) / 50.0; float edge = smoothstep(0.80, 0.90, d) * (1.0 - smoothstep(0.97, 1.0, d));"
                  "float w = frac(d * 1.6 + T * 0.55); float wave = smoothstep(0.55, 0.9, w) * (1.0 - smoothstep(0.9, 1.0, w)) * smoothstep(0.1, 0.5, d);"
                  "return saturate(0.82 * edge + 0.26 * wave * (1.0 - edge) + 0.12 * d);", 1, L=away, T=g.node(unreal.MaterialExpressionTime))
    glow = g.code("return C * 1.35 / max(E, 1e-6);", 3, C=g.color("Warna", (0.9, 0.6, 0.1)), E=seen)
    g.out(P.MP_EMISSIVE_COLOR, glow)
    g.out(P.MP_OPACITY, ring)
    return g.done()


def shade():
    """M_Bayang: bayangan di layar tancap. Tidak menerima cahaya, jadi tidak ikut mengilap kena proyektor.

    Layar berisi batas kain layarnya di dunia (kiri, bawah, kanan, atas). Di luar kain tidak ada bayangan.
    """
    g = Graph("M_Bayang", blend_mode=unreal.BlendMode.BLEND_MASKED, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    g.mat.set_editor_property("used_with_skeletal_mesh", True)
    g.out(P.MP_EMISSIVE_COLOR, g.color("Warna", (0.030, 0.021, 0.018)))
    low, high = g.color("Kiri_Bawah", (-1e7, 0, -1e7)), g.color("Kanan_Atas", (1e7, 0, 1e7))
    g.out(P.MP_OPACITY_MASK, g.code("return (W.x > A.x && W.z > A.z && W.x < B.x && W.z < B.z) ? 1.0 : 0.0;", 1, W=g.node(unreal.MaterialExpressionWorldPosition), A=low, B=high))
    g.done()


def instances(parent):
    for name, (base, texture, first, second, more) in ITEMS.items():
        path = f"{MAT}/MI_{name}"
        item = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(f"MI_{name}", MAT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        lib.clear_all_material_instance_parameters(item)
        lib.set_material_instance_parent(item, parent[base])
        if base in ("M_Gambar", "M_Jendela"):
            lib.set_material_instance_texture_parameter_value(item, "Gambar", assets.load_asset(f"{TEX}/{texture}"))
        elif texture:
            for key, kind in (("Detail", "D"), ("Normal", "N")):
                lib.set_material_instance_texture_parameter_value(item, key, assets.load_asset(f"{TEX}/T_{texture}_{kind}"))
            more = {"Warna": first, "Warna2": second, **more}
        for key, value in more.items():
            if isinstance(value, tuple):
                lib.set_material_instance_vector_parameter_value(item, key, unreal.LinearColor(*value, 1))
            else:
                lib.set_material_instance_scalar_parameter_value(item, key, value)
        lib.update_material_instance(item)
        assets.save_loaded_asset(item)
    return len(ITEMS)


def masked_twin(name, source, path):
    """Turunan bertopeng dari satu bahan padat."""
    item = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name, MAT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(item, source)
    change = item.get_editor_property("base_property_overrides")
    change.set_editor_property("override_blend_mode", True)
    change.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    item.set_editor_property("base_property_overrides", change)
    lib.update_material_instance(item)
    assets.save_loaded_asset(item)


def thin_leaves():
    """MD_X: bagian pohon yang menipis kalau tepat di depan kamera.

    Gumpalan gelap di dalam mahkotanya harus menipis bersama daunnya. Kalau tidak, pohonnya tampak botak dan bolong saat kamera berputar.
    """
    # MS_X: pot dan tanaman gantung. Kecil, jadi baru menipis kalau benar-benar di depan kamera.
    # MB_X: semak halaman. Kamera Damar bisa masuk ke dalamnya waktu ia berputar.
    for kind, name, near in (("MD", "Daun_Pohon", 0), ("MD", "Daun_Jingga", 0), ("MD", "Daun_Semak", 0), ("MD", "Daun_Gelap", 540), ("MD", "Kulit_Kayu", 380), ("MD", "Jeruk", 540),
                             # Gerigi batu di gua kelelawar yang baru dilewati Damar.
                             ("MS", "Batu_Gua", 430),
                             ("MS", "Daun", 150), ("MS", "Daun_Semak", 150), ("MS", "Daun_Gelap", 160),
                             ("MB", "Daun", 330), ("MB", "Daun_Semak", 330), ("MB", "Daun_Gelap", 340),
                             # Daun pintu kebun yang terbuka ke arah lembah, tepat di belakang Damar.
                             ("MP", "Cat_Biru", 320), ("MP", "Besi", 320), ("MP", "Logam", 320),
                             # Lengkungan pintu kebun: berdiri tepat di antara kamera dan Damar yang baru lewat.
                             *(("MG", name, 580) for name in ("Daun", "Bunga_Ungu", "Bunga_Putih", "Kayu", "Kayu_Muda", "Besi", "Hitam", "Jepit", "Papan_Kampung", "Genteng", "Bambu", "Kain_Emas", "Daun_Terang")),
                             # Tiang bata gapura kampung: Damar sering mengobrol tepat di baliknya.
                             *(("MG", name, 360) for name in ("Bata", "Batu", "Kain_Merah")),
                             # Pagar, tiang ayunan, dan sumur: saat Oyen menempel, kameranya menyerong jauh dari Damar dan sering jatuh di baliknya.
                             *(("MF", name, 340) for name in ("Cat_Putih", "Logam", "Kayu", "Kayu_Muda", "Kulit_Kayu", "Rotan", "Genteng", "Daun", "Bunga_Kuning", "Bunga_Ungu", "Bunga_Putih", "Bunga_Merah", "Besi", "Jepit", "Meteran",
                                                           # Pos ronda dan tiang listrik di jalan kampung.
                                                           "Bambu", "Papan", "Rafia", "Hitam", "Jendela_Senja", "Keramik", "Cat_Hijau"))):
        masked_twin(f"{kind}_{name}", assets.load_asset(f"{MAT}/MI_{name}"), f"{MAT}/{kind}_{name}")
        if near:
            item = assets.load_asset(f"{MAT}/{kind}_{name}")
            lib.set_material_instance_scalar_parameter_value(item, "Dekat", float(near))
            lib.update_material_instance(item)
            assets.save_loaded_asset(item)


def giants():
    """MR_X: turunan bertopeng dari MI_X untuk Damar versi raksasa, dan untuk tokoh yang memudar saat kameranya menempel. Bahan wajah sudah bertopeng dari sananya."""
    bodies = [assets.load_asset(f"/Game/Tokoh/SK_{who}") for who in ("Damar", "Kirana")]
    if not all(bodies):
        raise RuntimeError("SK_Damar atau SK_Kirana belum ada, jalankan tokoh.py dulu")
    # Helm panci dan ransel bantal ikut memudar bersama badannya.
    slots = [slot for body in bodies for slot in body.get_editor_property("materials")]
    slots += [slot for name in ("SM_Panci", "SM_Bantal") for slot in assets.load_asset(f"/Game/Model/{name}").get_editor_property("static_materials")]
    count = 0
    for slot in slots:
        source = slot.get_editor_property("material_interface")
        name = source.get_name() if source else ""
        if not name.startswith("MI_") or source.get_blend_mode() == unreal.BlendMode.BLEND_MASKED:
            continue
        masked_twin(f"MR_{name[3:]}", source, f"{MAT}/MR_{name[3:]}")
        count += 1
    return count
