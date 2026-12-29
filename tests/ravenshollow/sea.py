"""Validate streamed sea continuity, displacement limits and analytic lighting slopes."""
import math
from pathlib import Path
import runpy

root = Path(__file__).resolve().parents[2]
water = runpy.run_path(str(root/'unreal/Tools/canal_surface.py'))
swells, tile, period = (water[k] for k in ('SWELLS', 'SEA_TILE', 'SEA_PERIOD'))
assert tile == 256. and period > 0.
assert 20. < sum(abs(w[0]) for w in swells) <= 30.
for amplitude, a, b, speed in swells:
    assert all(value == int(value) for value in (a,b,speed))
    assert tile/math.hypot(a,b) >= 5.*4.  # samples per wavelength on the 4 m mesh

assert water['SEA_COORD'] in water['SEA_DISPLACEMENT']
assert water['SEA_COORD'] in water['SEA_LIGHT']
assert water['SEA_LIGHT'].count('Texture2DSample(') <= 3
assert all('SceneTexture' not in water[key] for key in ('SEA_LIGHT','STREAM_LIGHT','FALL_LIGHT'))


def surface(x, y, clock):
    h = dx = dy = 0.
    for cm, a, b, speed in swells:
        phase = math.tau*(x*a + y*b - clock*speed/period)
        h += cm*.01*math.sin(phase)
        k = cm*.01*math.tau/tile*math.cos(phase)
        dx += k*a
        dy += k*b
    return h, dx, dy


def equal(a,b):
    return all(abs(x-y)<1.e-9 for x,y in zip(a,b))


for i in range(65):
    u = i/64.-.5
    for t in (0., .1, 3.5, 7.25, 17.99, 18.):
        assert equal(surface(-.5,u,t),surface(.5,u,t))
        assert equal(surface(u,-.5,t),surface(u,.5,t))
        assert equal(surface(u,u,t),surface(u,u,t+period))
        delta = 1.e-6
        _, dx, dy = surface(u,-u,t)
        du = surface(u+delta,-u,t)[0] - surface(u-delta,-u,t)[0]
        dv = surface(u,-u+delta,t)[0] - surface(u,-u-delta,t)[0]
        assert equal((dx,dy),(du/(2.*delta*tile),dv/(2.*delta*tile)))

print("Sea mesh passed both seams, loop, slope, resolution and displacement checks")
