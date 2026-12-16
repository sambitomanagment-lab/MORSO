// x spessore, y tinta, z altezza onda, w velocita' onda
out vec4 o; uniform sampler2D uA,uBt; uniform vec4 uE[3]; uniform vec3 uF[3]; uniform vec4 uDrop; uniform float uBass;
void main(){
  vec2 w=1./vec2(textureSize(uBt,0)), wa=1./vec2(textureSize(uA,0)), u=gl_FragCoord.xy*w;
  vec2 v=textureLod(uA,u,0.).xy*wa*.15, q=u-v; v=textureLod(uA,u-.5*v,0.).xy*wa*.15; q=u-v;
  vec4 c=textureLod(uBt,q,0.), k=textureLod(uBt,u,0.);
  for(int i=0;i<3;i++){ vec2 d=u-uE[i].xy; d-=floor(d+.5); float a=exp(-dot(d,d)/(uF[i].x*uF[i].x*.55))*min(1.,uF[i].y*.16); c.y=mix(c.y,float(i)*.5,a); }
  c.x=mix(c.x,.65+.5*sin(6.2831853*(3.*u.x+.35*sin(6.2831853*u.y)+.2*sin(12.566*u.x))),.007);   // strati che il fluido ripiega
  c.y=mix(c.y,.5+.5*sin(6.2831853*(u.y+u.x)),.003);
  float L=textureLod(uBt,u+vec2(w.x,0),0.).z+textureLod(uBt,u-vec2(w.x,0),0.).z+textureLod(uBt,u+vec2(0,w.y),0.).z+textureLod(uBt,u-vec2(0,w.y),0.).z;
  vec2 d=u-uDrop.xy; d-=floor(d+.5); float r=length(d);
  float vel=(k.w+(L*.25-k.z)*.9-k.z*.002)*.982-uDrop.w*exp(-pow(r/uDrop.z,2.))*(1.-pow(r/uDrop.z,2.));
  vel+=uBass*.0012*cos(r*60.)*exp(-r*r*40.);
  float h=mix(k.z,L*.25,.02)+vel;
  o=vec4(clamp(c.x,0.,1.5),c.y,clamp(h,-1.5,1.5),clamp(vel,-1.,1.));
}
