import base64,subprocess,sys
from playwright.sync_api import sync_playwright
N=206;OUT='/home/claude/sito/kit/reel/';import os;os.makedirs(OUT,exist_ok=True)
v=lambda m,c,t,z=.5,i=.85:[m,0,c,t,i,.33,.5,z]
F={'reel-1-vetro-latte':[(N,v(2,12,2,.56))],'reel-2-bianco-e-nero':[(N,v(3,0,0))],
'reel-3-otto-forme':[(None,p) for p in(v(6,12,2,.58),v(9,0,0),v(1,12,0,.56,.95),v(7,0,0),v(8,12,2),v(3,5,0),v(0,0,0,.6),v(2,9,2,.58))]}
with sync_playwright() as p:
    b=p.chromium.launch(args=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']);g=b.new_page();g.set_default_timeout(900000);g.on('pageerror',lambda e:print('ERR',e,flush=True));g.goto('file:///home/claude/sito/lab/film.html')
    for nome,S in F.items():
        ff=subprocess.Popen(['ffmpeg','-v','error','-y','-f','image2pipe','-framerate','30','-c:v','mjpeg','-i','-','-f','s16le','-ar','44100','-ac','2','-i','/tmp/beat.raw','-t',f'{N/30:.3f}','-map','0:v','-map','1:a','-vf','scale=out_color_matrix=bt709:out_range=tv,format=yuv420p','-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-c:v','libx264','-preset','medium','-crf','16','-c:a','aac','-b:a','256k','-movflags','+faststart',OUT+nome+'.mp4'],stdin=subprocess.PIPE)
        cur=-1
        for f in range(N):
            k=min(len(S)-1,int(f/30/(60/140*2)+1e-6)) if len(S)>1 else 0;t=f/30
            if k!=cur:o=dict(w=1080,h=1920,q=.75,t=t,p=[S[k][1]]);g.evaluate('o=>apri(o)',o);cur=k
            ff.stdin.write(base64.b64decode(g.evaluate('([o,t])=>quadro(o,t)',[o,t]).split(',')[1]))
            if f%40==0:print(nome,f,flush=True)
        ff.stdin.close();ff.wait();print('FATTO',nome,flush=True)
    b.close()
