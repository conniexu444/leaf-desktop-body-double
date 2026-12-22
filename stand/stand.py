"""Leaf. One piece, 20° tilt, slide-in 1.28-inch Waveshare and a hidden cable.
Rebuilt in CadQuery after the supplied 2.1-inch stand. See README for credit.
Run from project root with CadQuery 2.6.1 and trimesh.
"""
from pathlib import Path
from math import radians,sin,cos,tan
import cadquery as cq
import trimesh

OUT=Path(__file__).resolve().parent
TEMP=OUT.parent/"build"/"stand"
TEMP.mkdir(parents=True,exist_ok=True)
ANGLE=20
S,C,T=sin(radians(ANGLE)),cos(radians(ANGLE)),tan(radians(ANGLE))
GLASS=38.51
# All dimensions in mm. The opening clears the whole module during entry,
# including the two lower flats and USB-C receptacle at six o'clock.
RIM_REFERENCE=40.60      # unchanged outer contour from the previous stand
POCKET=39.40             # width verified with the three-dot ring
INSET=(RIM_REFERENCE-POCKET)/2
GUIDE=.60
BOTTOM=22.60             # centre to the flat below the USB-C receptacle
CORNER=3.60
SHOULDER=radians(49)     # tangent angle from the bottom
RIM=2.50                 # true normal offset, including around the lower flats
BEVEL=.45
BEVEL_DEPTH=.80
DEPTH=13.8
PCB_SEAT=6.8
WIDTH=46.8
CABLE_FRONT=3.0
CHECK_DEPTH=8.6
SUPPORTS=[(16.8*x,11.82*y) for x in (-1,1) for y in (-1,1)]
PAD_RADIUS=2.55

def box(x0,x1,y0,y1,z0,z1):
    return cq.Workplane("XY").box(x1-x0,y1-y0,z1-z0,centered=False).translate((x0,y0,z0))
def disc(r,z0,z1,x=0,y=0):
    return cq.Workplane("XY",origin=(x,y,z0)).circle(r).extrude(z1-z0)
def yz(points,x0,x1):
    return cq.Workplane("YZ",origin=(x0,0,0)).polyline(points).close().extrude(x1-x0)

def outline(z,offset=0,inset=0):
    """One continuous circular arc, two tangent flats and a rounded USB end.
    Offsetting every radius makes the bezel and lead-in follow the whole profile.
    """
    s,c=sin(SHOULDER),cos(SHOULDER)
    r=RIM_REFERENCE/2+offset-inset
    # An inset changes the top and side clearance but keeps the same
    # bottom flat, including both endpoints. Offset adds the lead-in.
    fillet=CORNER-inset/(1-c)
    k=fillet+offset
    assert k>0
    ax=(RIM_REFERENCE/2-CORNER-(BOTTOM-CORNER)*c)/s
    ay=-BOTTOM+fillet
    mid=(ax+k*sin(SHOULDER/2),ay-k*cos(SHOULDER/2))
    return (cq.Workplane('XY',origin=(0,0,z)).moveTo(ax,ay-k)
            .threePointArc(mid,(ax+k*s,ay-k*c)).lineTo(r*s,-r*c)
            .threePointArc((0,r),(-r*s,-r*c)).lineTo(-ax-k*s,ay-k*c)
            .threePointArc((-mid[0],mid[1]),(-ax,ay-k)).close())

def rim(depth):
    return outline(0,RIM).extrude(depth).edges('<Z').fillet(.68)

def loft(*sections):
    return cq.Workplane('XY').add(cq.Solid.makeLoft([w.val() for w in sections],ruled=True))

def opening():
    # The new front aperture has a full-width lower flat. No overhanging lip.
    mouth=loft(outline(-.3,BEVEL,INSET),outline(0,BEVEL,INSET),
               outline(BEVEL_DEPTH,0,INSET),outline(DEPTH,0,INSET))
    # Ease the PCB onto the two lower guides. Their inner surface starts
    # behind the glass at 4.60 mm and reaches full height at 5.40 mm.
    core=loft(outline(4.6,0,INSET),outline(5.4,-GUIDE,INSET),
              outline(DEPTH+1,-GUIDE,INSET))
    for x0,x1 in [(-18,-9.2),(9.2,18)]:
        ledge=box(x0,x1,-24,-9,4.6,DEPTH+1).cut(core)
        mouth=mouth.cut(ledge)
    for x,y in SUPPORTS:
        mouth=mouth.cut(disc(PAD_RADIUS,PCB_SEAT,DEPTH+1,x,y))
    return mouth

def crown():
    blade=(cq.Workplane("XY").moveTo(.4,25)
           .threePointArc((8,33.6),(20.8,34.2))
           .threePointArc((14,26),(.4,24.3))
           .close().extrude(6.6))
    blade=blade.edges("|Z").fillet(.72)
    blade=blade.edges("<Z or >Z").fillet(.53)
    line=(cq.Workplane("XY").moveTo(3,25.8).threePointArc((9,29.4),(16,32))
          .threePointArc((10,30.8),(3,27.1)).close().extrude(.79))
    blade=blade.cut(line)
    return (box(-1.85,1.85,19,27,0,6.6).union(blade).union(blade.mirror("YZ"))
            .translate((0,0,3.5)))

class Stand:
    def __init__(self,compact=False):
        self.compact=compact
        self.height=42 if compact else 72
        self.base_h=16 if compact else 13
        self.length=55 if compact else 67
        self.name='Leaf-elbow' if compact else 'Leaf'
        self.folder=OUT/'alternative' if compact else OUT
        self.folder.mkdir(exist_ok=True)

    def world(self,part):
        # In pocket coordinates X is right, Y toward the sprout, Z into the case.
        return part.mirror('XZ').rotate((0,0,0),(1,0,0),-90-ANGLE).translate((0,self.height*T,self.height))

    def build(self):
        r=WIDTH/2
        panel=disc(r,1.6,17.5).union(box(-r,r,-100,0,1.6,17.5))
        panel=panel.edges(">Z").fillet(3.8).edges("<Z").fillet(1.25)
        panel=panel.union(rim(3.2)).union(crown())
        foot=box(-r,r,1.75,self.length,0,self.base_h)
        foot=foot.edges("|Z and >Y").fillet(17.5).edges("|Z and <Y").fillet(2.5)
        foot=foot.edges(">Z").fillet(3.3)
        # Trim the front of the base at the face's angle so the two flow together.
        slope=yz([(-8,-1),(1.6/C-T,-1),(1.6/C+T*20,20),(-8,20)],-30,30)
        foot=foot.cut(slope)
        panel=self.world(panel).cut(box(-60,60,-80,80,-80,0))
        piece=panel.union(foot)
        pocket=opening()
        # Allow removal and access to the two board buttons. Leave the top edge
        # free rather than placing any fastener against the S3 or its antenna.
        pocket=pocket.union(disc(6.5,10,20))
        for x in (-10.8,10.8):
            pocket=pocket.union(disc(3.4,10,21,x,11.6))
        # No load on the flex, the receptacle or its solder joints.
        # At least 1.4 mm of face in front of the concealed cable channel.
        tail=box(-9,9,-100,-14,CABLE_FRONT,14.6)
        piece=piece.cut(self.world(pocket.union(tail)))
        if self.compact:
            # The right-angle boot points *away* from the screen. Its cord
            # slides down into the open underside, which exits at the rear.
            piece=piece.cut(yz([(11,-1),(11,12.5),(23,12.5),(26,10),(26,-1)],-8.55,8.55))
            piece=piece.cut(self.world(box(-8.25,8.25,-48,-22,4,20)))
            piece=piece.cut(yz([(12,-1),(12,13),(24,13),(36,8.7),(60,8.7),(60,-1)],-5,5))
        else:
            # Extra turning space behind the plug. Keep the rear tunnel
            # short in Z to leave a solid top surface on the curved foot.
            piece=piece.cut(yz([(10,-1),(10,10),(23,10),(29,7.8),(69,7.8),(69,-1)],-5,5))
            piece=piece.cut(yz([(11,-1),(23,-1),(23,8),(18,16),(11,16)],-7.8,7.8))
        # Assert an uninterrupted outer front below the screen.
        for y in range(-int((self.height-4)/C),-24):
            for z in (1.72,CABLE_FRONT-.1):
                assert piece.val().isInside((0,self.height*T+y*S+z*C,self.height+y*C-z*S))
        return piece

    def export(self):
        p=self.build()
        assert p.val().isValid() and len(p.solids().vals())==1
        target=self.folder/self.name
        cq.exporters.export(p,str(target)+'.step')
        cq.exporters.export(p,str(target)+'.stl',tolerance=.015,angularTolerance=.055)
        mesh=trimesh.load(str(target)+'.stl')
        assert mesh.is_watertight and mesh.is_volume and mesh.is_winding_consistent
        parents=list(range(len(mesh.vertices)))
        def find(i):
            while i!=parents[i]:
                parents[i]=parents[parents[i]]
                i=parents[i]
            return i
        for a,b in mesh.edges_unique:
            parents[find(a)]=find(b)
        assert len({find(i) for i in range(len(parents))})==1
        print(self.name,'One solid. Dimensions',mesh.extents.round(2),'mm.',len(mesh.faces),'triangles')
        mesh.export(TEMP/(self.name+'.ply'))
        return p

class FitCheck(Stand):
    """Fast, flat, open-backed fit gauge using exactly the stand's cut and pads.
    No cable tunnel. Check the disconnected module while holding it off the table.
    """
    def __init__(self):
        self.name="Leaf-fit-check"
        self.folder=OUT/"fit-check"
        self.folder.mkdir(exist_ok=True)
        self.compact=False

    def world(self,part):
        return part.rotate((0,0,0),(1,0,0),180).translate((0,0,CHECK_DEPTH))

    def build(self):
        part=rim(CHECK_DEPTH).cut(opening())
        # Three recessed dots identify this print even after it leaves the bed.
        for x in (-2,0,2):
            part=part.cut(disc(.55,-.2,.48,x,21.2))
        return self.world(part)

if __name__=='__main__':
    for stand in (FitCheck(),Stand(False),Stand(True)):
        stand.export()
