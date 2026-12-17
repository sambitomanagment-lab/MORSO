import json,re,subprocess,pathlib,html,sys
S=pathlib.Path(__file__).parent;O=S/'out';DOM='https://himorso.date';OGGI='2026-12-16';OGGI_T='16 dicembre 2026'
L=json.loads(subprocess.check_output(['node','-e',"global.window={};require('%s/lang.js');console.log(JSON.stringify(window.MORSO_LANG))"%O]))
assert L['it'].keys()==L['en'].keys(),L['it'].keys()^L['en'].keys()
I=L['it'];e=lambda s:html.escape(s,quote=True)
def t(k,tag='span',cl='',ex=''):return f'<{tag}{" class="+chr(34)+cl+chr(34) if cl else ""}{" "+ex if ex else ""} data-t="{k}">{e(I[k])}</{tag}>'
CAT=[('vis','Visualizer','Cosa sono, come si fanno e con quale strumento.'),('fl','FL Studio e plugin','Installare, trovare ed esportare senza perdere tempo.'),('spo','Spotify','Canvas, copertina, volume e pubblicazione.'),('soc','Social','Formati giusti e modi onesti di farsi ascoltare.'),('beat','Beat','Type beat, licenze e vendita.'),('pro','Promozione','Un piano che regge anche senza budget.')]
def testa(r,title,desc,url,img,ld,tipo='',meta='',extra='',cls='',q=None):
    cur=q
    return f'''<!DOCTYPE html>
<html lang="it">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>{e(title)}</title>
<meta name="description" content="{e(desc)}">
<link rel="canonical" href="{DOM}{url}">
<meta property="og:type" content="{'article' if tipo=='guida' else 'website'}">
<meta property="og:site_name" content="Morso">
<meta property="og:locale" content="it_IT">
<meta property="og:title" content="{e(title)}">
<meta property="og:description" content="{e(desc)}">
<meta property="og:url" content="{DOM}{url}">
<meta property="og:image" content="{DOM}/assets/img/{img}">
<meta property="og:image:width" content="1200">
<meta property="og:image:height" content="630">
<meta name="twitter:card" content="summary_large_image">
<meta name="theme-color" content="{'#0a0a0a' if cls=='pprova' else '#dcd9d4'}">
<link rel="icon" href="{r}favicon.ico" sizes="32x32">
<link rel="icon" href="{r}icons/icon-192.png" type="image/png" sizes="192x192">
<link rel="apple-touch-icon" href="{r}icons/apple-touch-icon.png">
<link rel="manifest" href="{r}site.webmanifest">
<link rel="preload" href="{r}assets/f/largo.woff2" as="font" type="font/woff2" crossorigin>
<link rel="stylesheet" href="{r}assets/stile.css">{extra}
{''.join('<script type="application/ld+json">'+json.dumps(x,ensure_ascii=False).replace('</','<'+chr(92)+'/')+'</script>'+chr(10) for x in ld)}</head>
<body{f' class="{cls}"' if cls else ''} data-tipo="{tipo}" data-meta="{meta}">
<a class="salta" href="#contenuto" data-t="nav.skip">{I['nav.skip']}</a>
<header class="testa"><div class="dentro">
<a class="marchio" href="{r or './'}">MORSO</a>
<nav class="voci" aria-label="Morso">
<a href="{r}prova/"{' aria-current="page"' if cur=='prova' else ''} data-t="nav.try">{I['nav.try']}</a>

<a href="{r}#domande" data-t="nav.faq">{I['nav.faq']}</a>
<a href="{r}#dettagli" data-t="nav.specs">{I['nav.specs']}</a>
</nav>
<div class="lingua" role="group" aria-label="Lingua / Language"><button type="button" data-l="it" aria-pressed="true" lang="it" aria-label="Italiano">IT</button><button type="button" data-l="en" aria-pressed="false" lang="en" aria-label="English">EN</button></div>
<button class="apri" type="button" aria-expanded="false" data-t="nav.menu">{I['nav.menu']}</button>
</div></header>
'''
def compra(cl='b'):return f'<a class="{cl}" href="#prezzo" data-compra data-t="cta.buy">{I["cta.buy"]}</a>'
def piede(r,js=(),foot=True):
    f=f'''<footer class="piede buio"><div class="dentro">{t('foot.note','p')}
<a href="{r}prova/" data-t="nav.try">{I['nav.try']}</a><a href="{r}#domande" data-t="nav.faq">{I['nav.faq']}</a><a data-contatto hidden data-t="foot.contact">{I['foot.contact']}</a><a data-ig hidden>Instagram</a></div></footer>
''' if foot else ''
    return f+f'''<dialog id="acquisto" aria-labelledby="acqt">{t('buy.title','h2','','id="acqt"')}{t('buy.sub','p')}
<form hidden><label for="acqm" data-t="buy.mail">{I['buy.mail']}</label><input id="acqm" type="email" required autocomplete="email" data-ph="buy.label" placeholder="{I['buy.label']}"><button class="b" data-t="buy.send">{I['buy.send']}</button>{t('buy.privacy','small')}</form>
<div class="gruppo"><a class="b" href="{r}prova/" data-t="cta.try">{I['cta.try']}</a><button type="button" class="b piano" data-chiudi data-t="nav.close">{I['nav.close']}</button></div></dialog>
<script src="{r}config.js"></script><script src="{r}lang.js"></script><script src="{r}assets/sito.js"></script>{''.join(f'<script src="{r}assets/{j}" defer></script>' for j in js)}
</body>
</html>
'''
def faqld(q):return{"@context":"https://schema.org","@type":"FAQPage","mainEntity":[{"@type":"Question","name":a,"acceptedAnswer":{"@type":"Answer","text":b}} for a,b in q]}
ORG={"@type":"Organization","name":"Morso","url":DOM+"/","logo":DOM+"/icons/icon-512.png"}
IMG='assets/img/'
NFAQ=(2,3,4,1,6,5)
# ---- pagina iniziale
fq=[(I[f'faq.{i}q'],I[f'faq.{i}a']) for i in NFAQ]
app={"@context":"https://schema.org","@type":"SoftwareApplication","name":"Morso","applicationCategory":"MultimediaApplication","operatingSystem":"macOS 11, Windows 10","softwareVersion":"0.9.0 beta 5","description":I['m.desc'],"image":DOM+"/assets/img/og.jpg","offers":{"@type":"Offer","price":"2.99","priceCurrency":"EUR","url":"https://payhip.com/b/Oy2tQ"},"publisher":ORG}
def motivo(i,img):return f'<div class="motivo">{img}{t(f"why.{i}t","h3")}{t(f"why.{i}","p")}</div>'
home=testa('',I['m.title'],I['m.desc'],'/','og.jpg',[app,faqld(fq)],meta='m.',extra=f'\n<link rel="preload" as="image" href="{IMG}hero_m3.webp" media="(max-width:959px)"><link rel="preload" as="image" href="{IMG}hero_d2.webp" imagesrcset="{IMG}hero_d2.webp 2400w, {IMG}hero_d4.webp 4000w" imagesizes="158vw" media="(min-width:960px)">')+f'''<main id="contenuto">
<div class="apre">
<div class="scena" aria-hidden="true"><picture><source media="(min-width:960px)" srcset="{IMG}hero_d2.webp 2400w, {IMG}hero_d4.webp 4000w" sizes="158vw"><img src="{IMG}hero_m3.webp" alt="" width="1290" height="2550" fetchpriority="high"></picture><canvas id="vetro"></canvas></div>
<div class="dentro">{t('h.title','h1')}
<div class="sotto">{t('h.sub','p')}<div class="gruppo">{compra()}<a class="b piano" href="prova/#guida" data-t="cta.try">{I['cta.try']}</a></div>{t('h.price','small')}</div></div>
</div>
<section class="vivo buio" id="anteprima"><div class="dentro">{t('live.title','h2')}{t('live.sub','p')}</div>
<div class="palco"><img src="{IMG}cat-spo.webp" width="1600" height="900" loading="lazy" alt=""><canvas id="palco" aria-hidden="true"></canvas></div>
<div class="dentro tasti"><p id="spento" hidden data-t="live.off">{I['live.off']}</p><div class="riga" id="forme" role="group" aria-label="Forma"></div><div class="riga" id="luci" role="group" aria-label="Luce"></div><div class="gruppo"><a class="b" href="prova/#guida" data-t="live.more">{I['live.more']}</a></div></div></section>
<section class="perche" id="vantaggi"><div class="dentro">{t('why.title','h2')}
<div class="tre">
{motivo(2,'<div class="cornici">'+''.join(f'<img src="{IMG}{n}.webp" width="{w}" height="{h}" style="flex:{w/h:.4f}" loading="lazy" alt="">' for n,w,h in(('f169',960,540),('f916',540,960),('f45',720,900),('f11',800,800)))+'</div>')}
{motivo(3,f'<img src="{IMG}grid.webp" width="960" height="960" loading="lazy" data-alt="why.altgrid" alt="{I["why.altgrid"]}">')}
{motivo(4,f'<img src="{IMG}fer.webp" width="900" height="900" loading="lazy" data-alt="why.altfer" alt="{I["why.altfer"]}">')}
</div></div></section>
<section id="domande"><div class="dentro dom">{t('faq.title','h2')}<div>{''.join(f'<details><summary data-t="faq.{i}q">{e(I[f"faq.{i}q"])}</summary>{t(f"faq.{i}a","p")}</details>' for i in NFAQ)}</div></div></section>
<section class="dettagli buio" id="dettagli"><div class="dentro dom"><div id="prezzo">{t('end.title','h2')}{compra()}{t('h.price','p')}</div>
<dl>{''.join(f'<div>{t(f"s.{i}k","dt")}{t(f"s.{i}","dd")}</div>' for i in range(1,8))}</dl></div></section>
</main>
'''+piede('',['motore.js','vivo.js'])
(O/'index.html').write_text(home)
# ---- prova
def rig(h,idd,cls='riga'):return f'<div>{t(h,"h2")}<div class="{cls}" id="{idd}"></div></div>'
prova=testa('../',I['m.ptitle'],I['m.pdesc'],'/prova/','og.jpg',[{"@context":"https://schema.org","@type":"WebApplication","name":"Morso, prova nel browser","url":DOM+"/prova/","applicationCategory":"MultimediaApplication","operatingSystem":"Qualsiasi, serve WebGL 2","description":I['m.pdesc'],"offers":{"@type":"Offer","price":"0","priceCurrency":"EUR"},"publisher":ORG}],meta='m.p',cls='pprova',q='prova')+f'''<main id="contenuto" class="tavolo">
<h1 style="position:absolute;width:1px;height:1px;overflow:hidden;clip-path:inset(50%)" data-t="t.h1">{I['t.h1']}</h1>
<div class="alto"><div id="palco"><canvas id="cv"></canvas><div id="tempo" hidden></div><div id="msg" role="status" hidden></div></div>
<div class="barra"><button id="play" type="button" data-t="t.play">{I['t.play']}</button><label>{t('t.load')}<input type="file" id="file" data-aria="t.load"></label><button id="rec" type="button" aria-pressed="false"><i></i><span>{I['t.rec']}</span></button></div><div id="ora" data-x>{I['t.hint']}</div></div>
<div class="comandi">
<div id="pezzo"><h2>{t('t.part')} <b id="zona"></b></h2><canvas id="onda" tabindex="0" role="slider" aria-label="Punto di inizio / Start point" aria-valuemin="0"></canvas><canvas id="giro" aria-hidden="true"></canvas><label class="cur">{t('t.len')}<b id="dval"></b><input type="range" id="durata" min="3" max="10" step="1"></label></div>
{rig('t.scenes','pre')}{rig('t.panels','lay')}<div class="riga" id="tabs" hidden></div>
{rig('t.shape','mods','')}<div id="gmat">{t('t.mat','h2')}<div class="riga" id="mats"></div><h2>{t('t.light')} <b id="lnome"></b></h2><div id="pals"></div></div>{rig('t.listen','srcs')}{rig('t.format','fmt')}
<div>{t('t.tune','h2')}<div class="curs" id="psl"></div><div class="curs" id="gsl"></div></div>{rig('t.drift','dri')}{rig('t.mirror','mir')}{rig('t.back','bgs')}
{t('t.private','p')}
<div class="invito" id="prezzo">{t('t.limit','p')}{compra()}{t('h.price','p')}</div><button type="button" class="par" id="rifai" data-t="u.start">{I['u.start']}</button>
</div>
<aside id="guida" hidden aria-live="polite"></aside></main>
'''.replace('data-aria="t.load"','aria-label="Carica brano"')+piede('../',['motore.js','prova.js','guida.js'],False)
(O/'prova/index.html').write_text(prova)
# ---- area partner (fuori dal menu e dai motori di ricerca)
pa=testa('../',I['m.patitle'],I['m.padesc'],'/partner/','og.jpg',[],meta='m.pa',extra='\n<meta name="robots" content="noindex,nofollow">\n<meta name="referrer" content="no-referrer">',q='partner')+f'''<main id="contenuto" class="pax"><div class="dentro">
<form id="paf"><h1 data-t="pa.in">{I['pa.in']}</h1>{t('pa.insub','p')}<label for="pac" data-t="pa.code">{I['pa.code']}</label><input id="pac" autocomplete="off" autocapitalize="characters" spellcheck="false" required maxlength="40"><button class="b" data-t="pa.go">{I['pa.go']}</button><p id="pae" role="alert"></p></form>
<section id="pad" hidden><h1><span data-t="pa.hi">{I['pa.hi']}</span> <span id="pan"></span>.</h1>{t('pa.sub','p')}
<div id="pat">{t('pa.phone','p')}<button type="button" class="b" id="pal" data-t="pa.copy">{I['pa.copy']}</button></div>
<form method="post" action="/partner/api/scarica" id="pas"><input type="hidden" name="codice"><button class="b" name="sistema" value="mac" data-t="pa.mac">{I['pa.mac']}</button><button class="b" name="sistema" value="windows" data-t="pa.win">{I['pa.win']}</button></form>
<p class="par"><span data-t="pa.left">{I['pa.left']}</span> <b id="paq"></b></p><p id="paz" hidden data-t="pa.end">{I['pa.end']}</p>
<div class="pai"><div>{t('pa.how','h2')}<ol>{t('pa.m1','li')}{t('pa.w1','li')}{t('pa.d1','li')}</ol></div><div>{t('pa.tell','h2')}{t('pa.tells','p')}<p><a data-contatto hidden data-t="foot.contact">{I['foot.contact']}</a></p></div></div></section>
</div></main>
'''+piede('../',['partner.js'])
(O/'partner').mkdir(exist_ok=True);(O/'partner/index.html').write_text(pa)
# ---- link in bio
(O/'link').mkdir(exist_ok=True)
lk=testa('../',I['m.ltitle'],I['m.ldesc'],'/link/','og.jpg',[],meta='m.l',extra='\n<meta name="robots" content="noindex">')
lk=re.sub(r'<header class="testa">.*?</header>\n','<header class="testa" hidden><button class="apri"></button></header>\n',lk,flags=re.S)+f'''<main id="contenuto" class="bio"><picture><source media="(min-aspect-ratio:11/10)" srcset="../{IMG}hero_d2.webp 2400w, ../{IMG}hero_d4.webp 4000w" sizes="max(100vw, 137vh)"><img src="../{IMG}hero_m3.webp" width="1290" height="2550" alt=""></picture><div>{t('h.title','h1')}
<a class="b" href="../prova/#guida" data-t="cta.try">{I['cta.try']}</a>{compra()}
<div class="lingua" role="group" aria-label="Lingua / Language"><button type="button" data-l="it" aria-pressed="true" aria-label="Italiano">IT</button><button type="button" data-l="en" aria-pressed="false" aria-label="English">EN</button></div></div></main>
'''+piede('../',foot=False)
(O/'link/index.html').write_text(lk)
# ---- guide
def inl(s):
    s=e(s).replace('&#x27;','’').replace('&quot;','"')
    s=re.sub(r'\*\*(.+?)\*\*',r'<strong>\1</strong>',s);s=re.sub(r'`(.+?)`',r'<code>\1</code>',s)
    def a(m):
        u=m[2]
        if u.startswith('http'):return f'<a href="{u}" rel="noopener">{m[1]}</a>'
        if u=='prova':return f'<a href="../../prova/">{m[1]}</a>'
        LINKS.append((CURR,u));return f'<a href="../{u}/">{m[1]}</a>'
    return re.sub(r'\[(.+?)\]\((.+?)\)',a,s)
LINKS=[];CURR=''
G=[]
for c,_,_ in CAT:
    f=S/f'src/guide/{c}.txt'
    if not f.exists():continue
    for blk in re.split(r'^=== ',f.read_text(),flags=re.M)[1:]:
        h,body=blk.split('\n',1);slug,h1,mt,md=[x.strip() for x in h.split('|')];G.append(dict(c=c,slug=slug,h1=h1,mt=mt,md=md,body=body.strip()))
BY={g['slug']:g for g in G};slugid=lambda s:re.sub(r'[^a-z0-9]+','-',__import__('unicodedata').normalize('NFD',s.lower()).encode('ascii','ignore').decode()).strip('-')
def corpo(b):
    out=[];toc=[];faq=[];rel=[];intro=[];ls=b.split('\n');i=0;seen=False;plain=lambda s:re.sub(r'\[(.+?)\]\(.+?\)',r'\1',s).replace('**','').replace('`','')
    while i<len(ls):
        x=ls[i].strip()
        if not x:i+=1;continue
        if x.startswith('## '):seen=True;k=slugid(x[3:]);toc.append((k,x[3:]));out.append(f'<h2 id="{k}">{inl(x[3:])}</h2>')
        elif x.startswith('### '):out.append(f'<h3>{inl(x[4:])}</h3>')
        elif re.match(r'(- |\d+\. )',x):
            o=x[0]!='-';it=[]
            while i<len(ls) and re.match(r'(- |\d+\. )',ls[i].strip()):it.append(inl(re.sub(r'^(- |\d+\. )','',ls[i].strip())));i+=1
            tg='ol' if o else 'ul';out.append(f'<{tg}>'+''.join(f'<li>{z}</li>' for z in it)+f'</{tg}>');continue
        elif x.startswith('|'):
            rw=[]
            while i<len(ls) and ls[i].strip().startswith('|'):rw.append([inl(z.strip()) for z in ls[i].strip().strip('|').split('|')]);i+=1
            out.append('<div class="scorri"><table><thead><tr>'+''.join(f'<th scope="col">{z}</th>' for z in rw[0])+'</tr></thead><tbody>'+''.join('<tr>'+''.join(f'<td>{z}</td>' for z in r)+'</tr>' for r in rw[1:])+'</tbody></table></div>');continue
        elif x.startswith('> '):
            a,_,c=x[2:].partition(': ');out.append(f'<div class="esempio"><strong>{inl(a)}</strong> {inl(c)}</div>')
        elif x.startswith('?? '):faq.append((x[3:],ls[i+1].strip()));i+=1
        elif x.startswith('@@ '):rel=x[3:].split()
        elif not seen:intro.append(x)
        else:out.append(f'<p>{inl(x)}</p>')
        i+=1
    return out,toc,faq,rel,intro,plain
conta=[]
for g in G:
    CURR=g['slug'];out,toc,faq,rel,intro,plain=corpo(g['body']);g['intro']=plain(intro[0]);u=f"/guide/{g['slug']}/";cn=dict((a,b) for a,b,_ in CAT)[g['c']]
    for r in rel:LINKS.append((CURR,r))
    assert len(faq)>=3 and len(rel)>=3,(CURR,len(faq),rel)
    w=len(re.sub('<[^>]+>',' ',' '.join(out)+' '.join(a+' '+b for a,b in faq)+' '.join(intro)).split());conta.append((w,CURR))
    art={"@context":"https://schema.org","@type":"Article","headline":g['h1'],"description":g['md'],"image":f"{DOM}/assets/img/og-{g['c']}.jpg","inLanguage":"it","datePublished":OGGI,"dateModified":OGGI,"author":ORG,"publisher":ORG,"mainEntityOfPage":DOM+u,"articleSection":cn,"wordCount":w}
    br={"@context":"https://schema.org","@type":"BreadcrumbList","itemListElement":[{"@type":"ListItem","position":1,"name":"Morso","item":DOM+"/"},{"@type":"ListItem","position":2,"name":"Guide","item":DOM+"/guide/"},{"@type":"ListItem","position":3,"name":g['h1'],"item":DOM+u}]}
    p=testa('../../',g['mt'],g['md'],u,f"og-{g['c']}.jpg",[art,faqld([(a,plain(b)) for a,b in faq]),br],tipo='guida',q='guide')+f'''<main id="contenuto"><article class="art">
<header class="testata"><div class="dentro"><a href="../" data-t="a.back">{I['a.back']}</a><h1>{inl(g['h1'])}</h1>{''.join(f'<p class="intro">{inl(z)}</p>' for z in intro)}<p class="data">{t('a.updated')} <time datetime="{OGGI}">{OGGI_T}</time></p></div><img src="../../{IMG}cat-{g['c']}.webp" width="1600" height="900" alt=""></header>
<div class="dentro corpo"><nav class="sommario" aria-label="{I['a.toc']}">{t('a.toc','p')}<ol>{''.join(f'<li><a href="#{k}">{inl(n)}</a></li>' for k,n in toc)}<li><a href="#domande-frequenti" data-t="a.faq">{I['a.faq']}</a></li></ol></nav>
<div><div class="testo">{chr(10).join(out)}
<h2 id="domande-frequenti" data-t="a.faq">{I['a.faq']}</h2>{''.join(f'<details><summary>{inl(a)}</summary><p>{inl(b)}</p></details>' for a,b in faq)}</div>
<aside class="prova-ora buio">{t('a.ctat','h2')}{t('a.cta','p')}<a class="b" href="../../prova/" data-t="cta.try">{I['cta.try']}</a></aside>
<nav class="altre" aria-label="{I['a.rel']}">{t('a.rel','h2')}<ul class="lista" style="grid-template-columns:1fr">{''.join(f'<li><a href="../{r}/"><b>{inl(BY[r]["h1"]) if r in BY else r}</b></a></li>' for r in rel)}</ul></nav></div></div>
</article></main>
'''+piede('../../')
    d=O/'guide'/g['slug'];d.mkdir(exist_ok=True);(d/'index.html').write_text(p)
bad=[(a,b) for a,b in LINKS if b not in BY];print('link a guide mancanti:',bad[:20],len(bad))
idx=testa('../',I['m.gtitle'],I['m.gdesc'],'/guide/','og-vis.jpg',[{"@context":"https://schema.org","@type":"CollectionPage","name":I['g.title'],"url":DOM+"/guide/","inLanguage":"it","hasPart":[{"@type":"Article","headline":g['h1'],"url":f"{DOM}/guide/{g['slug']}/"} for g in G]}],meta='m.g',q='guide')+f'''<main id="contenuto"><div class="dentro gapre">{t('g.title','h1')}{t('g.sub','p')}{t('g.it','p')}<label class="cerca">{t('g.find')}<input id="cerca" type="search" autocomplete="off"></label></div>
<div class="dentro"><p id="nulla" hidden data-t="g.none">{I['g.none']}</p>{''.join(f'<section class="cat" id="{c}"><img class="fascia" src="../{IMG}cat-{c}.webp" width="1600" height="900" loading="lazy" alt=""><h2>{n}</h2><p>{d}</p><ul class="lista">'+''.join(f'<li><a href="{g["slug"]}/"><b>{inl(g["h1"])}</b><span>{e(g["md"])}</span></a></li>' for g in G if g['c']==c)+'</ul></section>' for c,n,d in CAT)}</div></main>
'''+piede('../')
(O/'guide/index.html').write_text(idx)
urls=['/','/prova/','/guide/']+[f"/guide/{g['slug']}/" for g in G]
(O/'sitemap.xml').write_text('<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n'+''.join(f'  <url><loc>{DOM}{u}</loc><lastmod>{OGGI}</lastmod></url>\n' for u in urls)+'</urlset>\n')
(O/'robots.txt').write_text(f'User-agent: *\nAllow: /\n\nSitemap: {DOM}/sitemap.xml\n')
(O/'site.webmanifest').write_text(json.dumps({"name":"Morso","short_name":"Morso","description":I['m.desc'],"lang":"it","start_url":"./prova/","scope":"./","display":"standalone","background_color":"#dcd9d4","theme_color":"#0a0a0a","icons":[{"src":"icons/icon-192.png","sizes":"192x192","type":"image/png"},{"src":"icons/icon-512.png","sizes":"512x512","type":"image/png"},{"src":"icons/icon-512.png","sizes":"512x512","type":"image/png","purpose":"maskable"}]},ensure_ascii=False,indent=1))
(O/'404.html').write_text('<!DOCTYPE html><html lang="it"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="robots" content="noindex"><title>Pagina non trovata | Morso</title><style>body{margin:0;min-height:100vh;display:grid;place-content:center;gap:18px;padding:24px;background:#dcd9d4;color:#0a0a0a;font:400 19px/1.5 system-ui,sans-serif}h1{margin:0;font-size:38px;line-height:1.1}a{color:inherit;font-weight:700}</style></head><body><h1>Questa pagina non c’è</h1><p>Il link è sbagliato o la pagina è stata spostata.</p><p><a href="/">Vai alla pagina iniziale</a></p></body></html>\n')
for k in('mt','md'):
    v=[g[k] for g in G]+[I['m.title' if k=='mt' else 'm.desc'],I['m.ptitle' if k=='mt' else 'm.pdesc'],I['m.gtitle' if k=='mt' else 'm.gdesc']];assert len(set(v))==len(v),'doppioni '+k
    print(k,'lunghi:',[(len(x),x) for x in v if len(x)>(62 if k=='mt' else 160)])
print(len(G),'guide; parole min/max/media',min(conta)if conta else'',max(conta)if conta else'',sum(x for x,_ in conta)//max(1,len(conta)))
