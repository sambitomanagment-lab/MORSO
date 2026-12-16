// Ripulisce gli scalini alla fonte: riconosce ogni bordo, ne misura la pendenza e lo ridisegna continuo
out vec4 o; uniform sampler2D uCur;
ivec2 S;
vec3 sq(vec3 c){ c=max(c,0.); return c/(1.+max(c.r,max(c.g,c.b))); }
vec3 T(ivec2 p){ return sq(texelFetch(uCur,clamp(p,ivec2(0),S-1),0).rgb); }
float L(ivec2 p){ return sqrt(dot(T(p),vec3(.3,.59,.11))); }
void main(){
  S=textureSize(uCur,0); ivec2 p=ivec2(gl_FragCoord.xy),X=ivec2(1,0),Y=ivec2(0,1); vec3 c=T(p);
  float m=sqrt(dot(c,vec3(.3,.59,.11))),n=L(p+Y),s=L(p-Y),e=L(p+X),w=L(p-X), hi=max(m,max(max(n,s),max(e,w))),lo=min(m,min(min(n,s),min(e,w))),r=hi-lo;
  o=vec4(c,1); if(r<max(.03,hi*.09)) return;
  float ne=L(p+X+Y),nw=L(p-X+Y),se=L(p+X-Y),sw=L(p-X-Y);
  float eh=abs(nw+sw-2.*w)+2.*abs(n+s-2.*m)+abs(ne+se-2.*e), ev=abs(nw+ne-2.*n)+2.*abs(e+w-2.*m)+abs(sw+se-2.*s);
  bool h=eh>=ev; float a=h?s:w,b=h?n:e,ga=abs(a-m),gb=abs(b-m); ivec2 N=(h?Y:X)*(ga>=gb?-1:1),D=h?X:Y;
  float av=.5*(m+(ga>=gb?a:b)),g=.25*max(ga,gb),d1=12.,d2=12.,e1=0.,e2=0.; bool f1=false,f2=false;
  for(int i=1;i<=12;i++){
    if(!f1){ e1=.5*(L(p-D*i)+L(p-D*i+N))-av; if(abs(e1)>=g){ f1=true; d1=float(i); } }
    if(!f2){ e2=.5*(L(p+D*i)+L(p+D*i+N))-av; if(abs(e2)>=g){ f2=true; d2=float(i); } }
    if(f1&&f2) break;
  }
  float k=0.; if(((d1<d2?e1:e2)<0.)!=(m-av<0.)) k=.5-(min(d1,d2)-.5)/(d1+d2-1.);
  float u=clamp(abs((2.*(n+s+e+w)+ne+nw+se+sw)/12.-m)/r,0.,1.); u=u*u*(3.-2.*u);
  o=vec4(mix(c,T(p+N),clamp(max(k,u*u*.7),0.,.75)),1);
}
