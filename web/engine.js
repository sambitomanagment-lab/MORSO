// Stessa matematica di Source/Analyzer.h e Source/Renderer.cpp: se cambi qui, cambia anche la'.
const FN=2048, clamp=(x,a=0,b=1)=>Math.min(b,Math.max(a,x));
class Analyzer{
  constructor(sr){this.sr=sr;this.re=new Float32Array(FN);this.im=new Float32Array(FN);this.win=Float32Array.from({length:FN},(_,i)=>.5-.5*Math.cos(2*Math.PI*i/(FN-1)));
    this.spec=new Float32Array(32);this.wave=new Float32Array(64);this.b=[0,0,0,0];this.hit=0;this.peak=.4;this.wpk=.1;this.slow=0;this.bmax=.02;
    this.edge=Array.from({length:33},(_,i)=>35*Math.pow(15000/35,i/32));}
  fft(){const n=FN,re=this.re,im=this.im;for(let i=1,j=0;i<n;i++){let b=n>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j){let t=re[i];re[i]=re[j];re[j]=t}}
    for(let L=2;L<=n;L<<=1){const a=-2*Math.PI/L,wr=Math.cos(a),wi=Math.sin(a),H=L>>1;for(let i=0;i<n;i+=L){let cr=1,ci=0;for(let k=0;k<H;k++){const p=i+k,q=p+H,xr=re[q]*cr-im[q]*ci,xi=re[q]*ci+im[q]*cr;re[q]=re[p]-xr;im[q]=im[p]-xi;re[p]+=xr;im[p]+=xi;const t=cr*wr-ci*wi;ci=cr*wi+ci*wr;cr=t}}}}
  // x: ultimi FN campioni mono
  process(x,dt,gain){
    let mx=0;for(let i=0;i<FN;i++)mx=Math.max(mx,Math.abs(x[i]));
    this.wpk=Math.max(mx,this.wpk*Math.exp(-dt*.5),.02);
    for(let i=0;i<64;i++){let s=0;for(let k=0;k<16;k++)s+=x[FN-1024+i*16+k];this.wave[i]=s/16/this.wpk}
    for(let i=0;i<FN;i++){this.re[i]=x[i]*this.win[i];this.im[i]=0}
    this.fft();const hz=this.sr/FN,mag=k=>Math.hypot(this.re[k],this.im[k])*4/FN;
    let top=0;const v=[];
    for(let i=0;i<32;i++){const a=this.edge[i]/hz,b=this.edge[i+1]/hz;let m=0;
      if(b-a<1.5){const c=(a+b)/2,k=Math.floor(c);m=mag(k)*(1-c+k)+mag(k+1)*(c-k)}else for(let k=Math.ceil(a);k<=b&&k<FN/2;k++)m=Math.max(m,mag(k));
      const f=Math.sqrt(this.edge[i]*this.edge[i+1]),dB=20*Math.log10(m+1e-7)+9*Math.log10(f/300+.3);
      v[i]=clamp((dB+58)/50);top=Math.max(top,v[i])}
    this.peak=Math.max(top,this.peak*Math.exp(-dt*.12),.3);
    const g=.4+1.2*gain;for(let i=0;i<32;i++)this.spec[i]=clamp(Math.pow(v[i]/this.peak,2.2)*g,0,1.2);
    const avg=(a,b)=>{let s=0;for(let i=a;i<b;i++)s+=this.spec[i];return s/(b-a)};
    const lo=avg(0,7),mi=avg(10,21),hi=avg(24,31);this.b=[lo,mi*1.25,hi*1.3,clamp(lo*.45+mi*.6+hi*.35,0,1.2)];
    let e=0;const kb=Math.round(130/hz);for(let k=1;k<=kb;k++)e+=mag(k);
    this.bmax=Math.max(e,this.bmax*Math.exp(-dt*.15),.004);
    this.hit=clamp((e-this.slow*1.2)/this.bmax*1.7)*Math.min(1.2,g);this.slow+=(e-this.slow)*(1-Math.exp(-dt*5));
  }
}
const NB=12, SIMDT=1/60;
// Corpo fluido di un pannello: inviluppi, molla con inerzia, gocce con massa, impatti
class PanelDyn{
  constructor(i){this.t=i*11.3+4;this.b=[0,0,0,0];this.hit=0;this.raw=0;this.spec=new Float32Array(32);this.spr=0;this.sx=0;this.sv=0;this.sj=0;this.gira=0;this.gv=0;this.gj=0;this.b0=[0,0,0,0];this.s0=new Float32Array(32);this.h0=0;this.bj=new Float32Array(NB*3);this.m=[0,0,0,0];this.ms=new Float32Array(32);this.imp=[9,0,9,0];this.cool=0;this.acc=0;this.steps=[];this.drop=null;this.n=0;
    this.bl=new Float32Array(NB*4);this.bv=new Float32Array(NB*3);this.dir=Array.from({length:NB},(_,k)=>{const y=1-2*(k+.5)/NB,r=Math.sqrt(1-y*y),a=k*2.399963;return[Math.cos(a)*r,y,Math.sin(a)*r]});
    for(let k=0;k<NB;k++){for(let j=0;j<3;j++)this.bl[k*4+j]=this.dir[k][j]*.7;this.bl[k*4+3]=.3}}
  step(A,p,dt){
    // Intensita': quanto resta del fondo (A), quanto esplode il colpo (P), quanta spinta (J). Densita': da scattante a viscoso, rapporto 30-50 a 1
    const q=p.int,d=p.flu,at=1-Math.exp(-dt/(.007*Math.pow(28,d))),rl=1-Math.exp(-dt/(.045*Math.pow(30,d))),sl=1-Math.exp(-dt/.45),A0=1.05*q,P=4.2*Math.pow(q,2.4),J=.35+2.6*q*q;
    const f=(c,x)=>c+(x-c)*(x>c?at:rl),soft=x=>x<.8?x:.8+.75*(1-Math.exp((.8-x)/.75)),r2=1-Math.exp(-dt/(.022+.02*d)),go=(x,m)=>soft(x*A0*(1-.5*q)+Math.max(0,x-m*.92)*P);
    const R=[[0,31],[0,8],[9,21],[21,31]][p.src];
    for(let i=0;i<32;i++){const x=R[0]+(R[1]-R[0])*i/31,k=Math.min(30,x|0),u=x-k,v=A.spec[k]*(1-u)+A.spec[k+1]*u;this.s0[i]=f(this.s0[i],go(v,this.ms[i]));this.spec[i]+=(this.s0[i]-this.spec[i])*r2;this.ms[i]+=(v-this.ms[i])*sl}
    const s=p.src,tr=j=>clamp((A.b[j]-this.m[j]*1.12-.03)*2.6);
    let now=s===0?Math.max(A.hit,.8*tr(1),.6*tr(2)):s===1?A.hit:tr(s-1);now=Math.min(1.2,now);
    for(let i=0;i<4;i++){const j=s===0?i:s-1,x=A.b[j]*(s===0?1:[1,.8,.8,.95][i]);this.b0[i]=f(this.b0[i],go(x,this.m[j]*(s===0?1:[1,.8,.8,.95][i])));this.b[i]+=(this.b0[i]-this.b[i])*r2}
    for(let i=0;i<4;i++)this.m[i]+=(A.b[i]-this.m[i])*sl;
    this.h0=f(this.h0,Math.min(1.5,now*(.2+1.5*q)));this.hit+=(this.h0-this.hit)*r2;
    const w=26-20*d,z=.07+.4*d;this.cool-=dt;this.imp[0]+=dt;this.imp[2]+=dt;this.kick=0;
    if(now>.2&&now>this.raw+.04&&this.cool<=0&&q>0){const k=now*J;this.kick=Math.min(1.2,now);this.cool=.07+.12*d;this.imp[2]=this.imp[0];this.imp[3]=this.imp[1];this.imp[0]=0;this.imp[1]=Math.min(2,k);
      this.sj+=k*w*(.5-.14*d);this.gj+=now*q*q*(4.2-2.2*d);for(let i=0;i<NB;i++)for(let j=0;j<3;j++)this.bj[i*3+j]+=(this.dir[i][j]*.5+this.bl[i*4+j]*.5)*k*(3.4-2*d)*(.55+.9*((i*7)%5)/4);
      this.n++;this.drop=[.5+.17*Math.sin(this.n*2.4),.5+.17*Math.cos(this.n*1.7),.085+.025*Math.min(2,k),.05*Math.min(2,k)]}
    this.raw=now;const sp=(.1+1.5*p.vel)*(.45+.6*this.b[3]+4.2*q*q*this.hit*(1-.6*d));this.t+=dt*sp;
    const n=Math.max(1,Math.ceil(dt*240-1e-6)),h=dt/n,t=this.t,dm=Math.exp(-h*(1.2+4*d)),pull=30-24*d,rj=1-Math.exp(-h/.026),dg0=Math.exp(-h*(6-2.5*d));
    for(let c0=0;c0<n;c0++){const dj=this.sj*rj,dg=this.gj*rj;this.sj-=dj;this.gj-=dg;this.gv=(this.gv+dg)*dg0;this.gira+=h*this.gv;for(let i=0;i<NB*3;i++){const u=this.bj[i]*rj;this.bj[i]-=u;this.bv[i]+=u}this.sv+=dj+h*((.25*Math.min(1.5,this.b[0])-this.sx)*w*w-2*z*w*this.sv);this.sx+=h*this.sv;this.spr=this.sx>0?1.1*Math.tanh(this.sx/1.1):1.5*Math.tanh(this.sx/1.1);
      for(let i=0;i<NB;i++){const a=i*4,v=i*3,g=this.dir[i],x=this.bl[a],y=this.bl[a+1],zz=this.bl[a+2],e=Math.min(1.5,this.spec[(i*31/NB)|0]),o=.42+.5*e,sw=Math.min(2.5,sp);
        const c=[g[0]*o+.34*Math.sin(t*.9+i*1.7),g[1]*o+.3*Math.sin(t*.7+i*2.3),g[2]*o+.34*Math.cos(t*.8+i*1.3)];
        this.bv[v]=(this.bv[v]+h*((c[0]-x)*pull+zz*1.6*sw))*dm;this.bv[v+1]=(this.bv[v+1]+h*(c[1]-y)*pull)*dm;this.bv[v+2]=(this.bv[v+2]+h*((c[2]-zz)*pull-x*1.6*sw))*dm;
        const R2=Math.hypot(x,y,zz),br=R2>1.15?Math.exp(-h*(R2-1.15)*30):1;for(let j=0;j<3;j++){this.bv[v+j]*=br;this.bl[a+j]+=h*this.bv[v+j]}this.bl[a+3]+=(.2+.14*((i*5)%7)/6+.2*e+.03*this.spr-this.bl[a+3])*(1-Math.exp(-h*(22-14*d)))}}
    // passi a tempo fisso per la simulazione sulla GPU
    this.acc=Math.min(this.acc+dt*(.5+p.vel),SIMDT*4);while(this.acc>=SIMDT){this.acc-=SIMDT;const E=[],G=[];
      for(let i=0;i<3;i++){const e=Math.min(2.8,[this.b[0]*.8+this.hit*1.1,this.b[1],this.b[2]][i]),a=t*(.5+.23*i)+i*2.1,P=[.5+.25*Math.sin(a)*Math.cos(a*.37+i),.5+.25*Math.cos(a*.83+i)],dr=t*(.9+.3*i)+i*2.6+this.n*1.9,m=e*[17,15,12][i];
        E.push(P[0],P[1],Math.cos(dr)*m,Math.sin(dr)*m);G.push([.075,.055,.04][i]*(.8+.5*e),e,0)}
      this.steps.push({E,G,drop:this.drop||[.5,.5,.05,0],bass:Math.min(1.6,this.b[0]),visc:.2+.75*p.flu});this.drop=null;if(this.steps.length>6)this.steps.shift()}
  }
}
// a Intensita' alta le forme isolate si allargano: l'inquadratura arretra quel tanto che basta
const fit=p=>1-([.13,.07,.13,0,0,0,.13][p.mod]||0)*clamp((p.int-.7)/.3);
function layoutRects(n,w,h){
  const ms=Math.min(w,h),X=w/ms,Y=h/ms;if(n===0)return[[0,0,X,Y]];
  const m=.055,g=.035,ax=X-m,ay=Y-m,wide=w>=h;
  if(n===1)return wide?[[-(ax+g)/2,0,(ax-g)/2,ay],[(ax+g)/2,0,(ax-g)/2,ay]]:[[0,(ay+g)/2,ax,(ay-g)/2],[0,-(ay+g)/2,ax,(ay-g)/2]];
  if(n===2){const q=.6;if(wide){const a=ax*q-g/2,b=ax*(1-q)-g/2;return[[-ax+a,0,a,ay],[ax-b,(ay+g)/2,b,(ay-g)/2],[ax-b,-(ay+g)/2,b,(ay-g)/2]]}
    const a=ay*q-g/2,b=ay*(1-q)-g/2;return[[0,ay-a,ax,a],[-(ax+g)/2,-ay+b,(ax-g)/2,b],[(ax+g)/2,-ay+b,(ax-g)/2,b]]}
  const a=(ax-g)/2,b=(ay-g)/2,cx=(ax+g)/2,cy=(ay+g)/2;return[[-cx,cy,a,b],[cx,cy,a,b],[-cx,-cy,a,b],[cx,-cy,a,b]];
}
const hex=h=>[1,3,5].map(i=>parseInt(h.substr(i,2),16)/255),lin=c=>c.map(x=>Math.pow(x,2.2));
const blurSpec=a=>Float32Array.from(a,(_,i)=>{let s=0,w=0;for(let k=-5;k<=5;k++){const g=Math.exp(-k*k/8);s+=a[clamp(i+k,0,31)]*g;w+=g}return s/w*1.15});
class Renderer{
  constructor(gl,SH,core){this.gl=gl;this.core=core;const pre='#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp sampler2D;\n';this.SH=SH;this.pre=pre;
    this.hdr=!!(gl.getExtension('EXT_color_buffer_float')||gl.getExtension('EXT_color_buffer_half_float'));
    this.vs=this.sh(gl.VERTEX_SHADER,pre+'void main(){vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);gl_Position=vec4(p,0,1);}');
    this.pr={};gl.bindVertexArray(gl.createVertexArray());this.fb=gl.createFramebuffer();this.jit=[0,0];
    this.tex=[0,1,2,3,4].map(()=>({t:gl.createTexture(),w:0,h:0}));this.sim=new Map();this.hist=new Map();this.fr=0;this.slot=0;this.taa=true}
  sh(type,src){const gl=this.gl,s=gl.createShader(type);gl.shaderSource(s,src);gl.compileShader(s);if(!gl.getShaderParameter(s,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(s));return s}
  source(id){const S=this.SH,bk=id.startsWith('bake:'),b=S[bk?id.slice(5):id];if(/^(composite|sim|resolve|bloom|edges|copy)/.test(id))return b;
    return S.common+(/float map\(/.test(b)?S.march:'')+(/relief\(/.test(b)?S.field:'')+(bk?b.replace('void main()','void unused()')+S.bake:b)}
  // avvia la compilazione senza aspettarla: cosi' non blocca l'animazione
  warm(id){if(this.pr[id])return this.pr[id];const gl=this.gl,p=gl.createProgram(),f=gl.createShader(gl.FRAGMENT_SHADER);gl.shaderSource(f,this.pre+this.source(id));gl.compileShader(f);
    gl.attachShader(p,this.vs);gl.attachShader(p,f);gl.linkProgram(p);const c={};return this.pr[id]={p,f,ok:false,u:n=>n in c?c[n]:c[n]=gl.getUniformLocation(p,n)}}
  ids(i){const id=this.core.modules[i][0];return /relief\(/.test(this.SH[id])?[id,'bake:'+id]:[id]}
  ready(i){const gl=this.gl;this.par??=gl.getExtension('KHR_parallel_shader_compile')||0;return this.ids(i).every(id=>{const P=this.warm(id);return P.ok||!this.par||gl.getProgramParameter(P.p,this.par.COMPLETION_STATUS_KHR)})}
  prog(id){const P=this.warm(id),gl=this.gl;if(!P.ok){if(!gl.getProgramParameter(P.p,gl.LINK_STATUS))throw Error(id+(gl.getShaderInfoLog(P.f)||gl.getProgramInfoLog(P.p)));P.ok=true}return P}
  size(i,w,h){const gl=this.gl,T=this.tex[i];gl.activeTexture(gl.TEXTURE0+i);gl.bindTexture(gl.TEXTURE_2D,T.t);if(T.w===w&&T.h===h)return T;T.w=w;T.h=h;
    gl.texImage2D(gl.TEXTURE_2D,0,this.hdr?gl.RGBA16F:gl.RGBA8,w,h,0,gl.RGBA,this.hdr?gl.HALF_FLOAT:gl.UNSIGNED_BYTE,null);const P=(a,b)=>gl.texParameteri(gl.TEXTURE_2D,a,b);
    P(gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_LINEAR);P(gl.TEXTURE_MAG_FILTER,gl.LINEAR);P(gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);P(gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);return T}
  to(t,w,h){const gl=this.gl;gl.bindFramebuffer(gl.FRAMEBUFFER,this.fb);gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.COLOR_ATTACHMENT0,gl.TEXTURE_2D,t,0);gl.viewport(0,0,w,h)}
  forget(d){const H=this.hist.get(d),s=this.sim.get(d),gl=this.gl;if(H)H.t.forEach(t=>gl.deleteTexture(t));if(s)[...s.a,...s.b].forEach(t=>gl.deleteTexture(t));this.hist.delete(d);this.sim.delete(d)}
  // porta il pannello a piena risoluzione accumulando i fotogrammi
  resolve(d,T,w,h){const gl=this.gl;let H=this.hist.get(d),fresh=0;
    if(!H||H.w!==w||H.h!==h){if(H)H.t.forEach(t=>gl.deleteTexture(t));fresh=1;H={w,h,t:[0,1,2].map(n=>{const t=gl.createTexture();gl.activeTexture(gl.TEXTURE5);gl.bindTexture(gl.TEXTURE_2D,t);gl.texImage2D(gl.TEXTURE_2D,0,this.hdr?gl.RGBA16F:gl.RGBA8,n>1?Math.max(8,w>>3):w,n>1?Math.max(8,h>>3):h,0,gl.RGBA,this.hdr?gl.HALF_FLOAT:gl.UNSIGNED_BYTE,null);
        const P=(a,b)=>gl.texParameteri(gl.TEXTURE_2D,a,b);P(gl.TEXTURE_MIN_FILTER,gl.LINEAR);P(gl.TEXTURE_MAG_FILTER,gl.LINEAR);P(gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);P(gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);return t})};this.hist.set(d,H)}
    gl.activeTexture(gl.TEXTURE5);gl.bindTexture(gl.TEXTURE_2D,T.t);gl.generateMipmap(gl.TEXTURE_2D);const ed=this.size(4,T.w,T.h);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.NEAREST);gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.NEAREST);const G=this.prog('edges');gl.useProgram(G.p);gl.uniform1i(G.u('uCur'),5);this.to(ed.t,T.w,T.h);gl.drawArrays(gl.TRIANGLES,0,3);
    const P=this.prog('resolve');gl.useProgram(P.p);gl.activeTexture(gl.TEXTURE6);gl.bindTexture(gl.TEXTURE_2D,H.t[0]);
    gl.uniform1i(P.u('uCur'),4);gl.uniform1i(P.u('uHist'),6);gl.uniform2f(P.u('uOut'),w,h);gl.uniform2f(P.u('uJit'),...this.jit);gl.uniform1f(P.u('uFresh'),fresh||!this.taa?1:0);
    this.to(H.t[1],w,h);gl.drawArrays(gl.TRIANGLES,0,3);[H.t[0],H.t[1]]=[H.t[1],H.t[0]];
    const B=this.prog('bloom'),bw=Math.max(8,w>>3),bh=Math.max(8,h>>3);gl.useProgram(B.p);gl.uniform1i(B.u('uCur'),5);gl.uniform2f(B.u('uOut'),bw,bh);this.to(H.t[2],bw,bh);gl.drawArrays(gl.TRIANGLES,0,3);return H.t}
  // fa avanzare il fluido di un pannello (chiave = oggetto PanelDyn)
  fluid(d){const gl=this.gl;let s=this.sim.get(d);
    if(!s){const mk=(n,c)=>{const t=gl.createTexture();gl.activeTexture(gl.TEXTURE5);gl.bindTexture(gl.TEXTURE_2D,t);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA16F,n,n,0,gl.RGBA,gl.HALF_FLOAT,null);
        const P=(a,b)=>gl.texParameteri(gl.TEXTURE_2D,a,b);P(gl.TEXTURE_MIN_FILTER,gl.LINEAR);P(gl.TEXTURE_MAG_FILTER,gl.LINEAR);P(gl.TEXTURE_WRAP_S,gl.REPEAT);P(gl.TEXTURE_WRAP_T,gl.REPEAT);
        this.to(t,n,n);gl.clearColor(...c);gl.clear(gl.COLOR_BUFFER_BIT);return t};
      s={a:[mk(192,[0,0,1,0]),mk(192,[0,0,1,0])],b:[mk(384,[.3,.3,0,0]),mk(384,[.3,.3,0,0])]};this.sim.set(d,s)}
    const bind=(u,t)=>{gl.activeTexture(gl.TEXTURE0+u);gl.bindTexture(gl.TEXTURE_2D,t)};
    for(const k of d.steps){let P=this.prog('simA');gl.useProgram(P.p);gl.uniform4fv(P.u('uE[0]'),k.E);gl.uniform3fv(P.u('uF[0]'),k.G);gl.uniform1f(P.u('uVisc'),k.visc);gl.uniform1i(P.u('uA'),5);
      for(let n=0;n<2;n++){bind(5,s.a[0]);this.to(s.a[1],192,192);gl.drawArrays(gl.TRIANGLES,0,3);s.a.reverse()}
      P=this.prog('simB');gl.useProgram(P.p);gl.uniform4fv(P.u('uE[0]'),k.E);gl.uniform3fv(P.u('uF[0]'),k.G);gl.uniform1i(P.u('uA'),5);gl.uniform1i(P.u('uBt'),6);gl.uniform1f(P.u('uBass'),k.bass);
      for(let n=0;n<2;n++){gl.uniform4fv(P.u('uDrop'),n?[0,0,1,0]:k.drop);bind(5,s.a[0]);bind(6,s.b[0]);this.to(s.b[1],384,384);gl.drawArrays(gl.TRIANGLES,0,3);s.b.reverse()}}
    d.steps.length=0;return s.b[0]}
  module(p,d,T,w,h,zoom,light){const gl=this.gl,id=this.core.modules[p.mod][0],sim=this.core.sim.includes(id)&&this.hdr?this.fluid(d):null;if(!sim)d.steps.length=0;
    const field=/relief\(/.test(this.SH[id]),set=P=>{
      gl.uniform2f(P.u('uRes'),w,h);gl.uniform2f(P.u('uJit'),...this.jit);gl.uniform1f(P.u('uT'),d.t);gl.uniform1f(P.u('uHit'),d.hit);gl.uniform1f(P.u('uSpr'),d.spr);gl.uniform1f(P.u('uGira'),d.gira);gl.uniform1f(P.u('uZoom'),zoom*Math.pow(2,(p.zoom-.5)*2)*fit(p));
      gl.uniform1f(P.u('uLight'),light);gl.uniform1i(P.u('uMat'),p.mat);gl.uniform4fv(P.u('uB'),d.b);gl.uniform1fv(P.u('uSpec[0]'),sp);gl.uniform4fv(P.u('uBl[0]'),d.bl);gl.uniform4fv(P.u('uImp'),d.imp)},sp=blurSpec(d.spec);
    if(field){if(!this.hm){this.hm=gl.createTexture();gl.activeTexture(gl.TEXTURE7);gl.bindTexture(gl.TEXTURE_2D,this.hm);gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA16F,384,384,0,gl.RGBA,gl.HALF_FLOAT,null);
        const Z=(a,b)=>gl.texParameteri(gl.TEXTURE_2D,a,b);Z(gl.TEXTURE_MIN_FILTER,gl.LINEAR);Z(gl.TEXTURE_MAG_FILTER,gl.LINEAR);Z(gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);Z(gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE)}
      const K=this.prog('bake:'+id);gl.useProgram(K.p);gl.activeTexture(gl.TEXTURE7);gl.bindTexture(gl.TEXTURE_2D,null);if(sim){gl.activeTexture(gl.TEXTURE6);gl.bindTexture(gl.TEXTURE_2D,sim);gl.uniform1i(K.u('uSimB'),6)}
      set(K);this.to(this.hm,384,384);gl.drawArrays(gl.TRIANGLES,0,3)}
    const P=this.prog(id);gl.useProgram(P.p);if(field){gl.activeTexture(gl.TEXTURE7);gl.bindTexture(gl.TEXTURE_2D,this.hm);gl.uniform1i(P.u('uHm'),7)}
    if(sim){gl.activeTexture(gl.TEXTURE6);gl.bindTexture(gl.TEXTURE_2D,sim);gl.uniform1i(P.u('uSimB'),6)}
    this.to(T.t,w,h);
    set(P);
    gl.uniform3fv(P.u('uC[0]'),this.core.palettes[p.pal].slice(1).flatMap(c=>lin(hex(c))));if(this.sc){gl.enable(gl.SCISSOR_TEST);gl.scissor(...this.sc)}gl.drawArrays(gl.TRIANGLES,0,3);gl.disable(gl.SCISSOR_TEST)}
  halton(n){const hal=(i,b)=>{let f=1,r=0;while(i>0){f/=b;r+=f*(i%b);i=Math.floor(i/b)}return r-.5};return[hal(n,2),hal(n,3)]}
  draw(S,d,i,T,w,h){const mv=S.g.move;this.module(S.p[i],d,T,w,h,1+mv*.14*d.spr,(S.g.light-.5)*4+d.t*.1*S.g.light+.35*mv*d.spr)}
  pose(S,d,r,i,t,one,Q){const mv=S.g.move;if(one)Q.push(0,0,0,0);else{const s=i%2?-1:1;Q.push(mv*(.16*Math.sin(t*.5+i*2.1)+.12*d.spr*Math.sin(i*3.7)),mv*(.2*Math.sin(t*.41+i*1.7+1)+.16*s*d.spr),mv*(.28*d.spr-.12),0);r[1]+=mv*.03*Math.sin(t*.6+i*2.6)}}
  render(S,dyn,W,H,q,time,target=null){
    const R=layoutRects(S.layout,W,H),ms=Math.min(W,H),one=R.length===1,Q=[],res=[];this.jit=this.taa?this.halton(1+this.fr++%16):[0,0];
    R.forEach((r,i)=>{const d=dyn[i],w=Math.max(16,Math.round(r[2]*ms*q)),h=Math.max(16,Math.round(r[3]*ms*q)),T=this.size(i+this.slot,w,h);
      this.draw(S,d,i,T,w,h);res.push(this.resolve(d,T,Math.max(16,Math.round(r[2]*ms)),Math.max(16,Math.round(r[3]*ms))));this.pose(S,d,r,i,time,one,Q)});
    this.comp(S,R,Q,res,W,H,time,target);return R}
  comp(S,R,Q,res,W,H,time,target){const gl=this.gl,one=R.length===1;
    gl.bindFramebuffer(gl.FRAMEBUFFER,target);gl.viewport(0,0,W,H);const P=this.prog('composite');gl.useProgram(P.p);
    const pal=this.core.palettes[S.p[0].pal].slice(1).map(hex),bg=[[0,0,0],pal[1].map((x,k)=>x*.28+pal[0][k]*.5),[.96,.96,.95],[0,.69,.25]][S.bg];
    for(let i=0;i<4;i++){gl.activeTexture(gl.TEXTURE0+i);gl.bindTexture(gl.TEXTURE_2D,res[Math.min(i,res.length-1)][0]);gl.activeTexture(gl.TEXTURE8+i);gl.bindTexture(gl.TEXTURE_2D,res[Math.min(i,res.length-1)][2]);gl.uniform1i(P.u('uBlo'+i),8+i);gl.uniform1i(P.u('uTex'+i),i)}
    gl.uniform2f(P.u('uRes'),W,H);gl.uniform4fv(P.u('uP[0]'),R.flat());gl.uniform4fv(P.u('uQ[0]'),Q);gl.uniform1i(P.u('uN'),R.length);gl.uniform1i(P.u('uMir'),S.mir||0);gl.uniform3fv(P.u('uBg'),bg);
    gl.uniform1f(P.u('uGlow'),S.g.glow*2);gl.uniform1f(P.u('uLens'),S.g.lens);gl.uniform1f(P.u('uTime'),time%100);gl.uniform1f(P.u('uRound'),one?0:.03);
    gl.drawArrays(gl.TRIANGLES,0,3)}
  // Un fotogramma vero alla risoluzione chiesta, qualunque sia lo schermo: N campioni per pixel, calcolati a riquadri
  async still(S,dyn,W,H,N,time,tick){const gl=this.gl,R=layoutRects(S.layout,W,H),ms=Math.min(W,H),one=R.length===1,Q=[],res=[],own=[];
    const mk=(w,h)=>{const t=gl.createTexture();own.push(t);gl.activeTexture(gl.TEXTURE5);gl.bindTexture(gl.TEXTURE_2D,t);gl.texImage2D(gl.TEXTURE_2D,0,this.hdr?gl.RGBA16F:gl.RGBA8,w,h,0,gl.RGBA,this.hdr?gl.HALF_FLOAT:gl.UNSIGNED_BYTE,null);for(const[a,b]of[[gl.TEXTURE_MIN_FILTER,gl.LINEAR],[gl.TEXTURE_MAG_FILTER,gl.LINEAR],[gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE],[gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE]])gl.texParameteri(gl.TEXTURE_2D,a,b);return t};
    try{const sum=mk(W,H),D=R.map(r=>[Math.round(r[2]*ms),Math.round(r[3]*ms)]);D.forEach(([w,h],i)=>{const T=this.size(i,w,h);res.push([T.t,0,mk(Math.max(8,w>>3),Math.max(8,h>>3))])});
      R.forEach((r,i)=>this.pose(S,dyn[i],r,i,time,one,Q));const G=768,tot=N*D.reduce((a,[w,h])=>a+Math.ceil(w/G)*Math.ceil(h/G),0);let k=0;
      for(let n=0;n<N;n++){
        for(let i=0;i<R.length;i++){const[w,h]=D[i];for(let y=0;y<h;y+=G)for(let x=0;x<w;x+=G){this.jit=this.halton(1+n);this.sc=[x,y,Math.min(G,w-x),Math.min(G,h-y)];this.draw(S,dyn[i],i,this.tex[i],w,h);this.sc=null;gl.flush();await tick(++k/tot)}
          gl.activeTexture(gl.TEXTURE5);gl.bindTexture(gl.TEXTURE_2D,this.tex[i].t);gl.generateMipmap(gl.TEXTURE_2D);const B=this.prog('bloom'),bw=Math.max(8,w>>3),bh=Math.max(8,h>>3);gl.useProgram(B.p);gl.uniform1i(B.u('uCur'),5);gl.uniform2f(B.u('uOut'),bw,bh);this.to(res[i][2],bw,bh);gl.drawArrays(gl.TRIANGLES,0,3)}
        this.to(sum,W,H);gl.enable(gl.BLEND);gl.blendColor(0,0,0,1/(n+1));gl.blendFunc(gl.CONSTANT_ALPHA,gl.ONE_MINUS_CONSTANT_ALPHA);this.comp(S,R,Q,res,W,H,time,this.fb);gl.disable(gl.BLEND)}
      const c=gl.canvas,w0=c.width,h0=c.height;c.width=W;c.height=H;this.SH.copy='out vec4 o;uniform sampler2D uA;void main(){o=vec4(texelFetch(uA,ivec2(gl_FragCoord.xy),0).rgb,1);}';const C=this.prog('copy');gl.bindFramebuffer(gl.FRAMEBUFFER,null);gl.viewport(0,0,W,H);gl.useProgram(C.p);gl.activeTexture(gl.TEXTURE5);gl.bindTexture(gl.TEXTURE_2D,sum);gl.uniform1i(C.u('uA'),5);gl.drawArrays(gl.TRIANGLES,0,3);
      if(gl.getError()||c.width!==W||gl.drawingBufferWidth!==W){c.width=w0;c.height=h0;throw Error('memoria')}
      const b=await new Promise(ok=>c.toBlob(ok,'image/png'));c.width=w0;c.height=h0;if(!b)throw Error('memoria');return b}
    finally{own.forEach(t=>gl.deleteTexture(t));this.sc=null;gl.disable(gl.BLEND)}}
}
// Brano demo originale, sintetizzato: 140 BPM mezzo tempo, 8 battute, loop
function demoTrack(sr){
  const beat=60/140,N=Math.round(32*beat*sr),L=new Float32Array(N),Rr=new Float32Array(N),T=6.2831853,at=b=>Math.round(b*beat*sr);
  let sd=7;const rnd=()=>(sd=(sd*16807)%2147483647)/1073741823.5-1,mt=m=>440*Math.pow(2,(m-69)/12),kicks=[],duck=new Float32Array(N).fill(1);
  for(let b=0;b<8;b++){kicks.push(b*4);if(b%2)kicks.push(b*4+2.5);if(b%4===3)kicks.push(b*4+3.5)}
  const snares=[...Array(8).keys()].map(b=>b*4+2).concat([30.5,31,31.25,31.5,31.75]);
  for(const k of[...kicks,...snares])for(let i=0;i<beat*.55*sr;i++){const j=at(k)+i;if(j<N)duck[j]=Math.min(duck[j],Math.pow(i/(beat*.55*sr),1.4))}
  // growl: FM con vocale che si apre a ritmi diversi
  const pat=[[0,1,4],[1,.5,0],[1.5,.5,6],[2.5,.5,3],[3,1,8]],notes=[29,29,32,29,29,29,27,36];
  for(let b=0;b<8;b++)pat.forEach(([o,d,r],pi)=>{const f=mt(notes[b]+(pi===2?12:pi===3&&b%2?7:0)),s=at(b*4+o),n=Math.round(d*beat*sr*.94);let l1=0,b1=0,l2=0,b2=0,p=0,q=0;
    for(let i=0;i<n&&s+i<N;i++){const t=i/sr,x=t/beat,lf=r?.5-.5*Math.cos(T*x*r*.5):Math.exp(-t*9),e=Math.min(1,i/90,(n-i)/300);
      p+=f/sr;q+=f*(pi%2?1.5:2)/sr;const raw=Math.tanh(3*Math.sin(T*p*2+(1.5+6*lf)*Math.sin(T*q)+1.5*Math.sin(T*p)));
      const c1=2*Math.sin(Math.PI*(280+1100*lf)/sr),c2=2*Math.sin(Math.PI*(900+2600*lf)/sr);
      l1+=c1*b1;b1+=c1*(raw-l1-.35*b1);l2+=c2*b2;b2+=c2*(raw-l2-.3*b2);
      const g=Math.tanh((b1*.9+b2*.75+raw*.12)*1.5)*.34*e*duck[s+i],sub=Math.sin(T*p)*.34*e*duck[s+i],w=b2*.16*e*duck[s+i];L[s+i]+=g+sub+w;Rr[s+i]+=g+sub-w}});
  for(const k of kicks){let p=0;for(let i=0;i<sr*.28&&at(k)+i<N;i++){const t=i/sr;p+=(48+230*Math.exp(-t*48))/sr;const v=Math.tanh(Math.sin(T*p)*2)*Math.exp(-t*10)*.8+(i<90?rnd()*.3:0);L[at(k)+i]+=v;Rr[at(k)+i]+=v}}
  for(const k of snares){const a=k>30&&k!==31?.5:1;let p=0;for(let i=0;i<sr*.3&&at(k)+i<N;i++){const t=i/sr;p+=(190+120*Math.exp(-t*60))/sr;const b=Math.sin(T*p)*Math.exp(-t*20)*.55;L[at(k)+i]+=a*(b+rnd()*Math.exp(-t*15)*.42);Rr[at(k)+i]+=a*(b+rnd()*Math.exp(-t*15)*.42)}}
  for(let s=0;s<64;s++){if(s%8===4)continue;const tr=s%16>12?3:1;for(let h=0;h<tr;h++){let l=0;const st=at(s/2+h/6);for(let i=0;i<sr*.045&&st+i<N;i++){const n=rnd(),v=(n-l)*.1*Math.exp(-i/sr*75);l=n;L[st+i]+=v*(s%2?.5:1);Rr[st+i]+=v*(s%2?1:.5)}}}
  for(let i=0;i<N;i++){L[i]=Math.tanh(L[i]*1.25)*.88;Rr[i]=Math.tanh(Rr[i]*1.25)*.88}return[L,Rr]
}
