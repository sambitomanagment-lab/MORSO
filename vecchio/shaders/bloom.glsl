// Alone stretto attorno ai soli punti piu' luminosi: accende la luce senza velare i neri ne' sfocare i bordi
out vec4 o; uniform sampler2D uCur; uniform vec2 uOut;
vec3 soft(vec2 p,float l){ vec2 e=exp2(l)*.7/vec2(textureSize(uCur,0)); return (textureLod(uCur,p+e*vec2(1,.4),l).rgb+textureLod(uCur,p+e*vec2(-.4,1),l).rgb+textureLod(uCur,p+e*vec2(-1,-.4),l).rgb+textureLod(uCur,p+e*vec2(.4,-1),l).rgb)*.25; }
void main(){
  vec2 p=gl_FragCoord.xy/uOut, s=vec2(textureSize(uCur,0)); float b=max(log2(min(s.x,s.y))-7.,-.5);
  vec3 c=max(soft(p,b)-1.5,0.)*.5+max(soft(p,b+1.)-1.5,0.)*.22; o=vec4(c/(1.+max(c.r,max(c.g,c.b))*2.)*.16,1);
}
