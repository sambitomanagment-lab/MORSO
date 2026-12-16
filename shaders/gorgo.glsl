// Gorgo: la materia gira e si avvita verso il buio, le onde della cassa risalgono le spire
float relief(vec2 p){
  p+=vec2(.12*sin(uT*.4),.1*cos(uT*.33)); float r=length(p)+1e-3, a=atan(p.y,p.x), l=log(r);
  float tw=a+l*2.2+uT*.55+.35*uSpr, am=smoothstep(.1,1.1,r)*(1.-.25*smoothstep(2.,5.,r));
  float q=tw*3.+.8*sin(tw+l*1.5)+.5*sin(l*4.-uT), f=.5+.5*sin(q+.5*sin(q)), s=spec(clamp(.05+r*.17,0.,.95));
  float k=exp(-pow(r-.3-uImp.x*4.2,2.)*2.2)*uImp.y*exp(-uImp.x*1.1);
  return -1.25/(r*1.35+.36)+.35+f*f*(3.-2.*f)*(.2+.55*s)*am+.3*k+.04*uB.y*am*sin(tw*9.+l*6.);
}
void main(){
  gFoc=2.6; vec2 u=screen(); vec3 ro=vec3(0,3.7,2.6), rd=normalize(vec3(u*.95,-gFoc)); rd.yz*=rot(-.97);
  float t=traceField(ro,rd,(1.1-ro.y)/min(rd.y,-.05),16.,.4); vec3 p=ro+rd*t;
  vec3 n=fieldNormalFp(p.xz,.014,px()*t/max(-rd.y,.25)); float y=p.y;
  float ao=fieldAO(p.xz,y,.18,.8)*smoothstep(-2.6,-.4,y);
  vec3 c=surface(n,rd,env(reflect(rd,n),(uMat==5?.38:.03)+gRough),ao,uMat==3?y*1.2+.4*n.x+length(p.xz)*.3:.25+.5*y,smoothstep(.3,2.6,length(p.xz)));
  o=vec4(c*mix(1.,.3,smoothstep(4.8,9.5,t)),1);
}
