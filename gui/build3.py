import json,pathlib,base64,io
from PIL import Image
G=pathlib.Path(__file__).parent;R=G.parent;use={}
for p in sorted((G/'r').glob('*.png')):
  if p.stem.startswith('cap') and (p.stem.endswith('_l') or p.stem=='cap5') or p.stem in('bead_l','halo_l'):continue
  b=io.BytesIO();Image.open(p).save(b,'WEBP',quality=90,alpha_quality=95,method=6);use[p.stem]='data:image/webp;base64,'+base64.b64encode(b.getvalue()).decode()
t=(G/'page2.html').read_text()
a=t.index('#win{position');b=t.index('</style>',a);t=t[:a]+(G/'ui3.css').read_text()+t[b:]
a=t.index('function sdf(');b=t.index('// =================== telaio comune');t=t[:a]+(G/'ui3.js').read_text()+t[b:]
t=t.replace('<canvas id="liq"></canvas>','<canvas id="glow"></canvas><div id="grain"></div>').replace('T=/*THUMBS*/0','P3='+json.dumps(use))
a=t.index('content="Prototipo')+9;b=t.index('"',a);t=t[:a]+'Prototipo funzionante del pannello del plugin visualizer MORSO: lastra opaca nel colore della palette, luci morbide che seguono la musica, manopole, ghiera e tasti resi in 3D. La forma si vede nell’oblò. Si prova il pannello o la finestra intera ridimensionabile.'+t[b:]
def cut(a,b,x):
  global t
  i=t.index(a);j=t.index(b,i);t=t[:i]+x+t[j:]
t=t.replace('<div id="msg" hidden></div>','<div id="msg" hidden></div><div id="big" hidden><div><b></b><button id="bI">Intero</button><button id="bP">Pixel reali</button><button id="bX">Chiudi</button></div><div id="vw"></div></div>')
cut('let q=touch?','const SR=44100',(G/'live3.js').read_text())
cut('let last=performance.now()',"  sdt+=(clamp(e",(G/'loop3.js').read_text())
t=t.replace("['Studio','Bianco','Puro'].includes(p[0])?'#ffffff':p[3]","NEU(p)?'#ffffff':p[3]")
sh={p.stem:p.read_text() for p in (R/'shaders').glob('*.glsl')}
t=t.replace('/*ENGINE*/',(R/'web/engine.js').read_text()).replace('/*SHADERS*/0',json.dumps(sh)).replace('/*CORE*/0',json.dumps(json.loads((R/'core.json').read_text()),ensure_ascii=False))
(G/'strumento.html').write_text(t);print(len(t),sum(map(len,use.values())))
