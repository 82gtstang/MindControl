"""Verify the actual packed skins, feet, timing and motion without an editor."""
import json
from pathlib import Path
import struct

root = Path(__file__).resolve().parents[2] / "assets" / "walkers"
assert len(list(root.glob("*.glb"))) == 50
triangles = 0
for i in range(1, 51):
    name = f"W{i:02}"
    raw = (root / (name + ".glb")).read_bytes()
    magic, version, size, count = struct.unpack_from("<4sIII", raw)
    assert (magic, version, size) == (b"glTF", 2, len(raw))
    doc = json.loads(raw[20:20+count])
    binary = memoryview(raw)[28+count:]

    def values(index, fmt):
        item = doc["accessors"][index]
        view = doc["bufferViews"][item["bufferView"]]
        offset = view.get("byteOffset", 0) + item.get("byteOffset", 0)
        length = struct.calcsize("<"+fmt) * item["count"]
        return struct.iter_unpack("<"+fmt, binary[offset:offset+length])

    skin, = doc["skins"]
    joints = {doc["nodes"][k]["name"] for k in skin["joints"]}
    assert len(joints) == 31 and {"root", "foot_l", "foot_r", "ball_l", "ball_r", "head"} <= joints
    mesh, = doc["meshes"]
    primitive, = mesh["primitives"]
    attrs = primitive["attributes"]
    assert len(doc["images"]) == 1 and "TEXCOORD_0" in attrs
    pos = doc["accessors"][attrs["POSITION"]]
    assert abs(pos["min"][1]) < .01 and 1.50 < pos["max"][1] < 2.0, name
    assert all(abs(sum(v)-1.) < .001 and min(v) >= 0. for v in values(attrs["WEIGHTS_0"], "4f"))
    assert all(max(v) < len(joints) for v in values(attrs["JOINTS_0"], "4B"))
    indices = doc["accessors"][primitive["indices"]]["count"]
    assert 0 < indices <= 24000 and indices % 3 == 0
    triangles += indices // 3
    clip, = doc["animations"]
    motion = set()
    for channel in clip["channels"]:
        sampler = clip["samplers"][channel["sampler"]]
        node = doc["nodes"][channel["target"]["node"]]["name"]
        path = channel["target"]["path"]
        if path == "rotation" and node.startswith("thigh_"):
            times = list(values(sampler["input"], "f"))
            frames = list(values(sampler["output"], "4f"))
            assert abs(times[-1][0]-1.1) < .001 and len(times) == len(frames) == 34
            assert abs(sum(a*b for a,b in zip(frames[0],frames[-1]))) > .99999
            assert min(abs(sum(a*b for a,b in zip(frames[0],q))) for q in frames) < .99
            motion.add(node)
        if node == "root" and path == "translation":
            assert all(max(map(abs,t)) < .001 for t in values(sampler["output"], "3f"))
    assert motion == {"thigh_l", "thigh_r"}, name
print(f"50 mobile rigs, {triangles} triangles. Both legs cycle in place on every model.")
