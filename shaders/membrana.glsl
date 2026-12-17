vec3 turn(vec3 p){ p.xz*=rot(uT*.17+uGira); p.xy*=rot(.3*sin(uT*.23)); return p; }
float map(vec3 p){
  p=turn(p); float l=length(p); vec3 n=p/max(l,1e-3); float t=uT;
  float h=(.16*uB.x+.3*uSpr)*(1.5*n.y*n.y-.5)*1.4;                       // modo 2: si schiaccia e si allunga
  h+=(.04+.24*uB.y)*sin(n.x*4.+t*1.3)*sin(n.y*3.6-t)*sin(n.z*4.2+t*.7);
  h+=(.006+.05*uB.z)*sin(n.x*7.-t*2.)*sin(n.y*7.+t*1.7)*sin(n.z*7.);
  h=.26*h/(.26+abs(h))*1.25;                            // mai oltre il riquadro
  float shell=l-.98-h;
  return shell*.7;
}
float tintAt(vec3 p){ return smoothstep(-1.,1.,p.x-p.y*.5); }
void main(){
  vec2 u=screen()/fit(),t; vec3 ro=vec3(0,0,5.4), rd=normalize(vec3(u*.95,-3.1)), c=backdrop(u);
  if(ball(ro,rd,2.1,t)) c=object(ro,rd,c,t.x,t.y,1.);
  o=vec4(c,1);
}
