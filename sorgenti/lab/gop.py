import asyncio,base64,json,sys
from playwright.sync_api import sync_playwright
def run(jobs):
    with sync_playwright() as p:
        b=p.chromium.launch(args=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist'])
        g=b.new_page();g.on('pageerror',lambda e:print('ERR',e));g.goto('file:///home/claude/sito/lab/shotp.html');g.set_default_timeout(600000)
        for name,o in jobs:
            d=g.evaluate('o=>shot(o)',o);open(name,'wb').write(base64.b64decode(d.split(',')[1]));print(name,flush=True)
        b.close()
if __name__=='__main__':
    run([(f'v{m}.jpg',dict(w=640,h=420,t=1.1,n=6,p=[[m,0,12,2,.85,.35,.5,.5]])) for m in range(10)])
