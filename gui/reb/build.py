import json,pathlib,base64,io
from PIL import Image
H=pathlib.Path(__file__).parent;R=H.parent.parent;b6=lambda b:base64.b64encode(b).decode()
im={p.stem:'data:image/jpeg;base64,'+b6(p.read_bytes()) for p in (H/'i').glob('*.jpg')}
n=H/'node_modules';F=[('AN','@fontsource-variable/anybody/files/anybody-latin-standard-normal.woff2','100 900','50% 150%'),('AR','@fontsource-variable/archivo/files/archivo-latin-standard-normal.woff2','100 900','62% 125%'),('BR','@fontsource-variable/bricolage-grotesque/files/bricolage-grotesque-latin-wght-normal.woff2','200 800',None),('HK','@fontsource-variable/hanken-grotesk/files/hanken-grotesk-latin-wght-normal.woff2','100 900',None),('SX','@fontsource/saira-extra-condensed/files/saira-extra-condensed-latin-500-normal.woff2','500',None),('SX','@fontsource/saira-extra-condensed/files/saira-extra-condensed-latin-700-normal.woff2','700',None)]
css=''.join("@font-face{font-family:%s;font-weight:%s;%ssrc:url(data:font/woff2;base64,%s) format('woff2')}\n"%(a,w,f'font-stretch:{s};' if s else '',b6((n/f).read_bytes())) for a,f,w,s in F)
t=(H/'page.html').read_text();sh={p.stem:p.read_text() for p in (R/'shaders').glob('*.glsl')}
for k in('cur','s0','s1'):t=t.replace(f'/*I:{k}*/',im[k])
for a,b in {'/*FONTS*/':css,'/*ENGINE*/':(R/'web/engine.js').read_text(),'/*SHADERS*/0':json.dumps(sh),'/*CORE*/0':json.dumps(json.loads((R/'core.json').read_text()),ensure_ascii=False),'/*IMGS*/0':json.dumps({k:v for k,v in im.items() if k not in('cur','s2')})}.items():assert a in t,a;t=t.replace(a,b)
(H/'out.html').write_text(t);print(len(t)//1024,'KB')
