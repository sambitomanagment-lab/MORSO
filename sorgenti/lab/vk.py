from vedi import *
import pathlib,re
from PIL import Image
K=pathlib.Path('/home/claude/sito/kit/mail')
with sync_playwright() as p:
    b=p.chromium.launch();g=page(b,True);g.goto('http://localhost:8123/link/');g.wait_for_timeout(500);g.screenshot(path='/tmp/b.png');print(g.title(),g.evaluate('document.documentElement.scrollWidth'))
    k=0
    for w,fs in((390,['italiano/1-iscrizione','italiano/2-apertura','italiano/3-consegna','english/4-dopo-tre-giorni']),(700,['italiano/3-consegna'])):
        for f in fs:
            g=b.new_page(viewport={'width':w,'height':700});g.route('https://morso.example/**',lambda r:r.fulfill(path='/home/claude/sito/out'+re.sub('https://morso.example','',r.request.url)));g.goto((K/(f+'.html')).as_uri());g.wait_for_timeout(300);g.screenshot(path=f'/tmp/e{k}.png',full_page=True);print(f,g.evaluate('document.documentElement.scrollWidth'));k+=1
    b.close()
o=Image.new('RGB',(2700,1700),'red');x=0
for i in range(5):a=Image.open(f'/tmp/e{i}.png');o.paste(a,(x,0));x+=a.width+10
o.paste(Image.open('/tmp/b.png'),(x,0));o.resize((1800,1133)).save('/tmp/z2.png')
