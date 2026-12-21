"""Generate compact, separate ODbL data layers for both clients."""
import json,sys,math
from pathlib import Path
src=json.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))
features={f['id']:f for f in src['features']}
def pos(point):
    n,e=point
    return round(e+1341,2),round(-1379-n,2)
def numbers(points): return ' '.join(f'{x} {z}' for x,z in map(pos,points))
route=[]
for way in (761483015,894780256,761483014,896042764,1206916366,896042772,1231129946,1206916367,1329585656,893732524):
    ps=features['w'+str(way)]['points']
    assert not route or route[-1]==ps[0], 'Review changed geometry'
    route+=ps[bool(route):]
out=Path('Content/World')
out.mkdir(exist_ok=True,parents=True)
with (out/'Presnya.dps').open('w',encoding='utf-8') as file:
    def write(*args):print(*args,file=file)
    write('A',src['attribution'],src['timestamp'])
    write('P',numbers(route))
    for f in features.values():
        ps=f['points']; t=f['tags']; k=f['kinds']
        x,z=pos(ps[0])
        if 'building' in k:
            # One bespoke mesh replaces the stack of OSM building parts.
            cx=sum(p[0] for p in ps[:-1])/(len(ps)-1)
            cy=sum(p[1] for p in ps[:-1])/(len(ps)-1)
            if math.hypot(cx+1185.7,cy+1266.6)<4 and len(ps)==5:continue
            if f['id'] in ['w1579820848','w550161227','w52929368']:continue
            write('B',f['id'][1:],f['height'] or 11,f['height_source'],numbers(ps))
        if 'road' in k and t['highway'] not in ['footway','steps','path','pedestrian','cycleway','construction','proposed']:
            write('R',numbers(ps))
        for kind,symbol in [('police_candidate','D'),('shop','S'),('entrance','E')]:
            if kind in k:write(symbol,x,z,t.get('name','').replace('\n',' '))
    for r in src['boundary']['outer']:write('L',numbers(r))
print('Drive axis length',sum(math.dist(a,b) for a,b in zip(route,route[1:])))
