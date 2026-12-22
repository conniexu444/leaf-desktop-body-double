"""Check packed graphics, outputs and absence of private credentials. No network needed."""
from pathlib import Path
from zipfile import ZipFile
import base64
import gzip
import re
import hashlib
import plistlib

root=Path(__file__).resolve().parent.parent
web=root/'web'
mobile=root/'mobile'
builds=mobile/'builds'
site=(root/'Leaf/Site.h').read_text()
app=mobile/'iOS/Leaf/Leaf.html'
packed=app.read_bytes()
assert packed==(mobile/'Android/app/src/main/assets/Leaf.html').read_bytes()
assert base64.b64encode((web/'leaf.wasm').read_bytes()) in packed
for i,name in enumerate(['index.html','leaf.css','leaf.js','icons.js','leaf.wasm','icon.png']):
    values=re.search(r'file'+str(i)+r'\[\]=\{([^}]*)\};',site)[1]
    data=bytes(int(part) for part in values.split(',') if part.strip())
    assert gzip.decompress(data)==(web/name).read_bytes()
    assert (root/'Leaf Desk.app/Contents/Resources/web'/name).read_bytes()==(web/name).read_bytes()
print('Firmware gzip assets, Leaf Desk and website match. Both phone projects embed the same WebAssembly.')
outputs={
    'Leaf-iOS-Simulator.zip':'Leaf.app/Leaf.html',
    'Leaf-iPhone-Project.zip':'iOS/Leaf/Leaf.html',
    'Leaf-Android-Project.zip':'Android/app/src/main/assets/Leaf.html',
    'Leaf-Android.apk':'assets/Leaf.html'
}
catalog=(mobile/'iOS/LeafWidget/Garden.dat').read_bytes()
assert catalog==(mobile/'Android/app/src/main/assets/Garden.dat').read_bytes()
assert catalog[:4]==b'LEAF' and int.from_bytes(catalog[4:8],'little')==1848
for name,path in outputs.items():
    archive=builds/name
    with ZipFile(archive) as z:
        assert z.testzip() is None
        assert z.read(path)==packed
        gardens=[p for p in z.namelist() if p.endswith('/Garden.dat')]
        assert len(gardens)==1 and z.read(gardens[0])==catalog
        if name=='Leaf-iPhone-Project.zip':
            for target in ['Leaf','LeafWidget']:
                groups=plistlib.loads(z.read(f'iOS/{target}/{target}.entitlements'))
                assert groups['com.apple.security.application-groups']==['group.studio.leafdesk.pocket']
        for entry in z.namelist():
            assert not entry.endswith(('.mobileprovision','.p12','.jks','.keystore','.pem','/password','/test-link'))
            assert 'xcuserdata' not in entry
            content=z.read(entry)
            assert not re.search(rb'/#[0-9a-fA-F]{32}',content),entry
            assert b'-----BEGIN PRIVATE KEY-----' not in content
        if name=='Leaf-iOS-Simulator.zip':
            info=plistlib.loads(z.read('Leaf.app/Info.plist'))
            assert info['CFBundleIdentifier']=='studio.leafdesk.pocket'
            assert info['CFBundleSupportedPlatforms']==['iPhoneSimulator']
            assert info['UIDeviceFamily']==[1]
            assert b'test-link' not in z.read('Leaf.app/Leaf')
            assert b'LEAF_UI_FIXTURE' not in z.read('Leaf.app/Leaf')
            widget='Leaf.app/PlugIns/LeafWidget.appex/'
            ext=plistlib.loads(z.read(widget+'Info.plist'))
            assert ext['CFBundleIdentifier']=='studio.leafdesk.pocket.widget'
            assert ext['NSExtension']['NSExtensionPointIdentifier']=='com.apple.widgetkit-extension'
            assert ext['CFBundleShortVersionString']==info['CFBundleShortVersionString']=='1.1'
            assert ext['CFBundleVersion']==info['CFBundleVersion']=='2'
            assert ext['CFBundleSupportedPlatforms']==['iPhoneSimulator'] and ext['UIDeviceFamily']==[1]
            assert len(z.read(widget+'LeafWidget'))>10000
        if name.endswith('apk'):
            assert z.read('classes.dex')[:3]==b'dex'
            assert b'Lstudio/leafdesk/pocket/LeafWidget;' in z.read('classes.dex')
            assert z.getinfo('assets/Garden.dat').compress_type==0
            assert 'res/xml/leaf_widget_info.xml' in z.namelist()
            assert 'res/layout/leaf_widget.xml' in z.namelist()
            assert 'assets/Apache-2.0.txt' in z.namelist()
    print(name,hashlib.sha256(archive.read_bytes()).hexdigest()[:12],'OK')
print('All phone archives passed. No pairing links or signing keys in the deliverables.')
