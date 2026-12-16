// Navier-Stokes in un solo passaggio: xy velocita', z densita', w vorticita'
out vec4 o; uniform sampler2D uA; uniform vec4 uE[3]; uniform vec3 uF[3]; uniform float uVisc;   // E: pos, forza xy  F: raggio, energia, -
void main(){
  ivec2 s=textureSize(uA,0); vec2 w=1./vec2(s), u=gl_FragCoord.xy*w; const float dt=.15;
  vec4 c=textureLod(uA,u,0.),r=textureLod(uA,u+vec2(w.x,0),0.),l=textureLod(uA,u-vec2(w.x,0),0.),t=textureLod(uA,u+vec2(0,w.y),0.),b=textureLod(uA,u-vec2(0,w.y),0.);
  vec3 dx=(r.xyz-l.xyz)*.5, dy=(t.xyz-b.xyz)*.5; float div=dx.x+dy.y; vec2 g=vec2(dx.z,dy.z);
  float z=c.z-dt*dot(vec3(g,div),c.xyz); vec2 lap=r.xy+l.xy+t.xy+b.xy-4.*c.xy;
  vec2 v=textureLod(uA,u-dt*c.xy*w,0.).xy; vec2 f=vec2(0);
  for(int i=0;i<3;i++){ vec2 d=u-uE[i].xy; d-=floor(d+.5); f+=uE[i].zw*exp(-dot(d,d)/(uF[i].x*uF[i].x)); }
  v+=dt*(uVisc*lap+f)-.2*g;
  float cu=r.y-l.y-t.x+b.x; vec2 vo=vec2(abs(t.w)-abs(b.w),abs(l.w)-abs(r.w)); vo*=.16/(length(vo)+1e-4)*c.w; v+=vo;
  v*=.9985; o=vec4(clamp(v,-12.,12.),clamp(mix(z,1.,.002),.5,3.),cu);
}
