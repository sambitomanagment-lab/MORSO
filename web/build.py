import json,pathlib
R=pathlib.Path(__file__).parent.parent
sh={p.stem:p.read_text() for p in (R/'shaders').glob('*.glsl')}
t=(R/'web/page.html').read_text().replace('/*ENGINE*/',(R/'web/engine.js').read_text()).replace('/*SHADERS*/0',json.dumps(sh)).replace('/*CORE*/0',json.dumps(json.loads((R/'core.json').read_text()),ensure_ascii=False))
(R/'web/index.html').write_text(t)
