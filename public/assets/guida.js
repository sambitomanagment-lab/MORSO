// Guida passo per passo: si impara facendo, un gesto alla volta.
(()=>{
const $=i=>document.getElementById(i),T=k=>MORSO.t(k),G=$('guida'),C=document.querySelector('.comandi'),N=7;let n=0,fatto=false,reg=false;
const carica=$('file').parentNode,dove=[null,carica,$('pezzo'),$('mods').parentNode,$('gmat'),$('srcs').parentNode,$('fmt').parentNode,$('rec'),null];
const el=(t,c,x)=>{const e=document.createElement(t);if(c)e.className=c;if(x)e.textContent=x;return e},bot=(c,k,f)=>{const b=el('button',c,T(k));b.type='button';b.onclick=f;return b};
function disegna(){if(!n)return;const top=el('div','gtop'),pass=el('div','gpass'),g=el('div','gruppo'+(n>N?' ultimo':''));
  top.append(el('span','',n<=N?n+' '+T('u.of')+' '+N:''),bot('', n<=N?'u.skip':'nav.close',chiudi));for(let i=1;i<=N;i++)pass.append(el('i',i<n||(i===n&&fatto)?'fatto':''));
  if(n===1)g.append(bot('b piano','u.1b',()=>$('play').click()));
  else if(n<N)g.append(bot('b piano','u.back',()=>vai(n-1)),bot('b','u.next',()=>vai(n+1)));
  else if(n===N&&!reg)g.append(bot('b piano','u.back',()=>vai(n-1)));
  else if(n>N){const a=el('a','b',T('cta.buy')),C=window.MORSO_CONFIG||{};a.href=C.acquisto||'#prezzo';if(!C.acquisto)a.onclick=e=>{e.preventDefault();$('acquisto').showModal()};g.append(a,bot('b piano','u.end',chiudi))}
  G.replaceChildren(top,pass,el('h2','',T('u.'+n+'t')),el('p','',T(n===N&&reg?'u.'+N+'w':'u.'+n)));if(g.childNodes.length)G.append(g)}
function vai(k){n=k;fatto=false;dove.forEach((e,i)=>e&&e.classList.toggle('qui',i===n));disegna();
  const e=dove[n],largo=matchMedia('(min-width:960px)').matches,b=matchMedia('(prefers-reduced-motion:reduce)').matches?'auto':'smooth';
  requestAnimationFrame(()=>{if(e&&C.contains(e)){const y=e.getBoundingClientRect().top;if(largo)C.scrollBy({top:y-C.getBoundingClientRect().top-18,behavior:b});else scrollBy({top:y-document.querySelector('.alto').offsetHeight-14,behavior:b})}else if(!largo&&n===1)scrollTo({top:document.querySelector('.alto').offsetTop,behavior:b})})}
function apri(){document.body.classList.add('inguida');G.hidden=false;vai(1)}
function chiudi(){n=0;reg=false;document.body.classList.remove('inguida');G.hidden=true;dove.forEach(e=>e&&e.classList.remove('qui'));try{localStorage.setItem('morso-guida','vista')}catch(e){}if(location.hash==='#guida')history.replaceState(null,'',location.pathname+location.search)}
document.addEventListener('morso',e=>{if(!n)return;if(e.detail==='suona'&&n===1)setTimeout(()=>n===1&&vai(2),700);if(e.detail==='registra'&&n<=N){reg=true;vai(N)}if(e.detail==='pronto'&&reg){reg=false;vai(N+1)}});
C.addEventListener('click',e=>{if(n>1&&n<N&&!fatto&&dove[n].contains(e.target)&&e.target.closest('button,canvas,input')){fatto=true;disegna()}});
$('rifai').onclick=apri;addEventListener('keydown',e=>{if(e.key==='Escape'&&n)chiudi()});addEventListener('hashchange',()=>{if(location.hash==='#guida')apri()});MORSO.quando(disegna);
let vista=false;try{vista=!!localStorage.getItem('morso-guida')}catch(e){}if(location.hash==='#guida'||!vista)apri();
})();
