import sys,json,pathlib;sys.path.insert(0,'/home/claude/morso/test')
import shots
from shots import *
from PIL import Image,ImageDraw,ImageFont
G=pathlib.Path('/home/claude/morso/gui');N=json.loads((G/'nuove.json').read_text());c2=json.loads(json.dumps(core));c2['palettes']=N
shots.html=shots.html.replace(json.dumps(core),json.dumps(c2))
L=[(1,1),(3,1),(6,2),(7,0)];F=ImageFont.truetype(str(G.parent/'assets/ui.ttf'),18)
def jobs(g):
  s=Image.new('RGB',(3*660,7*210),'#222');d=ImageDraw.Draw(s)
  for i,p in enumerate(N):
    x,y=i%3*660,i//3*210;d.text((x+6,y+2),f'{i+1} {p[0]}',fill='#fff',font=F)
    for j,(m,t) in enumerate(L):
      save(g.evaluate('a=>shot(a,320,360,1.6,.8,8)',st(p=[[m,0,i,t,.85,.35,.5,.5]])),'/tmp/q.png');s.paste(Image.open('/tmp/q.png').convert('RGB').resize((160,180),1),(x+j*162,y+26))
  s.save('/tmp/pal.png')
run(jobs)
