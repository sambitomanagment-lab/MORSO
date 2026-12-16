float map(vec3 p);
vec3 normalAt(vec3 p,float e){
  vec2 k=vec2(1,-1);
  return normalize(k.xyy*map(p+k.xyy*e)+k.yyx*map(p+k.yyx*e)+k.yxy*map(p+k.yxy*e)+k.xxx*map(p+k.xxx*e));
}
float gRough, gIn=1e3, gSelf=1., gEx=0.;   // gEx: il vetro esce da una sfera liscia di questo raggio   // spessore massimo del vetro, forza delle auto-riflessioni
// Normale mediata sull'area del pixel; la curvatura sfoca i riflessi che altrimenti sfarfallano
vec3 normalFp(vec3 p,float fp){
  float e=max(.003,fp*.8); vec2 k=vec2(1,-1);
  float a=map(p+k.xyy*e),b=map(p+k.yyx*e),c=map(p+k.yxy*e),d=map(p+k.xxx*e);
  gRough=min(abs((a+b+c+d)*.25-map(p))*2./(e*e)*fp*1.4,.5);
  return normalize(k.xyy*a+k.yyx*b+k.yxy*c+k.xxx*d);
}
float bounce(vec3 p,vec3 d,float far){ float t=.05; for(int i=0;i<16;i++){ float h=map(p+d*t); if(h<.006) return t; t+=max(h*1.25,.03); if(t>far) break; } return -1.; }
vec3 shade(vec3 p,vec3 rd,float tint,float fp){
  vec3 n=normalFp(p,fp), r=reflect(rd,n); float fr=gRough;
  float ao=0.,k=1.; for(int i=1;i<=2;i++){ float h=.13*float(i); ao+=(h-map(p+n*h))*k; k*=.5; } ao=clamp(1.-ao*2.2,0.,1.);
  float rough=(uMat==5?.38:uMat==4?.1:.0)+fr;
  vec3 refl; float b=uMat==5||gSelf<.5?-1.:bounce(p+n*.01,r,2.6);
  if(b>0.){ vec3 q=p+n*.01+r*b, m=normalFp(q,fp*2.5); refl=env(reflect(r,m),rough+gRough+.02)*(uMat==0?.78:.3+.0)+mix(uC[2],uC[1],tint)*.02; }
  else refl=env(r,rough);
  if(uMat==2){                                          // vetro: entra, attraversa, esce con dispersione
    float f=.04+.96*pow(1.-clamp(dot(-rd,n),0.,1.),5.); vec3 d=refract(rd,n,1./1.42), q=p-n*.02; float t=.02;
    if(gEx<=0.) for(int i=0;i<20;i++){ float h=-map(q+d*t); if(h<.003||t>gIn) break; t+=max(h*1.2,.02); }
    if(gEx<=0.&&t<gIn) for(int i=0;i<3;i++) t-=map(q+d*t)*1.3;      // uscita esatta: senza, i riflessi interni ondeggiano
    vec3 m=-normalFp(q+d*t,fp*2.5), c; float rr=.02+fr+gRough; if(gEx>0.){ float B=dot(q,d); t=-B+sqrt(max(B*B-dot(q,q)+gEx*gEx,0.)); m=-normalize(q+d*t); rr=.03+fr*.6; t=min(t*.6,1.1); } 
    vec3 a=refract(d,m,1.405),g=refract(d,m,1.42),v=refract(d,m,1.437), tr=reflect(d,m);
    c.r=env(dot(a,a)>0.?a:tr,rr).r; c.g=env(dot(g,g)>0.?g:tr,rr).g; c.b=env(dot(v,v)>0.?v:tr,rr).b;
    vec3 gel=mix(uC[2],uC[1],tint), abs_=exp(-t*(1.-gel/max(max(gel.r,gel.g),max(gel.b,.01)))*1.1);
    return c*abs_*(1.-f)*1.05+gel*.03*t+refl*f*1.2;
  }
  float th=0.; if(uMat==4){ vec3 l=normalize(vec3(-.6,.5,-.5)); for(int i=1;i<=4;i++){ float h=.11*float(i); th+=clamp(map(p+l*h)/h+.65,0.,1.)*.25; } }
  else if(uMat==3) th=.6+.5*n.x+.25*sin(p.y*2.2+p.x*1.7+uT*.4);
  return surface(n,rd,refl,ao,th,tint);
}
float tintAt(vec3 p);
// Ogni bordo, anche interno, viene coperto in proporzione al pixel: niente scalini
vec3 lit(vec3 ro,vec3 rd,float t,vec3 bg,float a){ vec3 p=ro+rd*t; return mix(shade(p,rd,tintAt(p),a*t),bg,smoothstep(gF0,gF1,t)); }
vec3 object(vec3 ro,vec3 rd,vec3 bg,float t,float far,float relax){
  float a=px(), lt=-1., lc=0., pd=1e9, pt=t; bool hit=false;
  for(int i=0;i<80;i++){
    float d=map(ro+rd*t); if(d<.22*a*t){ hit=true; break; }
    if(d>pd&&pd<a*pt&&lt<0.){ lt=pt; lc=1.-pd/(a*pt); }
    pd=d; pt=t; t+=max(min(d*relax,.6),.3*a*t); if(t>far) break;
  }
  vec3 c=hit?lit(ro,rd,t,bg,a):bg;
  return lt>0.?mix(c,lit(ro,rd,lt,bg,a),lc):c;
}
bool ball(vec3 ro,vec3 rd,float R,out vec2 t){ float b=dot(ro,rd), q=b*b-dot(ro,ro)+R*R; if(q<0.) return false; q=sqrt(q); t=vec2(max(-b-q,.05),-b+q); return true; }
