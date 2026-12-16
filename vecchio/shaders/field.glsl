uniform sampler2D uSimB;
// campionamento bicubico: superfici lisce anche in primissimo piano
vec4 tex3(vec2 u){
  vec2 s=vec2(textureSize(uSimB,0)), x=u*s-.5, f=fract(x); x-=f;
  vec2 f2=f*f,f3=f2*f, w0=(1.-f)*(1.-f)*(1.-f)/6., w1=(4.-6.*f2+3.*f3)/6., w2=(1.+3.*f+3.*f2-3.*f3)/6., w3=f3/6.;
  vec2 a=w0+w1,b=w2+w3, p=(x-.5+w1/a+.0)/s+.0/s, q=(x+1.5+w3/b)/s;
  return (textureLod(uSimB,vec2(p.x,p.y),0.)*a.x+textureLod(uSimB,vec2(q.x,p.y),0.)*b.x)*a.y+(textureLod(uSimB,vec2(p.x,q.y),0.)*a.x+textureLod(uSimB,vec2(q.x,q.y),0.)*b.x)*b.y;
}
float relief(vec2 p);
// Il rilievo viene calcolato una volta in una mappa e poi solo letto: stessa forma, molto meno lavoro
uniform sampler2D uHm; const float HD=13.;
float hm(vec2 p){ return textureLod(uHm,(p+vec2(0.,1.2))/HD+.5,0.).x; }
float gRough;
vec3 fieldNormal(vec2 p,float e){ return normalize(vec3(relief(p-vec2(e,0))-relief(p+vec2(e,0)),2.*e,relief(p-vec2(0,e))-relief(p+vec2(0,e)))); }
// come fieldNormal, ma misura anche quanto la superficie curva dentro un pixel
vec3 fieldNormalFp(vec2 p,float e,float fp){
  e=max(e,fp*.8); float l=relief(p-vec2(e,0)),r=relief(p+vec2(e,0)),b=relief(p-vec2(0,e)),t=relief(p+vec2(0,e)),c=relief(p);
  gRough=min((abs(l+r-2.*c)+abs(b+t-2.*c))/(e*e)*fp*.3,.3); return normalize(vec3(l-r,2.*e,b-t));
}
float traceField(vec3 ro,vec3 rd,float t,float far,float relax){
  float pt=t; for(int i=0;i<64;i++){ vec3 p=ro+rd*t; float h=p.y-hm(p.xz); if(h<0.||t>far) break; pt=t; t+=max(h*relax,.006+.002*t); }
  for(int i=0;i<6;i++){ float k=(pt+t)*.5; vec3 p=ro+rd*k; if(p.y<hm(p.xz)) t=k; else pt=k; } return t;
}
float fieldAO(vec2 p,float y,float r,float k){ return clamp(1.+k*(y-.25*(hm(p+vec2(r,.4*r))+hm(p-vec2(r,.4*r))+hm(p+vec2(-.4*r,r))+hm(p-vec2(-.4*r,r))))/r,0.,1.); }
// Riflesso campionato in quattro punti del pixel: bordi netti senza sfarfallio e senza sfocare la luce
vec3 envPx(vec3 rd,vec3 n,float r){
  vec3 a=dFdx(n),b=dFdy(n); float l=max(length(a),length(b)); if(l>.9){ a*=.9/l; b*=.9/l; }
  return (env(reflect(rd,normalize(n+.125*a+.375*b)),r)+env(reflect(rd,normalize(n-.375*a+.125*b)),r)+env(reflect(rd,normalize(n-.125*a-.375*b)),r)+env(reflect(rd,normalize(n+.375*a-.125*b)),r))*.25;
}
