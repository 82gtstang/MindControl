"""Check the texture the Unreal commandlet will import, including opposite-edge continuity."""
import runpy
import struct
from pathlib import Path

root = Path(__file__).resolve().parents[2]
water = runpy.run_path(str(root/'unreal/Tools/canal_surface.py'))
field = water['ripple_field']()
width, height, bits, flags = struct.unpack_from('<HHBB', field, 12)
assert (field[2],width,height,bits,flags) == (2, 256, 256, 24, 32)
assert len(field) == 18+width*height*3
for i in range(3):
    data = field[18+i::3]
    assert min(data)<15 and max(data)>240
    if i:
        assert 125 < sum(data)/len(data) < 131  # neutral mean slope
    for stride,count in ((1,width), (width,height)):
        # Compare jumps across the wrap with a typical adjacent row or column.
        seam = sum(abs(data[j]-data[j-stride*(count-1)]) for j in range(len(data)) if (j//stride)%count==count-1)
        interior = sum(abs(data[j]-data[j-stride]) for j in range(len(data)) if (j//stride)%count)
        assert seam*(count-1) < interior*1.6
print("Canal ripple texture passed size, slope, caustic range and both tile seam checks")
