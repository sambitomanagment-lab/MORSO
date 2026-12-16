void main(){ vec2 p=(gl_FragCoord.xy/384.-.5)*HD-vec2(0.,1.2); o=vec4(relief(p),0.,0.,1.); }
