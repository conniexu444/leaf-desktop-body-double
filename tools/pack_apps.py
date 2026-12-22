"""Build offline HTML for both phones from the same controller used on the LAN."""
import base64, pathlib, re, shutil
root=pathlib.Path(__file__).resolve().parents[1]
web=root/'web'
ios=root/'mobile/iOS/Leaf'
android=root/'mobile/Android/app/src/main'
page=(web/'index.html').read_text()
page=re.sub(r'<link [^>]+>|<script defer[^>]*></script>','',page)
page=page.replace('<body>', '<body class="native seeking">')
policy="default-src 'none'; script-src 'unsafe-inline' 'wasm-unsafe-eval'; style-src 'unsafe-inline'; img-src data:; connect-src https://api.open-meteo.com; base-uri 'none'; form-action 'none'"
page=page.replace('</head>',f'<meta http-equiv="Content-Security-Policy" content="{policy}"><style>{(web/"leaf.css").read_text()}</style></head>')
bridge=(root/'mobile/shared/native.js').read_text().replace('WASM_BASE64',base64.b64encode((web/'leaf.wasm').read_bytes()).decode())
code=[bridge,(web/'icons.js').read_text(),(web/'leaf.js').read_text()]
page=page.replace('</body>', ''.join('<script>'+s+'</script>' for s in code)+'</body>')
for path in (ios,android/'assets'):
    path.mkdir(parents=True,exist_ok=True)
    (path/'Leaf.html').write_text(page)
shutil.copyfile(web/'icon.png',ios/'Assets.xcassets/AppIcon.appiconset/Leaf.png')
shutil.copyfile(web/'icon.png',android/'res/drawable-nodpi/leaf.png')
from widget_catalog import generate
generate()
