# Misura quanto ogni forma si avvicina al bordo (100% = tocca), a intensita' massima
import io,base64
from shots import *
from PIL import Image
import numpy as np
def jobs(g):
  for m,n in [(0,'Mercurio'),(1,'Ferro'),(2,'Nastro'),(6,'Membrana')][:int(__import__('sys').argv[1]) if len(__import__('sys').argv)>1 else 4]:
    for f,(w,h) in {'9:16':(108,192),'1:1':(128,128),'16:9':(192,108)}.items():
      mx=0;out=0
      for i in range(14):
        d=g.evaluate('a=>shot(a[0],a[1],a[2],a[3],1,1)',[st(p=[[m,0,7,1,1,.2,.5,.5]],g=(.6,1,0,.5,0)),w,h,1.3+i*.83])
        a=np.asarray(Image.open(io.BytesIO(base64.b64decode(d.split(',')[1]))).convert('L')).astype(int)
        bg=np.median(np.concatenate([a[0],a[-1]])); k=np.abs(a-bg)>45; y,x=np.where(k)
        if len(x): e=max(abs(2*x/(w-1)-1).max() if w<=h else 0,abs(2*y/(h-1)-1).max() if h<=w else 0); mx=max(mx,e); out+=e>.985
      print(n,f,f'{mx:.0%}','tocca il bordo' if out else 'ok',out)
run(jobs)
