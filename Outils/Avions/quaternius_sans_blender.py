"""Fait les vaisseaux des mobs (pack Quaternius, voir quaternius.py) sans Blender : Python seul, même résultat que monter_avions.py.

python Outils/Avions/quaternius_sans_blender.py import import/montes [vaisseau ...]

Sans nom à la fin, tous sont refaits. Lit les FBX du pack, écrit un .glb par vaisseau : nez vers +X, centré, 6 m, texture dedans.
La place des réacteurs (Data/Reacteurs.csv) reste écrite par monter_avions.py.
"""
import array
import json
import math
import os
import struct
import sys
import types
import zlib

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.modules.setdefault("bpy", types.ModuleType("bpy"))  # quaternius.py l'importe, mais seule sa liste sert ici.
from quaternius import PACK, QUATERNIUS

def read_fbx(path):
    data = open(path, "rb").read()
    version = struct.unpack_from("<I", data, 23)[0]
    head, size = ("<QQQB", 25) if version >= 7500 else ("<IIIB", 13)
    def prop(p):
        t = chr(data[p]); p += 1
        if t in "YCIFDL":
            f = {"Y": "<h", "C": "<?", "I": "<i", "F": "<f", "D": "<d", "L": "<q"}[t]
            return struct.unpack_from(f, data, p)[0], p + struct.calcsize(f)
        if t in "SR":
            n = struct.unpack_from("<I", data, p)[0]
            return data[p + 4:p + 4 + n], p + 4 + n
        count, packed, n = struct.unpack_from("<III", data, p)
        raw = data[p + 12:p + 12 + n]
        a = array.array({"f": "f", "d": "d", "l": "q", "i": "i", "b": "b"}[t]); a.frombytes(zlib.decompress(raw) if packed else raw)
        return a, p + 12 + n
    def nodes(p, end):
        out = []
        while p < end:
            stop, count, _, n = struct.unpack_from(head, data, p)
            if not stop: break
            name = data[p + size:p + size + n].decode(); q = p + size + n; props = []
            for _ in range(count):
                v, q = prop(q); props.append(v)
            out.append((name, props, nodes(q, stop))); p = stop
        return out
    return nodes(27, len(data))

def kids(node, name): return [c for c in node[2] if c[0] == name]
def value(node, name): return kids(node, name)[0][1][0]

def matrix(model):
    v = {"Lcl Translation": (0, 0, 0), "Lcl Rotation": (0, 0, 0), "Lcl Scaling": (1, 1, 1), "PreRotation": (0, 0, 0)}
    for p in kids(kids(model, "Properties70")[0], "P"):
        k = p[1][0].decode()
        if k in v: v[k] = p[1][4:7]
        elif any(w in k for w in ("Pivot", "Offset", "PostRotation", "Geometric")) and any(isinstance(x, float) and abs(x) > 1e-6 and k != "GeometricScaling" for x in p[1][4:7]): print("ATTENTION", k, p[1])
    def rot(r):
        x, y, z = (math.radians(a) for a in r)
        X = [[1, 0, 0], [0, math.cos(x), -math.sin(x)], [0, math.sin(x), math.cos(x)]]
        Y = [[math.cos(y), 0, math.sin(y)], [0, 1, 0], [-math.sin(y), 0, math.cos(y)]]
        Z = [[math.cos(z), -math.sin(z), 0], [math.sin(z), math.cos(z), 0], [0, 0, 1]]
        return mul(Z, mul(Y, X))
    R = mul(rot(v["PreRotation"]), rot(v["Lcl Rotation"])); s = v["Lcl Scaling"]
    return [[R[i][j] * s[j] for j in range(3)] + [v["Lcl Translation"][i]] for i in range(3)]
def mul(a, b): return [[sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)] for i in range(3)]
def det(m): return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0])

def corners(tree):
    """(place, normale, uv) de chaque coin, en triangles, repère du fichier (Y en haut)."""
    objects = next(n for n in tree if n[0] == "Objects"); links = [c[1] for c in next(n for n in tree if n[0] == "Connections")[2]]
    models = {m[1][0]: m for m in kids(objects, "Model")}; up = {}
    for l in links: up.setdefault(l[1], []).append(l[2])
    out = []
    for g in kids(objects, "Geometry"):
        chain = []; cur = next(p for p in up[g[1][0]] if p in models)
        while cur in models: chain.append(matrix(models[cur])); cur = next((p for p in up.get(cur, []) if p in models), None)
        def place(p, w):
            for m in chain: p = [sum(m[i][j] * p[j] for j in range(3)) + w * m[i][3] for i in range(3)]
            return p
        flip = math.prod(det(m) for m in chain) < 0
        assert not flip, "miroir"
        verts, index = value(g, "Vertices"), value(g, "PolygonVertexIndex")
        def layer(kind, val, idx, n):
            L = kids(g, kind)[0]; how = value(L, "MappingInformationType"); vals = value(L, val)
            ids = value(L, idx) if kids(L, idx) else None
            def get(corner, vert):
                k = corner if how == b"ByPolygonVertex" else vert
                if ids is not None: k = ids[k]
                return vals[k * n:k * n + n]
            return get
        normal, uv = layer("LayerElementNormal", "Normals", "NormalsIndex", 3), layer("LayerElementUV", "UV", "UVIndex", 2)
        poly = []
        for c, i in enumerate(index):
            v = i if i >= 0 else ~i
            N = place(normal(c, v), 0); l = math.sqrt(sum(a * a for a in N)) or 1
            t = uv(c, v); poly.append((tuple(place(verts[v * 3:v * 3 + 3], 1)), tuple(a / l for a in N), (t[0], 1 - t[1])))
            if i < 0:
                for k in range(1, len(poly) - 1): out += [poly[0], poly[k], poly[k + 1]]
                poly = []
    return out

def write(path, name, tris, png):
    # Nez vers +X (il est vers +Z dans le fichier), centré, 6 m dans la plus grande dimension horizontale, comme monter_avions.py.
    turn = lambda p: (p[2], p[1], -p[0])
    tris = [(turn(p), turn(n), t) for p, n, t in tris]
    lo = [min(c[0][i] for c in tris) for i in range(3)]; hi = [max(c[0][i] for c in tris) for i in range(3)]
    s = 6.0 / max(hi[0] - lo[0], hi[2] - lo[2]); mid = [(a + b) / 2 for a, b in zip(lo, hi)]
    ids, uniq, idx = {}, [], []
    for p, n, t in tris:
        k = (tuple(round((p[i] - mid[i]) * s, 6) for i in range(3)), tuple(round(a, 4) for a in n), tuple(round(a, 6) for a in t))
        if k not in ids: ids[k] = len(uniq); uniq.append(k)
        idx.append(ids[k])
    blobs = [struct.pack("<%df" % (len(uniq) * n), *(a for u in uniq for a in u[j])) for j, n in ((0, 3), (1, 3), (2, 2))] + [struct.pack("<%dI" % len(idx), *idx), open(png, "rb").read()]
    body, views = b"", []
    for b in blobs: views.append({"buffer": 0, "byteOffset": len(body), "byteLength": len(b)}); body += b + b"\0" * (-len(b) % 4)
    acc = lambda v, n, t, c=5126, **k: dict(bufferView=v, componentType=c, count=n, type=t, **k)
    doc = {"asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0, "name": name}],
        "meshes": [{"name": name, "primitives": [{"attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2}, "indices": 3, "material": 0}]}],
        "materials": [{"name": name, "doubleSided": True, "pbrMetallicRoughness": {"baseColorTexture": {"index": 0}, "metallicFactor": 0, "roughnessFactor": 0.6}}],
        "textures": [{"source": 0, "sampler": 0}], "samplers": [{"magFilter": 9729, "minFilter": 9987}], "images": [{"bufferView": 4, "mimeType": "image/png", "name": os.path.basename(png)[:-4]}],
        "accessors": [acc(0, len(uniq), "VEC3", min=[min(u[0][i] for u in uniq) for i in range(3)], max=[max(u[0][i] for u in uniq) for i in range(3)]), acc(1, len(uniq), "VEC3"), acc(2, len(uniq), "VEC2"), acc(3, len(idx), "SCALAR", 5125)],
        "bufferViews": views, "buffers": [{"byteLength": len(body)}]}
    j = json.dumps(doc).encode(); j += b" " * (-len(j) % 4)
    with open(path, "wb") as f: f.write(struct.pack("<4sIIII", b"glTF", 2, 28 + len(j) + len(body), len(j), 0x4E4F534A) + j + struct.pack("<II", len(body), 0x004E4942) + body)
    print("AVION", name, len(idx) // 3, "triangles", [round((b - a) * s, 2) for a, b in zip(lo, hi)])

folder, output, *wanted = sys.argv[1:]
assert set(wanted) <= set(QUATERNIUS), "Vaisseau inconnu"
os.makedirs(output, exist_ok=True)
for name, (ship, texture, _, _) in QUATERNIUS.items():
    if wanted and name not in wanted:
        continue
    base = os.path.join(folder, PACK, ship)
    write(os.path.join(output, name + ".glb"), name, corners(read_fbx(os.path.join(base, "FBX", ship + ".fbx"))), os.path.join(base, "Textures", texture + ".png"))
