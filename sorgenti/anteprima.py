# copia del sito per l'anteprima privata: link alle cartelle resi espliciti, salvataggio adattato
import re,shutil,pathlib,json
S=pathlib.Path('/home/claude/sito');P=S/'ante';shutil.rmtree(P,ignore_errors=True);shutil.copytree(S/'out',P)
for n in('LEGGIMI.txt','404.html','sitemap.xml','robots.txt','site.webmanifest','favicon.ico','assets/f/OFL.txt'):(P/n).unlink()
def link(m):
    h=m[1]
    if re.match(r'https?:|mailto:|#',h):return m[0]
    a,x,f=h.partition('#');
    if a=='./' :a='index.html'
    elif a.endswith('/'):a+='index.html'
    elif a=='' :a=''
    return f'<a{m.group(0)[2:m.start(1)-m.start(0)]}{a}{x}{f}"'
for f in P.rglob('*.html'):
    t=f.read_text();t=re.sub(r'<a[^>]*?href="([^"]*)"',link,t)
    # ../#domande -> ../index.html#domande
    t=t.replace('href="../../#','href="../../index.html#').replace('href="../#','href="../index.html#')
    t=re.sub(r'<link rel="(manifest|canonical)"[^>]*>\n|<link rel="icon" href="[^"]*favicon.ico"[^>]*>\n','',t)
    d=re.search(r'name="description" content="([^"]*)"',t)[1];t=re.sub(r'(</title>)',lambda m:m[1]+f'\n<meta name="claude:search" content="Anteprima del sito di Morso, plugin visualizer per chi fa musica. {d}">',t,count=1);f.write_text(t)
p=P/'assets/prova.js';t=p.read_text();a="a.onclick=()=>setTimeout(()=>say(T('t.saved')),600);";assert a in t
t=t.replace(a,"a.onclick=async e=>{if(!window.claude?.use)return;e.preventDefault();try{const d=await claude.use('downloads');if(!d)throw 0;await d.save({filename:a.download,data:blob});say(T('t.saved'))}catch(_){say('Salvataggio annullato.')}};");p.write_text(t)
print(json.dumps([{'as':f.relative_to(P).as_posix(),'path':str(f)} for f in sorted(P.rglob('*')) if f.is_file()]))
