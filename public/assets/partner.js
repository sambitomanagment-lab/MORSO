// Area partner: il link personale ha il codice dopo #, quindi non finisce nei registri del server.
(()=>{const $=i=>document.getElementById(i),M=window.MORSO,T=k=>M.t(k);let c='',err='';
const link=()=>location.origin+'/partner/?lang='+M.lang()+'#'+c;
async function entra(v){c=v.toUpperCase().replace(/[^A-Z0-9]/g,'');if(!c)return;$('pae').textContent=err='';
  try{const r=await fetch('/partner/api/entra',{method:'POST',headers:{'content-type':'application/json'},body:JSON.stringify({codice:c})});
    if(r.status===404){err='pa.bad'}else if(!r.ok)err='pa.net';else{const d=await r.json();$('pan').textContent=d.nome;$('pas').elements.codice.value=c;resto(d.restano);$('paf').hidden=true;$('pad').hidden=false;return}}catch(e){err='pa.net'}
  $('pac').value=c;$('paf').hidden=false;$('pad').hidden=true;$('pae').textContent=T(err)}
function resto(n){$('paq').textContent=n;$('pas').hidden=n<1;$('paz').hidden=n>0}
$('paf').onsubmit=e=>{e.preventDefault();entra($('pac').value)};
$('pas').onsubmit=()=>setTimeout(()=>entra(c),2500);
$('pal').onclick=async()=>{const b=$('pal');try{await navigator.clipboard.writeText(link());b.textContent=T('pa.done')}catch(e){prompt(T('pa.copy'),link())}setTimeout(()=>b.textContent=T('pa.copy'),2200)};
M.quando(()=>{if(err)$('pae').textContent=T(err)});const h=()=>{if(location.hash.length>1&&location.hash!=='#contenuto')entra(location.hash.slice(1))};addEventListener('hashchange',h);h()})();
