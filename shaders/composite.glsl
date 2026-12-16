out vec4 o;
uniform vec2 uRes;
uniform sampler2D uTex0,uTex1,uTex2,uTex3,uBlo0,uBlo1,uBlo2,uBlo3;
uniform vec4 uP[4];         // centro xy, semi-dimensioni
uniform vec4 uQ[4];         // rot x, rot y, avanzamento
uniform int uN, uMir;
uniform vec3 uBg;
uniform float uGlow,uLens,uTime,uRound;
const float D=4.;
vec2 mir(vec2 p){ if(uMir>0) p.x=.5+abs(p.x-.5); if(uMir>1) p.y=.5+abs(p.y-.5); return p; }
vec3 tx(int i,vec2 p){ p=mir(p); return i==0?textureLod(uTex0,p,0.).rgb:i==1?textureLod(uTex1,p,0.).rgb:i==2?textureLod(uTex2,p,0.).rgb:textureLod(uTex3,p,0.).rgb; }
vec3 bl(int i,vec2 p){ p=mir(p); return i==0?textureLod(uBlo0,p,0.).rgb:i==1?textureLod(uBlo1,p,0.).rgb:i==2?textureLod(uBlo2,p,0.).rgb:textureLod(uBlo3,p,0.).rgb; }
vec3 tone(vec3 c){ c=max(c,0.)*.92; c=c*(2.51*c+.03)/(c*(2.43*c+.59)+.14); return pow(clamp(c,0.,1.),vec3(1./2.2)); }
vec3 pan(int i,vec2 p){
  vec2 d=p-.5; float r=dot(d,d); vec2 c=d*r*uLens*.011;        // dispersione solo ai bordi, come un obiettivo
  vec3 s=tx(i,p); if(dot(c,c)>4e-7) s=vec3(tx(i,p+c).r,s.g,tx(i,p-c).b);      // solo dove si vede
  vec3 g=bl(i,p);
  return (s+g*uGlow)*(1.-uLens*.55*r*1.4);
}
void main(){
  float ms=min(uRes.x,uRes.y); vec2 u=(2.*gl_FragCoord.xy-uRes)/ms; vec3 c=uBg;
  for(int i=0;i<uN;i++){
    vec4 P=uP[i],Q=uQ[i];
    float cx=cos(Q.x),sx=sin(Q.x),cy=cos(Q.y),sy=sin(Q.y);
    vec3 X=vec3(cy,0,-sy), Y=vec3(sy*sx,cx,cy*sx), N=cross(X,Y), C=vec3(P.xy,Q.z), rd=vec3(u,-D), ro=vec3(0,0,D);
    vec3 h=ro+rd*(dot(C-ro,N)/dot(rd,N))-C; vec2 l=vec2(dot(h,X),dot(h,Y));
    vec2 q=abs(l)-P.zw+uRound; float d=length(max(q,0.))+min(max(q.x,q.y),0.)-uRound, aa=2.2/ms;
    float m=uRound>0.?smoothstep(aa,0.,d):1.;
    if(m>0.) c=mix(c,tone(pan(i,clamp(l/P.zw*.5+.5,0.,1.))),m);
  }
  float n=fract(52.9829*fract(dot(gl_FragCoord.xy+fract(uTime)*61.,vec2(.06711056,.00583715))));
  o=vec4(c+(n-.5)*(1.2/255.+uLens*.025),1);
}
