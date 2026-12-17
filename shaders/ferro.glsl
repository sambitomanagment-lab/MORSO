// Ferrofluido: una massa liscia dove i magneti, muovendosi, tirano su foreste di aculei
const float N=420., PHI=1.61803399;
vec3 turn(vec3 p){ p.xz*=rot(uT*.16+uGira); p.yz*=rot(.35*sin(uT*.21)); return p; }
float field(vec3 n){
  vec3 a=normalize(vec3(sin(uT*.47),.8*sin(uT*.39+1.),cos(uT*.47))), b=normalize(vec3(cos(uT*.33+2.),.9*cos(uT*.41),sin(uT*.36+2.))), c=normalize(vec3(sin(uT*.29+4.),-.7+.5*sin(uT*.5),cos(uT*.31+4.)));
  return (.25+1.1*uB.x+.7*max(uSpr,0.))*smoothstep(.25,.98,dot(n,a))+(.2+1.1*uB.y)*smoothstep(.35,.98,dot(n,b))+(.15+1.2*uB.z+.4*uHit)*smoothstep(.45,.98,dot(n,c));
}
float spikes(vec3 p,float m){                        // reticolo di Fibonacci: i quattro aculei piu' vicini
  float ph=min(atan(p.y,p.x),3.14159265), ct=p.z, k=max(2.,floor(log(N*3.14159265*2.23606798*(1.-ct*ct)+1e-4)/log(PHI*PHI)));
  float Fk=pow(PHI,k)/2.23606798; vec2 F=floor(vec2(Fk,Fk*PHI)+.5), ka=-2.*F/N, kb=TAU*fract((F+1.)*PHI)-TAU*(PHI-1.);
  mat2 iB=mat2(ka.y,-ka.x,-kb.y,kb.x)/(ka.y*kb.x-ka.x*kb.y); vec2 c=floor(iB*vec2(ph,ct-(1.-1./N))); float s=0.;
  for(int i=0;i<4;i++){
    float z=dot(ka,vec2(i&1,i>>1)+c)+(1.-1./N); z=clamp(z,-1.,1.)*2.-z; float j=floor(N*.5-z*N*.5); float f=TAU*fract(j*(PHI-1.)); z=1.-(2.*j+1.)/N; float q=sqrt(max(1.-z*z,0.));
    vec3 d=vec3(cos(f)*q,sin(f)*q,z)-p; s=max(s,exp(-sqrt(dot(d,d)*N+.06)*1.25));
  }
  return s;
}
float map(vec3 p){
  p=turn(p); float l=length(p); if(l>1.85) return l-1.7; vec3 n=p/max(l,1e-3);
  float w=.1*sin(n.x*2.6+uT*.8)*sin(n.y*2.3-uT*.6)+.07*sin(n.z*3.1+uT*.7+n.x*2.)+.07*uSpr*(1.5*n.y*n.y-.5);
  float m=min(field(n),1.5); float h=m*.13+(m>.02?spikes(n,m)*m*.6:0.);
  h=1.02*h/(.62+h)*.92;                             // gli aculei si allungano ma restano in quadro
  return (l-.8-w-h)*.42;
}
float tintAt(vec3 p){ p=turn(p); return clamp(field(normalize(p))*.7,0.,1.); }
void main(){
  gEx=1.9;                                          // nel vetro la faccia interna si legge liscia: niente rumore tra gli aculei
  vec2 u=screen()/fit()*1.16,t; vec3 ro=vec3(0,0,5.4), rd=normalize(vec3(u*.95,-3.1)), c=backdrop(u);
  if(ball(ro,rd,1.9,t)) c=object(ro,rd,c,t.x,t.y,1.);
  o=vec4(c,1);
}
