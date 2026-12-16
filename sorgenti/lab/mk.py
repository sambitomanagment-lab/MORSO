import json,pathlib
R=pathlib.Path('/home/claude/morso')
sh={p.stem:p.read_text() for p in (R/'shaders').glob('*.glsl')}
e=(R/'web/engine.js').read_text()
pathlib.Path('eng.js').write_text(e+'\nconst SH='+json.dumps(sh)+',core='+json.dumps(json.loads((R/'core.json').read_text()),ensure_ascii=False)+';\n')
pathlib.Path('shot.html').write_text('''<canvas id=c></canvas><script src=eng.js></script><script>
const KEYS=['mod','src','pal','mat','int','flu','vel','zoom'],SR=44100;let trk=null,R=null;
function shot(o){const c=document.getElementById('c');c.width=o.w;c.height=o.h;if(!R){const gl=c.getContext('webgl2',{antialias:false,alpha:false,preserveDrawingBuffer:true});R=new Renderer(gl,SH,core);trk=demoTrack(SR)}
 const S={layout:o.layout||0,bg:o.bg||0,mir:o.mir||0,p:o.p.map(a=>Object.fromEntries(KEYS.map((n,i)=>[n,a[i]]))),g:Object.assign({gain:.5,move:.5,glow:.3,light:.5,lens:0},o.g||{})};
 const D=S.p.map((_,i)=>new PanelDyn(i+(o.seed||0))),A=new Analyzer(SR),x=new Float32Array(FN),n=trk[0].length;
 for(let k=0;k<(o.pre||60);k++){const e=Math.round((o.t+k/60)*SR);for(let i=0;i<FN;i++){const q=(e-FN+i+n)%n;x[i]=(trk[0][q]+trk[1][q])/2}A.process(x,1/60,.5);S.p.forEach((p,i)=>D[i].step(A,p,1/60))}
 R.hist.forEach((v,d)=>R.forget(d));const N=o.n||8;for(let k=0;k<N;k++)R.render(S,D,o.w,o.h,o.q||1,1);return c.toDataURL('image/jpeg',.92)}
</script>''')
