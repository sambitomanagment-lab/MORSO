// =================== il pannello: una sola massa di metallo liquido
// Ogni comando e' una forma che emerge dalla lastra; altezze e pendenze sono analitiche, quindi nitide a ogni misura.
const LIQ=`#version 300 es
precision highp float;out vec4 o;
uniform vec4 uV;uniform float uPx;uniform vec4 uB[64],uM[64];uniform int uN,uPat,uMat;uniform float uT,uH,uBass,uFlow;uniform vec3 uA,uA2;uniform sampler2D uVid,uLogo;uniform float uSp[32];
#define TAU 6.2831853
float bar(float x,float w,float s){return smoothstep(w+s,w-s,abs(x));}
mat2 rot(float a){float c=cos(a),s=sin(a);return mat2(c,-s,s,c);}
float sp(float x){x=clamp(x,0.,1.)*31.;int i=int(x+.5);float f=x-float(i)+.5;return uSp[max(i-1,0)]*.5*(1.-f)*(1.-f)+uSp[min(i,31)]*(.5+f-f*f)+uSp[min(i+1,31)]*.5*f*f;}
const vec2 C=vec2(200.,222.);
// il disegno della lastra segue la forma scelta e le gira attorno
float pat(vec2 p){
  vec2 q=(p-C)/100.;float r=length(q)+1e-3,a=atan(q.y,q.x),t=uFlow;
  if(uPat==4){float l=log(r+.25),w=a+l*2.1+t*.5;return 9.*smoothstep(.2,1.6,r)*sin(w*3.+.7*sin(w*2.-t*.4)+.5*sin(l*5.));}
  if(uPat==3){float w=0.;for(int i=0;i<3;i++){float f=float(i);vec2 c=vec2(1.9*sin(f*2.1+t*.07),f*2.6-.2+.5*cos(f+t*.09));float d=length(q-c);w+=sin(d*8.-t*1.7+f*2.)*exp(-d*.55);}return 5.2*w;}
  q*=rot(t*.045);
  if(uPat==5){float s=0.;vec2 u=q+.25*sin(q.yx*1.1+t*.16);for(int i=0;i<6;i++){float f=float(i),b=f*.5236;s+=cos(dot(u,vec2(cos(b),sin(b)))*7.6+f*f*2.1+t*.24*(mod(f,2.)*2.-1.));}return 6.5*s/sqrt(1.2+s*s);}
  if(uPat==1){vec2 u=q*9.+.5*sin(q.yx*2.+t*.3);float s=cos(u.x)+cos(u.x*.5+u.y*.866)+cos(u.x*.5-u.y*.866);s=max(s,0.)/3.;float z=.5+.5*sin(q.x*1.3+t*.35)*sin(q.y*1.1-t*.27);return 15.*s*s*s*(.25+z)+3.*sin(q.x*1.2+t*.2)*sin(q.y*1.4);}
  if(uPat==0){vec2 u=q+.4*sin(q.yx*1.3+vec2(t*.23,-t*.19));return 10.*sin(u.x*2.1+t*.2)*sin(u.y*1.9-t*.17)+3.*sin(u.x*4.1-u.y*3.2+t*.3);}
  vec2 u=q*.95+vec2(.05,-.04)*t;float m=1.;for(int i=0;i<3;i++){u+=m*.62*sin(u.yx*1.45/m+vec2(t*.15,-t*.13)+float(i)*1.9);m*=.6;u*=mat2(.8,.6,-.6,.8);}
  return 9.*sin(u.x*2.9+u.y*.9);
}
vec3 vid(vec2 u){return pow(textureLod(uVid,clamp(u,.02,.98),0.).rgb,vec3(2.2));}
// ambiente: luci da studio piu' il video dal vivo
vec3 env(vec3 r,float s){
  vec3 c=vid(.5+vec2(r.x,r.y)*.52)*1.15;
  c+=vec3(1.9)*bar(r.y-.62,.14,.07+s)*bar(r.x+.1,.62,.2+s)+vec3(1.)*bar(r.x+.8,.07,.04+s)*bar(r.y,.6,.2)+uA*1.1*bar(r.x-.82,.08,.05+s)*bar(r.y+.1,.5,.2)+uA2*.8*bar(r.y+.78,.07,.05+s);
  return mix(c,vec3(dot(c,vec3(.33)))*.5+vid(vec2(.5))*.5,smoothstep(.35,.6,s)*.6);
}
void main(){
  vec2 p=uV.xy+vec2(gl_FragCoord.x,uV.w/uPx-gl_FragCoord.y)*uPx;if(p.x<-1.&&p.y>66.)discard;
  float calm=1.,glow=0.,near=1e3,sh=1.;vec2 dg=vec2(0);float dh=0.;const float K=.24;
  // lastra
  float W=1.,h=0.,metal=0.,hot=0.,red=0.;vec2 g=vec2(0);
  for(int i=0;i<uN;i++){
    vec4 b=uB[i],m=uM[i];int ty=int(m.x+.5);vec2 q=p-b.xy;float ext=max(b.z,b.w)+46.;if(dot(q,q)>ext*ext*(ty==0||ty==1||ty==5?2.2:1.35))continue;
    float d;vec2 n;float l=length(q);
    if(ty==0||ty==1||ty==5){float r=min(min(b.z,b.w),ty==1&&m.w<.5?24.:99.);vec2 a=abs(q)-b.zw+r,v=max(a,0.);float k=length(v);d=k+min(max(a.x,a.y),0.)-r;n=k>.001?v/k*sign(q):(a.x>a.y?vec2(sign(q.x),0):vec2(0,sign(q.y)));
      if(ty==5){calm*=1.-m.y*smoothstep(34.,-12.,d);continue;}
      if(ty==1){float w=m.z,u=clamp((d+w)/(2.*w),0.,1.);dh-=m.y*(1.-u*u*(3.-2.*u));dg+=n*m.y*6.*u*(1.-u)/(2.*w);calm*=mix(.35,1.,u);continue;}
      float w=min(m.z,r),u=clamp(-d/w,0.,1.),e=1.-u,H=m.y*(1.-e*e*sqrt(e)),s=-m.y*2.5*e*sqrt(e)/w;if(d>0.){H=-d*.75;s=-.75;}
      float x=exp(K*H);W+=x;h+=x*H;g+=x*s*n;metal+=x*smoothstep(3.,-3.,d);red+=x*m.w;near=min(near,d);continue;}
    vec2 er=q/max(l,1e-3),et=vec2(-er.y,er.x);float th=atan(q.y,q.x);
    if(ty==2){                                     // manopola: goccia a lobi, un lobo si allunga e indica il valore
      float D=mod(th-m.z+3.14159,TAU)-3.14159,pk=.34*exp(-D*D*7.),R=b.z*(1.+pk+.012*sin(3.*th+uT*1.3)),Rd=b.z*(-14.*D*pk);d=l-R;vec2 gd=er-et*Rd/max(l,6.);
      float w=b.z*.6,u=clamp(-d/w,0.,1.),e=1.-u,H=m.y*(1.-e*e*sqrt(e)),s=-m.y*2.5*e*sqrt(e)/w;vec2 G=s*gd;if(d>0.){H=-d*.8;G=-.8*gd;}
      float c=l/(b.z*.82);if(c<1.){float z=1.-c*c;H-=m.w*z*z;G+=er*m.w*4.*c*z/(b.z*.82);}
      float x=exp(K*H);W+=x;h+=x*H;g+=x*G;metal+=x*smoothstep(3.,-3.,d);near=min(near,d);}
    else if(ty==3){                                // ghiera: toro che porta lo spettro, con la goccia sulla voce scelta
      float D=mod(th-m.z+3.14159,TAU)-3.14159,v=abs(mod(th+1.5708,TAU)/TAU*2.-1.),pk=exp(-D*D*26.),w=b.w*(1.+.5*sp(.04+.8*v)+.05*sin(th*9.-uT*1.1)+.1*sin(th*4.+uT*.7))+9.*pk,f=l-b.z-6.*pk;d=abs(f)-w;
      float u=clamp(1.-abs(f)/w,0.,1.),e=1.-u,H=(m.y+5.*pk)*(1.-e*e*sqrt(e)),s=-(m.y+5.*pk)*2.5*e*sqrt(e)/w*sign(f);if(d>0.){H=-d*.8;s=-.8*sign(f);}
      float x=exp(K*H);W+=x;h+=x*H;g+=x*(s*er+et*s*-.35*sin(th*9.-uT*1.1)*.3);metal+=x*smoothstep(3.,-3.,d);near=min(near,d);}
    else if(ty==4){                                // canale attorno alla manopola: si riempie di luce
      float D=mod(th-1.5708+TAU,TAU),a0=.7854,a1=TAU-.7854;D=clamp(D,a0,a1);vec2 e=b.xy+b.z*vec2(cos(D+1.5708),sin(D+1.5708));float k=length(p-e);d=k-b.w;float u=clamp((d+3.)/6.,0.,1.);
      dh-=5.*(1.-u);dg+=normalize(p-e+1e-3)*5.*6.*u*(1.-u)/6.;float A=mix(a0,a1,m.y),F=min(D,A);e=b.xy+b.z*vec2(cos(F+1.5708),sin(F+1.5708));k=length(p-e);hot=max(hot,smoothstep(b.w,b.w-1.6,k));glow+=.5*exp(-max(k-b.w,0.)/9.);calm*=mix(.6,1.,u);}
    else if(ty==6){                                // anello sottile attorno al campione scelto
      float f=l-b.z;d=abs(f)-b.w;float u=clamp(1.-abs(f)/b.w,0.,1.),e=1.-u,H=m.y*(1.-e*e),s=-m.y*2.*e/b.w*sign(f);if(d>0.){H=-d*.9;s=-.9*sign(f);}
      float x=exp(K*H);W+=x;h+=x*H;g+=x*s*er;metal+=x*smoothstep(2.,-2.,d);near=min(near,d);glow+=.35*exp(-max(d,0.)/8.);}
  }
  if(p.x<0.){                                      // il marchio e' fuso nella stessa lastra
    vec2 u=(p-vec2(-892.,-42.))/vec2(304.,152.);if(u.x>0.&&u.x<1.&&u.y>0.&&u.y<1.){vec2 e=vec2(2.5/512.,2.5/256.);vec2 v=vec2(u.x,1.-u.y);float d=textureLod(uLogo,v,0.).x*76.;vec2 n=vec2(textureLod(uLogo,v+vec2(e.x,0),0.).x-textureLod(uLogo,v-vec2(e.x,0),0.).x,textureLod(uLogo,v-vec2(0,e.y),0.).x-textureLod(uLogo,v+vec2(0,e.y),0.).x)*25.6;
      d-=.8*uBass;float w=7.,z=clamp(-d/w,0.,1.),q=1.-z,H=13.*(1.-q*q),s=-26.*q/w;if(d>0.){H=-d;s=-1.;}float x=exp(K*H);W+=x;h+=x*H;g+=x*s*n;metal+=x*smoothstep(1.,-1.,d);near=min(near,d);}}
  g/=W;metal/=W;red/=W;float plate=1./W,am=(.25+.75*calm)*(1.+.7*uBass+.5*uH);
  const float E=1.6;float p0=pat(p);vec2 pg=vec2(pat(p+vec2(E,0))-p0,pat(p+vec2(0,E))-p0)/E*am;
  float edge=mix(1.,smoothstep(0.,26.,near),.75);g+=pg*mix(.07,edge,plate)+dg*mix(.3,1.,plate);
  vec3 n=normalize(vec3(-g.x,g.y,1.));vec3 r=reflect(vec3(0,0,-1),n);float st=1.-n.z,fr=pow(clamp(st*1.25,0.,1.),1.6);
  // lastra scura e lucida
  vec2 fw=fwidth(n.xy);float aa=min(length(fw)*1.5,.6);vec3 R=env(r,aa),L=normalize(vec3(-.45,.75,.6));float dif=max(dot(n,L),0.);
  vec3 c=R*(.075+.8*fr)*mix(.3,1.,calm)+vec3(.012,.012,.014)+uA*.02*dif*calm;
  c*=mix(.42,1.,smoothstep(-2.,20.,near));c+=uA*glow*(.28+.3*uH);c*=1.+dh*.03;
  // comandi: prendono il materiale scelto
  vec3 m;float top=smoothstep(.35,0.,st);
  if(uMat==1) m=R*(.2+1.2*fr)+vec3(.02)+vec3(.05)*dif;
  else if(uMat==2){vec2 u=.5+vec2(-r.x,-r.y)*.3+(p-C)/vec2(1600.,2200.);m=vid(u)*.75*vec3(.9,1.,1.05)+vec3(.045,.05,.055)+R*(.1+1.1*fr)+vec3(.25)*pow(st,3.);}
  else if(uMat==3){vec3 f=.5+.5*cos(TAU*(st*1.5+n.x*.3+n.y*.2+p.y*.0012+uT*.02+vec3(0.,.16,.36)));m=mix(vec3(.75),f*1.15,.72)*(.3+.5*dif)+R*(.25+.8*fr)*mix(vec3(1.),f,.5);}
  else if(uMat==4) m=mix(uA,uA2,.35+.5*n.x)*(.16+.75*dif*dif+.6*pow(st,1.5))+R*(.04+.6*fr)+vec3(.9)*pow(max(dot(r,L),0.),30.);
  else if(uMat==5){vec3 f=.5+.5*cos(TAU*(st*.9+n.y*.3+vec3(0.,.12,.26)));m=vec3(.8,.79,.78)*(.2+.8*dif)*mix(vec3(1.),f+.35,.22)+env(r,.35)*.16;}
  else m=R*(.5+.55*fr)+vec3(.42,.43,.45)*top*(.8+.5*n.y)+vec3(.05)*dif;
  vec3 rr=vec3(.95,.012,.03)*(.1+.8*dif*dif+.35*st)+R*(.05+.55*fr);m=mix(m,rr,clamp(red/max(metal,.001),0.,1.));
  c=mix(c,m,clamp(metal,0.,1.));
  vec3 li=uA*(1.15+.9*uH)+.35;c=mix(c,li,hot);
  c*=1.-.25*smoothstep(150.,420.,abs(p.y-430.))*step(0.,p.x);
  c=max(c,0.);c=c*(2.51*c+.03)/(c*(2.43*c+.59)+.14);o=vec4(pow(clamp(c,0.,1.),vec3(1./2.2))+(fract(52.98*fract(dot(gl_FragCoord.xy,vec2(.0671,.00584))))-.5)/255.,1);
}`;
// Quale disegno prende la lastra per ogni forma
const PATT=[0,1,2,2,3,3,0,4,2,5];
// colore del testo sopra un comando acceso, per materiale
const ONC=[['#000','none'],['#fff','0 1px 3px #000'],['#fff','0 1px 4px #000,0 0 2px #000'],['#000','0 0 5px #fff9'],['#fff','0 1px 3px #000b,0 0 6px #0008'],['#000','none']];
const UI={
 build(P){this.P=P;const c=$('liq'),g=this.gl=c.getContext('webgl2',{alpha:false,antialias:false});this.c=c;this.flow=0;this.ang=null;this.small=el('canvas');this.small.width=128;this.small.height=72;this.s2=this.small.getContext('2d');
  if(g){g.getExtension('OES_texture_float_linear');const sh=(t,s)=>{const x=g.createShader(t);g.shaderSource(x,s);g.compileShader(x);if(!g.getShaderParameter(x,g.COMPILE_STATUS))throw Error(g.getShaderInfoLog(x));return x},p=g.createProgram();g.attachShader(p,sh(g.VERTEX_SHADER,'#version 300 es\nvoid main(){vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);gl_Position=vec4(p,0,1);}'));g.attachShader(p,sh(g.FRAGMENT_SHADER,LIQ));g.linkProgram(p);if(!g.getProgramParameter(p,g.LINK_STATUS))throw Error(g.getProgramInfoLog(p));g.useProgram(p);const m={};this.u=n=>m[n]??=g.getUniformLocation(p,n);
   const tex=(i)=>{const t=g.createTexture();g.activeTexture(g.TEXTURE0+i);g.bindTexture(g.TEXTURE_2D,t);for(const[a,b]of[[g.TEXTURE_MIN_FILTER,g.LINEAR],[g.TEXTURE_MAG_FILTER,g.LINEAR],[g.TEXTURE_WRAP_S,g.CLAMP_TO_EDGE],[g.TEXTURE_WRAP_T,g.CLAMP_TO_EDGE]])g.texParameteri(g.TEXTURE_2D,a,b);return t};tex(0);tex(1);g.uniform1i(this.u('uVid'),0);g.uniform1i(this.u('uLogo'),1);
   const lg=async()=>{try{await Promise.race([document.fonts.load("900 80px Anybody",'MORSO'),new Promise(r=>setTimeout(r,2500))])}catch(e){}const k=el('canvas');k.width=512;k.height=256;const z=k.getContext('2d');z.fillStyle='#fff';z.textAlign='center';let s=120;z.canvas.style.fontStretch='150%';z.font='900 '+s+'px Anybody, sans-serif';s*=400/z.measureText('MORSO').width;z.font='900 '+s+'px Anybody, sans-serif';const q=z.measureText('MORSO');z.fillText('MORSO',256,128+(q.actualBoundingBoxAscent-q.actualBoundingBoxDescent)/2);const F=sdf(k);g.activeTexture(g.TEXTURE1);g.texImage2D(g.TEXTURE_2D,0,g.R16F,512,256,0,g.RED,g.FLOAT,F.d)};g.activeTexture(g.TEXTURE1);g.texImage2D(g.TEXTURE_2D,0,g.R16F,1,1,0,g.RED,g.FLOAT,new Float32Array([1]));lg()}
  this.draw()},
 put(e,x,y,w,h){Object.assign(e.style,{left:x+'px',top:y+'px'});if(w){e.style.width=w+'px';e.style.height=h+'px'}this.P.append(e);return e},
 lab(f,x,y,w=150){const e=this.put(el('h4'),x,y);typeof f==='string'?e.textContent=f:this.s.push(()=>e.textContent=f());this.calm.push([x+w/2,y+7,w/2+6,11])},
 row(k,y,cols,h=40,names=NM[k],x=22,W=356){const w=W/cols,rows=Math.ceil(names.length/cols),G={k,z:names.map((n,i)=>({x:x+w*(i%cols)+w/2,y:y+h*(i/cols|0)+h/2,w:w/2-3,h:h/2-3})),box:[x+W/2,y+rows*h/2,W/2+1,rows*h/2+1]};
  names.forEach((n,i)=>{const b=this.put(el('button','t',n),x+w*(i%cols),y+h*(i/cols|0),w,h);b.onclick=()=>{if(k==='_f'){face=i;this.draw()}else if(k==='_p'){sel=i;accent();this.sync()}else set(k,i)};this.s.push(()=>press(b,i===this.val(k)))});
  const o=this.old?.[k];if(o)G.a=o;this.rows.push(G)},
 val(k){return k==='_f'?face:k==='_p'?sel:get(k)},
 samples(k,pre,y,n,r,x,dx){const G={k,ring:r,z:[]};for(let i=0;i<n;i++){const b=this.put(el('button','s'),x+i*dx-r,y-r,r*2,r*2);b.setAttribute('aria-label',NM[k][i]);b.style.backgroundImage='url('+T[pre+i]+')';b.onclick=()=>set(k,i);this.s.push(()=>press(b,get(k)===i));G.z.push({x:x+i*dx,y})}const o=this.old?.[k];if(o)G.a=o;this.rows.push(G)},
 knob(k,x,y){const d=this.put(el('div','k'),x-44,y-46),sp=el('span','',PN[k]);d.append(sp);drag(d,k,'y',170);const K={k,x,y,v:get(k),s:0,on:0};this.knobs.push(K);this.calm.push([x,y+62,38,9]);this.s.push(()=>d.setAttribute('aria-valuenow',Math.round(get(k)*100)));const f=()=>{sp.textContent=K.on?Math.round(get(k)*100):PN[k]};d.addEventListener('pointerdown',()=>{K.on=1;f()});d.addEventListener('pointermove',f);for(const e of['pointerup','pointercancel'])d.addEventListener(e,()=>{K.on=0;f()})},
 draw(){this.old={};this.rows?.forEach(r=>this.old[r.k]=r.a);this.P.replaceChildren();this.s=[];this.rows=[];this.knobs=[];this.calm=[];this.pv=null;this.rec=null;this.ringOn=face===0;
  this.row('_f',18,3,42,FACES);
  if(face===0){const r=this.put(el('div','ring'),62,84);this.pv=el('canvas');this.pv.width=this.pv.height=312;r.append(this.pv);
   NM.mod.forEach((n,i)=>{const a=(i*36-90)*Math.PI/180,x=200+Math.cos(a)*(150+7*Math.abs(Math.cos(a))),y=222+Math.sin(a)*139,b=this.put(el('button','n',n),x,y);b.onclick=()=>set('mod',i);this.calm.push([x,y,36,8]);this.s.push(()=>press(b,get('mod')===i))});
   let st=null;const an=e=>{const b=r.getBoundingClientRect();return Math.atan2(e.clientY-b.top-b.height/2,e.clientX-b.left-b.width/2)*180/Math.PI};r.onpointerdown=e=>{st=an(e);r.setPointerCapture(e.pointerId)};r.onpointermove=e=>{if(st===null)return;let d=an(e)-st;if(d>180)d-=360;if(d<-180)d+=360;if(Math.abs(d)>24){set('mod',(get('mod')+Math.sign(d)+10)%10);st=an(e)}};r.onpointerup=r.onpointercancel=()=>st=null;
   r.tabIndex=0;r.setAttribute('role','slider');r.setAttribute('aria-label','Forma');r.onkeydown=e=>{const d={ArrowRight:1,ArrowUp:1,ArrowLeft:-1,ArrowDown:-1}[e.key];if(d){e.preventDefault();set('mod',(get('mod')+d+10)%10)}};
   const o=S.layout?34:0,e=S.layout?0:1;if(S.layout)this.row('_p',384,S.layout+1,32,Array.from({length:S.layout+1},(_,i)=>''+(i+1)),90,220);
   this.lab(()=>'Materiale: '+NM.mat[get('mat')],26,396+o);this.samples('mat','m',449+o+4*e,6,23,52,59.2);
   this.lab(()=>'Luce: '+NM.pal[get('pal')],26,490+o+14*e);this.samples('pal','c',533+o+19*e,9,14.5,40,40);
   this.row('src',574+o+32*e,4,42);PK.forEach((k,i)=>this.knob(k,62+i*92,694+o+48*e))}
  if(face===1){this.row('pre',84,2,38);this.lab('Pannelli',26,294,70);this.row('layout',314,4);this.lab('Specchio',26,372,70);this.row('mir',392,3);this.lab('Dietro ai pannelli',26,450,130);this.row('bg',470,4);GK.forEach((k,i)=>this.knob(k,[76,200,324,138,262][i],[590,590,590,734,734][i]))}
  if(face===2){this.lab('Formato',26,88,70);this.row('fmt',110,4,54);this.lab('Risoluzione',26,194,90);this.row('res',216,2,46);this.lab('Fotogrammi al secondo',26,292,160);this.row('fps',314,3,46);this.lab('Render',26,390,60);this.row('rq',412,2,46);const b=this.rec=this.put(el('button','rec'),125,590);b.onclick=()=>{rec=!rec;this.sync()};this.s.push(()=>b.textContent=rec?'Stop':'Rec');this.rm??=0}
  this.L=S.layout;this.sync()},
 sync(){if(this.L!==S.layout)return this.draw();this.s.forEach(f=>f());const [a,b]=ONC[get('mat')],ac=getComputedStyle(document.documentElement).getPropertyValue('--a').trim(),[r,g,l]=hex(ac);this.P.style.setProperty('--on',a||(r*.3+g*.6+l*.1>.42?'#000':'#fff'));this.P.style.setProperty('--ts',b)},
 size(){const row=view==='W',c=this.c,w=row?1280:400,k=Math.min(Math.max(1,(devicePixelRatio||1)*scale),row?1.4:touch?1.5:2)*(this.q||1);this.v=row?[-880,0,1280,860]:[0,0,400,860];c.style.cssText='left:0;top:'+(row?0:225)+'px;width:'+w+'px;height:860px';const W=Math.round(w*k),H=Math.round(860*k);if(c.width!==W||c.height!==H){c.width=W;c.height=H}this.px=w/W},
 tick(dt,t){const g=this.gl,ez=k=>1-Math.exp(-dt*k);
  if(this.pv&&R){const r=rects[sel]||[0,0,1,1],ms=Math.min(cv.width,cv.height),s=Math.min(r[2],r[3])*ms*.94,x=cv.width/2+r[0]*ms/2-s/2,y=cv.height/2-r[1]*ms/2-s/2;if(frameN%2)this.pv.getContext('2d').drawImage(cv,x,y,s,s,0,0,312,312)}
  if(!g)return;this.flow+=dt*(.35+1.1*D[0].b[3]+.6*hit);
  const B=[],M=[],add=(a,b,c,d,ty,h,x=0,y=0)=>{if(B.length<256){B.push(a,b,c,d);M.push(ty,h,x,y)}};
  for(const c of this.calm)add(...c,5,.9);
  for(const r of this.rows){const z=r.z[this.val(r.k)];if(!z)continue;r.a??={x:z.x,y:z.y,u:z.x,v:z.y,w:z.w||0,h:z.h||0};const a=r.a;a.x+=(z.x-a.x)*ez(17);a.y+=(z.y-a.y)*ez(17);a.u+=(z.x-a.u)*ez(7);a.v+=(z.y-a.v)*ez(7);const s=Math.hypot(a.x-a.u,a.y-a.v);
   if(r.ring){for(const q of r.z)add(q.x,q.y,r.ring+1,r.ring+1,1,5,3);add(a.x,a.y,r.ring+3.5,r.ring>20?4.2:3.2,6,12);if(s>4){const k=Math.min(8,3+s*.1);add(a.u,a.v,k,k,0,10,k)}}
   else{add(...r.box,1,5,4);const f=1-Math.min(.3,s/300);add(a.x,a.y,z.w*f,z.h*f,0,15+3*hit,14);if(s>4){const k=z.h*.62;add(a.u,a.v,k,k,0,12,10);add((a.x+a.u)/2,(a.y+a.v)/2,k*.7,k*.7,0,10,8)}}}
  if(this.ringOn){let w=(get('mod')*36-90)*Math.PI/180;this.ang??=w;let d=(w-this.ang)%(2*Math.PI);if(d>Math.PI)d-=2*Math.PI;if(d<-Math.PI)d+=2*Math.PI;this.ang+=d*ez(9);add(200,222,98,12.5,3,24+5*hit,this.ang)}
  for(const K of this.knobs){const v=get(K.k);K.s+=(v-K.v)*dt*260;K.s*=Math.exp(-dt*13);K.v+=K.s*dt;const a=Math.PI/2+.7854+K.v*4.7124,u=K.on?1.07:1;add(K.x,K.y,42,3.4,4,clamp(K.v));add(K.x,K.y,(27+1.2*hit)*u,27*u*1.4,2,22+3*hit,a,5)}
  if(this.rec){this.rm+=((rec?1:0)-this.rm)*ez(7);const k=58+5*hit+(rec?3*Math.sin(t*5):0);add(200,665,76,76,1,6,8,1);add(200,665,k,k,0,34,40,1);for(let i=0;i<3;i++){const a=t*(i%2?-.23:.31)+i*2.1,d=k-9+(4+20*this.rm)*(.5+.5*Math.sin(t*(1.1+2*this.rm)+i*2.4)),z=13+3*i;add(200+Math.cos(a)*d,665+Math.sin(a)*d,z,z,0,24,z,1)}}
  if(R){this.s2.drawImage(cv,0,0,128,72);g.activeTexture(g.TEXTURE0);g.pixelStorei(g.UNPACK_FLIP_Y_WEBGL,true);g.texImage2D(g.TEXTURE_2D,0,g.RGBA,g.RGBA,g.UNSIGNED_BYTE,this.small);g.pixelStorei(g.UNPACK_FLIP_Y_WEBGL,false)}
  const p=core.palettes[get('pal')],u=this.u,neu=['Studio','Bianco','Puro'].includes(p[0]);g.viewport(0,0,this.c.width,this.c.height);g.uniform4f(u('uV'),...this.v);g.uniform1f(u('uPx'),this.px);g.uniform4fv(u('uB[0]'),new Float32Array(B));g.uniform4fv(u('uM[0]'),new Float32Array(M));g.uniform1i(u('uN'),B.length/4);g.uniform1i(u('uPat'),PATT[get('mod')]);g.uniform1i(u('uMat'),get('mat'));g.uniform1f(u('uT'),t%3600);g.uniform1f(u('uH'),hit);g.uniform1f(u('uBass'),D[sel].b[0]);g.uniform1f(u('uFlow'),this.flow);g.uniform1fv(u('uSp[0]'),blurSpec(D[sel].spec));
  g.uniform3f(u('uA'),...(neu?[.85,.9,1]:lin(hex(p[3]))));g.uniform3f(u('uA2'),...(neu?[.4,.45,.52]:lin(hex(p[2]))));g.drawArrays(g.TRIANGLES,0,3)}
};
