// Bagliore dell'obiettivo, calcolato in piccolo a partire dai mipmap del pannello
out vec4 o; uniform sampler2D uCur; uniform vec2 uOut;
vec3 soft(vec2 p,float l){ vec2 e=exp2(l)*.7/vec2(textureSize(uCur,0)); return (textureLod(uCur,p+e*vec2(1,.4),l).rgb+textureLod(uCur,p+e*vec2(-.4,1),l).rgb+textureLod(uCur,p+e*vec2(-1,-.4),l).rgb+textureLod(uCur,p+e*vec2(.4,-1),l).rgb)*.25; }
void main(){
  vec2 p=gl_FragCoord.xy/uOut, s=vec2(textureSize(uCur,0)); float b=max(log2(min(s.x,s.y))-7.,-.5);
  o=vec4(max(soft(p,b+1.)-.9,0.)*.35+max(soft(p,b+2.)-.6,0.)*.3+max(soft(p,b+3.2)-.35,0.)*.3,1);
}
