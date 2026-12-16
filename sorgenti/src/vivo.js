// Anteprime dal vivo della pagina iniziale: il motore di Morso mosso da un beat gia' analizzato (nessun suono).
(()=>{
const O=Uint8Array.from(atob(ONDA),c=>c.charCodeAt(0)),NF=O.length/37,K=['mod','src','pal','mat','int','flu','vel','zoom'],fermo=matchMedia('(prefers-reduced-motion:reduce)').matches;
const quadro=t=>{const f=t*30%NF,i=f|0,j=(i+1)%NF,u=f-i,v=n=>(O[i*37+n]*(1-u)+O[j*37+n]*u)/204,spec=new Float32Array(32);for(let n=0;n<32;n++)spec[n]=v(n);return{spec,b:[v(32),v(33),v(34),v(35)],hit:v(36)}};
window.vivo=(cv,p,g={})=>{
  if(fermo)return null;const gl=cv.getContext('webgl2',{antialias:false,alpha:false,powerPreference:'high-performance'});if(!gl)return null;
  let R;try{R=new Renderer(gl,SH,core)}catch(e){return null}
  const S={layout:0,bg:0,mir:0,g:{gain:.5,move:.5,glow:.3,light:.5,lens:0,...g},p:[Object.fromEntries(K.map((k,i)=>[k,p[i]]))]},D=new PanelDyn(2);
  const touch=matchMedia('(pointer:coarse)').matches,LV=[[1080,.6],[900,.55],[760,.5],[640,.45],[520,.43],[420,.43]];
  let lv=touch?2:1,vis=false,last=0,t=1.1,win=[],hold=20,n=0,dead=false,req=0;
  const fit=()=>{const w=cv.clientWidth,h=cv.clientHeight;if(!w||!h)return;const k=Math.min(Math.min(devicePixelRatio||1,2.5),LV[lv][0]/Math.min(w,h)),W=Math.round(w*k/2)*2,H=Math.round(h*k/2)*2;if(cv.width!==W||cv.height!==H){cv.width=W;cv.height=H;hold=12;win=[]}};
  const giro=now=>{req=0;if(!vis||document.hidden||dead)return;req=requestAnimationFrame(giro);const ms=now-last;last=now;if(ms>300)hold=10;
    if(!R.ready(S.p[0].mod))return;const dt=Math.min(.05,Math.max(0,ms/1000))||1/60;t+=dt;D.step(quadro(t),S.p[0],dt);
    try{R.render(S,[D],cv.width,cv.height,LV[lv][1],t)}catch(e){dead=true;cv.classList.remove('viva');return}
    if(++n===6)cv.classList.add('viva');if(hold-->0)return;win.push(ms);if(win.length<40)return;const a=win.reduce((x,y)=>x+y)/40;win=[];
    if(a>21){if(lv<LV.length-1){lv++;fit()}else if(a>70){dead=true;cv.classList.remove('viva')}}};
  const via=()=>{if(!req&&vis&&!dead){last=performance.now();req=requestAnimationFrame(giro)}};
  new ResizeObserver(fit).observe(cv);fit();new IntersectionObserver(e=>{vis=e[0].isIntersecting;via()}).observe(cv);document.addEventListener('visibilitychange',via);
  for(let k=0;k<70;k++)D.step(quadro(k/60),S.p[0],1/60);
  return{S,cambia(k,v){S.p[0][k]=v;hold=20}}};
const T=k=>MORSO.t(k),btn=(n,on,f)=>{const b=document.createElement('button');b.type='button';b.className='par';b.textContent=n;b.setAttribute('aria-pressed',on);b.onclick=()=>{[...b.parentNode.children].forEach(x=>x.setAttribute('aria-pressed',x===b));f()};return b};
const a=document.getElementById('vetro');if(a)vivo(a,[2,0,12,2,.72,.35,.42,innerWidth<960?.5:.56]);
const c=document.getElementById('palco');if(c){let v=null,fatto=false;const st={mod:7,pal:12},luci=[['Latte',12],['Puro',0],['Bianco',11],['Magma',5],['Ametista',9]];
  const applica=()=>{if(v){v.cambia('mod',st.mod);v.cambia('pal',st.pal)}};
  document.getElementById('forme').replaceChildren(...core.modules.map((m,i)=>btn(m[1],i===st.mod,()=>{st.mod=i;applica()})));
  document.getElementById('luci').replaceChildren(...luci.map(([n,i])=>btn(n,i===st.pal,()=>{st.pal=i;applica()})));
  new IntersectionObserver((e,o)=>{if(e[0].isIntersecting&&!fatto){fatto=true;o.disconnect();v=vivo(c,[st.mod,0,st.pal,2,.85,.35,.5,.5]);applica();if(!v)document.getElementById('spento').hidden=false}},{rootMargin:'300px'}).observe(c)}
})();
