"""Collision checks against dimensioned envelopes. Not a factory board STEP."""
import math
import cadquery as cq
import trimesh
from stand import (box,disc,Stand,FitCheck,C,S,T,ANGLE,TEMP,GLASS,
                   SUPPORTS,PAD_RADIUS,PCB_SEAT)

def save(name,solid):
    stl=TEMP/(name+'.stl')
    cq.exporters.export(solid,str(stl),tolerance=.015,angularTolerance=.05)
    tri=trimesh.load(stl)
    tri.export(TEMP/(name+'.ply'))

def cable(stand):
    if stand.compact:
        return [(0,17,11.1),(0,20,10.1),(0,25,8.1),(0,30,6.4),(0,35,4.9),(0,40,3.9),(0,45,3.8)]
    radius=14
    depth=8.1
    z0=3.8+(1+S)*radius
    y0=z0*T+depth/C
    arc=[]
    for i in range(41):
        angle=math.radians(180-ANGLE+i*(90+ANGLE)/40)
        arc.append((0,y0+radius*(C+math.cos(angle)),3.8+radius*(1+math.sin(angle))))
    z1=stand.height-47*C-depth*S
    return [(0,z1*T+depth/C,z1)]+arc

def module(swept=False,margin=0):
    """Conservative bare-module envelopes from the front and rear drawings.
    The glass is circular at the top, but the lower shoulders, flex and PCB
    protrude beyond the disc. Extending each footprint to the front gives the
    entire insertion sweep, even for a socket that clears once seated.
    """
    def start(depth):
        return -18 if swept else depth
    def shape(points,front,back):
        sketch=cq.Workplane("XY",origin=(0,0,start(front))).polyline(points).close()
        if margin:
            sketch=sketch.offset2D(margin)
        return sketch.extrude(back-start(front))
    face=disc((GLASS+.05)/2+margin,start(1.65),4.2)
    face=face.union(shape([(-14,-13),(-8.4,-19.30),(8.4,-19.30),(14,-13)],1.65,4.2))
    pcb=disc(18.75+margin,start(4.2),PCB_SEAT)
    pcb=pcb.union(shape([(-13.55,-12.8),(-6.5,-20.74),(6.5,-20.74),(13.55,-12.8)],4.2,PCB_SEAT))
    flex=box(-6.8-margin,6.8+margin,-20.75-margin,-14,start(1.9),7.4)
    port=box(-6.25-margin,6.25+margin,-21.30-margin,-12,start(2.7),11.3)
    components=disc(17.3+margin,start(PCB_SEAT),12.4)
    return face.union(pcb).union(flex).union(port).union(components)

def clearance(body,part,what,limit=.0001):
    intrusion=part.intersect(body).val().Volume()
    assert intrusion<limit,(what,intrusion)
    return intrusion

def check_board(stand,body):
    board=stand.world(module())
    clearance(body,board,stand.name+' seated')
    margin=.30
    sweep=stand.world(module(swept=True,margin=margin))
    overlap=clearance(body,sweep,stand.name+' insertion')
    print(stand.name,f'continuous insertion with {margin:.2f} mm extra margin:',overlap,'mm³ overlap',flush=True)
    # Check all four pads actually carry the PCB perimeter at the right depth.
    edge=disc(18.75,PCB_SEAT,PCB_SEAT+.1).cut(disc(17.3,PCB_SEAT-.01,PCB_SEAT+.2))
    for x,y in SUPPORTS:
        pad=edge.intersect(disc(PAD_RADIUS,PCB_SEAT-.1,PCB_SEAT+.2,x,y))
        contact=stand.world(pad).intersect(body).val().Volume()/.1
        assert contact>1.0,(x,y,contact)
    save(stand.name+'pcb',board)

def verify(stand):
    body=cq.importers.importStep(str(stand.folder/(stand.name+'.step')))
    assert body.val().isValid()
    check_board(stand,body)
    if isinstance(stand,FitCheck):return
    if stand.compact:
        def boot(offset):
            return box(-7.6,7.6,-33-offset,-21,3.8,13).union(box(-6,6,-33-offset,-23,8,19))
    else:
        def boot(offset):
            return box(-8,8,-48.8-offset,-21,3.6,12.6)
    save(stand.name+'plug',stand.world(boot(0)))
    clearance(body,stand.world(boot(65)),stand.name+' continuous plug entry')
    print('Plug can slide in from below')
    cord=cable(stand)
    cord.append((0,59,3.8))
    for i,point in enumerate(cord):
        sphere=cq.Workplane("XY",origin=point).sphere(2.65)
        clearance(body,sphere,('wire',point))
        if i:
            delta=cq.Vector(point)-cq.Vector(cord[i-1])
            segment=cq.Solid.makeCylinder(2.65,delta.Length,cq.Vector(cord[i-1]),delta.normalized())
            clearance(body,cq.Workplane("XY").add(segment),('between',cord[i-1],point))
    print('5 mm cable clear along its full route',flush=True)
    cord.extend([(0,70,3.8),(1,78,3.6),(4,89,3.5),(11,100,3.55),(21,110,3.5),(39,125,3.5),(75,144,3.5),(250,235,3.5)])
    vertices=[]
    faces=[]
    n=32
    for i,pt in enumerate(cord):
        before=cord[max(0,i-1)]
        after=cord[min(len(cord)-1,i+1)]
        direction=(cq.Vector(after)-cq.Vector(before)).normalized()
        side=cq.Vector(1,0,0) if i<len(cord)-9 else direction.cross(cq.Vector(0,0,1)).normalized()
        up=direction.cross(side).normalized()
        for j in range(n):
            angle=j*2*math.pi/n
            vertex=cq.Vector(pt)+side*(2.35*math.cos(angle))+up*(2.35*math.sin(angle))
            vertices.append(vertex.toTuple())
            if i:
                a=(i-1)*n+j
                b=(i-1)*n+(j+1)%n
                faces.extend([[a,b,a+n],[b,b+n,a+n]])
    trimesh.Trimesh(vertices,faces).export(TEMP/(stand.name+'wire.ply'))

if __name__=='__main__':
    for item in (FitCheck(),Stand(),Stand(True)):
        verify(item)
