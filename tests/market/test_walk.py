"""Exercise the Blender walk-loop fix without Blender or the character assets."""
import json
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
from market_walk import close_walk_loop


def fixture(interpolation='LINEAR', truncated=False):
    count = 9 if interpolation == 'CUBICSPLINE' else 3
    # Each translation has a leading word that isn't part of the accessor.
    binary = struct.pack('<3f', 0, .5, 1) + b''.join(
        struct.pack('<I3f', 100+i, i, -i, .5) for i in range(count))
    doc = {
        'asset': {'version': '2.0'}, 'nodes': [{'name': 'Shin_L'}],
        'buffers': [{'byteLength': len(binary)}],
        'bufferViews': [
            {'buffer': 0, 'byteLength': 12},
            {'buffer': 0, 'byteOffset': 12, 'byteStride': 16,
             'byteLength': 16*count - (4 if truncated else 0)}],
        'accessors': [
            {'bufferView': 0, 'componentType': 5126, 'type': 'SCALAR',
             'count': 3, 'min': [0], 'max': [1]},
            {'bufferView': 1, 'componentType': 5126, 'type': 'VEC3',
             'count': count, 'byteOffset': 4}],
        'animations': [
            {'name': name, 'samplers': [{'input': 0, 'output': 1, 'interpolation': interpolation}],
             'channels': [{'sampler': 0, 'target': {'node': 0, 'path': 'translation'}}]}
            for name in ('Walk_Fast_Loop', 'Serve_Drinks')],
    }
    header = json.dumps(doc).encode()
    header += b' ' * (-len(header) % 4)
    return (struct.pack('<4sIII4s', b'glTF', 2, 28+len(header)+len(binary), len(header), b'JSON')
            + header + struct.pack('<I4s', len(binary), b'BIN\0') + binary)


def values(raw, name):
    length, = struct.unpack_from('<I', raw, 12)
    doc = json.loads(raw[20:20+length])
    clip = next(a for a in doc['animations'] if a['name'] == name)
    acc = doc['accessors'][clip['samplers'][0]['output']]
    view = doc['bufferViews'][acc['bufferView']]
    start = 28 + length + view.get('byteOffset', 0) + acc.get('byteOffset', 0)
    return [struct.unpack_from('<3f', raw, start + i*view.get('byteStride', 12))
            for i in range(acc['count'])]


class TestWalk(unittest.TestCase):
    def test_shared_output(self):
        for mode, span in [('LINEAR', 1), ('STEP', 1), ('CUBICSPLINE', 3)]:
            with self.subTest(mode=mode):
                raw = fixture(mode)
                original = values(raw, 'Serve_Drinks')
                fixed = close_walk_loop(raw)
                self.assertEqual(struct.unpack_from('<I', fixed, 8)[0], len(fixed))
                self.assertEqual(values(fixed, 'Serve_Drinks'), original)
                self.assertEqual(values(fixed, 'Walk_Fast_Loop'), original[:-span] + original[:span])
                self.assertEqual(close_walk_loop(fixed), fixed)

    def test_truncated_output_view(self):
        with self.assertRaises(ValueError):
            close_walk_loop(fixture(truncated=True))


if __name__ == '__main__':
    unittest.main()
