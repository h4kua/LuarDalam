"""Alat bersama untuk membuat model di Blender.

Semua ukuran memakai sumbu Unreal dalam cm (X kanan Damar, Y ke arah Damar, Z atas).
Blender memakai meter dan arah Y yang terbalik, jadi titik diubah saat model dibuat.

Tiap model membawa dua lapis UV:
  UV0  proyeksi dalam meter, seratnya mengikuti sisi terpanjang tiap papan
  UV1  U = tepi yang aus, V = campuran ke warna kedua material
"""
import math
import os

import bmesh
import bpy
import numpy as np

# RDT_MODEL: menulis ke folder lain, untuk membandingkan sebelum menimpa model yang dipakai game.
OUT = os.environ.get("RDT_MODEL") or os.path.join(os.path.dirname(os.path.abspath(__file__)), "model")
os.makedirs(OUT, exist_ok=True)
BEVELS = (0.08, 0.2, 0.4, 0.8, 1.6)


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def material(name):
    mat = bpy.data.materials.get(name)
    if not mat:
        mat = bpy.data.materials.new(name)
        r = np.random.default_rng(abs(hash(name)) % 9999)
        mat.diffuse_color = (*PREVIEW.get(name, tuple(r.uniform(0.3, 0.8, 3))), 1)
    return mat


def drop_faces(obj, name):
    """Membuang sisi yang memakai bahan ini, berikut titik dan tempat bahannya."""
    import bmesh
    slot = next((i for i, mat in enumerate(obj.data.materials) if mat.name == name), None)
    if slot is None:
        return
    mesh = bmesh.new()
    mesh.from_mesh(obj.data)
    bmesh.ops.delete(mesh, geom=[f for f in mesh.faces if f.material_index == slot], context="FACES")
    mesh.to_mesh(obj.data)
    mesh.free()
    obj.data.materials.pop(index=slot)


PREVIEW = {
    "Kulit": (0.80, 0.52, 0.36), "Rambut": (0.10, 0.06, 0.05), "Putih": (0.9, 0.9, 0.88), "Hitam": (0.02, 0.02, 0.02), "Iris": (0.30, 0.15, 0.06),
    "Kayu": (0.36, 0.20, 0.10), "Kayu_Muda": (0.62, 0.42, 0.24), "Plester": (0.85, 0.78, 0.64), "Genteng": (0.66, 0.27, 0.15), "Batu": (0.45, 0.44, 0.42),
    "Bufet": (0.10, 0.36, 0.38), "Bufet_Pintu": (0.18, 0.48, 0.48), "Logam": (0.6, 0.5, 0.3), "Kertas": (0.82, 0.72, 0.52), "Papan": (0.55, 0.36, 0.2),
    "Daun": (0.20, 0.42, 0.12), "Daun_Muda": (0.42, 0.55, 0.16), "Oyen": (0.95, 0.50, 0.14), "Kaca": (0.4, 0.6, 0.7), "Topi": (0.10, 0.28, 0.62),
    "Baju_Damar": (0.20, 0.38, 0.62), "Baju_Kirana": (0.95, 0.62, 0.14), "Celana": (0.16, 0.22, 0.36), "Mulut": (0.45, 0.10, 0.09), "Pipi": (0.9, 0.5, 0.42), "Mata": (0.9, 0.9, 0.88), "Kilau": (1, 1, 1), "Sepatu": (0.75, 0.25, 0.18), "Hoodie": (0.95, 0.62, 0.14), "Jepit": (0.95, 0.35, 0.35), "Celana_Kirana": (0.30, 0.38, 0.52), "Bulu_Putih": (0.93, 0.88, 0.8), "Hidung": (0.85, 0.45, 0.42), "Mata_Tidur": (0.2, 0.1, 0.06), "Mata_Oyen": (0.85, 0.72, 0.15),
}


def make_object(name, points, faces, mats, uv0=None, uv1=None, smooth=True):
    """Obyek Blender dari larik. points dalam cm sumbu Unreal, faces sudah berputar benar untuk Blender."""
    mesh = bpy.data.meshes.new(name)
    points = np.asarray(points, dtype=np.float64)
    mesh.from_pydata((points * (0.01, -0.01, 0.01)).tolist(), [], faces if isinstance(faces, list) else faces.tolist())
    names = [mats] if isinstance(mats, str) else list(dict.fromkeys(mats))
    for item in names:
        mesh.materials.append(material(item))
    if not isinstance(mats, str):
        order = {item: i for i, item in enumerate(names)}
        mesh.polygons.foreach_set("material_index", [order[item] for item in mats])
    for label, values in (("UVMap", uv0), ("Tanda", uv1)):
        layer = mesh.uv_layers.new(name=label)
        if values is not None:
            layer.data.foreach_set("uv", np.asarray(values, dtype=np.float32).ravel())
        else:
            layer.data.foreach_set("uv", np.zeros(len(mesh.loops) * 2, dtype=np.float32))
    if smooth:
        mesh.polygons.foreach_set("use_smooth", np.ones(len(mesh.polygons), dtype=bool))
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    return obj


def project(points, faces, scale=0.01):
    """Proyeksi kotak untuk jala halus. Mengembalikan UV tiap sudut muka."""
    corners = points[faces]
    normal = np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0])
    axis = np.abs(normal * (1, 1, 1.0)).argmax(1)
    u = np.where((axis == 0)[:, None], corners[..., 1], corners[..., 0])
    v = np.where((axis == 2)[:, None], corners[..., 1], corners[..., 2])
    return (np.stack([u, v], -1) * scale).reshape(-1, 2)


class Model:
    """Benda keras: papan, tabung, dan bidang, lalu tepinya ditumpulkan otomatis."""

    def __init__(self, name):
        self.name = name
        self.verts, self.faces, self.mats, self.hulls, self.extra = [], [], [], [], []
        self.parts, self.face_part, self.weld = [], [], {}
        self.tint = 0.0
        self.offset = np.random.default_rng(len(name))
        self.current = None

    def begin(self, kind="box", grain=None, center=None, size=1e9):
        self.parts.append({"kind": kind, "grain": grain, "center": center, "shift": self.offset.random(2) * 7, "tint": self.tint, "size": size})
        return len(self.parts) - 1

    def poly(self, corners, mat, part=None):
        if part is None:
            spans = [max(c[i] for c in corners) - min(c[i] for c in corners) for i in range(3)]
            part = self.begin(grain=int(np.argmax(spans)), size=0)
        ids = []
        for x, y, z in corners:
            key = (part, round(x, 3), round(y, 3), round(z, 3))
            if key not in self.weld:
                self.weld[key] = len(self.verts)
                self.verts.append((x, y, z))
            if self.weld[key] not in ids:
                ids.append(self.weld[key])
        if len(ids) > 2:
            self.faces.append(tuple(ids))
            self.mats.append(mat)
            self.face_part.append(part)

    def quad(self, center, u, v, normal, mat, part=None):
        """Bidang datar satu sisi dengan setengah ukuran u dan v, menghadap ke normal."""
        corners = [tuple(c + su * a + sv * b for c, a, b in zip(center, u, v)) for su, sv in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        # Pencerminan Y membalik arah putaran titik.
        if np.dot(np.cross(u, v), normal) > 0:
            corners.reverse()
        self.poly(corners, mat, part)

    def grid(self, center, u, v, normal, mat, step=60):
        """Bidang yang dipecah kecil, supaya cahayanya halus."""
        nu, nv = (max(1, round(2 * np.linalg.norm(a) / step)) for a in (u, v))
        part = self.begin(grain=int(np.argmax(np.abs(u))), size=0)
        for i in range(nu):
            for j in range(nv):
                c = [center[k] + u[k] * ((2 * i + 1) / nu - 1) + v[k] * ((2 * j + 1) / nv - 1) for k in range(3)]
                self.quad(c, [a / nu for a in u], [b / nv for b in v], normal, mat, part)

    def box(self, lo, hi, mat, skip=(), turn=None, pivot=None, grain=None):
        """Balok. turn = (sumbu, derajat) memutar balok di sekitar pivot atau tengahnya."""
        lo, hi = [min(a, b) for a, b in zip(lo, hi)], [max(a, b) for a, b in zip(lo, hi)]
        size = [b - a for a, b in zip(lo, hi)]
        c = [(a + b) / 2 for a, b in zip(lo, hi)]
        part = self.begin(grain=int(np.argmax(size)) if grain is None else grain, size=min(size))
        self.parts[part]["turn"] = None
        spin = np.eye(3)
        about = np.array(pivot if pivot is not None else c, float)
        if turn:
            axis, deg = turn
            a, b = (axis + 1) % 3, (axis + 2) % 3
            s, k = math.sin(math.radians(deg)), math.cos(math.radians(deg))
            spin[a, a], spin[a, b], spin[b, a], spin[b, b] = k, -s, s, k
            self.parts[part]["turn"] = (spin, about)
        for axis in range(3):
            for sign in (-1, 1):
                if "xyz"[axis] + ("+" if sign > 0 else "-") in skip:
                    continue
                center = np.array(c, float)
                center[axis] += sign * size[axis] / 2
                u, v, n = np.zeros(3), np.zeros(3), np.zeros(3)
                u[(axis + 1) % 3] = size[(axis + 1) % 3] / 2
                v[(axis + 2) % 3] = size[(axis + 2) % 3] / 2
                n[axis] = sign
                self.quad(spin @ (center - about) + about, spin @ u, spin @ v, spin @ n, mat, part)

    def beam(self, a, b, wide, thick, mat, up=(0, 0, 1)):
        """Balok dari titik a ke b."""
        a, b, up = np.array(a, float), np.array(b, float), np.array(up, float)
        d = b - a
        d_len = np.linalg.norm(d)
        d /= d_len
        side = np.cross(d, up)
        side /= np.linalg.norm(side)
        top = np.cross(side, d)
        part = self.begin(kind="free", size=min(wide, thick))
        self.parts[part]["frame"] = (d, side, top, (a + b) / 2)
        c = (a + b) / 2
        for n, h, p, hp, q, hq in ((d, d_len, side, wide, top, thick), (side, wide, top, thick, d, d_len), (top, thick, d, d_len, side, wide)):
            for s in (-1, 1):
                self.quad(c + n * s * h / 2, p * hp / 2, q * hq / 2, n * s, mat, part)

    def lathe(self, profile, mat, sides=24, center=(0, 0, 0), axis=2, soft=True):
        """Benda putar dari daftar (jari-jari, tinggi), dari bawah ke atas."""
        part = self.begin(kind="turned", center=np.array(center, float), size=0 if soft else 1)
        self.parts[part]["axis"] = axis

        def ring(r, h):
            out = []
            for i in range(sides):
                a = 2 * math.pi * i / sides
                p = [0.0, 0.0, 0.0]
                p[axis], p[(axis + 1) % 3], p[(axis + 2) % 3] = h, r * math.cos(a), r * math.sin(a)
                out.append(tuple(center[k] + p[k] for k in range(3)))
            return out
        for (r0, z0), (r1, z1) in zip(profile, profile[1:]):
            a, b = ring(r0, z0), ring(r1, z1)
            for i in range(sides):
                j = (i + 1) % sides
                self.poly([b[i], b[j], a[j], a[i]], mat, part)

    def tube(self, points, radius, mat, sides=10):
        """Pipa atau tali sepanjang titik. radius boleh satu angka atau daftar."""
        points = np.array(points, float)
        radius = np.broadcast_to(radius, len(points))
        part = self.begin(kind="tube", size=0)
        self.parts[part]["path"] = points
        rings, up = [], np.array((0.31, 0.17, 0.93))
        for i, p in enumerate(points):
            d = points[min(i + 1, len(points) - 1)] - points[max(i - 1, 0)]
            d /= np.linalg.norm(d)
            side = np.cross(d, up)
            side /= np.linalg.norm(side)
            up = np.cross(side, d)
            rings.append([tuple(p + radius[i] * (math.cos(t) * side + math.sin(t) * up)) for t in np.arange(sides) * 2 * math.pi / sides])
        for a, b in zip(rings, rings[1:]):
            for i in range(sides):
                j = (i + 1) % sides
                self.poly([a[i], a[j], b[j], b[i]], mat, part)
        self.poly(rings[0][::-1], mat, part)
        self.poly(rings[-1], mat, part)

    def ball(self, center, radius, mat, sides=24, rings=14):
        """Bola atau telur. radius = (rx, ry, rz)."""
        part = self.begin(kind="turned", center=np.array(center, float), size=0)
        self.parts[part]["axis"] = 2

        def point(i, k):
            a, b = 2 * math.pi * (i % sides) / sides, math.pi * k / rings - math.pi / 2
            return (center[0] + radius[0] * math.cos(b) * math.cos(a), center[1] + radius[1] * math.cos(b) * math.sin(a), center[2] + radius[2] * math.sin(b))
        for k in range(rings):
            for i in range(sides):
                self.poly([point(i, k + 1), point(i + 1, k + 1), point(i + 1, k), point(i, k)], mat, part)

    def prism(self, outline, axis, lo, hi, mat):
        """Papan berbentuk bebas. outline = titik (a, b) pada dua sumbu lain, urut keliling."""
        a, c = (axis + 1) % 3, (axis + 2) % 3
        spans = {a: np.ptp([p[0] for p in outline]), c: np.ptp([p[1] for p in outline]), axis: hi - lo}
        part = self.begin(grain=max(spans, key=spans.get), size=min(spans.values()))
        area = sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(outline, [*outline[1:], outline[0]]))
        outline = outline if area > 0 else outline[::-1]

        def at(p, h):
            q = [0.0, 0.0, 0.0]
            q[axis], q[a], q[c] = h, p[0], p[1]
            return tuple(q)
        self.poly([at(p, hi) for p in outline][::-1], mat, part)
        self.poly([at(p, lo) for p in outline], mat, part)
        for p, q in zip(outline, [*outline[1:], outline[0]]):
            self.poly([at(p, lo), at(q, lo), at(q, hi), at(p, hi)][::-1], mat, part)

    def picture(self, center, u, v, normal, mat, rect=(0, 0, 1, 1)):
        """Gambar dengan UV pas. u ke kanan gambar, v ke atas gambar."""
        # Sumbu Y dibalik saat masuk Unreal. Kalau tanda ini salah, tulisannya jadi seperti di cermin.
        assert np.dot(np.cross(u, v), normal) < 0, "gambar terbalik seperti di cermin: tukar tanda u"
        part = self.begin(kind="picture", size=0)
        self.parts[part]["frame"] = (np.array(center, float), np.array(u, float), np.array(v, float), rect)
        self.quad(center, u, v, normal, mat, part)

    def blob(self, center, radius, mat, power=3.2, sides=12, rings=7, jitter=0.0):
        """Batu atau bantal: bola yang mendekati kotak."""
        part = self.begin(grain=int(np.argmax(radius)), size=0)
        self.parts[part]["size"] = 0.01
        r = self.offset
        bump = 1 + jitter * (r.random((rings + 1, sides)) - 0.5)

        def point(i, k):
            a, e = 2 * math.pi * (i % sides) / sides, math.pi * k / rings - math.pi / 2
            d = np.array((math.cos(e) * math.cos(a), math.cos(e) * math.sin(a), math.sin(e)))
            d /= (np.abs(d) ** power).sum() ** (1 / power)
            return tuple(center[n] + radius[n] * d[n] * (bump[k, i % sides] if 0 < k < rings else 1) for n in range(3))
        for k in range(rings):
            for i in range(sides):
                self.poly([point(i, k + 1), point(i + 1, k + 1), point(i + 1, k), point(i, k)], mat, part)

    def sheet(self, points, mat):
        """Kain dua sisi dari larik titik [baris][kolom]."""
        for flip in (False, True):
            part = self.begin(kind="sheet", size=0)
            for i in range(len(points) - 1):
                for j in range(len(points[0]) - 1):
                    face = [tuple(points[i][j]), tuple(points[i][j + 1]), tuple(points[i + 1][j + 1]), tuple(points[i + 1][j])]
                    self.poly(face[::-1] if flip else face, mat, part)

    def hull(self, lo, hi):
        self.hulls.append((lo, hi))

    # ---- penyelesaian ----

    def _uv(self, part, normal, points):
        """UV satu muka dari titik-titiknya (cm)."""
        kind = part["kind"]
        if kind == "turned":
            axis, center = part["axis"], part["center"]
            q = points - center
            a, b = q[:, (axis + 1) % 3], q[:, (axis + 2) % 3]
            r = np.hypot(a, b)
            angle = np.arctan2(b, a)
            if angle.max() - angle.min() > math.pi:
                angle = np.where(angle < 0, angle + 2 * math.pi, angle)
            if r.min() < 1e-3:
                angle = np.where(r < 1e-3, angle[r > 1e-3].mean() if (r > 1e-3).any() else 0, angle)
            if abs(normal[axis]) > 0.8:
                return np.stack([a, b], 1) * 0.01 + part["shift"]
            return np.stack([q[:, axis], angle * max(r.max(), 0.1)], 1) * 0.01 + part["shift"]
        if kind == "picture":
            mid, u, v, (a, b, c, d) = part["frame"]
            s, t = ((points - mid) @ u / (u @ u) + 1) / 2, ((points - mid) @ v / (v @ v) + 1) / 2
            return np.stack([a + (c - a) * s, b + (d - b) * t], 1)
        if kind == "sheet":
            if abs(normal[2]) > 0.7:
                return points[:, :2] * 0.01
            return np.stack([points[:, 0] + points[:, 1], points[:, 2]], 1) * 0.01
        if kind == "tube":
            path = part["path"]
            along = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))])
            near = np.linalg.norm(points[:, None] - path[None], axis=2).argmin(1)
            q = points - path[near]
            return np.stack([along[near], (q[:, 0] + q[:, 1] * 0.7 + q[:, 2] * 0.5)], 1) * 0.01 + part["shift"]
        if kind == "free":
            d, side, top, mid = part["frame"]
            q = np.stack([(points - mid) @ d, (points - mid) @ side, (points - mid) @ top], 1)
            n = np.abs([normal @ d, normal @ side, normal @ top])
            grain = 0
        else:
            q, n = points, np.abs(normal)
            if part.get("turn"):
                spin, about = part["turn"]
                q, n = (points - about) @ spin + about, np.abs(normal @ spin)
            grain = part["grain"]
        facing = int(np.argmax(n))
        rest = [i for i in range(3) if i != facing]
        if rest[1] == grain:
            rest.reverse()
        elif grain == facing and part["kind"] == "box":
            rest.sort(key=lambda i: -(q[:, i].max() - q[:, i].min()))
        shift = part["shift"] if part["size"] else np.zeros(2)
        return q[:, rest] * 0.01 + shift

    def build(self, bevel=0.8, save=True):
        bm = bmesh.new()
        layer = bm.faces.layers.int.new("part")
        verts = [bm.verts.new((x / 100, -y / 100, z / 100)) for x, y, z in self.verts]
        names = list(dict.fromkeys(self.mats))
        for face, mat, part in zip(self.faces, self.mats, self.face_part):
            try:
                item = bm.faces.new([verts[i] for i in face])
            except ValueError:
                continue
            item[layer] = part
            item.material_index = names.index(mat)
        worn = set()
        bm.normal_update()
        if bevel:
            groups = {}
            for edge in bm.edges:
                if len(edge.link_faces) == 2 and edge.calc_face_angle(0) > 0.6:
                    size = self.parts[edge.link_faces[0][layer]]["size"]
                    if size:
                        fit = [b for b in BEVELS if b <= min(bevel, size * 0.3)]
                        if fit:
                            groups.setdefault(fit[-1], []).append(edge)
            for width, edges in groups.items():
                # material=-1: tepi memakai bahan sisi di sebelahnya. Tanpa ini semua tepi mendapat bahan pertama modelnya.
                done = bmesh.ops.bevel(bm, geom=edges, offset=width / 100, segments=2, profile=0.5, affect="EDGES", clamp_overlap=False, material=-1)
                fresh = set(done["faces"])
                worn |= {v for f in fresh for v in f.verts if all(g in fresh for g in v.link_faces)}
        bm.normal_update()
        uv0, uv1 = bm.loops.layers.uv.new("UVMap"), bm.loops.layers.uv.new("Tanda")
        flip = np.array((100, -100, 100.0))
        for face in bm.faces:
            face.smooth = True
            part = self.parts[face[layer]]
            points = np.array([v.co for v in face.verts]) * flip
            values = self._uv(part, np.array(face.normal) * (1, -1, 1), points)
            for loop, value in zip(face.loops, values):
                loop[uv0].uv = value
                loop[uv1].uv = (1.0 if loop.vert in worn else 0.0, part["tint"])
        for edge in bm.edges:
            if len(edge.link_faces) == 2 and edge.calc_face_angle(0) > 0.7 and not self.parts[edge.link_faces[0][layer]].get("halus"):
                edge.smooth = False
        bm.faces.layers.int.remove(layer)
        mesh = bpy.data.meshes.new(self.name)
        bm.to_mesh(mesh)
        bm.free()
        for name in names:
            mesh.materials.append(material(name))
        obj = bpy.data.objects.new(self.name, mesh)
        bpy.context.scene.collection.objects.link(obj)
        if bevel and len(mesh.polygons):
            obj.modifiers.new("Normal", "WEIGHTED_NORMAL").keep_sharp = True
            select([obj])
            bpy.ops.object.modifier_apply(modifier="Normal")
        if self.extra:
            select([obj, *self.extra], obj)
            bpy.ops.object.join()
            obj.name = self.name
        if save:
            export(obj, self.hulls)
        return obj


def select(objects, active=None):
    for obj in bpy.context.scene.objects:
        obj.select_set(obj in objects)
    bpy.context.view_layer.objects.active = active or objects[0]


def export(obj, hulls=()):
    boxes = []
    for index, (lo, hi) in enumerate(hulls):
        corners = [(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]
        faces = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
        boxes.append(make_object(f"UCX_{obj.name}_{index:02d}", corners, faces, "Hitam", smooth=False))
    select([obj, *boxes])
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, obj.name + ".fbx"), use_selection=True, object_types={"MESH"}, mesh_smooth_type="FACE", use_tspace=False, bake_anim=False)
    for item in boxes:
        bpy.data.objects.remove(item)
    print("MODEL", obj.name, len(obj.data.polygons), "muka", len(hulls), "tabrakan")


# ---- Bentuk lembut dari medan jarak ----

def smin(a, b, k):
    if k <= 0:
        return np.minimum(a, b)
    h = np.maximum(k - np.abs(a - b), 0) / k
    return np.minimum(a, b) - h * h * k * 0.25


class Soft:
    """Tanah liat digital: gabungkan bola dan kapsul dengan sambungan halus, lalu jadikan jala."""

    def __init__(self, lo, hi, voxel):
        self.lo, self.voxel = np.array(lo, float), voxel
        self.shape = np.ceil((np.array(hi, float) - self.lo) / voxel).astype(int) + 1
        self.d = np.full(self.shape, 50.0, dtype=np.float32)

    def _part(self, lo, hi):
        a = np.clip(np.floor((np.array(lo) - self.lo) / self.voxel).astype(int), 0, self.shape)
        b = np.clip(np.ceil((np.array(hi) - self.lo) / self.voxel).astype(int) + 1, 0, self.shape)
        axes = [self.lo[i] + self.voxel * np.arange(a[i], b[i]) for i in range(3)]
        return tuple(slice(p, q) for p, q in zip(a, b)), np.stack(np.meshgrid(*axes, indexing="ij"), -1)

    def _apply(self, lo, hi, make, k, mode):
        pad = max(2.0 * k, 4 * self.voxel)
        where, p = self._part(np.array(lo) - pad, np.array(hi) + pad)
        if 0 in p.shape:
            return self
        old, new = self.d[where], make(p).astype(np.float32)
        if mode == "add":
            self.d[where] = smin(old, new, k)
        elif mode == "sub":
            self.d[where] = -smin(-old, new, k)
        elif mode == "cut":
            self.d[where] = -smin(-old, -new, k)
        return self

    def ellipsoid(self, c, r, k=0.0, mode="add", turn=None):
        c, r = np.array(c, float), np.array(r if np.ndim(r) else (r, r, r), float)

        def make(p):
            q = p - c
            if turn is not None:
                q = q @ turn
            a = np.linalg.norm(q / r, axis=-1)
            b = np.linalg.norm(q / (r * r), axis=-1)
            return np.where(b > 1e-6, a * (a - 1) / np.maximum(b, 1e-6), -r.min())
        reach = r.max() if turn is not None else r
        return self._apply(c - reach, c + reach, make, k, mode)

    def capsule(self, a, b, ra, rb=None, k=0.0, mode="add", flat=False, groove=None):
        a, b = np.array(a, float), np.array(b, float)
        rb = ra if rb is None else rb
        big = max(ra, rb)

        def make(p):
            d = b - a
            long = np.linalg.norm(d)
            t = ((p - a) @ d) / (long * long)
            s = np.clip(t, 0, 1)
            radial = np.linalg.norm(p - a - s[..., None] * d, axis=-1)
            r = ra + (rb - ra) * s
            if flat:
                axial = np.linalg.norm(p - a - t[..., None] * d, axis=-1)
                return np.maximum(axial - r, np.maximum(-t, t - 1) * long)
            return radial - r
        return self._apply(np.minimum(a, b) - big, np.maximum(a, b) + big, make, k, mode)

    def chain(self, points, radii, k=0.0, join=None, mode="add"):
        for i in range(len(points) - 1):
            self.capsule(points[i], points[i + 1], radii[i], radii[i + 1], k if i == 0 or join is None else join, mode)
        return self

    def custom(self, make, k=0.0, mode="add", lo=None, hi=None):
        lo = self.lo if lo is None else lo
        hi = self.lo + self.voxel * (self.shape - 1) if hi is None else hi
        return self._apply(lo, hi, make, k, mode)

    def bend(self, amount):
        """Menggeser permukaan: amount(p) positif = menonjol."""
        where, p = self._part(self.lo, self.lo + self.voxel * self.shape)
        near = np.abs(self.d) < 6 * self.voxel + 3
        self.d[near] -= amount(p[near]).astype(np.float32)
        return self

    def at(self, points):
        i = np.clip(((np.asarray(points) - self.lo) / self.voxel).round().astype(int), 0, self.shape - 1)
        return self.d[i[..., 0], i[..., 1], i[..., 2]]

    def front(self, x, z, start, axis=1, sign=1):
        """Titik permukaan yang terlihat dari depan pada (x, z)."""
        for step in np.arange(start, start - 60, -self.voxel * 0.25):
            p = np.array((x, sign * step, z), float) if axis == 1 else np.array((sign * step, x, z), float)
            if self.at(p) <= 0:
                return p
        return np.array((x, 0, z), float)

    def object(self, name, mat, tint=None, wear=None, uv=0.01, keep=0.25, motif=None):
        """mat = nama, atau fungsi(titik tengah muka) yang mengembalikan nama per muka.
        motif = fungsi(sudut tiap muka, bentuk [muka, 4, 3]) ke UV gambar motif, supaya garisnya tetap tajam di jala yang hemat."""
        import openvdb
        grid = openvdb.FloatGrid(50.0)
        self.d[[0, -1]] = self.d[:, [0, -1]] = self.d[:, :, [0, -1]] = 50.0
        grid.copyFromArray(np.clip(self.d, -50, 50), tolerance=0.0)
        points, quads = grid.convertToQuads(0.0)
        points = points.astype(float) * self.voxel + self.lo
        quads = quads.astype(int)
        c = points[quads]
        volume = np.einsum("ij,ij->i", c[:, 0], np.cross(c[:, 1], c[:, 2])) + np.einsum("ij,ij->i", c[:, 0], np.cross(c[:, 2], c[:, 3]))
        # Arah muka untuk Blender: sumbu Y dicerminkan, jadi volume dalam cm harus negatif.
        if volume.sum() > 0:
            quads = quads[:, ::-1]
        middle = points[quads].mean(1)
        mats = mat if isinstance(mat, str) else list(mat(middle))
        uv1 = np.zeros((len(quads) * 4, 2))
        flat = points[quads.ravel()]
        if wear is not None:
            uv1[:, 0] = np.clip(wear(flat), 0, 1)
        if tint is not None:
            uv1[:, 1] = np.clip(tint(flat), 0, 1)
        if motif is not None:
            uv1 = motif(points[quads]).reshape(-1, 2)
        obj = make_object(name, points, quads, mats, project(points, quads, uv), uv1)
        if keep < 1:
            slim = obj.modifiers.new("Ringkas", "DECIMATE")
            slim.ratio = keep
            select([obj])
            bpy.ops.object.modifier_apply(modifier="Ringkas")
        return obj


def ramp(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def preview(path, hide, camera, target, lens=50, size=(1400, 900)):
    """hide = nama material yang mukanya disembunyikan di gambar."""
    if os.environ.get("RDT_MODEL"):
        return
    from mathutils import Vector
    scene = bpy.context.scene
    for obj in scene.objects:
        if obj.type == "MESH" and hide:
            bad = {i for i, slot in enumerate(obj.material_slots) if slot.name in hide}
            bm = bmesh.new()
            bm.from_mesh(obj.data)
            bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.material_index in bad], context="FACES")
            bm.to_mesh(obj.data)
            bm.free()
    data = bpy.data.objects.new("Kamera", bpy.data.cameras.new("Kamera"))
    scene.collection.objects.link(data)
    where, to = (Vector((p[0] / 100, -p[1] / 100, p[2] / 100)) for p in (camera, target))
    data.location = where
    data.rotation_euler = (to - where).to_track_quat("-Z", "Y").to_euler()
    data.data.lens = lens
    data.data.clip_end = 2000
    scene.camera = data
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.display.shading.light = "STUDIO"
    scene.display.shading.color_type = "MATERIAL"
    scene.display.shading.show_backface_culling = True
    scene.display.shading.show_cavity = True
    scene.display.shading.show_shadows = True
    scene.render.resolution_x, scene.render.resolution_y = size
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
