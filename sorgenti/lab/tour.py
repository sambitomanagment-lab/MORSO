from vedi import *
from PIL import Image
import subprocess
with sync_playwright() as p:
    b=p.chromium.launch(args=A+['--autoplay-policy=no-user-gesture-required'])
    for m in(True,False):
        n='m' if m else 'd';g=page(b,m);g.goto('http://localhost:8123/');g.wait_for_timeout(800);g.click('[data-t="live.more"]');g.wait_for_timeout(2000);k=1;av='#guida .b:not(.piano)'
        def s():
            global k;g.wait_for_timeout(900);g.screenshot(path=f'/tmp/t{n}{k}.png');k+=1
        g.set_input_files('#file','/tmp/lunga.wav');g.wait_for_timeout(3500);s();print('zona',g.inner_text('#zona'),g.inner_text('#dval'))
        bx=g.locator('#onda').bounding_box();g.mouse.move(bx['x']+200,bx['y']+30);g.mouse.down();g.mouse.move(bx['x']+60,bx['y']+30,steps=5);g.mouse.up();print('trascinata',g.inner_text('#zona'))
        g.click(av);g.wait_for_timeout(500);g.click('#mods .forma:nth-child(1)');s();g.click('#mods .forma:nth-child(7)');s();print('lucchetto:',g.inner_text('#msg').replace('\n',' '))
        g.click(av);g.wait_for_timeout(300);g.click('#pals .luce:nth-child(6)');s();g.click(av);g.wait_for_timeout(300);g.click(av);g.wait_for_timeout(300)
        g.click('#fmt .par:nth-child(2)');g.click('#fmt .par:nth-child(3)');s();print('formato',g.evaluate("document.querySelector('#fmt [aria-pressed=true]').textContent"))
        g.click(av);g.wait_for_timeout(300);g.click('#rec');g.wait_for_timeout(13500);s();
        with g.expect_download() as d:g.click('#msg a')
        d.value.save_as(f'/tmp/clip{n}');print(subprocess.run(['ffprobe','-v','error','-show_entries','stream=codec_name,width,height,duration,avg_frame_rate','-of','csv',f'/tmp/clip{n}'],capture_output=True,text=True).stdout)
        g.click('#guida .b.piano');g.wait_for_timeout(300);g.evaluate('scrollTo(0,0)');s()
        if not m:
            g.click('#pre .par:last-child');g.wait_for_timeout(3500);s();print('scene',g.evaluate("[...document.querySelectorAll('#pre .par')].map(e=>e.textContent).join(',')"))
    b.close()
o=Image.new('RGB',(1600,1600),'red')
for i in range(1,8):o.paste(Image.open(f'/tmp/tm{i}.png'),((i-1)%4*400,(i-1)//4*800))
o.save('/tmp/tm.png');o=Image.new('RGB',(1460,880),'red')
for j,i in enumerate((1,3,7,8)):o.paste(Image.open(f'/tmp/td{i}.png').resize((720,430)),(j%2*730,j//2*440))
o.save('/tmp/td.png')
