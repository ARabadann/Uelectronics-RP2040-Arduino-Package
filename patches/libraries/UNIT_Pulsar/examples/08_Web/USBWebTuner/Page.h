/*
  UNIT Electronics - Pulsar RP2350A
  USB Web Tuner: Page.h

  Author: Adrián Rabadán Ortiz
  Copyright (c) 2026 UNIT Electronics
  Released under the MIT License: you may copy, modify and use
  this example in your own projects, commercial or not.
*/

#pragma once

// The page served at http://192.168.7.1/. It asks the Pulsar for
// /tuner about ten times per second and draws the note, a needle for
// the cents and the input level.

const char PAGE[] = R"rawliteral(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Pulsar Tuner</title>
<style>
  :root { --bg:#f4f5f7; --card:#fff; --ink:#1d2330; --muted:#6b7280; --track:#e5e7eb;
          --ok:#16a34a; --flat:#2563eb; --sharp:#dc2626; --accent:#f05a28; }
  @media (prefers-color-scheme: dark) {
    :root { --bg:#111318; --card:#1b1f27; --ink:#e8eaf0; --muted:#9aa3b2; --track:#2a303b; }
  }
  * { box-sizing:border-box; }
  body { margin:0; background:var(--bg); color:var(--ink);
         font:16px/1.4 system-ui, -apple-system, "Segoe UI", Roboto, sans-serif; }
  main { max-width:560px; margin:0 auto; padding:24px 16px; }
  h1 { font-size:22px; margin:0 0 4px; }
  h1 span { color:var(--accent); }
  .sub { color:var(--muted); margin:0 0 20px; font-size:14px; }
  .card { background:var(--card); border-radius:14px; padding:24px 20px;
          box-shadow:0 1px 3px rgba(0,0,0,.08); margin-bottom:14px; }
  .note { text-align:center; font-size:96px; font-weight:700; line-height:1;
          font-variant-numeric:tabular-nums; min-height:96px; }
  .note sub { font-size:32px; font-weight:600; color:var(--muted); }
  .note.ok { color:var(--ok); }
  .cents { text-align:center; font-size:20px; margin-top:6px; min-height:28px;
           font-variant-numeric:tabular-nums; }
  .gauge { position:relative; height:44px; margin:18px 0 4px; }
  .gauge .line { position:absolute; left:0; right:0; top:21px; height:2px; background:var(--track); }
  .gauge .zone { position:absolute; top:8px; height:28px; left:45%; width:10%;
                 background:var(--ok); opacity:.18; border-radius:6px; }
  .gauge .tick { position:absolute; top:12px; width:2px; height:20px; background:var(--track); }
  .gauge .needle { position:absolute; top:2px; width:4px; height:40px; left:calc(50% - 2px);
                   border-radius:2px; background:var(--muted); transition:left .12s ease-out; }
  .scale { display:flex; justify-content:space-between; color:var(--muted); font-size:12px; }
  .row { display:flex; justify-content:space-between; align-items:center; gap:12px; }
  .label { color:var(--muted); font-size:14px; }
  .hz { font-variant-numeric:tabular-nums; }
  select { font:inherit; padding:4px 8px; border-radius:8px; border:1px solid var(--track);
           background:var(--card); color:var(--ink); }
  .meter { flex:1; height:8px; background:var(--track); border-radius:4px; overflow:hidden; }
  .meter div { height:100%; width:0; background:var(--ok); transition:width .1s linear; }
  .status { font-size:14px; color:var(--muted); }
  .dot { display:inline-block; width:9px; height:9px; border-radius:50%;
         background:var(--sharp); margin-right:6px; vertical-align:middle; }
  .dot.on { background:var(--ok); }
</style>
</head>
<body>
<main>
  <h1><span>Pulsar</span> RP2350A</h1>
  <p class="sub">USB Web Tuner: play a note near the board</p>
  <div class="card">
    <div class="note" id="note">&ndash;</div>
    <div class="cents" id="cents">&nbsp;</div>
    <div class="gauge">
      <div class="line"></div><div class="zone"></div>
      <div class="tick" style="left:0"></div><div class="tick" style="left:25%"></div>
      <div class="tick" style="left:calc(50% - 1px)"></div><div class="tick" style="left:75%"></div>
      <div class="tick" style="left:calc(100% - 2px)"></div>
      <div class="needle" id="needle"></div>
    </div>
    <div class="scale"><span>-50</span><span>-25</span><span>0</span><span>+25</span><span>+50 cents</span></div>
  </div>
  <div class="card">
    <div class="row">
      <span class="label">Frequency</span><span class="hz" id="hz">-- Hz</span>
    </div>
    <div class="row" style="margin-top:12px">
      <span class="label">Reference</span>
      <select id="a4">
        <option>432</option><option>436</option><option>438</option><option selected>440</option>
        <option>442</option><option>444</option>
      </select>
    </div>
    <div class="row" style="margin-top:12px">
      <span class="label">Input</span><div class="meter"><div id="lvl"></div></div>
    </div>
    <div class="status" style="margin-top:14px"><span class="dot" id="dot"></span><span id="st">Connecting...</span></div>
  </div>
</main>
<script>
const $ = id => document.getElementById(id);
const IN_TUNE = 5;

async function tick() {
  try {
    const r = await fetch('/tuner?a4=' + $('a4').value, { cache: 'no-store' });
    const j = await r.json();
    if (j.hz > 0) {
      const c = Math.max(-50, Math.min(50, j.cents));
      const ok = Math.abs(j.cents) <= IN_TUNE;
      $('note').innerHTML = j.note + '<sub>' + j.octave + '</sub>';
      $('note').className = 'note' + (ok ? ' ok' : '');
      $('cents').textContent = ok ? 'in tune' : (j.cents > 0 ? '+' : '') + j.cents.toFixed(0) + ' cents' + (j.cents > 0 ? ' (sharp)' : ' (flat)');
      $('needle').style.left = 'calc(' + (50 + c) + '% - 2px)';
      $('needle').style.background = ok ? 'var(--ok)' : j.cents < 0 ? 'var(--flat)' : 'var(--sharp)';
      $('hz').textContent = j.hz.toFixed(1) + ' Hz';
    } else {
      $('note').className = 'note';
      $('note').innerHTML = '&ndash;';
      $('cents').innerHTML = '&nbsp;';
      $('needle').style.left = 'calc(50% - 2px)';
      $('needle').style.background = 'var(--muted)';
      $('hz').textContent = '-- Hz';
    }
    $('lvl').style.width = Math.max(0, Math.min(100, (j.level + 60) / 60 * 100)) + '%';
    $('dot').className = 'dot on';
    $('st').textContent = j.mic ? 'Listening on the Pulsar' : 'Microphone failed to start';
  } catch (e) {
    $('dot').className = 'dot';
    $('st').textContent = 'Pulsar not responding';
  }
  setTimeout(tick, 100);
}
tick();
</script>
</body>
</html>
)rawliteral";
