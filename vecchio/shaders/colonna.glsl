// Un solo filamento: tre correnti intrecciate attorno a un'anima che le tiene sempre unite
float map(vec3 p){
  float y=p.y, s=sspec(.42-.4*cos(y*.95-uT*.35)), a=y*1.1+uT*.75+.7*uSpr*sin(y*1.1);   // lettura delle frequenze ciclica, senza salti
  vec2 c0=.16*vec2(sin(y*.8+uT*.5),cos(y*.67-uT*.4)); p.xz-=c0;
  float R=.3+.1*sin(y*.9-uT*.9)+.2*s+.12*uSpr*cos(y*1.4-uT), d=length(p.xz)-.15-.12*s;
  for(int i=0;i<3;i++){
    float f=float(i)*TAU/3.+a; vec2 c=vec2(cos(f),sin(f))*R;
    d=smin(d,length(p.xz-c)-(.16+.05*sin(y*2.1+float(i)*2.1-uT*1.8)+.17*s),.5);
  }
  return d*.68;
}
float tintAt(vec3 p){ return .5+.5*sin(p.y*.9+uT*.3); }
void main(){
  vec2 u=screen(); if(uRes.x>uRes.y) u*=rot(1.25); else u*=rot(.18);
  vec3 ro=vec3(0,0,5.4), rd=normalize(vec3(u*.95,-3.1)), c=backdrop(u);
  float A=dot(rd.xz,rd.xz), B=dot(ro.xz,rd.xz), q=B*B-A*(dot(ro.xz,ro.xz)-3.2);
  if(q>0.) c=object(ro,rd,c,(-B-sqrt(q))/A,(-B+sqrt(q))/A,1.);
  o=vec4(c,1);
}
