#pragma once
#include <pgmspace.h>

// Receiver dashboard: deliberately mirrors the ParaVario card/tile visual language,
// but only renders values carried by the ESP-NOW telemetry frame.
static const char kReceiverHtml[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="ParaVario">
<meta name="theme-color" content="#f2f3f5">
<title>ParaVario · Remote display</title>
<style>
:root{--bg:#f2f3f5;--card:#fff;--fg:#15171b;--mut:#6b7280;--acc:#0b6bcb;--bad:#c62828;--ok:#1b8a4b;--warn:#b26a00;--bd:#dfe2e6}
@media(prefers-color-scheme:dark){:root:not([data-theme=light]){--bg:#0e1013;--card:#191c21;--fg:#e9ebef;--mut:#9aa1ab;--acc:#5aa7ff;--bad:#ff6b6b;--ok:#4cc38a;--warn:#f0b44c;--bd:#2a2f37}}
:root[data-theme=dark]{--bg:#0e1013;--card:#191c21;--fg:#e9ebef;--mut:#9aa1ab;--acc:#5aa7ff;--bad:#ff6b6b;--ok:#4cc38a;--warn:#f0b44c;--bd:#2a2f37}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--fg);font:15px/1.4 system-ui,-apple-system,Segoe UI,Roboto,sans-serif;padding:0 12px 28px}
header{display:flex;align-items:center;justify-content:space-between;gap:12px;padding:13px 0 10px}h1{font-size:20px;margin:0}.mut{color:var(--mut);font-size:13px}
.status{display:flex;align-items:center;gap:7px;font-size:13px;color:var(--mut)}.dot{width:9px;height:9px;border-radius:50%;background:var(--warn)}.dot.ok{background:var(--ok)}.dot.bad{background:var(--bad)}
.ready{display:flex;justify-content:space-between;align-items:center;gap:10px;border-radius:12px;padding:12px 14px;margin:0 0 8px;font-size:16px;color:#fff;background:var(--warn)}.ready.ok{background:var(--ok)}.ready.bad{background:var(--bad)}.ready span{font-size:13px;opacity:.95;text-align:right}
.tiles{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}.tile{background:var(--card);border:1px solid var(--bd);border-radius:12px;padding:10px 12px;min-width:0}
.tile .k{font-size:12px;color:var(--mut);text-transform:uppercase;letter-spacing:.04em}.tile .v{font-size:22px;font-weight:600;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.tile .s{font-size:12px;color:var(--mut);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.card{background:var(--card);border:1px solid var(--bd);border-radius:12px;padding:12px;margin-top:10px}h2{font-size:15px;margin:0 0 8px}.wide{grid-column:span 2}.foot{padding:18px 0 4px;text-align:center;color:var(--mut);font-size:12px}
@media(min-width:620px){.tiles{grid-template-columns:repeat(3,minmax(0,1fr))}}
</style></head><body>
<header><div><h1>ParaVario</h1><div class="mut">Remote telemetry display</div></div><div class="status"><i class="dot" id="dot"></i><span id="link">Waiting for vario</span></div></header>
<div class="ready" id="ready"><b id="readyTitle">Waiting for telemetry</b><span id="readySub">ESP-NOW link</span></div>
<section class="tiles">
<div class="tile"><div class="k">Height AGL</div><div class="v" id="agl">—</div><div class="s" id="msl">MSL —</div></div>
<div class="tile"><div class="k">Vario</div><div class="v" id="vario">—</div><div class="s">Vertical speed</div></div>
<div class="tile"><div class="k">Ground speed</div><div class="v" id="speed">—</div><div class="s" id="track">Track —</div></div>
<div class="tile"><div class="k">Battery</div><div class="v" id="battery">—</div><div class="s">Transmitter battery</div></div>
<div class="tile"><div class="k">GPS</div><div class="v" id="gps">—</div><div class="s" id="sats">Satellites —</div></div>
<div class="tile"><div class="k">Flight</div><div class="v" id="flight">—</div><div class="s" id="seq">Packet —</div></div>
</section>
<section class="card"><h2>Position</h2><div id="position">Waiting for GPS fix…</div><div class="mut" id="quality" style="margin-top:5px">No telemetry received</div></section>
<div class="foot">ParaVario ESP-NOW receiver · Values are telemetry from the transmitter</div>
<script>
const el=id=>document.getElementById(id);
function fmt(v,d=1){return Number.isFinite(v)?v.toFixed(d):'—'}
async function poll(){try{const r=await fetch('/api/telemetry',{cache:'no-store'});if(!r.ok)throw Error('HTTP '+r.status);const d=await r.json();
const live=d.valid&&d.ageMs<2500;el('dot').className='dot '+(live?'ok':'bad');el('link').textContent=live?'Receiving · '+d.ageMs+' ms ago':'Signal lost · '+(d.ageMs<0?'no packets':(d.ageMs/1000).toFixed(1)+' s ago');
el('ready').className='ready '+(live?(d.flying?'ok':''):'bad');el('readyTitle').textContent=!live?'No live telemetry':d.flying?'Flying':'On ground';el('readySub').textContent=live?'Sequence '+d.seq:'Check receiver channel and transmitter';
el('agl').textContent=d.baro?fmt(d.agl)+' m':'—';el('msl').textContent='MSL '+(d.baro?fmt(d.msl)+' m':'—');
el('vario').textContent=d.baro?(d.vario>=0?'+':'')+fmt(d.vario,2)+' m/s':'—';
el('speed').textContent=d.speedOk?fmt(d.speed*3.6)+' km/h':'—';el('track').textContent=d.speedOk?'Track '+Math.round(d.track)+'°':'Track —';
el('battery').textContent=d.battery+'%';el('gps').textContent=d.gpsFix?'Fix':'No fix';el('sats').textContent='Satellites '+d.sats;
el('flight').textContent=d.flying?'Flying':'Ground';el('seq').textContent='Packet '+d.seq+' · lost '+d.lost;
el('position').textContent=d.gpsFix?fmt(d.lat,6)+', '+fmt(d.lon,6):'No GPS position';el('quality').textContent='Received '+d.received+' · invalid '+d.bad+' · channel '+d.channel;
}catch(e){el('dot').className='dot bad';el('link').textContent='Receiver web link unavailable';
el('ready').className='ready bad';el('readyTitle').textContent='No live telemetry';el('readySub').textContent='Check the Wi-Fi connection to the receiver';}}
poll();setInterval(poll,250);
</script></body></html>)HTML";
