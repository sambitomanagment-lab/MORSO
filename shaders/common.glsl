out vec4 o;
uniform vec2 uRes, uJit;
uniform float uT, uHit, uSpr, uZoom, uLight, uGira;   // uSpr: molla con inerzia, oscilla dopo il colpo. uGira: sterzata accumulata dai colpi (radianti)
uniform vec4 uB;            // bassi, medi, alti, livello
uniform float uSpec[32];
uniform vec3 uC[4];         // fondo, gelatina B, gelatina A, luce principale (lineari)
uniform vec4 uBl[12];       // gocce simulate: posizione e raggio
uniform vec4 uImp;          // ultimo impatto (eta', forza), precedente (eta', forza)
uniform int uMat;           // 0 cromo 1 ossidiana 2 vetro 3 olio 4 gel 5 perla
#define TAU 6.2831853
mat2 rot(float a){ float c=cos(a), s=sin(a); return mat2(c,-s,s,c); }
// spettro letto con una spline: nessun gradino tra una banda e l'altra
float spec(float x){ x=clamp(x,0.,1.)*31.; int i=int(x+.5); float f=x-float(i)+.5; return uSpec[max(i-1,0)]*.5*(1.-f)*(1.-f)+uSpec[min(i,31)]*(.5+f-f*f)+uSpec[min(i+1,31)]*.5*f*f; }
float sspec(float x){ return spec(x); }   // lo spettro arriva gia' sfumato
float smin(float a,float b,float k){ float h=max(k-abs(a-b),0.)/k; return min(a,b)-h*h*h*k/6.; }
float hash(float n){ return fract(sin(n*127.1)*43758.5453); }
float lum(vec3 c){ return dot(c,vec3(.3,.6,.1)); }
float bar(float x,float w,float s){ return smoothstep(w+s,w-s,abs(x)); }

// Studio: un softbox sopra, due strisce colorate ai lati, un controluce. r = ruvidita'.
vec3 env(vec3 d,float r){
  d.xz*=rot(uLight); float s=.014+r*.9; vec3 bg=uC[0];
  vec3 c=bg*(.55+.45*d.y)+(uC[1]*(.5-.5*d.x)+uC[2]*(.5+.5*d.x))*.016;
  float e=1./(1.+r*2.2);
  if(d.y>.02){ vec2 q=d.xz/d.y-vec2(.25,.35); c+=uC[3]*(3.4*e)*bar(q.x,.95,s)*bar(q.y,.55,s)*(.55+.45*smoothstep(-1.,1.,q.x))*smoothstep(.02,.07,d.y); }
  if(d.x<-.02){ vec2 q=d.yz/-d.x; c+=uC[2]*(4.2*e)*bar(q.y-.25,.3,s)*bar(q.x-.1,1.7,s*1.5)*(.6+.4*smoothstep(-1.5,1.5,q.x))*smoothstep(.02,.07,-d.x); }
  if(d.x>.02){ vec2 q=d.yz/d.x; c+=uC[1]*(3.6*e)*bar(q.y+.15,.42,s)*bar(q.x+.15,1.3,s*1.5)*smoothstep(.02,.07,d.x); }
  if(d.z<-.02){ vec2 q=d.xy/-d.z; c+=mix(uC[2],uC[3],.5)*(1.6*e)*bar(q.y-.95,.12,s)*bar(q.x,1.6,s); }
  c*=1.-.85*bar(d.y+.28,.1,.06+r*.5)*smoothstep(.3,.8,lum(bg));   // bandiera nera per il set bianco
  return c;
}
vec3 backdrop(vec2 u){
  float b=lum(uC[0]);
  vec3 c=uC[0]*(1.-.1*dot(u,u)*b);
  c+=(uC[1]*.018*exp(-dot(u-vec2(.75,-.35),u-vec2(.75,-.35))*1.1)+uC[2]*.024*exp(-dot(u+vec2(.6,-.45),u+vec2(.6,-.45))*1.))*(1.+.8*uB.x+1.*uHit)*(1.-b*.85);
  return c;
}
float fit(){ return pow(max(uRes.x,uRes.y)/min(uRes.x,uRes.y),.32); }
vec2 screen(){ return (2.*(gl_FragCoord.xy+uJit)-uRes)/min(uRes.x,uRes.y)/uZoom; }
float gFoc=3.1, gF0=1e3, gF1=1e4;                     // focale e nebbia della scena
float px(){ return 1.9/min(uRes.x,uRes.y)/uZoom/gFoc; }  // lato di un pixel a distanza 1
vec3 film(float t,float c){ return .5+.5*cos(TAU*(t*(1.+.6*c)*vec3(1.,1.18,1.42)+vec3(0.,.08,.2))); }

// Superficie opaca lucida (usata anche dai campi d'altezza). ao 0..1, th = spessore apparente
vec3 surface(vec3 n,vec3 rd,vec3 refl,float ao,float th,float tint){
  float c=clamp(dot(-rd,n),0.,1.), f=pow(1.-c,5.); vec3 gel=mix(uC[2],uC[1],tint);
  if(uMat==0) return refl*mix(vec3(.9),vec3(1),f)*mix(.35,1.,ao);
  if(uMat==1) return refl*(.1+.9*f)*mix(.4,1.,ao)*1.6+gel*.006;
  if(uMat==3) return refl*(.16+.84*f+.9*film(th*1.2+n.y*.35+tint*.6,1.-c)*(.35+.65*(1.-c)))*mix(.3,1.,ao)+gel*.004;
  vec3 dif=env(n,1.)*.9;
  if(uMat==4) return gel*(dif*.4+.035+.38*pow(1.-c,2.2)+.42*th*th)*mix(.12,1.,ao*ao)+refl*(.045+.955*f);
  if(uMat==5) return (mix(vec3(.82),gel,.12)*dif*.62+film(.35+c*.8+tint*.3,0.)*.07)*mix(.25,1.,ao)+refl*(.07+.7*f);
  return refl*(.06+.94*f)+gel*(.05+.4*th)*mix(.3,1.,ao);
}
