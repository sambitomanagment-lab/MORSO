import base64,time
from playwright.sync_api import sync_playwright
with sync_playwright() as p:
    b=p.chromium.launch(args=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']);g=b.new_page();g.set_default_timeout(600000);g.on('pageerror',lambda e:print(e));g.goto('file:///home/claude/sito/lab/film.html')
    open('/tmp/beat.raw','wb').write(base64.b64decode(g.evaluate('audio()')))
    for nome,P in(('nastro',[2,0,12,2,.85,.35,.5,.55]),('colata',[3,0,0,0,.9,.35,.5,.5]),('ferro',[1,0,12,0,.95,.3,.5,.55])):
        o=dict(w=1080,h=1920,q=.75,t=0,p=[P]);g.evaluate('o=>apri(o)',o);t=time.time()
        for i in range(12):d=g.evaluate('([o,t])=>quadro(o,t)',[o,i/30])
        print(nome,(time.time()-t)/12);open(f'/tmp/f_{nome}.jpg','wb').write(base64.b64decode(d.split(',')[1]))
    b.close()
