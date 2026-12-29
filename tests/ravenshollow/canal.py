"""Check the texture the Unreal commandlet will import, including opposite-edge continuity."""
import math
import runpy
import struct
from pathlib import Path

root = Path(__file__).resolve().parents[2]
water = runpy.run_path(str(root/'unreal/Tools/canal_surface.py'))
field = water['ripple_field']()
width, height, bits, flags = struct.unpack_from('<HHBB', field, 12)
assert (field[2],width,height,bits,flags) == (2, 256, 256, 32, 40)
assert len(field) == 18+width*height*4
for i in range(4):
    data = field[18+i::4]
    if i==3:
        assert min(data)<=24 and max(data)>211  # riverbed gravel
    else:
        assert min(data)<15 and max(data)>240
    if i in (1,2):
        assert 125 < sum(data)/len(data) < 131  # neutral mean slope
    for stride,count in ((1,width), (width,height)):
        # Compare jumps across the wrap with a typical adjacent row or column.
        seam = sum(abs(data[j]-data[j-stride*(count-1)]) for j in range(len(data)) if (j//stride)%count==count-1)
        interior = sum(abs(data[j]-data[j-stride]) for j in range(len(data)) if (j//stride)%count)
        assert seam*(count-1) < interior*1.6
print("Canal ripple texture passed size, slope, caustic range and both tile seam checks")

wind = water["wind_field"]()
width,height,bits,flags = struct.unpack_from('<HHBB',wind,12)
assert (wind[2],width,height,bits,flags) == (2,128,2048,32,40)
assert len(wind)==18+width*height*4
assert water["PERIOD"]==6. and len(water["WIND"])==12
# Decode both phase components as the shader does. Check the directional
# derivatives against finite differences of the twelve wind wave heights.
for i,j in ((0,0),(47,102),(114,701),(15,1605),(127,2047)):
    x=((i+.5)/width-.5)*12.4
    y=(j+.5)*water["REACH"]/height-9.
    offset=18+(j*width+i)*4
    b,g,r,a=[(byte/255.-.5)*.2 for byte in wind[offset:offset+4]]
    for t in (0.,.37,2.88,5.99,6.):
        angle=t*math.tau*11./6.
        def swell(u,v):
            return sum(h*math.sin(kx*u+ky*v+phase-angle)
                       for h,kx,ky,phase in water["WIND"])
        delta=.00001
        dx=(swell(x+delta,y)-swell(x-delta,y))/(2*delta)
        dy=(swell(x,y+delta)-swell(x,y-delta))/(2*delta)
        assert abs(dx-r*math.cos(angle)-b*math.sin(angle))<.00056
        assert abs(dy-g*math.cos(angle)-a*math.sin(angle))<.00056
print("Checked all 12 wind waves at both ends of the canal and across the six-second loop")

# The full-exposure harbor was 2x the canal height in Build 46. Keep the
# requested fivefold increase on the height signal, independent of the clock.
gain = water['OFFSHORE_GAIN']
assert gain == 5. * 2.
assert water['DISPLACEMENT'].startswith(water['COORD'])
assert water['LIGHT'].startswith(water['COORD'])
assert 'Bank.r' not in water['OPACITY']  # no opacity seam at the inlet
assert gain * sum(abs(w[0]) for w in water['MAIN'] + water['WIND']) < .48
print('Offshore swell has 5x the prior gain with an absolute displacement bound below 48 cm')
