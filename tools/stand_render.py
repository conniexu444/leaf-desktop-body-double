"""Render the actual geometry with a simulated powered screen and cable."""
import math,sys,os
from pathlib import Path
import mitsuba as mi
mi.set_variant('scalar_rgb')
T=mi.ScalarTransform4f
folder=Path('build/stand').resolve()
def color(rgb):
    return {'type':'rgb','value':rgb}

def display(h):
    with open(folder/'screen.obj','w') as f:
        for i in range(120):
            u=math.cos(2*math.pi*i/120)
            v=math.sin(2*math.pi*i/120)
            f.write(f"v {u*16.7} {v*16.7} 0\nvt {(u+1)/2} {(v+1)/2}\n")
        for i in range(2,120):
            f.write(f"f 1/1 {i}/{i} {i+1}/{i+1}\n")
    return {'type':'obj','filename':str(folder/'screen.obj'),
            'to_world':T.translate([0,h*math.tan(math.radians(20))+1.62*math.cos(math.radians(20)),
                                       h-1.62*math.sin(math.radians(20))]) @ T.rotate([1,0,0],70),
            'bsdf':{'type':'diffuse','reflectance':color([.016]*3)},
            'emitter':{'type':'area','radiance':{'type':'bitmap','filename':str(Path('web/icon.png').resolve()),'filter_type':'nearest'}}}

def light(pos,intensity,size):
    return {'type':'rectangle','to_world':T.look_at(origin=pos,target=[0,0,55],up=[0,0,1]) @ T.scale(size),
            'emitter':{'type':'area','radiance':color(intensity)}}

def render(rear,size,spp,compact,empty=False):
    name='Leaf-elbow' if compact else 'Leaf'
    h=42 if compact else 72
    target=[0,22,36] if compact else [0,29,51]
    eye=[-124,225,115] if compact else [-156,297,155]
    if not rear:eye=[100,-180,124] if compact else [118,-242,153]
    scene={'type':'scene','integrator':{'type':'path','max_depth':5},
           'camera':{'type':'perspective','fov':25,
                     'to_world':T.look_at(origin=eye,target=target,up=[0,0,1]),
                     'film':{'type':'hdrfilm','width':size,'height':size,'filter':{'type':'gaussian'}},
                     'sampler':{'type':'independent','sample_count':spp}},
           'fill':{'type':'constant','radiance':color([.49,.51,.55])},
           'sun':light([-105,-105,243],[3.1,2.95,2.68],106),
           'rim':light([20,160,200],[2.05,2.0,1.82],93),
           'table':{'type':'rectangle','to_world':T.translate([0,0,-.015]) @ T.scale(2000),
                    'bsdf':{'type':'diffuse','reflectance':color([.74,.714,.625])}}}
    parts={'':[.35,.65,.32]}
    if not empty:parts.update(wire=[.066,.086,.081],pcb=[.012,.018,.021],plug=[.09]*3)
    for part,tint in parts.items():
        scene[part or 'body']={'type':'ply','filename':str(folder/(name+part+'.ply')),'face_normals':part!='wire',
                     'bsdf':{'type':'roughplastic','alpha':.31,'diffuse_reflectance':color(tint)}}
    if not rear and not empty:scene['screen']=display(h)
    image=mi.render(mi.load_dict(scene),spp=spp)
    path=name+('-empty' if empty else '-back' if rear else '-stand')
    mi.util.write_bitmap('previews/'+path+'.png',image,write_async=False)

def fit_view(size,spp,name='Leaf-fit-check'):
    # Same ring as the slice. Place the flattened USB end toward the viewer.
    scene={'type':'scene','integrator':{'type':'path','max_depth':5},
        'camera':{'type':'perspective','fov':25,
           'to_world':T.look_at(origin=[-35,-59,121],target=[0,0,4],up=[0,1,0]),
           'film':{'type':'hdrfilm','width':size,'height':size,'filter':{'type':'gaussian'}},
           'sampler':{'type':'independent','sample_count':spp}},
        'fill':{'type':'constant','radiance':color([.49,.51,.55])},
        'sun':light([-105,-105,243],[3.1,2.95,2.68],106),
        'rim':light([20,160,200],[2.05,2.0,1.82],93),
        'table':{'type':'rectangle','to_world':T.translate([0,0,-.015]) @ T.scale(2000),
                 'bsdf':{'type':'diffuse','reflectance':color([.74,.714,.625])}},
        'check':{'type':'ply','filename':str(folder/(name+'.ply')),
                 'to_world':T.rotate([0,0,1],180),'face_normals':True,
                 'bsdf':{'type':'roughplastic','alpha':.31,'diffuse_reflectance':color([.35,.65,.32])}}}
    mi.util.write_bitmap('previews/'+name+'.png',mi.render(mi.load_dict(scene),spp=spp),write_async=False)

if __name__=='__main__':
    size,spp=map(int,sys.argv[1:3])
    if len(sys.argv)>3 and sys.argv[3]=='v3':
        fit_view(size,spp,'Leaf-v3-test-39.4')
    if len(sys.argv)<4 or sys.argv[3]=='fit':
        fit_view(size,spp)
        render(False,size,spp,False,empty=True)
    if len(sys.argv)<4 or sys.argv[3]=='stand':
        for compact in (False,True):
            for rear in [False,True]:
                render(rear,size,spp,compact)
