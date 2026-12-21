"""Moscow World Builder. Convert Overpass JSON (out body geom) to a metric UE layer."""
import json, math, sys, re
from collections import Counter
from pathlib import Path

ORIGIN = (55.759,37.562)
DISTRICT = 1275551
def ecef(lat,lon):
    lat,lon=map(math.radians,(lat,lon))
    e2=6.6943799901413165e-3
    n=6378137/math.sqrt(1-e2*math.sin(lat)**2)
    return (n*math.cos(lat)*math.cos(lon),n*math.cos(lat)*math.sin(lon),n*(1-e2)*math.sin(lat))

def xy(pt):
    # Local tangent plane. UE X north, Y east. Store metres, not centimetres.
    a,b=map(math.radians,ORIGIN)
    x,y,z=[i-j for i,j in zip(ecef(pt['lat'],pt['lon']),ecef(*ORIGIN))]
    return [round(-math.sin(a)*(math.cos(b)*x+math.sin(b)*y)+math.cos(a)*z,3),
            round(-math.sin(b)*x+math.cos(b)*y,3)]

def rings(parts):
    parts=[list(line) for line in parts if len(line)>1]
    result=[]
    while parts:
        cur=parts.pop()
        while cur[0]!=cur[-1]:
            for i,line in enumerate(parts):
                if cur[-1]==line[0]: cur.extend(line[1:])
                elif cur[-1]==line[-1]: cur.extend(line[-2::-1])
                elif cur[0]==line[-1]: cur=line[:-1]+cur
                elif cur[0]==line[0]: cur=line[:0:-1]+cur
                else: continue
                parts.pop(i)
                break
            else: raise ValueError('Incomplete boundary, aborting import')
        if len(cur)<4: raise ValueError('Degenerate ring')
        result.append(cur)
    return result

def inside(p,ring):
    x,y=p
    return sum((b>y)!=(d>y) and x<(c-a)*(y-b)/(d-b)+a
               for (a,b),(c,d) in zip(ring,ring[1:]))%2==1

def num(text):
    m=re.fullmatch(r'\s*(\d+(?:[.,]\d+)?)\s*m?\s*',str(text))
    return float(m[1].replace(',','.')) if m else None

def build(raw):
    if raw.get('remark'): raise ValueError(raw['remark'])
    district=next(e for e in raw['elements'] if e['type']=='relation' and e['id']==DISTRICT)
    bounds={role:rings([[xy(p) for p in m['geometry']] for m in district['members']
                         if m['type']=='way' and m['role']==role]) for role in ('outer','inner')}
    if not bounds['outer']: raise ValueError('Missing administrative boundary')
    def local(p):
        return any(inside(p,r) for r in bounds['outer']) and not any(inside(p,r) for r in bounds['inner'])
    features=[]
    entrances={}
    counts=Counter()
    for e in raw['elements']:
        if e is district: continue
        t=e.get('tags',{})
        key=e['type'][0]+str(e['id'])
        geom=[xy(p) for p in ([e] if e['type']=='node' else e.get('geometry',[])) if p]
        if not geom:
            counts['unresolved_geometry']+=1
            continue
        if not any(map(local,geom)): continue
        names=[]
        closed=len(geom)>3 and geom[0]==geom[-1]
        if closed and ('building' in t or 'building:part' in t): names.append('building')
        if 'highway' in t: names.append('road' if len(geom)>1 else 'street_point')
        if t.get('entrance') not in (None,'no'):
            names.append('entrance')
            entrances[tuple(geom[0])]=key
        if t.get('shop') not in (None,'no','vacant') or t.get('amenity') in ('cafe','restaurant','pharmacy'): names.append('shop')
        if t.get('amenity')=='police' or 'police' in t: names.append('police_candidate')
        if t.get('amenity')=='parking': names.append('parking')
        if not names: continue
        counts.update(names)
        f=dict(id=key,kinds=names,points=geom,tags=t)
        if 'building' in names:
            height=num(t.get('height'))
            levels=num(t.get('building:levels'))
            f.update(height=height or (levels*3.25 if levels else None),
                     height_source='osm_height' if height else 'estimated_levels' if levels else 'unknown')
        features.append(f)
    buildings=[f for f in features if 'building' in f['kinds']]
    for b in buildings:
        b['doors']=sorted({entrances[tuple(p)] for p in b['points'] if tuple(p) in entrances})
    for s in features:
        if 'shop' not in s['kinds']: continue
        # A polygon intersection never establishes which door belongs to a tenant.
        s['building_candidates']=[b['id'] for b in buildings if b is s or inside(s['points'][0],b['points'])]
        s['enterable']=False
        s['door']=None
    return dict(schema=1,origin=ORIGIN,axis='north,east metres',district=DISTRICT,
                attribution='© OpenStreetMap contributors | ODbL 1.0 | https://www.openstreetmap.org/copyright',
                timestamp=raw.get('osm3s',{}).get('timestamp_osm_base'),boundary=bounds,counts=dict(counts),features=features)

if __name__=='__main__':
    data=build(json.loads(Path(sys.argv[1]).read_text(encoding='utf-8')))
    out=Path(sys.argv[2])
    out.parent.mkdir(parents=True,exist_ok=True)
    out.write_text(json.dumps(data,ensure_ascii=False,separators=(',',':')),encoding='utf-8')
    print(data['timestamp'], data['counts'])
