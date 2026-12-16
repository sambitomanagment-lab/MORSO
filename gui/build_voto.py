import json,pathlib,subprocess,re
G=pathlib.Path(__file__).parent;subprocess.run(['python3',G/'build3.py'],check=True)
t=(G/'strumento.html').read_text()
def r(a,b,n=1):
  global t
  assert a in t,a[:80];t=t.replace(a,b,n)
def cut(a,b,x):
  global t
  i=t.index(a);j=t.index(b,i);t=t[:i]+x+t[j:]
core=json.loads((G.parent/'core.json').read_text());N=json.loads((G/'nuove.json').read_text())
r(json.dumps(core['palettes'],ensure_ascii=False),json.dumps(N,ensure_ascii=False))
t=t.replace('MORSO, pannello Strumento','MORSO, vota le palette')
cut('content="Prototipo','">','content="Ventuno palette candidate per il visualizer MORSO, mostrate dal vivo una alla volta sulle forme e sui materiali del plugin. Si vota sì o no e alla fine si preme Fatto.')
cut('<button id="vP">','<label>','')
r('</style>\n<div id="desk">','''#win,#win.col{width:400px;height:712px;display:block;background:#1a1c20}#hd,#grip{display:none!important}#stage{position:relative;height:300px;cursor:pointer}#panel{position:relative;height:412px}#desk{padding:8px 0 24px}#desk #panel h4{font-size:15px}#desk #panel h4 b{order:-1;font-size:27px;line-height:24px;font-variation-settings:'wdth' 120}#desk #panel h4{line-height:24px}
.bt{border-radius:11px;display:grid;place-items:center;font-size:21px;font-weight:850;color:#fff;text-shadow:0 1px 2px #000a}.bt::before{content:'';position:absolute;inset:1px;border-radius:9px;background:var(--bc,#0007);transition:background .2s;z-index:-1}.bt{z-index:0}.bt i{inset:-12px;border:22px solid transparent;z-index:-1}.bt:active{transform:translateY(1px)}
.bt[disabled]{opacity:.45;cursor:default}.ds{display:flex;justify-content:space-between;align-items:center}.ds span{width:9px;height:9px;border-radius:50%;background:#0008;box-shadow:0 1px #ffffff26}.ds .y{background:#fff}.ds .x{background:#ffffff4d}.ds .c{outline:2px solid #fff;outline-offset:2px}
.end{left:24px;width:352px;margin:0;font-weight:550;font-size:15px;line-height:1.4;text-align:center;color:#eee}
</style>\n<div id="desk">''')
cut(" draw(){this.was??={}"," sync(){",''' bt(txt,x,y,w,h,f,col){const b=this.put(el('button','bt'),x,y,w,h);const i=el('i');i.style.borderImage=I('cap4')+' 66 fill / 22px';b.append(i,el('span','',txt));b.onclick=f;b.col=col;return b},
 draw(){this.was??={};this.P.replaceChildren();this.s=[];this.li=[];this.pv=this.rb=null;const n=core.palettes.length,nm=i=>core.palettes[i][0];
  const h=this.put(el('h4','',''),24,12),cn=el('span'),nb=el('b');h.append(nb,cn);this.s.push(()=>{const i=get('pal');nb.textContent=nm(i);cn.textContent=(i+1)+' di '+n});
  this.balls('mat','m',70,6,19);this.row('mod',102,5,'cap4');
  const no=this.bt('No',24,206,170,56,()=>vote(0)),si=this.bt('Sì',206,206,170,56,()=>vote(1));this.s.push(()=>{const v=V[nm(get('pal'))];no.style.setProperty('--bc',v===0?'#8b8d94':'#0007');si.style.setProperty('--bc',v===1?'var(--c)':'#0007');press(no,v===0);press(si,v===1)});
  const L=this.bt('‹',24,276,44,44,()=>go(-1)),Rr=this.bt('›',332,276,44,44,()=>go(1));L.setAttribute('aria-label','Precedente');Rr.setAttribute('aria-label','Successiva');
  const d=this.put(el('div','ds'),80,276,240,44);for(let i=0;i<n;i++){const s=el('span');d.append(s);this.s.push(()=>{const v=V[nm(i)];s.className=(v===1?'y':v===0?'x':'')+(i===get('pal')?' c':'')})}
  const f=this.bt('Fatto',24,334,352,56,finish),sp=f.lastChild;this.s.push(()=>{const m=n-Object.keys(V).length;f.disabled=m>0||done==='wait';sp.textContent=done===2?'Salvato. Scrivimi «fatto» in chat':done==='wait'?'Salvo…':m?(m===1?'Ne manca 1':'Ne mancano '+m):'Fatto';sp.style.fontSize=done===2?'16px':'';f.style.setProperty('--bc',m||done===2?'#0007':'var(--c)')});
  this.L=S.layout;this.sync()},
''')
r("const [cw,ch]={cap1:","const [cw,ch]=k==='mod'?[66,40]:{cap1:")
r("left:(w-cw)/2-12+'px',top:'-10px'});","left:(w-cw)/2-12+'px',top:'-10px'});if(k==='mod'){c.style.backgroundImage='none';c.className='nine';T.className='tr sm'}")
r(".tr button{",".sm button{font-size:13px!important}.sm button[aria-pressed=true]{font-weight:700!important;letter-spacing:-.4px}.tr .nine::after{inset:0;border:22px solid transparent;border-image:var(--cap) 66 fill/22px}.tr button{")
r("this.e=[0,0,0,0];","this.e=[0,0,0,0];P.style.setProperty('--cap',I('cap4'));")
t=t.replace("col?225:0","300").replace("c.height=r?108:136","c.height=89").replace("c.width=r?160:50","c.width=50").replace("col=view!=='W'","col=true")
cut("let scale=1,view='P'","// ---- visual",'''let scale=1,view='P',zoom=100;const touch=matchMedia('(pointer:coarse)').matches;
function layout(){const W=$('desk').clientWidth,w=$('win');scale=Math.min(W/400,Math.max(1,Math.min(1.4,(innerHeight-90)/712)));w.style.transform='translateX('+(W-400*scale)/2+'px) scale('+scale+')';$('desk').style.height=712*scale+32+'px';UI.size();fit()}
new ResizeObserver(layout).observe($('nav'));
// ---- voti: salvati nell'artifact a ogni tocco, con copia locale
let V={},done=0,db=null,busy=false,again=false;const KEY='morso-palette-1';try{V=JSON.parse(localStorage.getItem(KEY))||{}}catch(e){}
const clean=v=>Object.fromEntries(core.palettes.map(p=>p[0]).filter(n=>v&&(v[n]===0||v[n]===1)).map(n=>[n,v[n]]));V=clean(V);let touched=false;
async function push(fin){try{localStorage.setItem(KEY,JSON.stringify(V))}catch(e){}if(!db)return false;if(busy){again=true;return true}busy=true;let ok=true;try{do{again=false;await db.doc('voti/palette').set({v:{...V},fatto:!!fin||done===2})}while(again)}catch(e){ok=false}busy=false;return ok}
const go=d=>set('pal',(get('pal')+d+core.palettes.length)%core.palettes.length);let tm=0;
function vote(x){touched=true;if(done===2)done=0;const i=get('pal'),n=core.palettes.length;V[core.palettes[i][0]]=x;UI.sync();push();clearTimeout(tm);tm=setTimeout(()=>{if(get('pal')!==i)return;for(let k=1;k<n;k++){const j=(i+k)%n;if(!(core.palettes[j][0] in V)){set('pal',j);return}}},320)}
async function finish(){if(done==='wait')return;done='wait';UI.sync();while(busy)await new Promise(r=>setTimeout(r,60));const ok=await push(true);done=ok?2:0;UI.sync();if(!ok){const s=Object.keys(V).filter(n=>V[n]).join(', ');$('msg').textContent='Non riesco a salvare da qui. Copia questo e mandamelo in chat: Sì a '+(s||'nessuna');$('msg').hidden=false;scrollTo(0,0)}}
(async()=>{try{db=window.claude?await claude.use('db'):null;if(!db)return;const s=await db.doc('voti/palette').get();if(s.exists&&!touched){const d=s.data();V=clean(d.v);if(d.fatto)done=2;const j=core.palettes.findIndex(p=>!(p[0] in V));if(j>0)set('pal',j);UI.sync()}else if(touched)push()}catch(e){}})();
''')
cut('function fit(){','const SR=44100',"function fit(){cv.style.width='400px';cv.style.height='300px';const k=Math.min(3,(devicePixelRatio||1)*scale,(touch?620:900)/300),X=Math.round(200*k)*2,Y=Math.round(150*k)*2;if(cv.width!==X||cv.height!==Y){cv.width=X;cv.height=Y;hold=20}}\n")
cut('cv.onclick=','if(innerWidth>1000)',"cv.onclick=()=>set('mod',(get('mod')+1)%10);\n")
r("if(innerWidth>1000)view='W';","S.layout=0;S.mir=0;Object.assign(S.p[0],{mod:3,mat:1,pal:0});{const j=core.palettes.findIndex(p=>!(p[0] in V));if(j>0)S.p[0].pal=j}")

(G/'voto.html').write_text(t);print(len(t))
