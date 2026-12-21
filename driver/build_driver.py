"""Build a separate, head-skinned Car01 accessory. All game assets stay local."""
from hashlib import sha256
from pathlib import Path
from struct import pack, unpack_from
from math import cos, sin, tau, sqrt
import argparse

SCENE = Path('export/gfxlib/cars/Car01/driver.n2')
MESH = Path('export/meshes/cars/Car01/driver.nvx2')
CLIP = Path('export/anims/cars/Car01/driver0.nax2')
PROP = MESH.with_name('protaxi_tip.nvx2')
MAP = Path('export/texturesdds/cars/Car01/protaxi_tip.tga.dds')
PROFILE = {
    SCENE: '455a90a595e1d1a28180e741ddc3d8278be274200fa075db16e34e1d0785eb10',
    MESH: 'cd52b18bc3a340683accb17ac63b0111ecdecde2b31c92da8e35603f79ddd1fa',
    CLIP: '04e7d877931b1ac02e4d32d3b650de7d2613a56fac144802445283542edfa4e3',
}
HEAD = 5
ANCHOR = (-0.024, -0.007, 0.092)
LENGTH = 0.081


def plus(a,b):
    return tuple(x+y for x,y in zip(a,b))


def scale(a,k):
    return tuple(x*k for x in a)


def unit(a):
    return scale(a,1/sqrt(sum(x*x for x in a)))


def cross(a,b):
    x,y,z=a
    i,j,k=b
    return y*k-z*j,z*i-x*k,x*j-y*i


def rotate(q,p):
    u=scale(cross(q[:3],p),2)
    return plus(p,plus(scale(u,q[3]),cross(q[:3],u)))


def head_transform(scene, bone=HEAD):
    joints={}
    for line in scene.splitlines():
        fields=line.split()
        if fields and fields[0]=='.setjoint':
            joints[int(fields[1])]=(int(fields[2]),tuple(map(float,fields[3:6])),
                                    unit(tuple(map(float,fields[6:10]))),fields[-1])
    if joints[HEAD][3]!='"Bip02_Head"' or len(joints)!=58:
        raise ValueError('Unexpected skeleton')
    def world(p,normal=False):
        i=bone
        while i!=-1:
            i,position,rotation,_=joints[i]
            p=rotate(rotation,p)
            if not normal:
                p=plus(position,p)
        return p
    return world


def cylinder(world):
    # +X points down and +Z forward in this head's local space.
    forward=unit((0.22,-0.22,1.0))
    side=unit(cross((1,0,0),forward))
    up=cross(forward,side)
    count=20
    vertices=[]
    indices=[]
    def vertex(point,normal,tangent,u,v):
        pos=world(point)
        n,t=world(normal,True),world(tangent,True)
        vertices.append((*pos,*n,u,v,u,v,0,0,0,0,1,1,1,1,*t,*cross(n,t),
                         1,0,0,0,0,0,0,0))
    rings=[(0,0.0039),(0.073,0.0039),(0.077,0.0038),(LENGTH,0.0033)]
    for k,(d,radius) in enumerate(rings):
        for j in range(count+1):
            phi=j*tau/count
            radial=plus(scale(side,cos(phi)),scale(up,sin(phi)))
            centre=plus(ANCHOR,scale(forward,d))
            vertex(plus(centre,scale(radial,radius)),radial,forward,d/LENGTH,j/count)
            if k and j:
                i=len(vertices)-1
                a=i-count-2
                indices.extend((a,a+1,i,a,i,i-1))
    cap=len(vertices)
    tip=plus(ANCHOR,scale(forward,LENGTH))
    vertex(tip,forward,side,0.94,0.5)
    for j in range(count+1):
        phi=j*tau/count
        radial=plus(scale(side,cos(phi)),scale(up,sin(phi)))
        vertex(plus(tip,scale(radial,0.0033)),forward,side,0.994,j/count)
        if j:
            indices.extend((cap,cap+j,cap+j+1))
    n=len(vertices)
    triangles=len(indices)//3
    header=pack('<4s12I',b'2XVN',1,n,32,triangles,0,2047,0,n,0,triangles,0,1)
    return (header+b''.join(pack('<32f',*v) for v in vertices)
            +pack(f'<{len(indices)}H',*indices))


def texture():
    # Original 128 x 16 BGRA8 DDS, with paper, filter, ember and ash bands.
    width,height=128,16
    header=[124,0x100f,height,width,width*4,0,0]+[0]*11
    header+=[32,0x41,0,32,0xff0000,0xff00,0xff,0xff000000,0x1000,0,0,0,0]
    data=bytearray(pack('<4s31I',b'DDS ',*header))
    for y in range(height):
        for x in range(width):
            noise=(x*47+y*31+x*y*7)%19-9
            rgb=(195,136,75) if x<32 else (232,229,213)
            if 28<=x<30:
                rgb=(252,202,92)
            if 115<=x<123:
                rgb=(243,84+4*noise,21)
            elif x>=123:
                rgb=(100+4*noise,93+3*noise,89+3*noise)
            data.extend([max(0,min(255,c+noise)) for c in reversed(rgb)]+[255])
    return bytes(data)


def with_prop(scene, bone=HEAD):
    # Borrow the installed character's shader and skeleton configuration.
    start=scene.index('new nskinshapenode driver\n')
    end=scene.index('new nskinanimator skinanimator0',start)
    shape=scene[start:end].split('.beginfragments')[0]
    shape=shape.replace('nskinshapenode driver','nskinshapenode protaxi_tip')
    shape=shape.replace('sel driver','sel protaxi_tip')
    shape=shape.replace('driver_car01_diff.tga','protaxi_tip.tga')
    shape=shape.replace('driver.nvx2','protaxi_tip.nvx2')
    shape+=f""".beginfragments 1
	.setfraggroupindex 0 0
	.beginjointpalette 0 1
	.setjointindices 0 0 {bone} 0 0 0 0 0 0 0
	.endjointpalette 0
	.endfragments
sel ..
"""
    if 'protaxi_tip.tga' not in shape or 'protaxi_tip.nvx2' not in shape:
        raise ValueError('Missing material or mesh')
    return scene[:end]+shape+scene[end:]


def generate(inputs):
    for path,digest in PROFILE.items():
        if sha256(inputs[path]).hexdigest()!=digest:
            raise ValueError(f'Unsupported Car01 file: {path}')
    scene=inputs[SCENE].decode('ascii')
    if unpack_from('<4s3I',inputs[MESH])!=(b'2XVN',5,6246,32):
        raise ValueError('Unexpected mesh')
    if unpack_from('<4s6I',inputs[CLIP])!=(b'2XAN',1,57505,174,0,1085,53):
        raise ValueError('Unexpected animation')
    return {PROP:cylinder(head_transform(scene)),MAP:texture(),SCENE:with_prop(scene).encode('ascii')}


def build(root,out):
    files=generate({path:(root/path).read_bytes() for path in PROFILE})
    out.mkdir(parents=True,exist_ok=False)
    for path,data in files.items():
        (out/path).parent.mkdir(parents=True,exist_ok=True)
        (out/path).write_bytes(data)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('game',type=Path)
    cli.add_argument('output',type=Path)
    args=cli.parse_args()
    build(args.game,args.output)
