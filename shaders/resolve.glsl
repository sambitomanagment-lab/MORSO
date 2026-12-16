// Ricostruzione temporale: somma fotogrammi campionati in punti diversi del pixel
// e porta il risultato a piena risoluzione. La nuvola dei vicini limita le scie.
out vec4 o; uniform sampler2D uCur,uHist; uniform vec2 uOut,uJit; uniform float uFresh;
vec3 sq(vec3 c){ c=max(c,0.); return c/(1.+max(c.r,max(c.g,c.b))); }
void main(){
  ivec2 s=textureSize(uCur,0); vec2 x=gl_FragCoord.xy/uOut*vec2(s)-uJit; ivec2 b=ivec2(floor(x));
  vec3 sum=vec3(0),m=vec3(0),v=vec3(0); float W=0.,M=0.;
  vec2 fr=x-vec2(b)-.5; ivec2 sg=ivec2(fr.x<0.?-1:1,fr.y<0.?-1:1);
  for(int i=0;i<6;i++){                                // il punto, i tre vicini piu' prossimi e due opposti
    ivec2 k=b+(i<4?ivec2(i&1,i>>1)*sg:i==4?ivec2(-sg.x,0):ivec2(0,-sg.y)); vec3 c=sq(texelFetch(uCur,clamp(k,ivec2(0),s-1),0).rgb); vec2 d=x-vec2(k)-.5;
    float w=exp(-dot(d,d)*1.35); sum+=c*w; W+=w; M=max(M,w); m+=c; v+=c*c;
  }
  vec3 f=sum/W; m/=6.; v=sqrt(max(v/6.-m*m,0.));
  vec3 h=sq(texelFetch(uHist,ivec2(gl_FragCoord.xy),0).rgb), k=clamp(h,m-1.15*v-.002,m+1.15*v+.002);
  float far=clamp(length(h-k)*5.,0.,1.), a=mix(.1+.06*M,.5,far);
  vec3 c=mix(k,f,uFresh>.5?1.:a);
  o=vec4(c/max(1.-max(c.r,max(c.g,c.b)),.004),1);
}
