"""Build rigid T-pose binary glTF templates in metres, +Y up, +Z forward."""
import json, struct, math, pathlib

def build(role,cloth,skin):
    data=bytearray()
    doc=dict(asset=dict(version="2.0"),scene=0,scenes=[dict(nodes=[])],nodes=[],meshes=[],materials=[],accessors=[],bufferViews=[])
    def add(key,**value):
        doc[key].append(value)
        return len(doc[key])-1
    def part(name,color,x,y,z,w,h,d,taper=1):
        verts=[]
        def ring(i,j):
            r=taper if j else 1
            a=math.pi*i/4
            return x+w*math.cos(a)*r,y+h*j,z+d*math.sin(a)*r
        for i in range(8):
            a,b,c,e=ring(i,0),ring(i+1,0),ring(i+1,1),ring(i,1)
            verts.extend([a,e,c,a,c,b,(x,y,z),a,b,(x,y+h,z),c,e])
        v=add('bufferViews',buffer=0,byteOffset=len(data),byteLength=len(verts)*12)
        for p in verts:data.extend(struct.pack('<3f',*p))
        acc=add('accessors',bufferView=v,componentType=5126,type="VEC3",count=len(verts),min=list(map(min,zip(*verts))),max=list(map(max,zip(*verts))))
        rgb=[((color>>i&255)/255)**2 for i in [16,8,0]]
        mat=add('materials',pbrMetallicRoughness=dict(baseColorFactor=rgb+[1],metallicFactor=0))
        mesh=add('meshes',primitives=[dict(attributes=dict(POSITION=acc),material=mat)])
        doc['scenes'][0]['nodes'].append(add('nodes',mesh=mesh,name=name))
    dark=0x202939
    if role=='pick':
        part('Handle',0x953e25,0,-.29,0,.024,.65,.024)
        for i in range(8):
            part('Wrap',dark,0,-.25+i*.025,0,.027,.016,.027)
        part('Blade',0xb3c3ce,-.074,.305,0,.204,.067,.046,.75)
        part('Tip',0xe2f1ff,-.253,.272,0,.014,.054,.021,2.6)
    elif role in ('pistol','scatter','rifle'):
        steel=0x536276
        length=dict(pistol=.26,scatter=.44,rifle=.39)[role]
        part('Grip',dark,0,-.17,-.12,.058,.21,.077)
        part('Receiver',steel,0,0,0,.092,.105,length,.93)
        part('Slide',0x273044,0,.105,0,.068,.043,length,.92)
        part('Sight',0x5effc0,0,.149,length*.72,.009,.014,.017)
        for i in range(7):
            part('Rail',0x899098,0,.146,-.12+.03*i,.064,.009,.011)
        if role=='rifle':
            part('Magazine',dark,0,-.22,.105,.047,.24,.082)
            part('Optic',dark,0,.151,-.04,.053,.049,.091)
            part('Lens',0x38b7ab,0,.162,-.134,.032,.023,.012)
        if role=='scatter':
            part('Foregrip',0xac5a26,0,-.07,.19,.094,.088,.15)
            part('Second barrel',steel,.083,.04,.19,.036,.069,.36)
        part('Muzzle',dark,0,.052,length,.032,.06,.115)
    else:
        part('Torso',cloth,0,.8,0,.21,.64,.16,1.26)
        part('Collar',dark,0,1.42,0,.147,.10,.13)
        part('Head',skin,0,1.5,0,.149,.30,.146,1.12)
        part('Cap',dark if role!='scientist' else 0xc9c7bb,0,1.75,0,.18,.1,.18,.8)
        part('Visor',0xef5c22 if role=='security' else dark,0,1.64,.132,.14,.045,.035)
        part('Badge',0x43e9ec,-.11,1.27,.178,.056,.075,.014)
        for s,k in [(-1,'L'),(1,'R')]:
            part('Leg.'+k,dark,.113*s,.1,0,.094,.76,.103,1.12)
            part('Boot.'+k,0x11131a,.113*s,0,.048,.11,.18,.17)
            part('Arm.'+k,cloth,s*.54,1.26,0,.35,.166,.102)
            part('Hand.'+k,skin,s*.93,1.265,0,.11,.145,.078)
    doc['buffers']=[dict(byteLength=len(data))]
    header=json.dumps(doc,separators=(',',':')).encode()
    header+=b' '*(-len(header)%4)
    pathlib.Path('games/station/assets',role+'.glb').write_bytes(struct.pack('<4sIII4s',b'glTF',2,28+len(header)+len(data),len(header),b'JSON')+header+struct.pack('<I4s',len(data),b'BIN\0')+data)
build('scientist',0xe5f1f4,0xb97d5d)
build('security',0x506179,0x292934)
build('infected',0x596a44,0x959560)

for name in ('pistol','scatter','rifle','pick'):build(name,0,0)
