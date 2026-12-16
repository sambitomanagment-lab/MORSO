import pathlib
from playwright.sync_api import sync_playwright
K=pathlib.Path('/home/claude/sito/kit/instagram');L='file:///home/claude/sito/lab/';F='file:///home/claude/sito/out/assets/f/'
CSS=f'''@font-face{{font-family:W;src:url({F}largo.woff2)}}@font-face{{font-family:T;src:url({F}testo.woff2)}}@font-face{{font-family:B;src:url({F}forte.woff2)}}
*{{box-sizing:border-box;margin:0}}body{{background:#dcd9d4;color:#0a0a0a;font:40px/1.35 T;position:relative;overflow:hidden}}img{{display:block;position:absolute;inset:0;width:100%;height:100%;object-fit:cover}}
h1{{white-space:nowrap;font:400 104px/1.02 W;letter-spacing:-.015em;position:absolute}}p{{position:absolute;font:44px/1.3 B}}.m{{position:absolute;font:400 34px/1 W}}.w{{color:#f2efea}}'''
P={}
def a(n,w,h,body):P[n]=(w,h,body)
i=lambda f,s='':f'<img src="{L}{f}.jpg" style="{s}">'
a('01 il tuo beat in immagine',1080,1350,i('k1','top:150px')+'<div style="position:absolute;inset:0 0 auto;height:300px;background:linear-gradient(#d8d5cf 60%,#d8d5cf00)"></div><h1 style="left:80px;top:90px;font-size:96px">Il tuo beat,<br>in immagine.</h1>')
a('02 gorgo',1080,1350,i('k2'))
a('03 ogni suono muove qualcosa',1080,1350,i('k3','height:820px')+'<div style="position:absolute;inset:820px 0 0;background:#0a0a0a"></div><h1 class=w style="left:80px;top:920px;font-size:72px">La cassa spinge.<br>L’immagine<br>la sente.</h1>')
a('04 fino a quattro riquadri',1080,1350,i('k4'))
a('05 anche la copertina',1080,1350,i('k5','top:-70px;height:1420px')+'<h1 style="left:80px;bottom:90px;font-size:104px">Anche la<br>copertina.</h1>')
a('06 diciotto luci',1080,1350,'<div style="position:absolute;inset:0 0 390px;display:grid;grid-template-columns:1fr 1fr 1fr;grid-template-rows:1fr 1fr">'+''.join(f'<div style="position:relative;overflow:hidden"><img src="{L}kp{k}.jpg" style="transform:scale(1.25)"></div>' for k in(0,1,2,3,4,5))+'</div><h1 style="left:80px;bottom:90px;font-size:104px">Una forma.<br>18 luci.</h1>')
a('07 provalo nel browser',1080,1350,i('k7','top:110px')+'<div style="position:absolute;inset:0 0 auto;height:330px;background:linear-gradient(#d9d6d0 70%,#d9d6d000)"></div><h1 style="left:80px;top:90px;font-size:80px">Provalo con<br>la tua traccia.</h1>')
A=f'{L}../out/assets/img/'
a('08 quattro formati',1080,1350,'<div style="position:absolute;inset:0;background:#0a0a0a"></div>'+''.join(f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;overflow:hidden"><img src="{A}{f}.webp"></div><div class=w style="position:absolute;left:{x}px;top:{y+h+12}px;font:32px/1 B">{t}</div>' for f,t,x,y,w,h in(('f169','16:9',80,90,920,518),('f916','9:16',80,690,205,364),('f45','4:5',325,690,291,364),('f11','1:1',636,690,364,364)))+'<h1 class=w style="left:80px;bottom:80px;font-size:72px">Una scena sola.</h1>')
a('09 beta',1080,1350,i('k9','transform:scale(1.4) translateX(14%)')+'<h1 style="left:80px;top:90px;font-size:178px">2,99 €</h1><p style="left:80px;top:310px;font-size:46px">La beta di Morso.<br>Prezzo di lancio<br>per i primi 1000.</p>')
# storie: fascia alta e bassa libere, spazio per gli adesivi
a('storia 1 provalo',1080,1920,i('s1')+'<h1 style="left:80px;top:290px;font-size:84px">Dieci secondi<br>del tuo beat.</h1><p style="left:80px;top:1330px">Scegli il pezzo, scegli la forma,<br>salva il video.</p>')
a('storia 2 sondaggio',1080,1920,i('s2a','height:960px')+i('s2b','top:960px;height:960px')+'<h1 style="left:80px;top:290px;font-size:88px">Cromo</h1><h1 style="left:80px;top:1480px;font-size:88px">o vetro?</h1>')
a('storia 3 mandami il beat',1080,1920,i('s3')+'<div style="position:absolute;left:80px;right:80px;top:560px;background:#dcd9d4;padding:64px 56px;height:640px"><h1 style="position:static;font-size:84px">Mandaci<br>il tuo beat.</h1><p style="position:static;margin-top:26px">I più belli<br>li facciamo muovere.</p></div>')
a('storia 4 beta',1080,1920,i('s4','transform:scale(1.4) translateX(14%)')+'<h1 style="left:80px;top:290px;font-size:172px">2,99 €</h1><p style="left:80px;top:500px;font-size:48px">Beta di Morso.<br>Per i primi 1000.</p>')
for k,(f,t) in enumerate((('h1','Prova'),('h2','Forme'),('h3','Guide'),('h4','Beta')),1):a(f'evidenza {k} {t.lower()}',1080,1920,f'<div style="position:absolute;left:0;top:420px;width:1080px;height:1080px"><img src="{L}{f}.jpg"></div>' if 0 else i(f))
with sync_playwright() as p:
    b=p.chromium.launch()
    for n,(w,h,x) in P.items():
        g=b.new_page(viewport={'width':w,'height':h});f=pathlib.Path('/home/claude/sito/lab/_g.html');f.write_text(f'<meta charset=utf-8><style>{CSS}body{{width:{w}px;height:{h}px}}</style>{x}');g.goto(f.as_uri());g.evaluate('document.fonts.ready');g.wait_for_timeout(150)
        s='post' if n[0]=='0' else 'storie' if n.startswith('storia') else 'storie in evidenza';(K/s).mkdir(parents=True,exist_ok=True);g.screenshot(path=str(K/s/f'{n}.png'));g.close()
    # intestazione mail
    b.close()
from PIL import Image
o=Image.new('RGB',(1500,1900),'red');po=sorted((K/'post').glob('*.png'))[::-1]
for j,f in enumerate(po):o.paste(Image.open(f).convert('RGB').resize((300,375)),(j%3*304,j//3*379))
for j,f in enumerate(sorted((K/'storie').glob('*.png'))):o.paste(Image.open(f).convert('RGB').resize((280,498)),(930+j%2*285,j//2*503))
for j,f in enumerate(sorted((K/'storie in evidenza').glob('*.png'))):o.paste(Image.open(f).convert('RGB').resize((220,391)),(j*225,1160))
o.save('/tmp/z.png')
