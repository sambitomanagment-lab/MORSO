// Porta il calcolo alla risoluzione dello schermo seguendo la direzione delle linee (kernel orientato, tipo FSR)
// e somma fotogrammi campionati in punti diversi del pixel. La nuvola dei vicini limita le scie.
out vec4 o; uniform sampler2D uCur,uHist; uniform vec2 uOut,uJit; uniform float uFresh;
vec3 sq(vec3 c){ c=max(c,0.); return c/(1.+max(c.r,max(c.g,c.b))); }
vec2 dir; float len;
void way(float w,float a,float b,float c,float d,float e){   // sopra, sinistra, centro, destra, sotto
  vec2 g=vec2(d-b,e-a), m=max(vec2(max(abs(d-c),abs(c-b)),max(abs(e-c),abs(c-a))),1e-4), l=clamp(abs(g)/m,0.,1.);
  dir+=g*w; len+=dot(l,l)*w;
}
void main(){
  ivec2 s=textureSize(uCur,0); vec2 x=gl_FragCoord.xy/uOut*vec2(s)-uJit-.5; ivec2 b=ivec2(floor(x)); vec2 f=x-vec2(b);
  ivec2 O[12]=ivec2[12](ivec2(0,-1),ivec2(1,-1),ivec2(-1,0),ivec2(0,0),ivec2(1,0),ivec2(2,0),ivec2(-1,1),ivec2(0,1),ivec2(1,1),ivec2(2,1),ivec2(0,2),ivec2(1,2));
  vec3 C[12]; float l[12]; vec3 m=vec3(0),v=vec3(0);
  for(int i=0;i<12;i++){ C[i]=texelFetch(uCur,clamp(b+O[i],ivec2(0),s-1),0).rgb; l[i]=sqrt(dot(C[i],vec3(.3,.59,.11))); m+=C[i]; v+=C[i]*C[i]; }
  dir=vec2(0); len=0.;
  way((1.-f.x)*(1.-f.y),l[0],l[2],l[3],l[4],l[7]); way(f.x*(1.-f.y),l[1],l[3],l[4],l[5],l[8]);
  way((1.-f.x)*f.y,l[3],l[6],l[7],l[8],l[10]); way(f.x*f.y,l[4],l[7],l[8],l[9],l[11]);
  float q=dot(dir,dir); dir=q<3e-5?vec2(1,0):dir/sqrt(q); len*=.5; len*=len;
  vec2 st=vec2(1.+(1./max(abs(dir.x),abs(dir.y))-1.)*len,1.-.5*len); float lob=.5-.29*len, W=0.; vec3 a=vec3(0);
  for(int i=0;i<12;i++){
    vec2 d=vec2(O[i])-f; d=vec2(dot(d,dir),dot(d,vec2(-dir.y,dir.x)))*st; float r=min(dot(d,d),1./lob), A=.4*r-1., B=lob*r-1.; A=1.5625*A*A-.5625; float w=A*B*B; a+=C[i]*w; W+=w;
  }
  vec3 c=clamp(a/W,min(min(C[3],C[4]),min(C[7],C[8])),max(max(C[3],C[4]),max(C[7],C[8])));
  m/=12.; v=sqrt(max(v/12.-m*m,0.));
  vec3 h=sq(texelFetch(uHist,ivec2(gl_FragCoord.xy),0).rgb), k=clamp(h,m-v-.002,m+v+.002);
  // peso costante: un peso variabile da pixel a pixel disegnerebbe righe
  c=mix(k,c,uFresh>.5?1.:.33);
  o=vec4(c/max(1.-max(c.r,max(c.g,c.b)),.004),1);
}
