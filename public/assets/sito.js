// Lingua, menu, acquisto, ricerca nelle guide.
(()=>{
const L=window.MORSO_LANG,C=window.MORSO_CONFIG||{},$=(s,e=document)=>e.querySelector(s),$$=(s,e=document)=>[...e.querySelectorAll(s)];
let lang='it';try{const q=new URLSearchParams(location.search).get('lang');lang=L[q]?q:L[localStorage.getItem('morso-lingua')]?localStorage.getItem('morso-lingua'):'it'}catch(e){}
const ascolta=[],t=k=>L[lang][k]??L.it[k]??k;window.MORSO={t,lang:()=>lang,quando:f=>ascolta.push(f)};
function traduci(){
  const art=document.body.dataset.tipo==='guida';document.documentElement.lang=art?'it':lang;
  $$('[data-t]').forEach(e=>e.textContent=t(e.dataset.t));$$('[data-alt]').forEach(e=>e.alt=t(e.dataset.alt));$$('[data-ph]').forEach(e=>e.placeholder=t(e.dataset.ph));
  if(!art){const m=document.body.dataset.meta;document.title=t(m+'title');$('meta[name=description]').content=t(m+'desc')}
  $$('.lingua button').forEach(b=>b.setAttribute('aria-pressed',b.dataset.l===lang));ascolta.forEach(f=>f())}
$$('.lingua button').forEach(b=>b.onclick=()=>{lang=b.dataset.l;try{localStorage.setItem('morso-lingua',lang)}catch(e){}traduci()});
const testa=$('.testa'),ap=$('.apri');const menu=on=>{testa.classList.toggle('aperta',on);ap.setAttribute('aria-expanded',on);ap.dataset.t=on?'nav.close':'nav.menu';ap.textContent=t(ap.dataset.t)};
ap.onclick=()=>menu(!testa.classList.contains('aperta'));$$('.voci a').forEach(a=>a.addEventListener('click',()=>menu(false)));addEventListener('keydown',e=>{if(e.key==='Escape')menu(false)});
// acquisto
const d=$('#acquisto');$$('[data-compra]').forEach(b=>b.addEventListener('click',e=>{if(C.acquisto)return;e.preventDefault();d.showModal()}));
if(C.acquisto)$$('[data-compra]').forEach(b=>b.href=C.acquisto);
if(d){$('[data-chiudi]',d).onclick=()=>d.close();d.onclick=e=>{if(e.target===d)d.close()};const f=$('form',d);if(C.modulo){f.hidden=false;f.action=C.modulo;f.method='post';$('input',f).name=C.campoEmail||'email'}}
$$('[data-contatto]').forEach(a=>{if(C.contatto){a.href='mailto:'+C.contatto;a.hidden=false}});
$$('[data-ig]').forEach(a=>{const u=(C.instagram||'').replace(/^@/,'');if(u){a.href='https://www.instagram.com/'+encodeURIComponent(u)+'/';a.hidden=false}});
// ricerca nelle guide
const q=$('#cerca');if(q){const pul=s=>s.toLowerCase().normalize('NFD').replace(/[̀-ͯ]/g,'');q.oninput=()=>{const w=pul(q.value).split(/\s+/).filter(Boolean);let n=0;$$('.cat').forEach(c=>{let k=0;$$('li',c).forEach(l=>{const ok=w.every(x=>pul(l.textContent).includes(x));l.hidden=!ok;k+=ok});c.hidden=!k;n+=k});$('#nulla').hidden=n>0}}
// aperto come file dal computer: le cartelle non mostrano da sole index.html
if(location.protocol==='file:')$$('a[href]').forEach(a=>{const h=a.getAttribute('href');if(!/^(https?:|mailto:|#)/.test(h))a.setAttribute('href',h.replace(/(^|\/)(#.*)?$/,(m,s,x)=>(s||'')+'index.html'+(x||'')))});
traduci();
})();
