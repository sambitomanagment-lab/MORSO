// Un foglio di lattice teso: sotto premono corpi con massa, la cassa li spinge contro la superficie
float relief(vec2 p){
  p+=.22*sin(p.yx*.8+vec2(uT*.3,-uT*.24)); float s=0., w=0.;
  for(int i=0;i<8;i++){
    vec4 b=uBl[i]; vec2 c=vec2(b.x+.55*b.z,b.y-.35*b.z)*vec2(2.5,2.5), d=p-c; float R=.52+1.5*(b.w-.15), q=dot(d,d)/(R*R);
    float H=.42+1.5*(b.w-.15)+.16*b.z+.35*uSpr; float f=max(H,.04)/pow(1.+q*q*.8,.8);
    s+=f*f*f; w+=f*sin(atan(d.y,d.x)*11.+float(i)*2.+uT*.4)*smoothstep(.6,2.2,q)*smoothstep(7.,2.5,q);
  }
  return pow(s+1e-5,1./3.)+w*(.004+.018*uB.z);
}
void main(){
  gFoc=2.7; vec2 u=screen(); vec3 ro=vec3(0,4.1,2.5), rd=normalize(vec3(u*.95,-gFoc)); rd.yz*=rot(-1.02);
  mat2 m=rot(.3*sin(uT*.07)); ro.xz*=m; rd.xz*=m;
  float t=traceField(ro,rd,(1.5-ro.y)/min(rd.y,-.05),14.,.5); vec3 p=ro+rd*t;
  vec3 n=fieldNormalFp(p.xz,.016,px()*t/max(-rd.y,.25)), r=reflect(rd,n); float y=p.y;
  float ao=fieldAO(p.xz,y,.22,.95)*mix(.45,1.,smoothstep(0.,.45,y));
  vec3 c=surface(n,rd,envPx(rd,n,(uMat==5?.38:.03)+gRough),ao,uMat==3?y*1.3+.4*n.x:.12+.75*y,smoothstep(-1.2,1.2,p.x+.6*p.z));
  o=vec4(c*mix(1.,.35,smoothstep(4.6,9.,t)),1);
}
