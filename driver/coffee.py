"""Alternative Car01 driver. Bake a right-arm reach into a private clip copy."""
from math import sin, cos, tau, sqrt, dist
from struct import pack, pack_into, unpack_from
from . import build_driver as d
from .build_driver import plus, scale, cross, unit, rotate

CUP = d.PROP.with_name('protaxi_cup.nvx2')
MAP = d.MAP.with_name('protaxi_cup.tga.dds')
ANIM = d.CLIP.with_name('protaxi_coffee.nax2')
GRIP = (-0.071, 0.0, 0.034)
LIP = (-0.071, 0.062, 0.034)
TRACKS = (28,29,30,46,47)


def sub(a,b):
    return plus(a,scale(b,-1))


def dot(a,b):
    return sum(x*y for x,y in zip(a,b))


def mul(a,b):
    xyz=plus(plus(scale(a[:3],b[3]),scale(b[:3],a[3])),cross(a[:3],b[:3]))
    return unit((*xyz,a[3]*b[3]-dot(a[:3],b[:3])))


def inv(q):
    return (-q[0],-q[1],-q[2],q[3])


def basis(x,y):
    # Quaternion from a right-handed orthonormal frame. Handle half turns.
    z=cross(x,y)
    candidates=((1+x[0]-y[1]-z[2],x[1]+y[0],x[2]+z[0],y[2]-z[1]),
                (x[1]+y[0],1-x[0]+y[1]-z[2],y[2]+z[1],z[0]-x[2]),
                (x[2]+z[0],y[2]+z[1],1-x[0]-y[1]+z[2],x[1]-y[0]),
                (y[2]-z[1],z[0]-x[2],x[1]-y[0],1+x[0]+y[1]+z[2]))
    return unit(max(candidates,key=lambda row:dot(row,row)))


def pose(shoulder,head,look):
    # When the face turns away, relax the cup away from the face.
    forward=rotate(look,(0,0,1))
    w=min(1,max(0,(-forward[2]-.86)/.136))
    w=w*w*(3-2*w)
    mouth=plus(head,rotate(look,(-.024,0,.101)))
    rim=plus(scale((-.199,.222,-.22),1-w),scale(mouth,w))
    tilt=.045+.64*w
    hand=mul((sin(tilt/2),0,0,cos(tilt/2)),(0,sin(-.42),0,cos(-.42)))
    # Palm inward, fingers pointing forward and towards the centre of the car.
    up=rotate(hand,(0,1,0))
    right=rotate(hand,(1,0,0))
    hand=basis(right,up)
    wrist=sub(sub(rim,rotate((sin(tilt/2),0,0,cos(tilt/2)),(0,0,.033))),rotate(hand,LIP))
    distance=dist(wrist,shoulder)
    if not .005<distance<.472:
        raise ValueError('Unreachable wrist')
    direction=unit(sub(wrist,shoulder))
    pole=(.72,-.88,-.35)
    bend=unit(sub(pole,scale(direction,dot(direction,pole))))
    u,v=.234279,.238059
    along=(u*u-v*v+distance*distance)/(2*distance)
    elbow=plus(plus(shoulder,scale(direction,along)),scale(bend,sqrt(u*u-along*along)))
    x=unit(sub(shoulder,elbow))
    fx=unit(sub(elbow,wrist))
    y=unit(cross(fx,x))
    return basis(x,y),basis(fx,y),hand,wrist


def animate(scene,raw):
    parents={int(row.split()[1]):int(row.split()[2]) for row in scene.splitlines()
             if row.strip().startswith('.setjoint ')}
    curves=[unpack_from('<hi4f',raw,36+22*i) for i in range(174)]
    start=36+174*22
    data=bytearray(raw)
    previous={}
    for frame in range(1085):
        base=start+frame*53*16
        def read(i):
            _,index,*v=curves[i]
            return v if index<0 else unpack_from('<4f',raw,base+index*16)
        def world(i):
            p,q=(0,0,0),(0,0,0,1)
            while i>=0:
                rotation=unit(read(3*i+1))
                p=plus(read(3*i)[:3],rotate(rotation,p))
                q=mul(rotation,q)
                i=parents[i]
            return p,q
        shoulder,_=world(28)
        _,clavicle=world(27)
        upper,fore,hand,wrist=pose(shoulder,*world(5))
        arm=mul(inv(clavicle),upper)
        elbow=mul(inv(upper),fore)
        palm=mul(inv(fore),hand)
        # Preserve the wrist roll on the forearm twist helper.
        roll=unit((palm[0],0,0,palm[3])) if abs(palm[0])+abs(palm[3])>1e-6 else (0,0,0,1)
        if roll[3]<0:
            roll=scale(roll,-1)
        twist=mul(elbow,unit(plus(roll,(0,0,0,1))))
        for joint,q in zip(TRACKS,(arm,elbow,palm,twist,arm)):
            if joint in previous and dot(q,previous[joint])<0:
                q=scale(q,-1)
            previous[joint]=q
            index=curves[3*joint+1][1]
            if index!=joint:
                raise ValueError('Unexpected rotation track')
            pack_into('<4f',data,base+index*16,*q)
        check=plus(shoulder,plus(rotate(upper,(-.234279,0,0)),rotate(fore,(-.238059,0,0))))
        if dist(check,wrist)>1e-6:
            raise ValueError('Arm pose mismatch')
    return bytes(data)


def cup(world):
    # Tapered paper cup, sleeve, rolled rim and lid. Axial UV bands.
    profile=[(-.048,.0001,.01),(-.048,.026,.02),(-.046,.027,.04),
             (-.020,.029,.22),(-.019,.030,.25),(.025,.033,.64),
             (.026,.032,.66),(.049,.034,.78),(.050,.036,.80),
             (.055,.036,.86),(.056,.034,.88),(.062,.033,.92),
             (.062,.028,.95),(.059,.027,.96),(.059,.0001,.99)]
    n=32
    vertices=[]
    indices=[]
    for k,(y,r,u) in enumerate(profile):
        dy=y-profile[k-1][0] if k else 0
        dr=r-profile[k-1][1] if k else r
        for j in range(n+1):
            a=tau*j/n
            radial=(cos(a),0,sin(a))
            p=world(plus(GRIP,(r*cos(a),y,r*sin(a))))
            normal=world(unit(plus(scale(radial,dy),(0,-dr,0))),True)
            tangent=world((-sin(a),0,cos(a)),True)
            vertices.append((*p,*normal,u,j/n,u,j/n,0,0,0,0,1,1,1,1,
                             *cross(tangent,normal),*tangent,1,0,0,0,0,0,0,0))
            if j and k:
                i=len(vertices)-1
                b=i-n-2
                indices.extend((b,i-1,i,b,i,b+1))
    return (pack('<4s12I',b'2XVN',1,len(vertices),32,len(indices)//3,0,2047,
                 0,len(vertices),0,len(indices)//3,0,1)
            +b''.join(pack('<32f',*v) for v in vertices)+pack(f'<{len(indices)}H',*indices))


def generate(files):
    d.generate(files)  # Reject any unsupported asset before creating a clip.
    scene=files[d.SCENE].decode('ascii')
    modified=d.with_prop(scene,30).replace('protaxi_tip','protaxi_cup')
    modified=modified.replace('driver0.nax2',ANIM.name)
    tex=bytearray(d.texture())
    for y in range(16):
        for x in range(128):
            color=(228,214,188)
            if 31<=x<=82:
                color=(255,201,26)
                if 48<=x<64 and (x//8+y)%2:
                    color=(23,24,30)
            if x>=102:
                color=(36,36,41)
            pack_into('4B',tex,128+4*(128*y+x),*color[::-1],255)
    return {d.SCENE:modified.encode('ascii'),MAP:bytes(tex),CUP:cup(d.head_transform(scene,30)),
            ANIM:animate(scene,files[d.CLIP])}
