// Labirinto: creste di metallo liquido a distanza costante, che si uniscono e si separano senza mai ripetersi
float maze(vec2 p){
  p+=.3*sin(p.yx*.7+vec2(uT*.21,-uT*.17))+.1*uSpr*p*exp(-dot(p,p)*.35); float s=0.;
  for(int i=0;i<8;i++){ float f=float(i), a=f*.3927+.12*sin(uT*.1+f); s+=cos(dot(p,vec2(cos(a),sin(a)))*7.2+f*f*2.1+uT*(.24+.08*sin(f*2.4))*(mod(f,2.)*2.-1.)); }
  return s*.36;
}
float relief(vec2 p){
  float r=length(p), m=maze(p), s=sspec(clamp(.05+r*.2,0.,.9)), w=exp(-pow(r-uImp.x*4.6,2.)*1.8)*uImp.y*exp(-uImp.x*1.2);
  float x=m+.35*uB.x-.12, f=.5+.5*x/sqrt(.16+x*x);                              // cresta tonda, valle piatta
  return f*(.17+.34*s+.25*w)+.1*sin(p.x*.7+uT*.3)*sin(p.y*.6-uT*.25);
}
void main(){
  gFoc=2.7; vec2 u=screen(); vec3 ro=vec3(0,3.5,2.3), rd=normalize(vec3(u*.95,-gFoc)); rd.yz*=rot(-.98);
  mat2 k=rot(uT*.035); ro.xz*=k; rd.xz*=k;
  float t=traceField(ro,rd,(1.15-ro.y)/min(rd.y,-.05),13.,.42); vec3 p=ro+rd*t;
  vec3 n=fieldNormalFp(p.xz,.014,px()*t/max(-rd.y,.25)); float y=p.y;
  float ao=fieldAO(p.xz,y,.13,.9)*mix(.3,1.,smoothstep(-.05,.3,y));
  vec3 c=surface(n,rd,env(reflect(rd,n),(uMat==5?.38:.03)+gRough),ao,uMat==3?y*1.8+.4*n.x:.1+1.1*y,smoothstep(-2.,2.,p.x+.7*p.z));
  o=vec4(c*mix(1.,.3,smoothstep(4.4,8.6,t)),1);
}
