"""Report printed support material in stand coordinates and check one-piece project settings."""
import zipfile, re, json
from pathlib import Path
from math import tan,radians
for name,folder in [('Leaf-v3-test-39.4',Path('tests/fixtures')),
                    ('Leaf',Path('stand')),('Leaf-elbow',Path('stand/alternative')),
                    ('Leaf-fit-check',Path('stand/fit-check'))]:
    gauge=name=='Leaf-fit-check' or name.startswith('Leaf-v3-test-')
    with zipfile.ZipFile(folder/(name+'-A1-mini.3mf')) as z:
        st=json.loads(z.read('Metadata/project_settings.config'))
        assert st['printer_settings_id']=='Bambu Lab A1 mini 0.4 nozzle'
        assert st['filament_settings_id']==['Bambu PLA Basic @BBL A1M']
        assert st['curr_bed_type']=='Textured PEI Plate'
        assert st['wall_loops']=='3' and st['sparse_infill_density']=='16%'
        assert st['layer_height']=='0.16' and st['sparse_infill_pattern']=='gyroid'
        assert st['enable_support']==('0' if gauge else '1')
        assert st['brim_type']==('no_brim' if gauge else 'outer_only')
        assert not re.search(rb'(?m)^\s*M1006',z.read('Metadata/plate_1.gcode'))
        assert len(json.loads(z.read('Metadata/plate_1.json'))['bbox_objects'])==1
        model=z.read('3D/3dmodel.model').decode()
        a,b,_,c,d,_,_,_,_,tx,ty,_=map(float,re.search(r'<item [^>]*transform="([^"]+)"',model)[1].split())
        features={}
        mode=''
        support=[]
        for row in z.read('Metadata/plate_1.gcode').decode().splitlines():
            if row.startswith('; FEATURE: '):mode=row[11:]
            if not row.startswith(('G1 ','G2 ','G3 ')):continue
            cmd={k:float(v) for k,v in re.findall(r'([XYZE])([-.0-9]+)',row)}
            features.update(cmd)
            if mode.startswith('Support') and 'X' in cmd and cmd.get('E',0)>0:
                u=features['X']-tx
                v=features['Y']-ty
                x,y,h=a*u+b*v,c*u+d*v,features['Z']
                support.append((x,y,h))
        if gauge:
            assert not support
            print(name, 'No support or brim needed.')
            continue
        print(name, 'Support height ranges and bounds, relative to front and centre (mm)')
        for lower in range(0,110,10):
            band=[p for p in support if lower<=p[2]<lower+10]
            if band:print(lower,len(band),[(round(min(dim),1),round(max(dim),1)) for dim in zip(*band)])
        core=[p for p in support if abs(p[0])<9 and p[2]>15 and p[2]<(42 if name.endswith('elbow') else 72)-23 and 2 < p[1]-p[2]*tan(radians(20)) < 15.6]
        print('Supports in the enclosed plug tunnel',len(core))
        assert not core

