from vedi import *
from PIL import Image
with sync_playwright() as p:
    b=p.chromium.launch(args=A);o=Image.new('RGB',(1700,900),'white');x=0
    for u,s in(('',None),('#dettagli',None),('link/',None)):
        g=page(b,True);g.goto('http://localhost:8123/'+u);g.wait_for_timeout(2500);print(u,g.evaluate("[...document.querySelectorAll('[data-compra]')].map(a=>a.href+' | '+a.textContent)"));g.screenshot(path='/tmp/v.png');o.paste(Image.open('/tmp/v.png'),(x,0));x+=400
    g=page(b,True);g.goto('http://localhost:8123/prova/');g.wait_for_timeout(2500);g.click('#guida .gtop button');g.click('#mods .forma:nth-child(7)');g.wait_for_timeout(400);g.screenshot(path='/tmp/v.png');o.paste(Image.open('/tmp/v.png'),(x,0));print(g.get_attribute('#msg a','href'));b.close()
    o.save('/tmp/vv.png')
