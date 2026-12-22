"""Resolve the installed Bambu Studio profile inheritance for CLI slicing."""
import json
from pathlib import Path
folder=Path('/Applications/BambuStudio.app/Contents/Resources/profiles/BBL')
out=Path('build/stand')
out.mkdir(parents=True,exist_ok=True)

def read(kind,name):
    path=folder/kind/(name+'.json')
    profile=json.loads(path.read_text())
    result={}
    if 'inherits' in profile:
        result.update(read(kind,profile.pop('inherits')))
    for template in profile.pop('include',[]):
        result.update(read(kind,template))
    return result|profile

for kind,name in [('machine','Bambu Lab A1 mini 0.4 nozzle'),
                  ('process','0.16mm Optimal @BBL A1M'),
                  ('filament','Bambu PLA Basic @BBL A1M')]:
    p=read(kind,name)
    if kind=='machine':
        # Leave the printer's melodic start and finish cues out of this project.
        for key in ('machine_start_gcode','machine_end_gcode'):
            p[key]=''.join(line for line in p[key].splitlines(keepends=True) if not line.lstrip().startswith('M1006'))
    if kind=='process':
        p.update(wall_loops="3",sparse_infill_density="16%",sparse_infill_pattern="gyroid",
                 top_shell_layers="5",bottom_shell_layers="4",brim_type="outer_only",brim_width="4",enable_support="1",
                 support_type="normal(auto)",support_style="snug",support_threshold_angle="30",support_on_build_plate_only="0",
                 support_top_z_distance="0.20",bridge_no_support="1",
                 outer_wall_speed=["100"],initial_layer_speed=["40"],elefant_foot_compensation="0.12",
                 curr_bed_type="Textured PEI Plate")
    if kind=='filament':
        p.update(filament_colour=["#96CF8B"])
    (out/(kind+'.json')).write_text(json.dumps(p,indent=2))
    if kind=='process':
        check=p|dict(enable_support="0",brim_type="no_brim",brim_width="0")
        (out/'check.json').write_text(json.dumps(check,indent=2))
