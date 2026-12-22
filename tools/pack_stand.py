"""Bundle the verified 3MF files under distinct names to avoid reprinting an old plate."""
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile
import re

root=Path(__file__).resolve().parents[1]
stand=root/'stand'
target=stand/'Leaf-v3-A1-mini.zip'
names={
    'fit-check/Leaf-fit-check-A1-mini.3mf':'01-Leaf-v3-fit-check.3mf',
    'Leaf-A1-mini.3mf':'02-Leaf-v3-straight-USB-C.3mf',
    'alternative/Leaf-elbow-A1-mini.3mf':'03-Leaf-v3-rear-elbow-USB-C.3mf',
}
instructions=(stand/'README.md').read_text()
for src,dst in names.items():
    instructions=instructions.replace(']('+src+')',']('+dst+')')
instructions=instructions.replace('../previews/','previews/')
instructions=re.sub('Each folder also contains STEP and STL files.*?\n','',instructions)
with ZipFile(target,'w',compression=ZIP_DEFLATED) as bundle:
    for src,dst in names.items():
        bundle.write(stand/src,'Leaf-v3/'+dst)
    bundle.writestr('Leaf-v3/README.md',instructions)
    for preview in re.findall(r'\((previews/[^)]+.png)\)',instructions):
        bundle.write(root/preview,'Leaf-v3/'+preview)
with ZipFile(target) as bundle:
    assert bundle.testzip() is None
    for src,dst in names.items():
        assert bundle.read('Leaf-v3/'+dst)==(stand/src).read_bytes()
    for path in re.findall(r'\]\(([^)]+)\)',instructions):
        if not path.startswith('https:'):
            assert 'Leaf-v3/'+path in bundle.namelist(),path
print('Verified three projects and assembly references in',target.name)
