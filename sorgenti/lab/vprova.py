from vedi import *
with sync_playwright() as p:
    b=p.chromium.launch(args=A+['--autoplay-policy=no-user-gesture-required'])
    for m in(True,False):
        n='m' if m else 'd';g=page(b,m);g.goto('http://localhost:8123/prova/');g.wait_for_timeout(9000);g.screenshot(path=f'/tmp/p_{n}.png');print('overflow',g.evaluate('document.documentElement.scrollWidth'))
        if m:
            g.evaluate("scrollTo(0,900)");g.wait_for_timeout(500);g.screenshot(path='/tmp/p_m2.png')
            g.evaluate("scrollTo(0,0)");g.set_input_files('#file','/tmp/tre.wav');g.wait_for_timeout(2500);print(g.inner_text('#ora'),g.inner_text('#play'))
            g.evaluate("MORSO_CONFIG");g.click('#rec');g.wait_for_timeout(14500);print('rec:',g.inner_text('#msg'))
            with g.expect_download() as d:g.click('#msg a')
            d.value.save_as('/tmp/clip.bin');print(d.value.suggested_filename)
        else:
            g.click('.lingua [data-l=en]');g.click('text=Four');g.wait_for_timeout(4000);g.screenshot(path='/tmp/p_en.png');print(g.title())
    for m in(True,False):
        g=page(b,m);g.goto('http://localhost:8123/');g.wait_for_timeout(3000);g.screenshot(path=f"/tmp/h_{'m' if m else 'd'}.png")
        if m:g.click('[data-compra]');g.wait_for_timeout(400);g.screenshot(path='/tmp/dlg.png')
    b.close()
