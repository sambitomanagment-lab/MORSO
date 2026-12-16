// Materia densa che si ripiega; sopra corrono le onde d'urto della simulazione
const float Z=.2;
vec2 fold(vec2 p){
  float a=1.; p*=.62; p+=vec2(.12,-.07)*uT;
  for(int i=0;i<4;i++){ p+=a*.72*sin(p.yx*1.35/a+vec2(uT*.31,-uT*.27)+float(i)*1.9)*(1.+.22*uB.x+.3*uSpr); a*=.6; p*=mat2(.8,.6,-.6,.8); }
  return p;
}
float relief(vec2 p){
  vec2 q=fold(p); float a=sin(q.x*2.1+q.y*.8), y=.5+.5*a;
  return .34*y*y*(3.-2.*y)+(.02+.09*uB.y)*sin(q.y*3.1+q.x)+.32*tex3(p*Z+.5).z;
}
void main(){
  gFoc=2.6;
  vec2 u=screen(); vec3 ro=vec3(0,2.9,2.3), rd=normalize(vec3(u*.95,-2.6)); rd.yz*=rot(-.88);
  mat2 m=rot(.35+.12*sin(uT*.1)); ro.xz*=m; rd.xz*=m;
  float t=traceField(ro,rd,(.75-ro.y)/min(rd.y,-.05),14.,.45);
  vec3 p=ro+rd*t, n=fieldNormalFp(p.xz,.012,px()*t/max(-rd.y,.25)); vec2 q=fold(p.xz); float y=p.y;
  float ao=clamp(.45+1.9*(y-.25*(hm(p.xz+vec2(.17,.06))+hm(p.xz-vec2(.17,.06))+hm(p.xz+vec2(-.06,.17))+hm(p.xz-vec2(-.06,.17))))+.9*y,0.,1.);
  vec3 c=surface(n,rd,env(reflect(rd,n),(uMat==5?.38:.03)+gRough),ao,uMat==3?y*1.6+.4*n.x:.2+1.2*y,smoothstep(-.8,.8,sin(q.y*.9)));
  if(uMat==2) c=mix(c,c+mix(uC[2],uC[1],.5+.5*n.x)*.25*y,1.);
  o=vec4(c*mix(1.,.45,smoothstep(4.2,8.,t)),1);
}
