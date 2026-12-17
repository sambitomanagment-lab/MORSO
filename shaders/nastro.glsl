vec3 turn(vec3 p){ p.yz*=rot(.95+.28*sin(uT*.31)); p.xz*=rot(uT*.2+uGira); return p; }
float map(vec3 p){
  p=turn(p); float a=atan(p.z,p.x), s=.75*sspec(.04+.3*abs(sin(a*.5+uT*.1)));
  p.y+=.16*sin(a*2.+uT*.9)*(1.+uB.y);
  vec2 q=vec2(length(p.xz)-.98-.05*uSpr,p.y); q*=rot(a+uT*.55+.6*uSpr);
  q.x=abs(q.x)-.26-.1*uB.x-.1*uSpr; q*=rot(a*2.+uT*.4);
  vec2 d=abs(q)-vec2(.015,.14+.26*s+.1*uB.x);
  float r=.075+.05*sin(a*3.-uT*1.6)+.07*s;                // la goccia che corre lungo il nastro
  return (length(max(d,0.))+min(max(d.x,d.y),0.)-r)*.6;
}
float tintAt(vec3 p){ p=turn(p); return .5+.5*sin(atan(p.z,p.x)+uT*.4); }
void main(){
  vec2 u=screen()/sqrt(fit())*1.466,t; vec3 ro=vec3(0,0,5.4), rd=normalize(vec3(u*.95,-3.1)), c=backdrop(u);
  if(ball(ro,rd,2.1,t)) c=object(ro,rd,c,t.x,t.y,1.);
  o=vec4(c,1);
}
