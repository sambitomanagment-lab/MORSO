// =================== il pannello: lastra opaca ferma, luci morbide dietro, comandi resi in 3D
// colori in OKLCH: la lastra prende la tinta della palette ma resta scura e leggibile
const ok=c=>{const [r,g,b]=lin(hex(c)),l=Math.cbrt(.4122*r+.5363*g+.0515*b),m=Math.cbrt(.2119*r+.6807*g+.1074*b),s=Math.cbrt(.0883*r+.2817*g+.6300*b),A=1.978*l-2.4286*m+.4506*s,B=.0259*l+.7828*m-.8087*s;return[.2105*l+.7936*m-.0041*s,Math.hypot(A,B),Math.atan2(B,A)]};
const unok=(L,C,h)=>{const A=C*Math.cos(h),B=C*Math.sin(h),l=(L+.3963*A+.2158*B)**3,m=(L-.1056*A-.0639*B)**3,s=(L-.0895*A-1.2915*B)**3;return[4.0767*l-3.3077*m+.231*s,-1.2685*l+2.6098*m-.3413*s,-.0042*l-.7034*m+1.7076*s].map(v=>255*clamp(v)**(1/2.2))};
const NEU=p=>ok(p[3])[1]<.045,CH=p=>ok(p[1])[0]>.45;
const I=n=>'url('+P3[n]+')',rgb=(c,a)=>`rgba(${c.map(v=>v|0)},${a})`;
const UI={
 build(P){this.P=P;this.g=$('glow').getContext('2d');this.e=[0,0,0,0];
  // grana della lastra: rilievo finissimo illuminato dall'alto, calcolato una volta sola
  const n=512,c=el('canvas');c.width=c.height=n;const x=c.getContext('2d'),d=x.createImageData(n,n);let s=7;const h=Float32Array.from({length:n*n},()=>(s=s*16807%2147483647)/2147483647),at=(i,j)=>h[((j+n)%n)*n+(i+n)%n];
  for(let j=0;j<n;j++)for(let i=0;i<n;i++){const v=at(i,j)-at(i,j-1),k=4*(j*n+i);d.data[k]=d.data[k+1]=d.data[k+2]=v>0?255:0;d.data[k+3]=Math.min(255,Math.abs(v)*(v>0?15:34))}
  x.putImageData(d,0,0);$('grain').style.backgroundImage='url('+c.toDataURL()+')';this.draw()},
 put(e,x,y,w,h,P=this.P){e.style.left=x+'px';e.style.top=y+'px';if(w){e.style.width=w+'px';e.style.height=h+'px'}P.append(e);return e},
 hr(y){this.put(el('hr'),24,y)},
 lab(y,t,f){const e=this.put(el('h4','',t),24,y);if(f){const b=el('b');e.append(b);this.s.push(()=>b.textContent=f())}},
 img(P,n,c=''){const e=el('i',c);e.style.backgroundImage=I(n);P.append(e);return e},
 lit(P,n,k){const e=el('i','lit');e.style.webkitMask=e.style.mask=I(n)+' 0 0/100% 100%';P.append(e);this.li.push([e,k]);return e},
 val(k){return k==='_f'?face:k==='_p'?sel:get(k)},
 row(k,y,cols,cap,names=NM[k],x=24,W=352){const [cw,ch]={cap1:[44,28],cap2:[174,40],cap3:[114,40],cap4:[84,40]}[cap],w=W/cols,h=ch+4,T=this.put(el('div','tr'),x,y,W,h*Math.ceil(names.length/cols));
  const c=this.img(T,cap);Object.assign(c.style,{width:cw+24+'px',height:ch+24+'px',left:(w-cw)/2-12+'px',top:'-10px'});const at=i=>`translate(${w*(i%cols)}px,${h*(i/cols|0)}px)`;
  if(this.was[k]!=null){c.style.transform=at(this.was[k]);c.offsetWidth}
  this.s.push(()=>{const i=this.was[k]=this.val(k);c.hidden=i<0;c.style.transform=at(Math.max(i,0))});
  names.forEach((n,i)=>{const b=this.put(el('button','',n),w*(i%cols),h*(i/cols|0),w,h,T);b.onclick=()=>{if(k==='_f'){face=i;this.draw()}else if(k==='_p'){sel=i;accent();this.sync()}else set(k,i)};this.s.push(()=>press(b,i===this.val(k)))})},
 balls(k,pre,y,n,r,cols=n,hh=Math.max(22,r+3)){const dx=352/cols;for(let i=0;i<n;i++){const b=this.put(el('button','s'),24+dx*(i%cols),y-hh+2*hh*(i/cols|0),dx,2*hh);b.setAttribute('aria-label',NM[k][i]);const cx=dx/2,cy=hh,box=(e,s)=>Object.assign(e.style,{inset:'auto',left:cx-s/2+'px',top:cy-s/2+'px',width:s+'px',height:s+'px'});
   box(this.img(b,'sock'),(r+2)*2*84/70);box(this.img(b,pre+i,'b'),r*2-1);box(this.img(b,'halo','ha'),(r+2.5)*2*90/70);b.onclick=()=>set(k,i);this.s.push(()=>press(b,get(k)===i))}},
 knob(k,x,y){const d=this.put(el('div','k'),x-44,y-44),N='http://www.w3.org/2000/svg',g=document.createElementNS(N,'svg'),dots=[];g.setAttribute('viewBox','-46 -46 92 92');for(let i=0;i<=24;i++){const a=(135+i*11.25)*Math.PI/180,c=document.createElementNS(N,'circle');c.setAttribute('cx',38.5*Math.cos(a));c.setAttribute('cy',38.5*Math.sin(a));c.setAttribute('r',1.4);g.append(c);dots.push(c)}d.append(g);
  this.img(d,'knob');this.lit(d,'knob_l',.75);const p=el('i','p'),sp=el('span','',PN[k]);d.append(p,sp);drag(d,k,'y',170);let on=0;
  this.s.push(()=>{const v=get(k);d.setAttribute('aria-valuenow',Math.round(v*100));p.style.transform=`rotate(${v*270-135}deg)`;dots.forEach((c,i)=>c.setAttribute('class',i<=v*24+.01?'on':''));sp.textContent=on?Math.round(v*100):PN[k]});
  const f=v=>()=>{on=v;sp.textContent=on?Math.round(get(k)*100):PN[k]};d.addEventListener('pointerdown',f(1));d.addEventListener('pointerup',f(0));d.addEventListener('pointercancel',f(0))},
 bt(txt,x,y,w,h,f){const b=this.put(el('button','bt'),x,y,w,h),i=el('i');i.style.borderImage=I('cap4')+' 66 fill / 22px';b.append(i,el('span','',txt));b.onclick=f;return b},
 draw(){this.was??={};this.P.replaceChildren();this.s=[];this.li=[];this.pv=this.rb=null;this.row('_f',18,3,'cap3',FACES);
  if(face===0){const X=200,Y=S.layout?222:230,t=this.put(el('i','trk'),X-120,Y-120,240,240),r=this.put(el('div','dial'),X-118,Y-118);this.pv=el('canvas');this.pv.width=this.pv.height=touch?400:340;r.append(this.pv,el('i','gl'));const im=this.img(r,'ring'),l=this.lit(r,'ring_l',.8);im.style.inset=l.style.inset='0';
   const bd=this.img(this.P,'bead');Object.assign(bd.style,{left:X-16+'px',top:Y-16+'px',width:'32px',height:'32px'});this.bd=bd;const pos=a=>bd.style.transform=`rotate(${a}deg) translateY(-119px) rotate(${-a}deg)`;this.ba??=get('mod')*36;this.bp=pos;pos(this.ba);
   NM.mod.forEach((n,i)=>{const a=(i*36-90)*Math.PI/180,c=Math.cos(a),b=this.put(el('button','n',n),X+c*(Math.abs(c)<.7?172:159),Y+Math.sin(a)*141);b.onclick=()=>set('mod',i);this.s.push(()=>press(b,get('mod')===i))});
   let st=null;const an=e=>{const b=r.getBoundingClientRect();return Math.atan2(e.clientY-b.top-b.height/2,e.clientX-b.left-b.width/2)*180/Math.PI},go=d=>set('mod',(get('mod')+d+10)%10);r.onpointerdown=e=>{st=an(e);r.setPointerCapture(e.pointerId)};r.onpointermove=e=>{if(st===null)return;let d=an(e)-st;if(d>180)d-=360;if(d<-180)d+=360;if(Math.abs(d)>24){go(Math.sign(d));st=an(e)}};r.onpointerup=r.onpointercancel=()=>st=null;
   r.tabIndex=0;r.setAttribute('role','slider');r.setAttribute('aria-label','Forma');r.onkeydown=e=>{const d={ArrowRight:1,ArrowUp:1,ArrowLeft:-1,ArrowDown:-1}[e.key];if(d){e.preventDefault();go(d)}};
   const m=S.layout>0,Z=m?[424,434,475,508,544,600,612,668,735]:[398,412,456,494,532,592,608,668,740];if(m)this.row('_p',382,S.layout+1,'cap1',['1','2','3','4'].slice(0,S.layout+1),200-26*(S.layout+1),52*(S.layout+1));
   this.hr(Z[0]);this.lab(Z[1],'Materiale',()=>NM.mat[get('mat')]);this.balls('mat','m',Z[2],6,21);this.lab(Z[3],'Luce',()=>NM.pal[get('pal')]);this.balls('pal','c',Z[4],18,13,9,18);this.hr(Z[5]);this.row('src',Z[6],4,'cap4');this.hr(Z[7]);PK.forEach((k,i)=>this.knob(k,68+i*88,Z[8]))}
  if(face===1){this.row('pre',84,2,'cap2');this.hr(322);this.lab(338,'Pannelli');this.row('layout',360,4,'cap4');this.lab(414,'Specchio');this.row('mir',436,3,'cap3');this.lab(490,'Dietro ai pannelli');this.row('bg',512,4,'cap4');this.hr(574);GK.forEach((k,i)=>this.knob(k,[82,200,318,141,259][i],i<3?634:756))}
  if(face===2){this.lab(88,'Formato');this.row('fmt',112,4,'cap4');this.lab(180,'Risoluzione del video');this.row('res',204,2,'cap2');this.lab(272,'Fotogrammi al secondo');this.row('fps',296,3,'cap3');this.lab(364,'Render');this.row('rq',388,2,'cap2');this.hr(452);const gb=this.bt('',24,472,352,48,still4);this.s.push(()=>gb.lastChild.textContent='Guarda un fotogramma in '+NM.res[S.res]);
   const b=this.put(el('button','rec'),104,574,192,192);this.rb=el('i','bg');b.append(this.rb);this.img(b,'rec');this.lit(b,'rec_l',.6);const s=el('span');b.append(s);b.onclick=()=>{rec=!rec;this.sync()};this.s.push(()=>s.textContent=rec?'Stop':'Rec')}
  this.L=S.layout;this.sync()},
 sync(){if(this.L!==S.layout)return this.draw();const p=core.palettes[get('pal')],o=ok(p[3]);this.P.style.setProperty('--c',rgb(unok(.56,NEU(p)?Math.min(o[1],.02):Math.max(o[1],.14),o[2]),1));this.s.forEach(f=>f())},
 size(){const c=$('glow'),r=view==='W';c.width=r?160:50;c.height=r?108:136},
 tick(dt,t){const ez=k=>1-Math.exp(-dt*k),b=D[sel].b,E=this.e;for(let i=0;i<4;i++)E[i]+=(clamp(b[i])-E[i])*ez(b[i]>E[i]?16:3.2);
  if(this.pv&&R){const r=rects[sel]||[0,0,1,1],ms=Math.min(cv.width,cv.height),s=Math.min(r[2],r[3])*ms*.96,w=this.pv.width;this.pv.getContext('2d').drawImage(cv,cv.width/2+r[0]*ms/2-s/2,cv.height/2-r[1]*ms/2-s/2,s,s,0,0,w,w)}
  if(this.pv){let d=(get('mod')*36-this.ba)%360;if(d>180)d-=360;if(d<-180)d+=360;if(Math.abs(d)>.05){this.ba+=d*ez(11);this.bp(this.ba)}}
  // lastra e luci: tinta scelta dalla palette, passaggio graduale quando cambia
  const p=core.palettes[get('pal')],neu=NEU(p),a=ok(p[2]),c=ok(p[3]),w=CH(p),bg=ok(p[1]);
  const tg=[w?unok(.37,Math.min(Math.max(bg[1],.014),.13),bg[2]):unok(.235,Math.min(a[1],neu?.022:.062),a[2]),unok(neu?.7:.6,Math.min(c[1],.19),c[2]),unok(neu?.6:.52,Math.min(a[1],.2),a[2])];this.c??=tg.map(v=>[...v]);this.c.forEach((v,i)=>v.forEach((_,j)=>v[j]+=(tg[i][j]-v[j])*ez(5)));
  const g=this.g,W=g.canvas.width,H=g.canvas.height,col=view!=='W',u=col?50/400:160/1280,ox=col?0:880,oy=col?225:0,[B,C1,C2]=this.c;g.globalCompositeOperation='source-over';g.fillStyle=rgb(B,1);g.fillRect(0,0,W,H);g.globalCompositeOperation='screen';
  const gl=(x,y,r,c,al)=>{const X=(ox+x)*u,Y=(oy+y)*u,q=g.createRadialGradient(X,Y,0,X,Y,r*u);for(let i=0;i<=6;i++){const z=i/6;q.addColorStop(z,rgb(c,al*(1-z*z)**2))}g.fillStyle=q;g.fillRect(0,0,W,H)},s=Math.sin,m=still?0:1,L=rec&&face===2?.5:1;
  gl(200+90*m*s(t*.13),770+20*m*s(t*.21),250+40*E[0],C1,(.10+.42*E[0])*L);gl(60+60*m*s(t*.17+1),500+50*m*s(t*.11),210,C2,(.12+.34*E[1])*L);gl(350+40*m*s(t*.15+2),430+60*m*s(t*.12+3),190,C1,(.05+.34*E[2])*L);gl(200+120*m*s(t*.1+4),190+30*m*s(t*.14),230,C2,(.10+.3*E[3])*L);
  if(!col){gl(-700+160*m*s(t*.09),30,260,C2,.1+.3*E[1]);gl(-240+200*m*s(t*.07+2),30,240,C1,.05+.3*E[2])}
  const h=.14+.5*E[0]+.3*hit;for(const[e,k]of this.li)e.style.opacity=Math.min(1,h*k).toFixed(2);if(this.rb)this.rb.style.opacity=rec?(.35+.4*E[0]).toFixed(2):0}
};
