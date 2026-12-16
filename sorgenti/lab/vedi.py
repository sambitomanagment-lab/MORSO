import sys
from playwright.sync_api import sync_playwright
A=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']
def page(b,m,**k):
    c=b.new_context(viewport={'width':390,'height':780} if m else {'width':1440,'height':860},device_scale_factor=1,has_touch=m,is_mobile=m,**k);g=c.new_page();g.on('pageerror',lambda e:print('ERR',e));g.on('console',lambda m:m.type=='error' and print('CON',m.text));return g
if __name__=='__main__':
    with sync_playwright() as p:
        b=p.chromium.launch(args=A)
        for m in(True,False):
            g=page(b,m);g.goto('http://localhost:8123/');g.wait_for_timeout(3500);n='m' if m else 'd'
            print(n,'viva',g.evaluate("document.getElementById('vetro').className"),'overflow',g.evaluate('document.documentElement.scrollWidth'));g.screenshot(path=f'/tmp/h_{n}.png')
            H=g.evaluate('document.body.scrollHeight');y=0
            while y<H:g.evaluate(f'scrollTo({{top:{y},behavior:"instant"}})');g.wait_for_timeout(350);y+=600
            g.evaluate("document.querySelectorAll('canvas').forEach(c=>c.remove());document.querySelector('.testa').style.position='static'");g.screenshot(path=f'/tmp/f_{n}.png',full_page=True)
        b.close()
