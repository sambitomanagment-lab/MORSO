const float Z=.145;
float softw(float z){ return .42*z/(.3+abs(z)); }                // le creste non diventano mai punte
float relief(vec2 p){ return softw(tex3(p*Z+.5).z)*smoothstep(4.3,2.1,length(p))+.02*sin(p.x*1.3+uT*.7)*sin(p.y*1.1-uT*.5); }
void main(){
  gFoc=2.5;
  vec2 u=screen(); vec3 ro=vec3(0,1.75,4.3), rd=normalize(vec3(u*.95,-2.5)); rd.yz*=rot(-.4);
  mat2 m=rot(uT*.05); ro.xz*=m; rd.xz*=m; vec3 bg=backdrop(u*.8)+env(rd,.5)*.0, c=bg;
  if(rd.y<-.015){
    float t=traceField(ro,rd,max((.7-ro.y)/rd.y,.2),min((-.8-ro.y)/rd.y,16.),.6);
    vec3 p=ro+rd*t, n=fieldNormalFp(p.xz,.07+.006*t,px()*t/max(-rd.y,.12)); float fr=gRough*2.4; n=normalize(mix(n,vec3(0,1,0),smoothstep(6.,15.,t)*.8));
    vec3 r=reflect(rd,n); r.y=abs(r.y); float y=p.y, f=pow(1.-clamp(dot(-rd,n),0.,1.),5.);
    vec3 e=env(r,(uMat==5?.4:.02)+fr);
    if(uMat==2||uMat==4){ vec3 d=refract(rd,n,.75); vec2 q=p.xz+d.xz*(1.1/max(-d.y,.2));          // fondo con caustiche
      float ca=0.; for(int i=0;i<3;i++){ float k=.05+.03*float(i); vec3 a=fieldNormal(q+vec2(k,-k),.05); ca+=pow(clamp(1.-abs(length(a.xz)-.2)*3.2,0.,1.),5.); }
      vec3 gel=mix(uC[2],uC[1],smoothstep(-3.,3.,q.x)); c=gel*(.05+.55*ca*.45+.5*max(y,0.))*exp(-t*.06)+e*(.04+.96*f); }
    else c=surface(n,rd,e,clamp(.75+y,0.,1.),.5+y+.3*n.x,smoothstep(-.35,.5,y));
    c=mix(c,bg,smoothstep(3.8,10.5,t));
  }
  o=vec4(c,1);
}
