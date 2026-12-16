import sys,json;sys.path.insert(0,'/home/claude/morso/test')
import shots
from shots import *
from PIL import Image,ImageDraw
sh=dict(shots.sh);c2=json.loads(json.dumps(core));c2['modules'].append(['sfera','S'])
sh['sfera']='''float map(vec3 p){ return length(p)-1.; }
float tintAt(vec3 p){ return smoothstep(-.75,.75,p.x*.8-p.y*.6); }
void main(){ vec2 u=screen(),t; vec3 ro=vec3(0,0,5.4), rd=normalize(vec3(u*.62,-3.1)), c=vec3(0); if(ball(ro,rd,1.05,t)) c=object(ro,rd,c,t.x,t.y,1.); o=vec4(c,1); }'''
shots.html=shots.html.replace(json.dumps(shots.sh),json.dumps(sh)).replace(json.dumps(core),json.dumps(c2))
G='/home/claude/morso/gui/r/'
def jobs(g):
  def one(n,pal,mat,L,sz):
    s=st(p=[[10,0,pal,mat,.3,.35,.5,.5]],g=(.5,0,0,L,0));save(g.evaluate('a=>shot(a[0],480,480,.6,1,12)',[s]),'/tmp/m.png')
    im=Image.open('/tmp/m.png').convert('RGB');a=__import__('numpy').asarray(im.convert('L'));R=int(480*.5*(1/5.4*3.1/.62)*1.0);R=min(R,238)
    m=Image.new('L',(960,960),0);ImageDraw.Draw(m).ellipse((480-2*R+3,480-2*R+3,480+2*R-3,480+2*R-3),fill=255);im.putalpha(m.resize((480,480),1));im.crop((240-R,240-R,240+R,240+R)).resize((sz,sz),1).save(G+n+'.png')
  for i in range(6): one(f'm{i}',1,i,.5,132)
  for i in range(len(core['palettes'])): one(f'c{i}',i,4,.5,84)
run(jobs)
s=Image.new('RGBA',(1500,620),(38,41,47,255))
for i in range(6): s.alpha_composite(Image.open(G+f'm{i}.png'),(10+i*140,10))
for i in range(18): s.alpha_composite(Image.open(G+f'c{i}.png'),(10+i*50,150))
for n,X,Y in [('knob',880,0),('ring',860,0),('cap4',10,260),('cap2',10,420),('sock',330,250),('halo',500,250)]:
  if n=='ring':
    r=Image.open(G+n+'.png');s.alpha_composite(r.resize((560,560),1),(920,60))
  else:s.alpha_composite(Image.open(G+n+'.png'),(X if n!='knob' else 620,Y if n!='knob' else 300))
s.convert('RGB').save('/tmp/sheet.png')
