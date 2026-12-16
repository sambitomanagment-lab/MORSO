from go import run
P=[[8,0,12,2,.85,.35,.5,.5]]
run([('f169.jpg',dict(w=1280,h=720,t=2.2,n=8,p=P)),('f916.jpg',dict(w=540,h=960,t=2.2,n=8,p=P)),('f45.jpg',dict(w=720,h=900,t=2.2,n=8,p=P)),('f11.jpg',dict(w=800,h=800,t=2.2,n=8,p=P)),
('grid.jpg',dict(w=1080,h=1080,t=1.4,n=8,layout=3,bg=2,g=dict(move=0),p=[[2,0,12,2,.85,.35,.5,.5],[7,0,12,2,.85,.35,.5,.5],[9,0,12,2,.85,.35,.5,.5],[6,0,12,2,.85,.35,.5,.5]]))])
from PIL import Image
for n in('f169','f916','f45','f11','grid'):
    i=Image.open(n+'.jpg');i.thumbnail((960,960));i.save(f'../out/assets/img/{n}.webp',quality=84,method=6)
