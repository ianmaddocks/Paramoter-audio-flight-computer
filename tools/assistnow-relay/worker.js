// ParaVario AssistNow relay: a Cloudflare Worker.
//
// u-blox's AssistNow servers do not send the header (Access-Control-Allow-Origin) that lets a web page read their replies, so the
// vario's page cannot ask them directly. This worker asks on the page's behalf and adds the header. It keeps nothing: the page
// sends its own chipcode (and, once, its token) with each request, and only the two u-blox addresses below are ever contacted.
//
//   GET  /orbits?chipcode=<code>&days=<1..14>[&gnss=gps,gal,bds]  the orbit data (UBX messages) for that chipcode
//   POST /register   {"token", "uniq", "ver"}                     u-blox's registration; gives back {"chipcode", ...}

const CORS = {
  'Access-Control-Allow-Origin': '*',
  'Access-Control-Allow-Methods': 'GET, POST, OPTIONS',
  'Access-Control-Allow-Headers': 'Content-Type',
  'Access-Control-Max-Age': '86400',
};
const DATA = 'https://assistnow.services.u-blox.com/GetAssistNowData.ashx';
const ZTP = 'https://api.thingstream.io/ztp/assistnow/credentials';
const GNSS = ['gps', 'gal', 'bds', 'glo', 'qzss'];

const json = (o, status = 200) =>
  new Response(JSON.stringify(o), { status, headers: { ...CORS, 'Content-Type': 'application/json' } });

export default {
  async fetch(req) {
    const url = new URL(req.url);
    if (req.method === 'OPTIONS') return new Response(null, { status: 204, headers: CORS });

    if (url.pathname === '/orbits' && req.method === 'GET') {
      const chip = url.searchParams.get('chipcode') || '';
      if (!/^[A-Za-z0-9+/=_-]{8,200}$/.test(chip)) return json({ error: 'the chipcode is not valid' }, 400);
      const want = parseInt(url.searchParams.get('days') || '3', 10) || 3;
      const days = [1, 3, 7, 14].find((d) => d >= want) || 14;  // the sizes the service has
      const gnss = (url.searchParams.get('gnss') || 'gps,gal,bds').split(',').filter((g) => GNSS.includes(g)).join(',') || 'gps';
      const r = await fetch(`${DATA}?chipcode=${encodeURIComponent(chip)}&gnss=${gnss}&data=uporb_${days},ualm`);
      if (!r.ok) return json({ error: 'u-blox said ' + r.status }, r.status);
      return new Response(r.body, {
        headers: { ...CORS, 'Content-Type': 'application/octet-stream', 'Cache-Control': 'no-store' },
      });
    }

    if (url.pathname === '/register' && req.method === 'POST') {
      let b;
      try { b = await req.json(); } catch (e) { return json({ error: 'not JSON' }, 400); }
      const hex = /^[0-9A-Fa-f]{2,1400}$/;
      if (!/^[A-Za-z0-9_-]{8,80}$/.test(b.token || '') || !hex.test(b.uniq || '') || !hex.test(b.ver || ''))
        return json({ error: 'the token or the GPS IDs are not valid' }, 400);
      const r = await fetch(ZTP, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ token: b.token, messages: { 'UBX-SEC-UNIQID': b.uniq, 'UBX-MON-VER': b.ver } }),
      });
      const text = await r.text();
      let o = {};
      try { o = JSON.parse(text); } catch (e) { /* not JSON */ }
      if (!r.ok || !o.chipcode) return json({ error: 'u-blox said ' + r.status + ' ' + text.slice(0, 120) }, r.ok ? 502 : r.status);
      return json({ chipcode: o.chipcode, allowedData: o.allowedData });
    }

    return json({ error: 'not found' }, 404);
  },
};
