// Area partner di himorso.date. Tutto il resto del sito e' statico e non passa da qui.
const ALFA = 'ABCDEFGHJKMNPQRSTUVWXYZ23456789';
const FILE = { mac: 'MORSO-0.9.0-beta5-Mac.zip', windows: 'MORSO-0.9.0-beta5-Windows.zip' };
const CARTELLA = 'f114d8b757e66b7053113d9ac';
const testa = { 'cache-control': 'private, no-store', 'x-robots-tag': 'noindex', 'x-content-type-options': 'nosniff' };
const json = (d, s = 200) => Response.json(d, { status: s, headers: testa });
const pulisci = c => String(c ?? '').toUpperCase().replace(/[^A-Z0-9]/g, '').slice(0, 40);
const codice = n => { let s = ''; while (s.length < n) for (const b of crypto.getRandomValues(new Uint8Array(32))) if (b < 248 && s.length < n) s += ALFA[b % 31]; return s; };
const impronta = async s => [...new Uint8Array(await crypto.subtle.digest('SHA-256', new TextEncoder().encode(s)))].map(b => b.toString(16).padStart(2, '0')).join('');
const ora = () => new Date().toISOString();

async function capo(req, env) {
  const r = await env.DB.prepare("SELECT valore FROM config WHERE chiave='capo'").first();
  if (!r) return false;
  const a = new TextEncoder().encode(await impronta(pulisci(req.headers.get('x-chiave')))), b = new TextEncoder().encode(r.valore);
  return a.length === b.length && crypto.subtle.timingSafeEqual(a, b);
}

async function scarica(req, env, url) {
  const f = await req.formData(), c = pulisci(f.get('codice')), s = String(f.get('sistema'));
  if (!Object.hasOwn(FILE, s)) return json({ errore: 'sistema' }, 400);
  const file = await env.ASSETS.fetch(new Request(`${url.origin}/${CARTELLA}/${s}.zip`));
  if (!file.ok) return json({ errore: 'file' }, 503);
  // Conta e controlla in un colpo solo: due richieste insieme non superano il limite.
  const r = await env.DB.prepare('UPDATE partner SET scaricati=scaricati+1, ultimo=? WHERE codice=? AND attivo=1 AND scaricati<limite').bind(ora(), c).run();
  if (!r.meta.changes) { await file.body?.cancel(); return Response.redirect(`${url.origin}/partner/#${c}`, 303); }
  return new Response(file.body, { headers: { ...testa, 'content-type': 'application/zip', 'content-disposition': `attachment; filename="${FILE[s]}"`, ...(file.headers.get('content-length') ? { 'content-length': file.headers.get('content-length') } : {}) } });
}

async function api(req, env, url) {
  const via = url.pathname.slice('/partner/api/'.length), m = req.method;
  if (via === 'scarica' && m === 'POST') return scarica(req, env, url);
  if (via === 'entra' && m === 'POST') {
    const c = pulisci((await req.json()).codice);
    const p = await env.DB.prepare('SELECT nome, limite-scaricati AS restano FROM partner WHERE codice=? AND attivo=1').bind(c).first();
    if (!p) return json({ errore: 'codice' }, 404);
    await env.DB.prepare('UPDATE partner SET aperto=COALESCE(aperto,?) WHERE codice=?').bind(ora(), c).run();
    return json(p);
  }
  if (via === 'elenco') {
    if (!await capo(req, env)) return json({ errore: 'chiave' }, 401);
    if (m === 'POST') {
      const d = await req.json();
      if (d.azione === 'crea') {
        const nome = String(d.nome ?? '').trim().slice(0, 60); if (!nome) return json({ errore: 'nome' }, 400);
        const c = codice(12);
        await env.DB.prepare('INSERT INTO partner(codice,nome,lingua,creato) VALUES(?,?,?,?)').bind(c, nome, d.lingua === 'it' ? 'it' : 'en', ora()).run();
      } else if (d.azione === 'stato') await env.DB.prepare('UPDATE partner SET attivo=? WHERE codice=?').bind(d.attivo ? 1 : 0, pulisci(d.codice)).run();
      else if (d.azione === 'altri') await env.DB.prepare('UPDATE partner SET limite=scaricati+6 WHERE codice=?').bind(pulisci(d.codice)).run();
      else return json({ errore: 'azione' }, 400);
    }
    return json((await env.DB.prepare('SELECT * FROM partner ORDER BY creato DESC LIMIT 500').all()).results);
  }
  return json({ errore: 'indirizzo' }, 404);
}

export default {
  async fetch(req, env) {
    const url = new URL(req.url); let via; try { via = decodeURIComponent(url.pathname); } catch { via = url.pathname; }
    if (via.includes(CARTELLA)) return env.ASSETS.fetch(new Request(url.origin + '/non-trovata'));
    if (url.pathname.startsWith('/partner/api/')) try { return await api(req, env, url); } catch (e) { console.error(e); return json({ errore: 'richiesta' }, 400); }
    return env.ASSETS.fetch(req);
  },
};
