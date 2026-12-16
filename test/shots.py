# Rende fogli di prova dei moduli con il brano demo
import json,sys,base64,pathlib
from playwright.sync_api import sync_playwright
R=pathlib.Path(__file__).parent.parent
sh={p.stem:p.read_text() for p in (R/'shaders').glob('*.glsl')}
core=json.loads((R/'core.json').read_text())
html='<canvas id=c></canvas><script>'+(R/'web/engine.js').read_text()+f';const SH={json.dumps(sh)},core={json.dumps(core)};'+'''
const [DL,DR]=demoTrack(44100);
function mk(w,h){const c=document.getElementById('c');c.width=w;c.height=h;return window.RR||(window.RR=new Renderer(c.getContext('webgl2',{preserveDrawingBuffer:true}),SH,core))}
function shot(S,w,h,sec,q,tail){const r=mk(w,h),A=new Analyzer(44100),D=[0,1,2,3].map(i=>new PanelDyn(i)),x=new Float32Array(FN);
 for(let t=.1;t<sec;t+=1/60){const p=Math.round(t*44100);for(let i=0;i<FN;i++){const k=(p-FN+i+DL.length)%DL.length;x[i]=(DL[k]+DR[k])/2}A.process(x,1/60,S.g.gain);D.forEach((d,i)=>{d.step(A,S.p[i],1/60);if(core.sim.includes(core.modules[S.p[i].mod][0])&&i<=S.layout)r.fluid(d)})}
 r.taa=true;const n=Math.min(12,tail||12);for(let j=0;j<n;j++){r.render(S,D,w,h,q||1,sec);const p=Math.round((sec+j/60)*44100);for(let i=0;i<FN;i++){const k=(p-FN+i+DL.length)%DL.length;x[i]=(DL[k]+DR[k])/2}A.process(x,1/60,S.g.gain);D.forEach((d,i)=>d.step(A,S.p[i],1/60))}r.hist.forEach(H=>H.t.forEach(t=>r.gl.deleteTexture(t)));r.hist.clear();return document.getElementById('c').toDataURL('image/png')}
function dynlog(){const A=new Analyzer(44100),x=new Float32Array(FN),o=[];for(let t=.1;t<8;t+=1/60){const p=Math.round(t*44100);for(let i=0;i<FN;i++){const k=(p-FN+i);x[i]=k<0?0:(DL[k]+DR[k])/2}A.process(x,1/60,.5);o.push([...A.b,A.hit])}return o}
</script>'''
def run(jobs):
  with sync_playwright() as p:
    b=p.chromium.launch(args=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader'])
    g=b.new_page();g.on('console',lambda m:print(m.text[:600]));g.on('pageerror',lambda e:print('ERR',str(e)[:900]));g.set_content(html)
    return jobs(g)
def st(layout=0,p=None,g=(.5,.5,.4,.5,.15),bg=0,mir=0):
  k=['mod','src','pal','mat','int','flu','vel','zoom'];P=[dict(zip(k,x)) for x in (p or [[0,0,0,0,.8,.35,.5,.5]])]
  while len(P)<4:P.append(dict(P[0]))
  return dict(layout=layout,bg=bg,mir=mir,p=P,g=dict(zip(['gain','move','glow','light','lens'],g)))
def save(d,f):pathlib.Path(f).write_bytes(base64.b64decode(d.split(',')[1]))
