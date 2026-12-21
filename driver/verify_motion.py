"""Offline check of the prop against every head pose of the supported clip."""
from build_driver import SCENE, CLIP, MESH, PROP, HEAD, ANCHOR, LENGTH, generate
from build_driver import head_transform, unit, plus, rotate
from pathlib import Path
from struct import unpack_from
from math import dist
import sys


def verify(files):
    mesh=generate(files)[PROP]
    text=files[SCENE].decode('ascii')
    parents={int(line.split()[1]):int(line.split()[2])
             for line in text.splitlines() if line.strip().startswith('.setjoint ')}
    clip=files[CLIP]
    start=36+174*22
    curves=[unpack_from('<hi4f',clip,36+22*i) for i in range(174)]
    def key(i,frame):
        _,offset,*v=curves[i]
        return v if offset==-1 else unpack_from('<4f',clip,start+16*(53*frame+offset))

    # Read back the base of the mesh and its end cap in bind space.
    ring=[unpack_from('<3f',mesh,52+128*i) for i in range(20)]
    origin=tuple(sum(axis)/20 for axis in zip(*ring))
    tip=unpack_from('<3f',mesh,52+128*84)
    world=head_transform(text)
    zero=world((0,0,0))
    axes=[world(axis,True) for axis in ((1,0,0),(0,1,0),(0,0,1))]
    def local(point):
        return tuple(sum((x-y)*k for x,y,k in zip(point,zero,axis)) for axis in axes)

    worst=0.0
    for frame in range(1085):
        points=[local(origin),local(tip),ANCHOR]
        i=HEAD
        while i!=-1:
            t=key(i*3,frame)[:3]
            q=unit(key(i*3+1,frame))
            points=[plus(rotate(q,p),t) for p in points]
            i=parents[i]
        base,end,expected=points
        worst=max(worst,dist(base,expected),abs(dist(base,end)-LENGTH))
    if not worst<1e-6:
        raise ValueError('Accessory transform mismatch')
    print(f'1085 samples, maximum transform error {worst:.3g} m')


if __name__=='__main__':
    verify({p:(Path(sys.argv[1])/p).read_bytes() for p in (SCENE,MESH,CLIP)})
