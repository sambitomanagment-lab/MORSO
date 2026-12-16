# Rende i pezzi dell'interfaccia in 3D (ray marching, 36 campioni per pixel) e li salva come PNG trasparenti
import base64,pathlib,sys
from playwright.sync_api import sync_playwright
G=pathlib.Path(__file__).parent/'r'
FS=r'''#version 300 es
precision highp float;out vec4 o;uniform vec2 R;uniform float S;uniform int K,PASS;uniform vec2 B;uniform vec3 Q;
const float PI=3.14159265;
float h1(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float box2(vec2 p,vec2 b,float r){vec2 q=abs(p)-b+r;return length(max(q,0.))+min(max(q.x,q.y),0.)-r;}
float smax(float a,float b,float k){float h=max(k-abs(a-b),0.)/k;return max(a,b)+h*h*k*.25;}
float smin(float a,float b,float k){return -smax(-a,-b,k);}
// K 0 manopola, 1 ghiera, 2 tasto, 3 goccia, 4 rec, 5 incavo tondo, 6 anello campione
int mid;
float map(vec3 p){float r=length(p.xy);mid=0;
  if(K==0){vec2 q=vec2(r,p.z);float sk=box2(q-vec2(0.,.07),vec2(1.,.07),.05);float sl=.80-.13*smoothstep(.1,.72,p.z)+.05*exp(-pow((p.z-.14)*9.,2.));float body=max((r-sl)*.97,abs(p.z-.38)-.36);body=smax((r-sl)*.97,p.z-.74,.09);body=max(body,-p.z);
    float dish=3.2-length(p-vec3(0,0,.74+3.2-.075));float d=smax(body,dish*1.,.045);float a=min(sk,d);mid=sk<d?1:(dish>-.03&&r<.66?2:0);return a*.8;}
  if(K==1){vec2 q=vec2(r-1.,p.z-.06);float a=length(q*vec2(1.,1.15))-.075;a=smin(a,box2(vec2(r-1.,p.z),vec2(.12,.025),.02),.05);float lip=box2(vec2(r-.89,p.z-.0),vec2(.045,.05),.03);mid=lip<a?1:0;return min(a,lip)*.8;}
  if(K==2){float d=box2(p.xy,B,min(B.y,.34)),z=abs(p.z)-.2;d=smax(d,z-.03*(1.-pow(abs(p.y)/B.y,2.)),.17);return d*.8;}
  if(K==3) return length(p-vec3(0,0,.72))-.8;
  if(K==4){vec2 q=vec2(r-1.04,p.z-.05);float a=length(q*vec2(1.,1.1))-.09,d=length(p-vec3(0,0,-1.02))-1.5;d=smax(d,r-.9,.08);mid=d<a?3:0;return min(a,d)*.8;}
  if(K==6){return (length(vec2(r-1.,p.z-.03)*vec2(1.,1.))-.075)*.9;}
  return 1.;}
vec3 nor(vec3 p){vec2 e=vec2(.0012,0);return normalize(vec3(map(p+e.xyy)-map(p-e.xyy),map(p+e.yxy)-map(p-e.yxy),map(p+e.yyx)-map(p-e.yyx)));}
float bar(float x,float w,float s){return smoothstep(w+s,w-s,abs(x));}
// studio: softbox grande in alto a sinistra, striscia a destra, fondo scuro
vec3 env(vec3 d,float s){float g=.5+.5*d.y;vec3 c=mix(vec3(.018),vec3(.11,.112,.118),g*g);
  vec3 a=normalize(vec3(-.42,.78,.62)),u=normalize(cross(a,vec3(0,0,1))),v=cross(u,a);float k=dot(d,a);if(k>0.){vec2 q=vec2(dot(d,u),dot(d,v))/k;c+=vec3(2.5,2.5,2.45)*bar(q.x,.62,.1+s)*bar(q.y,.3,.08+s)*(.7+.3*q.x);}
  c+=vec3(.9,.95,1.05)*bar(d.x-.86,.07,.05+s)*bar(d.y+.05,.5,.25+s);c+=.55*bar(d.y+.84,.06,.06+s)*bar(d.x,.5,.3);c+=.35*bar(d.z-1.,.16,.2+s)*.6;return c;}
float march(vec3 ro,vec3 rd,float far){float t=0.;for(int i=0;i<110;i++){float d=map(ro+rd*t);if(d<.0006)return t;t+=d;if(t>far)break;}return -1.;}
float ao(vec3 p,vec3 n){float s=0.,k=1.;for(int i=1;i<6;i++){float h=.045*float(i);s+=(h-map(p+n*h))*k;k*=.72;}return clamp(1.-1.5*s,0.,1.);}
void main(){vec2 f=gl_FragCoord.xy;vec4 acc=vec4(0);
 float gA=1.;for(int s=0;s<36;s++){vec2 j=(vec2(s%6,s/6)+vec2(h1(f+float(s)),h1(f.yx-float(s))))/6.;vec2 u=(2.*(f+j)-R)/S;vec3 ro=vec3(u,4.),rd=vec3(0,0,-1);vec4 c=vec4(0);
  float t=K==5?-1.:march(ro,rd,4.);vec3 p=ro+rd*max(t,0.);bool obj=t>0.&&p.z>.002;
  if(obj){map(p);int m=mid;vec3 n=nor(p);float a=ao(p,n);vec3 r=reflect(rd,n);float fr=pow(1.-clamp(n.z,0.,1.),4.);vec3 col;float rim=0.;
   float b=march(p+n*.02,r,1.5);float oc=b>0.?.25:1.;
   if(K==0){float rr=length(p.xy),th=atan(p.y,p.x);
     if(m==2){float gr=h1(vec2(floor(rr*210.),3.))*.5+h1(vec2(floor(rr*90.),7.))*.5;float an=pow(abs(cos(th-2.06)),22.)+.55*pow(abs(cos(th-.5)),30.);col=vec3(.030,.031,.034)+vec3(.085)*an*(.8+.4*gr)*smoothstep(.0,.2,rr)+vec3(.006)*gr;col+=env(r,.3)*.05;col*=.75+.35*dot(n,normalize(vec3(-.4,.7,.6)));}
     else if(m==1) col=env(r,.16)*.16+vec3(.012);
     else {col=env(r,.03)*(.5+.5*fr)*oc+vec3(.02);}
     rim=pow(clamp(dot(n,normalize(vec3(0.,-1.,.12))),0.,1.),1.6)*(m==2?.0:1.);}
   else if(K==1){col=(m==1?env(r,.1)*.12+vec3(.006):env(r,.03)*(.42+.4*fr)+vec3(.01));rim=m==1?0.:pow(clamp(dot(n,normalize(vec3(0.,-1.,.1))),0.,1.),1.8);}
   else if(K==2){float gr=h1(floor(f*.5)*vec2(.02,1.));float dif=max(dot(n,normalize(vec3(-.35,.8,.75))),0.);col=vec3(1.);float ed=pow(1.-clamp(n.z,0.,1.),1.2);float sh=.5+.5*p.y/B.y;gA=clamp(.13+.16*smoothstep(.45,1.,sh)+.75*ed*smoothstep(-.3,.7,n.y)+.25*ed,0.,.95);rim=pow(clamp(dot(n,normalize(vec3(0.,-1.,.1))),0.,1.),1.5);}
   else if(K==3){col=env(r,.015)*(.8+.2*fr)*oc+vec3(.012);rim=pow(clamp(dot(n,normalize(vec3(0.,-1.,.25))),0.,1.),2.);}
   else if(K==4){if(m==3){float dif=max(dot(n,normalize(vec3(-.35,.75,.7))),0.);float rr=length(p.xy);col=vec3(.62,.012,.02)*(.12+.75*dif*dif)+vec3(.8,.05,.03)*.35*smoothstep(.2,.95,rr)*(.5-.5*p.y)+env(r,.03)*(.05+.9*fr);}else col=env(r,.03)*(.42+.4*fr)+vec3(.01);rim=m==3?0.:pow(clamp(dot(n,normalize(vec3(0.,-1.,.1))),0.,1.),1.8);}
   else {col=env(r,.03)*(.8+.2*fr);rim=pow(clamp(dot(n,normalize(vec3(0.,-1.,.1))),0.,1.),1.6);}
   col*=mix(.35,1.,a);c=PASS==1?vec4(vec3(1.),clamp(rim,0.,1.)):vec4(col,K==2?gA:1.);
  } else if(PASS==0){                                  // ombra morbida sulla lastra
   float q=0.;vec3 w=vec3(u,.004);
   if(K==5){float r=length(u);float d=r-1.;c=vec4(vec3(.004),.82*smoothstep(.03,-.02,d));vec3 hi=vec3(1.);float lw=.3*smoothstep(.1,-1.,u.y)*smoothstep(.035,0.,abs(d-.03));c=vec4(mix(c.rgb,hi,lw/max(lw+c.a*(1.-lw),.001)),lw+c.a*(1.-lw));if(d<0.)c.rgb+=.05*smoothstep(.0,-1.,u.y)*smoothstep(-.35,0.,d);}
   else{for(int k=0;k<10;k++){float e=float(k);vec3 l=normalize(vec3(-.42,.78,.95)+.5*vec3(h1(f+e*3.1+float(s))-.5,h1(f.yx+e*1.7-float(s))-.5,0.));q+=march(w+l*.01,l,3.)>0.?1.:0.;}q/=10.;float cont=exp(-max(map(vec3(u,.03)),0.)*9.);c=vec4(vec3(0),clamp(.62*q+.45*cont,0.,.9)*smoothstep(0.,.16,min(min(f.x,R.x-f.x),min(f.y,R.y-f.y))/(.5*S))*(K==2?.75:1.));}
  }
  c.rgb*=c.a;acc+=c;}
 acc/=36.;vec3 x=acc.a>0.?acc.rgb/acc.a:vec3(0);x=x*(2.51*x+.03)/(x*(2.43*x+.59)+.14);x=pow(clamp(x,0.,1.),vec3(1./2.2));x+=(h1(f*1.37)-.5)/255.;o=vec4(x*acc.a,acc.a);}'''
H='''<canvas id=c></canvas><script>const g=c.getContext('webgl2',{alpha:true,premultipliedAlpha:true,preserveDrawingBuffer:true}),s=(t,x)=>{const q=g.createShader(t);g.shaderSource(q,x);g.compileShader(q);if(!g.getShaderParameter(q,g.COMPILE_STATUS))console.log(g.getShaderInfoLog(q));return q};let P;
function init(f){P=g.createProgram();g.attachShader(P,s(g.VERTEX_SHADER,`#version 300 es
void main(){gl_Position=vec4(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.,0,1);}`));g.attachShader(P,s(g.FRAGMENT_SHADER,f));g.linkProgram(P);g.useProgram(P)}
function go(w,h,S,k,ps,bx,by){c.width=w;c.height=h;g.viewport(0,0,w,h);const u=n=>g.getUniformLocation(P,n);g.uniform2f(u('R'),w,h);g.uniform1f(u('S'),S);g.uniform1i(u('K'),k);g.uniform1i(u('PASS'),ps);g.uniform2f(u('B'),bx,by);g.clearColor(0,0,0,0);g.clear(16384);g.drawArrays(4,0,3);return c.toDataURL()}</script>'''
# nome: larghezza, altezza, pixel per unita' (x2), tipo, semi-dimensioni del tasto
J={'knob':(264,264,172,0,0,0),'ring':(660,660,520,1,0,0),'bead':(96,96,60,3,0,0),'rec':(480,480,380,4,0,0),'sock':(168,168,140,5,0,0),'halo':(180,180,140,6,0,0)}
for n,(w,h) in {'cap2':(174,40),'cap3':(114,40),'cap4':(84,40),'cap5':(174,34),'cap1':(44,28)}.items(): J[n]=((w+24)*3,(h+24)*3,3*h,2,w/h,1.)
with sync_playwright() as p:
  b=p.chromium.launch(args=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']);g=b.new_page();g.on('console',lambda m:print(m.text[:900]) if 'Driver' not in m.text else 0);g.set_content(H);g.evaluate('f=>init(f)',FS)
  for n,(w,h,S,k,bx,by) in J.items():
    for ps in (0,1):
      if ps and n=='sock':continue
      (G/(n+('_l' if ps else '')+'.png')).write_bytes(base64.b64decode(g.evaluate('a=>go(...a)',[w,h,S,k,ps,bx,by]).split(',')[1]))
