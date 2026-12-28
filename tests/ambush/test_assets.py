"""Check source animation timing and the warning sound without an Unreal install."""
import array
import json
import math
from pathlib import Path
import re
import struct
import wave

root = Path(__file__).resolve().parents[2]
folder = root / "assets" / "RedMaggie"
source = root / "unreal" / "Source" / "MindControl"
actor = (source / "RedMaggie.cpp").read_text()
encounter = (source / "MaggieEncounter.h").read_text()
names = re.findall(r'TEXT\("(\w+)"\)', actor.split("Names[]=", 1)[1].split("};", 1)[0])
lengths = [float(s) for s in re.search(r"Length\[Count\]\s*=\s*\{([^}]+)", encounter)[1].split(",")]
assert len(names) == len(lengths) == 9

raw = (folder / "RedMaggie.glb").read_bytes()
magic, version, size, n, kind = struct.unpack_from("<4sIII4s", raw)
assert (magic, version, size, kind) == (b"glTF", 2, len(raw), b"JSON")
doc = json.loads(raw[20:20+n])
data = memoryview(raw)[28+n:]
assert len(doc["skins"]) == len(doc["meshes"]) == len(doc["images"]) == 1
nodes = doc["nodes"]
joints = {nodes[j]["name"] for j in doc["skins"][0]["joints"]}
assert {"Foot.L", "Foot.R", "Toe.L", "Toe.R", "Head", "Grip.R", "Hem.L", "Hem.R"} <= joints
primitives = doc["meshes"][0]["primitives"]
assert len(primitives) == 1
assert {"POSITION", "TEXCOORD_0", "JOINTS_0", "WEIGHTS_0"} <= primitives[0]["attributes"].keys()
assert doc["bufferViews"][doc["images"][0]["bufferView"]]["byteLength"] > 1024
assert [a["name"] for a in doc["animations"]] == names

def samples(index):
    accessor = doc["accessors"][index]
    view = doc["bufferViews"][accessor["bufferView"]]
    width = {"SCALAR": 1, "VEC3": 3, "VEC4": 4}[accessor["type"]]
    assert accessor["componentType"] == 5126
    stride = view.get("byteStride", width * 4)
    start = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
    fmt = struct.Struct("<" + "f" * width)
    return [fmt.unpack_from(data, start + j * stride) for j in range(accessor["count"])]

motions = {}
for anim, seconds in zip(doc["animations"], lengths):
    tracks = {}
    for channel in anim["channels"]:
        target = channel["target"]
        if target["path"] != "rotation":
            continue
        sampler = anim["samplers"][channel["sampler"]]
        times = samples(sampler["input"])
        values = samples(sampler["output"])
        assert len(values) == len(times) and len(times) > 2
        assert times[0][0] == 0 and abs(times[-1][0] - seconds) < .001
        assert all(a < b for a, b in zip(times, times[1:]))
        assert all(abs(math.hypot(*v) - 1.) < .0001 for v in values)
        tracks[nodes[target["node"]]["name"]] = values
    assert {"Thigh.L", "Thigh.R", "UpperArm.L", "UpperArm.R", "Grip.R"} <= tracks.keys()
    assert any(math.dist(v, values[0]) > .01 for values in tracks.values() for v in values)
    motions[anim["name"]] = tracks

# The drop must flow into the first cut. A backward snap at landing is very visible.
for bone, values in motions["Drop"].items():
    final, initial = values[-1], motions["Ambush"][bone][0]
    assert abs(sum(a*b for a, b in zip(final, initial))) > .9999
assert motions["DodgeL"]["Spine"] != motions["DodgeR"]["Spine"]
assert motions["Attack"]["Grip.R"] != motions["Ambush"]["Grip.R"]

with wave.open(str(folder / "Branches.wav")) as f:
    assert f.getnchannels() == 1 and f.getsampwidth() == 2 and f.getframerate() >= 16000
    samples16 = array.array("h", f.readframes(f.getnframes()))
    assert len(samples16) >= f.getframerate() // 2
    assert max(map(abs, samples16[:f.getframerate()//4])) > 500, "Missing audible branch cue before drop"
print("Red Maggie rig, nine timed clips, continuous landing, dodges and branch cue passed.")
