import re,json,pathlib,html
from vedi import *
O=pathlib.Path('/home/claude/sito/out');P=sorted(O.rglob('index.html'));bad=0;ids={}
for f in P:ids[f]=set(re.findall(r'id="([^"]+)"',f.read_text()))
for f in P:
    t=f.read_text()
    for j in re.findall(r'<script type="application/ld\+json">(.*?)</script>',t,re.S):json.loads(j)
    assert t.count('<h1')==1,f
    for a in re.findall(r'(?:href|src|srcset)="([^"]+)"',t):
        for u in([x.split()[0] for x in a.split(',')] if ' ' in a and 'w' in a else [a]):
            if re.match(r'https?:|mailto:|data:',u) or u=='#prezzo':continue
            u,_,h=u.partition('#');q=(f.parent/html.unescape(u)).resolve() if u else f
            if q.is_dir():q=q/'index.html'
            if not q.exists() or(h and q in ids and h not in ids[q]):print('ROTTO',f.relative_to(O),u,h);bad+=1
print(len(P),'pagine, rotti',bad)
with sync_playwright() as p:
    b=p.chromium.launch(args=A)
    for w in(320,1440):
        c=b.new_context(viewport={'width':w,'height':800});g=c.new_page();g.on('pageerror',lambda e:print('ERR',g.url,e));g.on('response',lambda r:r.status>=400 and print(r.status,r.url))
        for f in P:
            r=f.parent.relative_to(O).as_posix();g.goto('http://localhost:8123/'+('' if r=='.' else r+'/'),wait_until='load');g.wait_for_timeout(60)
            s=g.evaluate("[document.documentElement.scrollWidth,[...document.querySelectorAll('h1,h2')].filter(e=>e.scrollWidth>e.clientWidth+1&&e.getBoundingClientRect().width>2).map(e=>e.textContent).join('|')]")
            if s[0]>w or s[1]:print('LARGO',w,r,s)
    for m in(True,False):
        n='m' if m else 'd';g=page(b,m);g.goto('http://localhost:8123/guide/spotify-canvas-dimensioni/');g.wait_for_timeout(400);g.screenshot(path=f'/tmp/a_{n}.png',full_page=True);g.goto('http://localhost:8123/guide/');g.wait_for_timeout(300)
        for y in range(0,9000,700):g.evaluate(f'scrollTo(0,{y})');g.wait_for_timeout(60)
        g.evaluate('scrollTo(0,0)');g.screenshot(path=f'/tmp/i_{n}.png',full_page=True);g.fill('#cerca','canvas');print('ricerca canvas:',g.evaluate("[...document.querySelectorAll('.cat:not([hidden]) li:not([hidden])')].length"))
    g=b.new_page();g.on('pageerror',lambda e:print('ERR',e));g.goto('file:///home/claude/sito/out/index.html');g.goto('http://localhost:8123/guide/');g.wait_for_timeout(300);g.click('.lista a');g.wait_for_timeout(300);print('da file:',g.url,g.evaluate("getComputedStyle(document.body).backgroundColor"));b.close()
from PIL import Image
o=Image.new('RGB',(2060,2300),'red');a=Image.open('/tmp/a_m.png');o.paste(a.crop((0,0,390,2300)),(0,0));o.paste(a.crop((0,a.height-2300,390,a.height)),(400,0))
d=Image.open('/tmp/a_d.png').resize((720,int(Image.open('/tmp/a_d.png').height/2)));o.paste(d.crop((0,0,720,2300)),(800,0));i=Image.open('/tmp/i_d.png');i=i.resize((500,int(i.height*500/1440)));o.paste(i.crop((0,0,500,2300)),(1540,0));o.save('/tmp/z.png')
