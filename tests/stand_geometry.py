"""Measure the actual mesh in each delivered 3MF, independently of the CAD model.
Use NumPy for rays through the inner walls. Distances in mm, in the board frame.
"""
from math import cos, sin, radians, tan
from pathlib import Path
import re
from zipfile import ZipFile
import numpy as np

def pose(parent, tag):
    matrix=re.search(rb'<'+tag+rb' [^>]*transform="([^"]+)"',parent)[1]
    values=np.fromstring(matrix.decode(),sep=" ").reshape((4,3))
    q=values[:3]
    assert np.allclose(q @ q.T,np.eye(3),atol=1e-6), "Plate changed scale"
    assert np.linalg.det(q)>0 and np.isclose(q[2,2],1)
    return values

def read(path,height):
    with ZipFile(path) as project:
        parent=project.read('3D/3dmodel.model')
        assert b'unit="millimeter"' in parent and parent.count(b'<item ')==1
        part=pose(parent,b'component')
        place=pose(parent,b'item')
        data=project.read('3D/Objects/object_1.model')
        pts=np.array(re.findall(rb'<vertex x="([^"]+)" y="([^"]+)" z="([^"]+)"',data),dtype=float)
        faces=np.array(re.findall(rb'<triangle v1="(\d+)" v2="(\d+)" v3="(\d+)"',data),dtype=int)
        pts=pts @ part[:3]+part[3]
        plate=pts @ place[:3]+place[3]
        assert abs(plate[:,2].min())<.001
        assert (plate.min(axis=0)[:2]>5).all() and (plate.max(axis=0)<175).all()
        assert (np.linalg.norm(np.cross(pts[faces[:,1]]-pts[faces[:,0]],
                             pts[faces[:,2]]-pts[faces[:,0]]),axis=1)>1e-10).all()
        if height:
            angle=radians(20)
            s,c=sin(angle),cos(angle)
            pts-=np.array([0,height*tan(angle),height])
            pts=pts @ np.array([[1,0,0],[0,s,c],[0,c,-s]])
        else:
            pts[:,1]*=-1
            pts[:,2]=8.6-pts[:,2]
        return pts[faces]

def distance(triangles,depth,angle):
    # Ray from the centre, intersecting all potentially relevant triangles.
    rad=radians(angle)
    direction=np.array([cos(rad),sin(rad),0.])
    origin=np.array([0.,0.,depth])
    a,b,c=triangles.swapaxes(0,1)
    ab,ac=b-a,c-a
    h=np.cross(direction,ac)
    det=np.einsum('ij,ij->i',ab,h)
    valid=abs(det)>1e-10
    inv=np.divide(1,det,out=np.zeros_like(det),where=valid)
    t=origin-a
    u=inv*np.einsum('ij,ij->i',t,h)
    q=np.cross(t,ab)
    v=inv*(q @ direction)
    d=inv*np.einsum('ij,ij->i',q,ac)
    hits=d[valid & (u>=-1e-8) & (v>=-1e-8) & (u+v<=1+1e-8) & (d>0)]
    return hits.min() if hits.size else np.inf

def seat_profile(triangles):
    """Sample the shared surfaces, excluding the stand's open cable tunnel."""
    lo,hi=triangles[:,:,2].min(axis=1),triangles[:,:,2].max(axis=1)
    radii=[]
    for depth in (.02,.20,.50,.78,.82,1.65,2.7,2.98,3.05,4.2,4.59,4.8,
                  5.1,5.39,5.42,6.76,6.82,7.50,8.5):
        section=triangles[(lo<=depth)&(depth<=hi)]
        angles=range(-90,270,2) if depth<3 else range(-64,245,2)
        radii.extend(distance(section,depth,angle) for angle in angles)
    return np.array(radii)

def verify(path,height):
    triangles=read(path,height)
    wall=19.7
    bevel,length=.45,.8
    lo,hi=triangles[:,:,2].min(axis=1),triangles[:,:,2].max(axis=1)
    for depth in [.04,.46,.93,1.68,2.55,3.8,4.55,5.1,5.45,6.78]:
        section=triangles[(lo<=depth)&(depth<=hi)]
        extra=bevel*max(0,1-depth/length)
        radius=wall+extra
        inset=.6*min(1,max(0,(depth-4.6)/.8))
        for angle in range(-40,221,5):
            measured=distance(section,depth,angle)
            expected=radius-inset if angle<=-30 or angle>=210 else radius
            assert abs(measured-expected)<.012,(path,depth,angle,measured,expected)
        # Follow both lower flats past the circle's tangent point.
        for off_axis in (5,12):
            target=(radius-inset)/cos(radians(off_axis))
            for angle in (-41-off_axis,221+off_axis):
                assert abs(distance(section,depth,angle)-target)<.012,(path,depth,angle)
        if depth<3 or not height:
            bottom=distance(section,depth,270)
            assert abs(bottom-(22.6+extra))<.012,(path,depth,bottom)
        if depth==1.68:
            width=distance(section,depth,0)+distance(section,depth,180)
            tall=bottom+distance(section,depth,90)
            print(f'{path.name} measured {width:.3f} × {tall:.3f}, lower flat {bottom:.3f} from centre')
    for angle in (-145,-35,35,145):
        for depth in [6.76,6.84]:
            hit=distance(triangles[(lo<=depth)&(depth<=hi)],depth,angle)
            if depth<6.8:assert abs(hit-(wall-(.6 if angle<0 else 0)))<.012
            else:assert 17.95<hit<18.1,(angle,depth,hit)
    print("Four seat stops at 6.8 mm. Bevel and 100% scaling verified.")
    return triangles

if __name__=='__main__':
    reference=seat_profile(read(Path('tests/fixtures/Leaf-v3-test-39.4-A1-mini.3mf'),0))
    for location,height in [('Leaf',72),('alternative/Leaf-elbow',42),('fit-check/Leaf-fit-check',0),
                            ('../tests/fixtures/Leaf-v3-test-39.4',0)]:
        mesh=verify(Path('stand')/(location+'-A1-mini.3mf'),height)
        error=np.max(np.abs(reference-seat_profile(mesh)))
        assert error<.015,(location,error)
        print(f'{len(reference)} samples vs. printed ring model, max difference {error:.4f} mm.')
