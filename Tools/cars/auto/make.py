# Builds a car: make.py [views] shows pictures; make.py export writes Import/Cars/auto/Car<CAR>.glb. The variable CAR picks the body (styles.py).
import sys

import hatch
import fittings
import interior
import wheels
import preview
from lib import *

if hatch.S.buggy:
    import buggy
    P = {k: v for k, v in buggy.build().items() if v.count}
else:
    P = hatch.build()
    for part in (wheels, interior, fittings):
        part.build(P)
print({k: sum(len(t) for t in v.t) for k, v in P.items()})
a = sys.argv[1] if len(sys.argv) > 1 else 'front34,side,rear34,high'
if a == 'export':
    preview.bake(P)
    write_glb(__import__("os").path.expanduser(f'~/TSDRally/Import/Cars/auto/Car{hatch.CAR}.glb').replace("\\", "/"), P)
    print('written')
else:
    preview.show(P, 'car' + (sys.argv[2] if len(sys.argv) > 2 else ''), tuple(a.split(',')))
