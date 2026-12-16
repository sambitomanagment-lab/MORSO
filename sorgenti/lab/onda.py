import base64,pathlib
from playwright.sync_api import sync_playwright
with sync_playwright() as p:
    b=p.chromium.launch();g=b.new_page();g.goto('file:///home/claude/sito/lab/shot.html')
    d=g.evaluate('''()=>{const SR=44100,[l,r]=demoTrack(SR),n=l.length,A=new Analyzer(SR),x=new Float32Array(FN),N=Math.round(n/SR*30),o=[];
    for(let z=0;z<2;z++)for(let f=0;f<N;f++){for(let s=0;s<2;s++){const e=Math.round((f/30+s/60)*SR);for(let i=0;i<FN;i++){const q=(e-FN+i+n)%n;x[i]=(l[q]+r[q])/2}A.process(x,1/60,.5)}
     if(z)for(const v of[...A.spec,...A.b,A.hit])o.push(Math.round(Math.min(1,Math.max(0,v/1.25))*255))}return o}''')
    b.close()
print(len(d),len(d)//37)
pathlib.Path('/home/claude/sito/lab/onda.b64').write_text(base64.b64encode(bytes(d)).decode())
