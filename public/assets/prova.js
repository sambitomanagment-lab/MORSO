// Pagina di prova: carica un brano, scegli la materia, registra una clip.
(()=>{
const $=i=>document.getElementById(i),T=k=>MORSO.t(k),CF=window.MORSO_CONFIG||{},SEC=Math.min(10,CF.secondiProva||10),LIBERE=[6,4,9,2,3],FORMATI=[3,1],KEYS=['mod','src','pal','mat','int','flu','vel','zoom'];
const S={drift:0,layout:0,fmt:matchMedia('(min-width:960px)').matches?3:1,bg:0,mir:0,p:[],g:{}};let sel=0;const segna=n=>document.dispatchEvent(new CustomEvent('morso',{detail:n}));
function preset(i){const q=core.presets[i];S.layout=q.layout;S.mir=q.mir;core.global.forEach((g,k)=>S.g[g[0]]=q.g[k]);S.p=[0,1,2,3].map(k=>{const a=q.p[k]||[...core.defaults[k],...core.panel.map(x=>x[2])];return Object.fromEntries(KEYS.map((n,j)=>[n,a[j]]))});sel=0;S.pre=i}
// nella prova entrano solo le scene fatte con le forme libere
const pp=(m,s,c,t)=>[m,s,c,t,.85,.35,.5,.5];core.defaults=[[2,0,12,2],[9,1,12,0],[6,2,12,2],[3,3,12,3]];
core.presets=[{name:'Latte',layout:0,mir:0,p:[pp(2,0,12,2)],g:[.5,.5,.3,.5,0]},...core.presets.filter(q=>q.p.every(a=>LIBERE.includes(a[0]))),{name:'Duo',layout:1,mir:0,p:[pp(6,1,0,0),pp(9,0,0,0)],g:[.5,.5,.35,.5,.1]},{name:'Quattro',layout:3,mir:0,p:[pp(6,1,12,2),pp(3,0,6,0),pp(9,0,0,0),pp(2,2,9,3)],g:[.5,.5,.35,.5,.1]}];preset(0);
const chiuso=b=>{b.classList.add('chiuso');b.setAttribute('aria-label',b.textContent+'. '+T('t.locked'));b.removeAttribute('aria-pressed');b.insertAdjacentHTML('beforeend','<svg viewBox="0 0 12 14" width="12" height="14" aria-hidden="true"><path d="M1 6h10v8H1zM3 6V4a3 3 0 0 1 6 0v2" fill="none" stroke="currentColor" stroke-width="1.8"/></svg>');b.onclick=()=>{const a=document.createElement('a'),C=CF.acquisto;a.className='b';a.textContent=T('cta.buy');a.href=C||'#prezzo';if(!C)a.onclick=e=>{e.preventDefault();$('acquisto').showModal()};say('',7000);$('msg').replaceChildren(T('t.locked'),a)};return b};
const btn=(c,t,on,f)=>{const b=document.createElement('button');b.type='button';b.className=c;b.textContent=t;b.setAttribute('aria-pressed',on);b.onclick=f;return b},fill=(id,x)=>$(id).replaceChildren(...x);let meters=[];
function slider(o,k,name){const l=document.createElement('label');l.className='cur';l.innerHTML='<span></span><b></b><input type="range" min="0" max="100">';l.firstChild.textContent=name;const r=l.lastChild,u=()=>{l.children[1].textContent=Math.round(o[k]*100);r.style.setProperty('--v',o[k]*100+'%')};r.value=o[k]*100;r.oninput=()=>{o[k]=r.value/100;u()};u();return l}
const thumbs=core.modules.map(()=>{const c=document.createElement('canvas');c.width=c.height=136;return c});let todo=[],tkey='';
function ui(){
  const P=S.p[sel],set=(k,v)=>()=>{P[k]=v;S.pre=-1;ui()},L=k=>T('c.'+k);
  fill('pre',core.presets.map((q,i)=>btn('par',q.name,S.pre===i,()=>{preset(i);ui()})));
  fill('lay',L('layouts').map((n,i)=>btn('par',n,S.layout===i,()=>{S.layout=i;S.pre=-1;sel=Math.min(sel,i);ui()})));
  $('tabs').hidden=!S.layout;fill('tabs',Array.from({length:S.layout+1},(_,i)=>btn('par',T('t.panel')+' '+(i+1),sel===i,()=>{sel=i;ui()})));
  fill('mods',[...LIBERE,...core.modules.keys()].filter((v,i,a)=>a.indexOf(v)===i).map(i=>{const b=btn('forma','',P.mod===i,set('mod',i));b.append(thumbs[i],core.modules[i][1]);return LIBERE.includes(i)?b:chiuso(b)}));
  fill('mats',L('materials').map((m,i)=>btn('par',m,P.mat===i,set('mat',i))));
  fill('srcs',L('sources').map((m,i)=>btn('par',m,P.src===i,set('src',i))));
  fill('pals',core.palettes.map((m,i)=>{const b=btn('luce','',P.pal===i,set('pal',i));b.setAttribute('aria-label',m[0]);b.title=m[0];b.style.background=`linear-gradient(160deg,${m[1]} 0 22%,${m[2]} 22% 48%,${m[3]} 48% 84%,${m[4]} 84%)`;return b}));$('lnome').textContent=core.palettes[P.pal][0];
  fill('psl',core.panel.map((x,i)=>slider(P,x[0],L('panel')[i])));fill('gsl',core.global.map((x,i)=>slider(S.g,x[0],L('global')[i])));
  fill('fmt',[3,1,0,2].map(i=>{const b=btn('par',core.formats[i][0],S.fmt===i,()=>{if(mr)return;S.fmt=i;fitStage();ui()});return FORMATI.includes(i)?b:chiuso(b)}));
  $('dri').parentNode.hidden=!S.layout;fill('dri',L('drift').map((f,i)=>btn('par',f,S.drift===i,()=>{S.drift=i;ui()})));fill('mir',L('mirrors').map((f,i)=>btn('par',f,S.mir===i,()=>{S.mir=i;ui()})));fill('bgs',L('backgrounds').map((f,i)=>btn('par',f,S.bg===i,()=>{S.bg=i;ui()})));
  const tk=P.pal+'/'+P.mat;if(tk!==tkey){tkey=tk;todo=[...core.modules.keys()]}
  $('play').textContent=T(playing?'t.pause':'t.play');$('rec').lastChild.textContent=mr?T('t.stop'):T('t.rec');if(!touched)$('ora').textContent=T('t.hint');else if(!mio)$('ora').textContent=T('t.demo');
}
const cv=$('cv'),gl=cv.getContext('webgl2',{antialias:false,alpha:false,powerPreference:'high-performance'});let mt,R=null,rects=[];
const say=(t,ms=5000)=>{$('msg').replaceChildren(t);$('msg').hidden=false;clearTimeout(mt);if(ms)mt=setTimeout(()=>$('msg').hidden=true,ms)};
const LV=[[1080,.75],[1080,.6],[900,.55],[810,.5],[720,.48],[640,.45],[540,.43],[440,.43]],touch=matchMedia('(pointer:coarse)').matches,LV0=touch?4:1;let lv=LV0,bad=-1,cap=0,win=[],good=0,hold=20,lastMd=0,flat=0,recOn=false;
let ctx=null,src=null,out=null,playing=false,t0=0,off=0,buf=null,touched=false,mio=false,nome='',free=performance.now()/1000-3,mr=null,fineT=0;
if(gl)try{R=new Renderer(gl,SH,core);const posa=R.pose.bind(R);R.pose=(S,d,r,i,t,one,Q)=>S.drift?posa(S,d,r,i,t,one,Q):Q.push(0,0,0,0)}catch(e){}
function fitStage(){if(recOn)return;const f=core.formats[S.fmt],a=f[1]/f[2],W=$('palco').clientWidth,H=$('palco').clientHeight,w=Math.min(W,H*a),h=w/a;cv.style.width=w+'px';cv.style.height=h+'px';const k=Math.min(Math.min(devicePixelRatio||1,3),LV[lv][0]/Math.min(w,h)),W2=Math.round(w*k/2)*2,H2=Math.round(h*k/2)*2;if(cv.width!==W2||cv.height!==H2){cv.width=W2;cv.height=H2}hold=20;win.length=0}
new ResizeObserver(fitStage).observe($('palco'));
const SR=44100,[dl,dr]=demoTrack(SR);let L=dl,Rr=dr,sr=SR,A=new Analyzer(SR);const D=[0,1,2,3].map(i=>new PanelDyn(i)),x=new Float32Array(FN);
let za=0,zl=10;const pos=()=>za+(((playing?ctx.currentTime-t0+off-(ctx.outputLatency||0):ctx?off:performance.now()/1000-free)%zl)+zl)%zl;
function audio(){if(!ctx){ctx=new(window.AudioContext||window.webkitAudioContext)();out=ctx.createGain();out.connect(ctx.destination)}ctx.resume().catch(()=>{})}
function start(){audio();if(!buf){buf=ctx.createBuffer(2,L.length,sr);buf.copyToChannel(L,0);buf.copyToChannel(Rr,1)}src=ctx.createBufferSource();src.buffer=buf;src.loop=true;src.loopStart=za;src.loopEnd=za+zl;src.connect(out);src.start(0,za+off);t0=ctx.currentTime;playing=true;touched=true;segna('suona');if(mio)$('ora').textContent=nome;ui()}
function stop(){off=pos()-za;try{src.stop()}catch(e){}playing=false;ui()}
$('play').onclick=()=>playing?stop():start();
async function apri(f){if(!f)return;say(T('t.opening')+' '+f.name,0);try{audio();const data=await new Promise((ok,no)=>{const r=new FileReader();r.onload=()=>ok(r.result);r.onerror=()=>no(r.error);r.readAsArrayBuffer(f)}),b=await new Promise((ok,no)=>{const q=ctx.decodeAudioData(data,ok,no);q&&q.catch&&q.catch(no)});
    if(playing)stop();buf=b;L=b.getChannelData(0);Rr=b.getChannelData(b.numberOfChannels>1?1:0);sr=b.sampleRate;A=new Analyzer(sr);off=0;mio=true;nome=f.name;onda();start();$('msg').hidden=true}catch(e){say(T('t.badfile'),9000)}}
$('file').onchange=async e=>{await apri(e.target.files[0]);e.target.value=''};$('palco').ondragover=e=>e.preventDefault();$('palco').ondrop=e=>{e.preventDefault();apri(e.dataTransfer.files[0])};
// clip breve, 720p
$('rec').onclick=()=>{if(mr){mr.stop();return}const DUR=Math.min(SEC,zl);if(!R||!window.MediaRecorder||!cv.captureStream){say(T('t.norec'),8000);return}
  const f=core.formats[S.fmt],k=1080/Math.min(f[1],f[2]);recOn=true;due=0;cv.width=Math.round(f[1]*k/2)*2;cv.height=Math.round(f[2]*k/2)*2;audio();const dst=ctx.createMediaStreamDestination();out.connect(dst);if(playing)stop();off=0;
  const type=['video/mp4;codecs=avc1.42E01F,mp4a.40.2','video/mp4','video/webm;codecs=vp9,opus','video/webm'].find(t=>MediaRecorder.isTypeSupported(t)),ch=[],giu=()=>{try{out.disconnect(dst)}catch(e){}mr=null;recOn=false;clearInterval(fineT);$('rec').classList.remove('on');$('rec').setAttribute('aria-pressed',false);$('tempo').hidden=true;fitStage();ui()};
  try{mr=new MediaRecorder(new MediaStream([...cv.captureStream(30).getVideoTracks(),...dst.stream.getAudioTracks()]),{mimeType:type,videoBitsPerSecond:14e6});
    mr.ondataavailable=e=>e.data.size&&ch.push(e.data);mr.onstop=()=>{giu();const blob=new Blob(ch,{type:type.split(';')[0]}),a=document.createElement('a');a.className='b';a.href=URL.createObjectURL(blob);a.download='morso.'+(type.includes('mp4')?'mp4':'webm');a.textContent=T('t.save')+' ('+(blob.size/1e6).toFixed(1)+' MB)';a.onclick=()=>setTimeout(()=>say(T('t.saved')),600);say('',0);$('msg').replaceChildren(T('t.ready'),a);segna('pronto')};mr.start(500);start()}catch(e){giu();say(T('t.norec'),8000);return}
  segna('registra');$('rec').classList.add('on');$('rec').setAttribute('aria-pressed',true);$('msg').hidden=true;const z=performance.now();$('tempo').hidden=false;const u=()=>{const s=(performance.now()-z)/1000;$('tempo').textContent=Math.min(DUR,s).toFixed(0)+' / '+Math.round(DUR)+' s';if(s>=DUR&&mr)mr.stop()};u();fineT=setInterval(u,100);ui()};
cv.onclick=e=>{const r=cv.getBoundingClientRect(),ms=Math.min(r.width,r.height),X=(2*(e.clientX-r.left)-r.width)/ms,Y=-(2*(e.clientY-r.top)-r.height)/ms,i=rects.findIndex(a=>Math.abs(X-a[0])<a[2]&&Math.abs(Y-a[1])<a[3]);if(i>=0&&i!==sel){sel=i;ui()}};
function thumb(i){const P=S.p[sel],p={mod:i,src:0,pal:P.pal,mat:P.mat,int:.75,flu:.3,vel:.5,zoom:.53},d=new PanelDyn(i),a=new Analyzer(SR),b=new Float32Array(FN);for(let k=0;k<26;k++){const e=Math.round((1.2+k/30)*SR);for(let n=0;n<FN;n++)b[n]=(dl[e-FN+n]+dr[e-FN+n])/2;a.process(b,1/30,.5);d.step(a,p,1/30)}
  R.taa=false;R.slot=4;R.render({layout:0,bg:0,mir:0,p:[p],g:{move:.3,glow:.35,light:.5,lens:0}},[d],136,136,1.3,1);R.slot=0;R.taa=true;R.forget(d);thumbs[i].getContext('2d').drawImage(cv,0,cv.height-136,136,136,0,0,136,136)}
function pace(ms){if(hold>0){hold--;return}win.push(ms);if(win.length<30)return;const md=[...win].sort((a,b)=>a-b)[15],av=win.reduce((a,b)=>a+b)/30;win.length=0;if(recOn)return;const lim=cap?36:20;
  if(av>lim&&lv<LV.length-1){if(lastMd&&md>lastMd*.94&&Math.abs(md-33.3)<2.5)flat++;else flat=0;lastMd=md;bad=Math.max(bad,lv);if(flat>=2){cap=1;lv=Math.max(LV0,lv-2);bad=lv-1}else lv=Math.min(LV.length-1,lv+(av>45?2:1));good=0;fitStage()}
  else if(av<=lim){lastMd=0;if(++good>=10&&lv-1>bad&&lv>(touch?2:0)){lv--;good=0;fitStage()}}}
let due=0,last=performance.now(),fc=0,sdt=1/60;const still=matchMedia('(prefers-reduced-motion:reduce)').matches;
function frame(now){requestAnimationFrame(frame);if(!R||document.hidden)return;if(recOn){if(now<due-4)return;due=Math.max(due+1000/30,now)}const el=Math.max(0,now-last);last=now;if(el>400)hold=10;else pace(el);if(!S.p.slice(0,S.layout+1).every(p=>R.ready(p.mod)))return;
  sdt+=(clamp(el/1000,0,.05)-sdt)*.25;const dt=sdt;if(still&&!playing&&fc>30&&!todo.length)return;
  const idle=ctx&&!playing,p=Math.round(pos()*sr),n=L.length;for(let i=0;i<FN;i++){const k=(p-FN+i+n)%n;x[i]=idle?0:(L[k]+Rr[k])*.5}A.process(x,dt,S.g.gain);for(let i=0;i<4;i++)D[i].step(A,S.p[i],dt);
  if(++fc%5===0&&todo.length&&!recOn&&cv.width>=136){const i=todo.find(i=>R.ready(i));if(i!==undefined){thumb(i);todo.splice(todo.indexOf(i),1);hold=Math.max(hold,4)}}
  rects=R.render(S,D,cv.width,cv.height,recOn?(lv>4?.43:.55):LV[lv][1],now/1000)}
// ---- scelta del pezzo: sopra il dettaglio da trascinare, sotto il brano intero
const oz=$('onda'),og=$('giro'),FR=50;let E=new Float32Array(1),dur=1;
function onda(){const n=L.length,q=Math.max(1,Math.floor(sr/FR)),N=Math.ceil(n/q);dur=n/sr;E=new Float32Array(N);let mx=.001;for(let i=0;i<N;i++){let m=0;for(let k=i*q,e=Math.min(n,k+q);k<e;k+=3)m=Math.max(m,Math.abs(L[k]+Rr[k])/2);E[i]=m;mx=Math.max(mx,m)}for(let i=0;i<N;i++)E[i]/=mx;
  zl=Math.min(SEC,dur);const w=Math.max(1,Math.round(zl*FR)),r=Math.round(sr*.02);let best=-1,at=0;const P2=new Float64Array(N+1);for(let i=0;i<N;i++){let s=0,c=0;for(let k=i*q,e=Math.min(n,k+q);k<e;k+=7){const v=(L[k]+Rr[k])/2;s+=v*v;c++}P2[i+1]=P2[i]+(c?s/c:0)}for(let i=0;i+w<=N;i++){const v=P2[i+w]-P2[i];if(v>best*1.002){best=v;at=i}}
  za=Math.min(at/FR,Math.max(0,dur-zl));$('durata').max=Math.max(3,Math.floor(zl));$('durata').min=Math.min(3,$('durata').max);$('durata').value=zl;taglio()}
const tempo=s=>Math.floor(s/60)+':'+String(Math.floor(s%60)).padStart(2,'0');
function righe(c,a,l,sel){const r=devicePixelRatio||1,W=Math.round(c.clientWidth*r),H=Math.round(c.clientHeight*r);if(!W)return;if(c.width!==W||c.height!==H){c.width=W;c.height=H}const x=c.getContext('2d');x.clearRect(0,0,W,H);const bw=Math.max(2,Math.round(2*r)),st=bw+Math.round(r*1.5);
  for(let p=0;p<W;p+=st){const i0=Math.floor((a+l*p/W)*FR),i1=Math.max(i0+1,Math.floor((a+l*(p+st)/W)*FR));let m=0;for(let i=i0;i<i1;i++)m=Math.max(m,E[i]||0);const h=Math.max(r*2,m*H*.94),t=a+l*p/W;x.fillStyle=!sel||(t>=za&&t<za+zl)?'#dcd9d4':'#5b544b';x.fillRect(p,(H-h)/2,bw,h)}
  if(sel){x.strokeStyle='#fff';x.lineWidth=2*r;const X=za/dur*W,w=Math.max(8*r,zl/dur*W);x.strokeRect(Math.min(X+r,W-w-r),r,w-2*r,H-2*r)}}
function taglio(){za=clamp(za,0,Math.max(0,dur-zl));righe(oz,za,zl,false);righe(og,0,dur,true);$('zona').textContent=tempo(za)+' – '+tempo(za+zl);$('dval').textContent=Math.round(zl)+' s';$('durata').style.setProperty('--v',(($('durata').value-$('durata').min)/Math.max(1,$('durata').max-$('durata').min)*100)+'%');oz.setAttribute('aria-valuenow',Math.round(za));oz.setAttribute('aria-valuemax',Math.round(dur-zl));oz.setAttribute('aria-valuetext',$('zona').textContent)}
const riparti=()=>{off=0;if(playing){try{src.stop()}catch(e){}start()}else free=performance.now()/1000};
const tira=(c,f)=>{c.onpointerdown=e=>{if(mr)return;c.setPointerCapture(e.pointerId);const x0=e.clientX,z0=za;f(e,0,z0,true);c.onpointermove=m=>f(m,m.clientX-x0,z0,false);c.onpointerup=c.onpointercancel=()=>{c.onpointermove=c.onpointerup=c.onpointercancel=null;riparti();segna('taglio')}}};
tira(oz,(e,dx,z0)=>{za=z0-dx/oz.clientWidth*zl;taglio()});tira(og,e=>{const b=og.getBoundingClientRect();za=(e.clientX-b.left)/b.width*dur-zl/2;taglio()});
oz.onkeydown=e=>{const d={ArrowLeft:-.5,ArrowRight:.5,PageDown:-5,PageUp:5}[e.key];if(d&&!mr){e.preventDefault();za+=d;taglio();riparti();segna('taglio')}};
$('durata').oninput=e=>{if(mr)return;zl=Math.min(+e.target.value,dur);taglio()};$('durata').onchange=riparti;new ResizeObserver(taglio).observe(oz);onda();
MORSO.quando(ui);ui();fitStage();if(!R)say(T('t.nogl'),0);else core.modules.forEach((_,i)=>R.ready(i));requestAnimationFrame(frame);
})();
