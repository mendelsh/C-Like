# Writes tests/data/gltf_all.glb: a small .glb using most of what std/gltf reads
# (for tests/std_gltf_damage). python3 tests/tools/make_gltf_all.py tests/data/gltf_all.glb
import json, struct, sys, zlib
out = sys.argv[1]
bin_ = bytearray()
views, accs = [], []
def view(data, target=None):
    while len(bin_) % 4: bin_.append(0)
    views.append({"buffer": 0, "byteOffset": len(bin_), "byteLength": len(data)})
    bin_.extend(data)
    return len(views) - 1
def acc(fmt, ctype, typ, rows, **kw):
    data = b"".join(struct.pack("<" + fmt, *r) for r in rows)
    a = {"bufferView": view(data), "componentType": ctype, "count": len(rows), "type": typ}
    a.update(kw)
    accs.append(a)
    return len(accs) - 1
pos = acc("3f", 5126, "VEC3", [(0,0,0),(1,0,0),(0,1,0),(1,1,0)], min=[0,0,0], max=[1,1,0])
nrm = acc("3f", 5126, "VEC3", [(0,0,1)]*4)
uv = acc("2H", 5123, "VEC2", [(0,0),(65535,0),(0,65535),(65535,65535)], normalized=True)
col = acc("4B", 5121, "VEC4", [(255,0,0,255),(0,255,0,255),(0,0,255,255),(255,255,255,255)], normalized=True)
jnt = acc("4B", 5121, "VEC4", [(0,0,0,0),(1,0,0,0),(0,1,0,0),(1,0,0,0)])
wgt = acc("4f", 5126, "VEC4", [(1,0,0,0),(1,0,0,0),(0.5,0.5,0,0),(1,0,0,0)])
idx = acc("H", 5123, "SCALAR", [(0,),(1,),(2,),(2,),(1,),(3,)])
tgt = acc("3f", 5126, "VEC3", [(0,0,1)]*4)
qpos = acc("3h", 5122, "VEC3", [(0,0,0),(100,0,0),(0,100,0),(100,100,-30)])
# sparse: pos with corner 2 moved
si = view(struct.pack("<H", 2)); sv = view(struct.pack("<3f", 5, 6, 7))
accs.append({"bufferView": views and accs[pos]["bufferView"], "componentType": 5126, "count": 4, "type": "VEC3",
             "sparse": {"count": 1, "indices": {"bufferView": si, "componentType": 5123}, "values": {"bufferView": sv}}})
spos = len(accs) - 1
ibm = acc("16f", 5126, "MAT4", [(1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1), (1,0,0,0, 0,1,0,0, 0,0,1,0, 0,-1,0,1)])
times = acc("f", 5126, "SCALAR", [(0,),(1,),(2,)], min=[0], max=[2])
moves = acc("3f", 5126, "VEC3", [(0,0,0),(1,0,0),(1,2,0)])
cubic = acc("4f", 5126, "VEC4", [(0,0,0,0),(0,0,0,1),(0,0,0,0)] + [(0,0,0,0),(0,0,0.7071,0.7071),(0,0,0,0)] + [(0,0,0,0),(0,0,1,0),(0,0,0,0)])
wts = acc("f", 5126, "SCALAR", [(0,),(1,),(0.5,)])
inst_t = acc("3f", 5126, "VEC3", [(0,0,0),(3,0,0)])
inst_r = acc("4f", 5126, "VEC4", [(0,0,0,1),(0,0.7071,0,0.7071)])
# a 2x1 PNG
def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 2, 1, 8, 2, 0, 0, 0)) + \
      chunk(b"IDAT", zlib.compress(b"\x00\xff\x00\x00\x00\xff\x00")) + chunk(b"IEND", b"")
img = view(png)
prim = lambda extra: dict({"attributes": {"POSITION": pos, "NORMAL": nrm, "TEXCOORD_0": uv, "COLOR_0": col,
                                          "JOINTS_0": jnt, "WEIGHTS_0": wgt}, "indices": idx, "material": 0,
                           "targets": [{"POSITION": tgt}]}, **extra)
doc = {
  "asset": {"version": "2.0", "generator": "c-like tests"},
  "extensionsUsed": ["KHR_lights_punctual", "EXT_mesh_gpu_instancing", "KHR_materials_variants",
                     "KHR_texture_transform", "KHR_materials_clearcoat", "KHR_mesh_quantization"],
  "extensionsRequired": ["KHR_mesh_quantization"],
  "extensions": {"KHR_lights_punctual": {"lights": [{"type": "spot", "intensity": 5}]},
                 "KHR_materials_variants": {"variants": [{"name": "a"}, {"name": "b"}]}},
  "buffers": [{"byteLength": 0}], "bufferViews": views, "accessors": accs,
  "images": [{"bufferView": img, "mimeType": "image/png"}],
  "samplers": [{"magFilter": 9728, "minFilter": 9987, "wrapS": 33648, "wrapT": 33071}],
  "textures": [{"source": 0, "sampler": 0}],
  "materials": [{"name": "m0", "pbrMetallicRoughness": {"baseColorTexture": {"index": 0,
                   "extensions": {"KHR_texture_transform": {"offset": [0.5, 0], "scale": [2, 2]}}}},
                 "normalTexture": {"index": 0, "scale": 0.5}, "emissiveFactor": [1, 0, 0],
                 "extensions": {"KHR_materials_clearcoat": {"clearcoatFactor": 1, "clearcoatTexture": {"index": 0}}}},
                {"name": "m1"}],
  "meshes": [{"primitives": [prim({"extensions": {"KHR_materials_variants": {"mappings": [{"material": 1, "variants": [1]}]}}}),
                             {"attributes": {"POSITION": pos}, "mode": 5, "targets": [{"POSITION": tgt}]}],
              "weights": [0.25]},
             {"primitives": [{"attributes": {"POSITION": spos}, "mode": 3}, {"attributes": {"POSITION": qpos}, "mode": 0}]}],
  "skins": [{"joints": [2, 3], "inverseBindMatrices": ibm, "skeleton": 2}],
  "cameras": [{"type": "perspective", "perspective": {"yfov": 0.8, "znear": 0.1, "zfar": 100}}],
  "nodes": [{"name": "root", "children": [1, 2, 4], "translation": [0, 0, -2]},
            {"mesh": 0, "skin": 0},
            {"children": [3]},
            {"translation": [0, 1, 0]},
            {"mesh": 1, "camera": 0, "extensions": {"KHR_lights_punctual": {"light": 0},
               "EXT_mesh_gpu_instancing": {"attributes": {"TRANSLATION": inst_t, "ROTATION": inst_r}}}}],
  "scenes": [{"nodes": [0]}], "scene": 0,
  "animations": [{"name": "go", "samplers": [{"input": times, "output": moves},
                                             {"input": times, "output": cubic, "interpolation": "CUBICSPLINE"},
                                             {"input": times, "output": wts, "interpolation": "STEP"}],
                  "channels": [{"sampler": 0, "target": {"node": 2, "path": "translation"}},
                               {"sampler": 1, "target": {"node": 3, "path": "rotation"}},
                               {"sampler": 2, "target": {"node": 1, "path": "weights"}}]}],
}
while len(bin_) % 4: bin_.append(0)
doc["buffers"][0]["byteLength"] = len(bin_)
j = json.dumps(doc, separators=(",", ":")).encode()
while len(j) % 4: j += b" "
glb = b"glTF" + struct.pack("<II", 2, 12 + 8 + len(j) + 8 + len(bin_)) + struct.pack("<I", len(j)) + b"JSON" + j + \
      struct.pack("<I", len(bin_)) + b"BIN\0" + bin_
open(out, "wb").write(glb)
print(len(glb), "bytes")
