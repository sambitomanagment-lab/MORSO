# Costo relativo di ogni forma (senza GPU: contano i rapporti, non i millisecondi)
from shots import *
def jobs(g):
  r=[]
  for m in range(10):
    ms=g.evaluate('''async s=>{const r=mk(540,675),A=new Analyzer(44100),D=[new PanelDyn(0)],x=new Float32Array(FN);let px=new Uint8Array(4);const gl=r.gl;
      const f=t=>{const p=Math.round(t*44100);for(let i=0;i<FN;i++)x[i]=DL[(p-FN+i+DL.length)%DL.length];A.process(x,1/60,.5);D[0].step(A,s.p[0],1/60);r.render(s,D,540,675,.5,t);gl.readPixels(0,0,1,1,gl.RGBA,gl.UNSIGNED_BYTE,px)};
      for(let i=0;i<4;i++)f(3+i/60);const a=performance.now();for(let i=0;i<8;i++)f(3.1+i/60);return (performance.now()-a)/8}''',st(p=[[m,0,0,0,.85,.35,.5,.5]]))
    r.append((core['modules'][m][1],round(ms)))
  print(r, 'totale',sum(x[1] for x in r))
run(jobs)
