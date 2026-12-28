"""Pack a clean RGB24 capture of a single spell for the in-book player.

Example: python tools/pack_spell_preview.py 0 Ember.rgb
Supply 66 top-down frames at 576x260 and 30 fps (2.2 seconds, in real time).
Numbers correspond to Spellcraft::Art. The player holds the final frame
another 400 ms. Leave titles, costs and inventory out of the capture.
"""
import argparse
import io
import struct
from pathlib import Path

from PIL import Image

SIZE = (576, 260)
FRAMES = 66
STRIDE = 3 * SIZE[0] * SIZE[1]


def pack(index, source):
    if not 0 <= index < 12 or source.stat().st_size != STRIDE * FRAMES:
        raise ValueError("Expected a spell index from 0 to 11 and exactly 66 RGB24 frames")
    header = struct.pack("<8sI", b"MCPV0001", index)
    offsets = [len(header) + 4 * (FRAMES + 1)]
    frames = io.BytesIO()
    with source.open("rb") as stream:
        for _ in range(FRAMES):
            image = Image.frombytes("RGB", SIZE, stream.read(STRIDE))
            image.save(frames, "JPEG", quality=83, optimize=True, subsampling=2)
            offsets.append(offsets[0] + frames.tell())
    return header + struct.pack("<67I", *offsets) + frames.getvalue()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("index", type=int, choices=range(12))
    parser.add_argument("capture", type=Path)
    args = parser.parse_args()
    path = Path(__file__).resolve().parents[1] / "unreal/Content/SpellBook" / f"Cast{args.index:02}.bin"
    path.write_bytes(pack(args.index, args.capture))
    print(path)
