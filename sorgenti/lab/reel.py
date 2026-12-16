import sys,base64,subprocess,time
from playwright.sync_api import sync_playwright
B=60/140;p=lambda m,c,t,z=.5:[m,0,c,t,.85,.35,.5,z]
R={'reel1':[dict(t=0,p=p(2,12,2))],
'reel2':[dict(t=0,p=p(9,0,0)),dict(t=4*B,p=p(1,0,0,.55)),dict(t=8*B,p=p(7,0,0)),dict(t=12*B,p=p(3,0,0))],
'reel3':[dict(t=0,p=p(6,12,0)),dict(t=3*B,p=p(6,12,1),keep=1),dict(t=6*B,p=p(6,12,2),keep=1),dict(t=8*B,p=p(6,12,3),keep=1),dict(t=11*B,p=p(6,12,4),keep=1),dict(t=13.5*B,p=p(6,12,5),keep=1)]}
n=sys.argv[1];N=int(sys.argv[2]) if len(sys.argv)>2 else round(16*B*30)
with sync_playwright() as pw:
    b=pw.chromium.launch(args=['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']);g=b.new_page();g.set_default_timeout(900000);g.on('pageerror',lambda e:print('ERR',e))
    g.goto('file:///home/claude/sito/lab/shot.html');g.evaluate('o=>seqInit(o)',dict(w=1080,h=1920,q=.6,n=1,cuts=R[n],seed=2))
    f=subprocess.Popen(['ffmpeg','-v','error','-y','-f','image2pipe','-r','30','-c:v','mjpeg','-i','-','-c:v','libx264','-crf','12','-preset','fast','-pix_fmt','yuv420p',f'/home/claude/kit/v/{n}_raw.mp4'],stdin=subprocess.PIPE)
    t=time.time()
    for k in range(N):f.stdin.write(base64.b64decode(g.evaluate('k=>seqFrame(k)',k).split(',')[1]))
    f.stdin.close();f.wait();print(n,N,round(time.time()-t,1),'s',flush=True);b.close()
