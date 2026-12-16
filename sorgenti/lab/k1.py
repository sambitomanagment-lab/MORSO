from go import run
import sys
p=lambda m,c,t,z=.5,s=0:[m,s,c,t,.85,.35,.5,z]
K='/home/claude/kit/r/'
F=dict(w=1080,h=1350,n=9);T=dict(w=1080,h=1920,n=9)
run([(K+'n_latte.jpg',dict(F,t=1.1,p=[p(2,12,2)])),(K+'colata_latte.jpg',dict(F,t=2.2,p=[p(3,12,2)])),(K+'ferro_puro.jpg',dict(F,t=1.15,g=dict(glow=.3),p=[p(1,0,0,.55)])),
(K+'gorgo_puro.jpg',dict(F,t=1.4,p=[p(7,0,0)])),(K+'membrana_latte.jpg',dict(F,t=1.35,p=[p(6,12,2)])),(K+'labirinto_puro.jpg',dict(F,t=1.75,p=[p(9,0,0)])),(K+'stagno_latte.jpg',dict(F,t=2.3,p=[p(4,12,2)])),(K+'merc_puro.jpg',dict(F,t=1.1,p=[p(0,0,0,.55)])),(K+'colonna_latte.jpg',dict(F,t=2.2,p=[p(8,12,2)])),
(K+'s_nastro.jpg',dict(T,t=2.3,p=[p(2,12,2)])),(K+'s_colata.jpg',dict(T,t=1.1,p=[p(3,12,2)])),(K+'s_gorgo.jpg',dict(T,t=1.4,p=[p(7,0,0)])),(K+'s_membrana.jpg',dict(T,t=1.75,p=[p(6,12,2)])),(K+'s_labirinto.jpg',dict(T,t=1.1,p=[p(9,12,2)])),(K+'s_merc.jpg',dict(T,t=1.35,p=[p(0,0,0)])),
(K+'m_colata.jpg',dict(w=1200,h=560,t=2.2,n=9,p=[p(3,12,2)])),(K+'m_nastro.jpg',dict(w=1200,h=560,t=1.1,n=9,p=[p(2,12,2,.55)])),(K+'m_gorgo.jpg',dict(w=1200,h=560,t=1.4,n=9,p=[p(7,12,2)])),(K+'m_membrana.jpg',dict(w=1200,h=560,t=1.35,n=9,p=[p(6,12,2,.55)]))])
