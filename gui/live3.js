// ---- risoluzione: sempre i pixel reali dello schermo. q = quanti punti si calcolano per pixel: sale finche' il dispositivo regge
let q=.5,win=[],hold=40,ceil=1.4,ceilAt=0,wait=12e3,floorT=0,was=null,best=99,frozen=false;
function fit(){const f=core.formats[S.fmt],a=f[1]/f[2],row=view==='W',W=row?880:400,H=row?796:225,w=Math.min(W,H*a),h=w/a;cv.style.width=w+'px';cv.style.height=h+'px';if(frozen)return;const k=Math.min((devicePixelRatio||1)*scale,4096/Math.max(w,h)),X=Math.max(64,Math.round(w*k/2)*2),Y=Math.max(64,Math.round(h*k/2)*2);if(cv.width!==X||cv.height!==Y){cv.width=X;cv.height=Y;hold=20;win.length=0}}
const period=()=>[1e3/30,1e3/60,0][S.fps];
function adapt(e,now){if(hold>0){hold--;return}win.push(e);if(win.length<30)return;const a=win.reduce((x,y)=>x+y)/30;win.length=0;best=Math.min(best,a);
  const T=Math.max(S.fps===2&&best<10?8.4:16.7,period(),floorT);
  // se calcolare meno punti non velocizza, il limite e' il dispositivo (per esempio risparmio energetico a 30): si torna su
  if(was&&a>was.a*.93){if(++was.n>1){floorT=Math.min(a*1.02,50);q=was.q;ceil=1.4;was=null;hold=10;return}}else if(was)was=null;
  if(a>T*1.17&&q>.4){was??={a,q,n:0};ceil=Math.max(.4,q-.1);ceilAt=now;q=Math.max(.4,+(q-(a>T*1.6?.2:.1)).toFixed(2));hold=12}
  else if(a<T*1.06){if(now-ceilAt>wait&&ceil<1.4){ceil=Math.min(1.4,ceil+.1);ceilAt=now;wait=Math.min(12e4,wait*2)}if(q<ceil){q=Math.min(ceil,+(q+.1).toFixed(2));hold=8}}}
// ---- un fotogramma vero in HD o 4K, da guardare anche pixel per pixel
async function still4(){if(frozen||!R)return;const f=core.formats[S.fmt],m=S.res?2:1,W=f[1]*m,H=f[2]*m,big=$('big'),vw=$('vw'),lab=big.querySelector('b');frozen=true;big.hidden=false;vw.className='';vw.replaceChildren();const mode=p=>{vw.className=p?'px':'';const i=vw.firstChild;if(i)i.style.width=p?W/(devicePixelRatio||1)+'px':'';press($('bP'),p);press($('bI'),!p);if(p&&i)vw.scrollTo((vw.scrollWidth-vw.clientWidth)/2,(vw.scrollHeight-vw.clientHeight)/2)};let stopIt=false;
  $('bI').onclick=()=>mode(false);$('bP').onclick=()=>mode(true);$('bX').onclick=()=>{stopIt=true;big.hidden=true;const i=vw.firstChild;if(i)URL.revokeObjectURL(i.src);vw.replaceChildren()};press($('bP'),false);press($('bI'),true);
  try{const b=await R.still(S,D,W,H,window.__n||8,performance.now()/1000,async p=>{if(stopIt)throw Error('stop');lab.textContent='Calcolo '+Math.round(p*100)+'%';await new Promise(r=>requestAnimationFrame(r))});const i=new Image();i.alt='Fotogramma '+W+' per '+H;i.src=URL.createObjectURL(b);await i.decode().catch(()=>{});if(!stopIt){vw.append(i);lab.textContent=W+' × '+H}}
  catch(e){if(!stopIt)lab.textContent='Questo dispositivo non ha abbastanza memoria grafica. Prova in HD.'}
  frozen=false;hold=40;win.length=0;fit()}
