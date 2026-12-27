"""Add a second UV channel to the working copy of the Crown's wooden tankard.

Only the reconstructed beer surface moves. The oak, metal hoops, handle and
original colour UVs are unchanged. The level parameter defaults to full so the
same material works on the bar, in either hand and on the tables.
"""
import json
import math
from pathlib import Path
import struct


def prepare_tankard(doc, binary, path):
    primitive, = doc["meshes"][0]["primitives"]
    attrs = primitive["attributes"]
    accessor = doc["accessors"][attrs["POSITION"]]
    view = doc["bufferViews"][accessor["bufferView"]]
    if accessor["componentType"] != 5126 or "TEXCOORD_1" in attrs:
        raise ValueError("Expected the single-UV wooden tankard")
    begin = view.get("byteOffset", 0) + accessor.get("byteOffset", 0)
    stride = view.get("byteStride", 12)
    low, high = accessor["min"], accessor["max"]
    scale = 16. / (high[1] - low[1])
    # glTF is Y up. The handle extends out along +X. Measure from the
    # centre of the round body, 2.1 cm away from the whole mesh's centre.
    cx = .5 * (low[0] + high[0]) - 2.1 / scale
    cz = .5 * (low[2] + high[2])
    buf = bytearray(binary)
    buf.extend(b'\0' * (-len(buf) % 4))
    start = len(buf)
    surface = 0
    for i in range(accessor["count"]):
        x, y, z = struct.unpack_from("<fff", binary, begin + i * stride)
        r = math.hypot(x - cx, z - cz) * scale
        # The scan has a thin double surface beneath the head. Lower both
        # skins together and leave a narrow transition against the inside lip.
        mask = max(0., min(1., (4.42 - r) / .55)) if (high[1]-y)*scale < 1.35 else 0.
        surface += int(mask > .99)
        buf.extend(struct.pack("<ff", mask, .5))
    if surface < 12:
        raise RuntimeError("Could not locate the liquid surface on the tankard")
    attrs["TEXCOORD_1"] = len(doc["accessors"])
    doc["accessors"].append(dict(bufferView=len(doc["bufferViews"]), componentType=5126,
                                 count=accessor["count"], type="VEC2"))
    doc["bufferViews"].append(dict(buffer=0, byteLength=len(buf)-start, byteOffset=start, target=34962))
    doc["buffers"][0]["byteLength"] = len(buf)
    header = json.dumps(doc, separators=(",", ":")).encode()
    header += b' ' * (-len(header) % 4)
    with Path(path).open("wb") as f:
        f.write(struct.pack("<4sIII4s", b"glTF", 2, 28+len(header)+len(buf), len(header), b"JSON"))
        f.write(header)
        f.write(struct.pack("<I4s", len(buf), b"BIN\0"))
        f.write(buf)
    return surface


def wire_level(unreal, editor, node, output, original):
    coord = node(unreal.MaterialExpressionTextureCoordinate)
    coord.set_editor_property("coordinate_index", 1)
    fill = node(unreal.MaterialExpressionScalarParameter)
    fill.set_editor_property("parameter_name", unreal.Name("BeerLevel"))
    fill.set_editor_property("default_value", 1.)
    for prop, code in [
        (unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET,
         "return float3(0.,0.,-11.0*(1.-saturate(Level))*saturate(Surface.x));"),
        (unreal.MaterialProperty.MP_BASE_COLOR, """
        float3 liquor=lerp(float3(.018,.006,.002),float3(.64,.19,.013),smoothstep(0.,.25,Level));
        float3 head=lerp(float3(.99,.80,.48),Oak.rgb,.42);
        float3 top=lerp(liquor,head,smoothstep(.60,.99,Level));
        return lerp(Oak.rgb,top,saturate(Surface.x));""")]:
        effect = node(unreal.MaterialExpressionCustom)
        effect.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        wires = [("Surface", coord, ""), ("Level", fill, "")]
        if prop == unreal.MaterialProperty.MP_BASE_COLOR:
            wires.append(("Oak", original, "RGB"))
        ports = []
        for name, _, _ in wires:
            port = unreal.CustomInput()
            port.set_editor_property("input_name", name)
            ports.append(port)
        effect.set_editor_property("inputs", ports)
        effect.set_editor_property("code", code)
        for name, src, pin in wires:
            if not editor.connect_material_expressions(src, pin, effect, name):
                raise RuntimeError("Cannot connect tankard material " + name)
        output(effect, "", prop)
