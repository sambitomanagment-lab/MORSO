import json,pathlib,base64
G=pathlib.Path(__file__).parent;R=G.parent
sh={p.stem:p.read_text() for p in (R/'shaders').glob('*.glsl')};th={p.stem:'data:image/jpeg;base64,'+base64.b64encode(p.read_bytes()).decode() for p in (G/'t').glob('*.jpg')}
t=(G/'page2.html').read_text().replace('/*ENGINE*/',(R/'web/engine.js').read_text()).replace('/*SHADERS*/0',json.dumps(sh)).replace('/*CORE*/0',json.dumps(json.loads((R/'core.json').read_text()),ensure_ascii=False)).replace('/*THUMBS*/0',json.dumps(th))
(G/'strumento.html').write_text(t);print(len(t))
