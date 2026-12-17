vec4 g[12];                                              // gocce riportate dentro una sfera di raggio 1.2
float map(vec3 p){
  float d=1e3; for(int i=0;i<12;i++) d=smin(d,length(p-g[i].xyz)-g[i].w,.62);
  return d;
}
float tintAt(vec3 p){ return smoothstep(-.9,.9,p.y+.5*p.x); }
void main(){
  for(int i=0;i<12;i++){ vec3 b=uBl[i].xyz; float r=length(b)/1.2; r*=r; b/=sqrt(sqrt(1.+r*r)); b.xz*=rot(uGira); g[i]=vec4(b,uBl[i].w); }
  vec2 u=screen()/sqrt(fit())*1.22,t; vec3 ro=vec3(0,0,5.4), rd=normalize(vec3(u*.95,-3.1)), c=backdrop(u);
  mat2 m=rot(uT*.08); ro.xz*=m; rd.xz*=m;
  if(ball(ro,rd,2.7,t)) c=object(ro,rd,c,t.x,t.y,.95);
  o=vec4(c,1);
}
