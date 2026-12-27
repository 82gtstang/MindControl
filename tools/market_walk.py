"""Close Blender's frame-sampled walk without altering any other GLB clip."""
import json
import struct


def close_walk_loop(data):
    # Blender samples the 0.94 s source at whole frames. Its last key falls
    # just short of the loop boundary, leaving a small ankle jump every stride.
    magic, version, size, length, kind = struct.unpack_from('<4sIII4s', data)
    if (magic, version, size, kind) != (b'glTF', 2, len(data), b'JSON'):
        raise ValueError('Invalid GLB header')
    doc = json.loads(data[20:20+length])
    count, kind = struct.unpack_from('<I4s', data, 20+length)
    buffer, = doc['buffers']
    used = buffer['byteLength']
    if kind != b'BIN\0' or len(data) != 28+length+count or not 0 <= count-used <= 3:
        raise ValueError('Expected one embedded GLB buffer')
    binary = bytearray(data[28+length:28+length+used])
    walk, = [a for a in doc['animations'] if a['name'] == 'Walk_Fast_Loop']
    accessors, views = doc['accessors'], doc['bufferViews']
    for sampler in walk['samplers']:
        acc = accessors[sampler['output']]
        keys = accessors[sampler['input']]['count']
        mode = sampler.get('interpolation', 'LINEAR')
        rows = {'STEP': 1, 'LINEAR': 1, 'CUBICSPLINE': 3}.get(mode)
        width = {'VEC3': 12, 'VEC4': 16}.get(acc['type'])
        if (not rows or not width or acc['componentType'] != 5126 or 'sparse' in acc
                or keys < 1 or acc['count'] != rows*keys):
            raise ValueError(f'Invalid skeletal track {mode}, {keys} keys, {acc}')
        view = views[acc['bufferView']]
        start = view.get('byteOffset', 0)
        end = start + view['byteLength']
        first = start + acc.get('byteOffset', 0)
        stride = view.get('byteStride', width)
        last = first + (acc['count']-1)*stride
        if (view['buffer'] != 0 or stride < width
                or not 0 <= start <= first <= last < last+width <= end <= used):
            raise ValueError(f'Invalid walk view {view} for {acc}')

        # Keep in-tangent, value and out-tangent together on cubic tracks.
        packed = b''.join(binary[i:i+width] for i in range(first, last+1, stride))
        span = rows*width
        if packed[:span] == packed[-span:]:
            continue
        # Blender can deduplicate across animations, including entire accessors.
        # Redirect just this sampler to a new, tightly packed copy.
        binary.extend(bytes(-len(binary) % 4))
        views.append(dict(buffer=0, byteOffset=len(binary), byteLength=len(packed)))
        binary.extend(packed[:-span])
        binary.extend(packed[:span])
        sampler['output'] = len(accessors)
        accessors.append(dict(bufferView=len(views)-1, componentType=5126,
                              type=acc['type'], count=acc['count']))

    if len(binary) == used:
        return bytes(data)
    buffer['byteLength'] = len(binary)
    header = json.dumps(doc, separators=(',', ':')).encode()
    header += b' ' * (-len(header) % 4)
    total = 28 + len(header) + len(binary)
    return (struct.pack('<4sIII4s', b'glTF', 2, total, len(header), b'JSON') + header
            + struct.pack('<I4s', len(binary), b'BIN\0') + binary)
