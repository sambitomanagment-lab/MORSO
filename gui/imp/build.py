import json,pathlib,base64,sys
H=pathlib.Path(__file__).parent;G=H.parent;R=G.parent;b6=lambda p:base64.b64encode(p.read_bytes()).decode()
im={p.stem:'data:image/jpeg;base64,'+b6(p) for p in (H/'i').glob('*.jpg')};im['s1']='data:image/jpeg;base64,'+b6(G/'reb/i/s0.jpg')
n=G/'reb/node_modules/@fontsource-variable';css="@font-face{font-family:AN;font-weight:100 900;font-stretch:50%% 150%%;src:url(data:font/woff2;base64,%s)}@font-face{font-family:HK;font-weight:100 900;src:url(data:font/woff2;base64,%s)}"%(b6(n/'anybody/files/anybody-latin-standard-normal.woff2'),b6(n/'hanken-grotesk/files/hanken-grotesk-latin-wght-normal.woff2'))
L=(G/'live3.js').read_text();i=L.index('function fit(){');j=L.index('const period=');L=L[:i]+L[j:]
t=(H/'page.html').read_text()
for a,b in {'/*FONTS*/':css,'/*LIVE*/':L,'/*ENGINE*/':(R/'web/engine.js').read_text(),'/*SHADERS*/0':json.dumps({p.stem:p.read_text() for p in (R/'shaders').glob('*.glsl')}),'/*CORE*/0':json.dumps(json.loads((R/'core.json').read_text()),ensure_ascii=False),'/*IMGS*/0':json.dumps(im)}.items():assert a in t,a;t=t.replace(a,b)
(H/'out.html').write_text(t);print(len(t)//1024,'KB')
