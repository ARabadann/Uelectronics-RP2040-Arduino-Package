/*
  UNIT Electronics - Pulsar RP2350A
  USB Web IMU: Page.h

  Author: Adrián Rabadán Ortiz
  Copyright (c) 2026 UNIT Electronics
  Released under the MIT License: you may copy, modify and use
  this example in your own projects, commercial or not.
*/

#pragma once

// The page served at http://192.168.7.1/. It asks the Pulsar for /imu
// about 20 times per second, tilts and turns a drawing of the board to
// match, and shows the six readings as bars.

const char PAGE[] = R"rawliteral(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Pulsar IMU</title>
<style>
  :root { --bg:#f4f5f7; --card:#fff; --ink:#1d2330; --muted:#6b7280; --track:#e5e7eb;
          --pcb:#1f2a44; --pcb2:#2c3a5c; --accent:#f05a28; --ok:#16a34a; --bad:#dc2626; }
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
  .card { background:var(--card); border-radius:14px; padding:20px;
          box-shadow:0 1px 3px rgba(0,0,0,.08); margin-bottom:14px; }
  .stage { height:240px; display:flex; align-items:center; justify-content:center;
           perspective:700px; }
  .board { width:120px; height:200px; border-radius:12px; position:relative;
           background:linear-gradient(160deg, var(--pcb2), var(--pcb));
           box-shadow:0 18px 30px rgba(0,0,0,.25); transform-style:preserve-3d;
           transition:transform .06s linear; }
  .board .usb { position:absolute; top:-10px; left:44px; width:32px; height:16px;
                border-radius:4px; background:#9aa3b2; }
  .board .chip { position:absolute; top:70px; left:35px; width:50px; height:50px;
                 border-radius:4px; background:#0e1320; }
  .board .led { position:absolute; bottom:22px; width:12px; height:12px; border-radius:50%;
                background:#2a303b; }
  .board .name { position:absolute; bottom:44px; width:100%; text-align:center;
                 color:#fff; font-size:13px; font-weight:600; letter-spacing:.5px; }
  .angles { display:flex; justify-content:space-around; margin-top:8px;
            font-variant-numeric:tabular-nums; }
  .angles b { font-size:22px; display:block; text-align:center; }
  .angles span { color:var(--muted); font-size:13px; }
  .grid { display:grid; grid-template-columns:28px 1fr 74px; gap:8px 10px; align-items:center;
          font-variant-numeric:tabular-nums; font-size:14px; }
  .grid .k { color:var(--muted); }
  .grid .v { text-align:right; }
  .bar { position:relative; height:8px; background:var(--track); border-radius:4px; }
  .bar div { position:absolute; top:0; bottom:0; left:50%; width:0; background:var(--accent);
             border-radius:4px; }
  h2 { font-size:14px; color:var(--muted); font-weight:600; margin:0 0 10px; }
  button { font:inherit; padding:6px 18px; border-radius:8px; border:1px solid var(--track);
           background:var(--card); color:var(--ink); cursor:pointer; }
  button:hover { border-color:var(--accent); }
  .status { font-size:14px; color:var(--muted); }
  .dot { display:inline-block; width:9px; height:9px; border-radius:50%;
         background:var(--bad); margin-right:6px; vertical-align:middle; }
  .dot.on { background:var(--ok); }
</style>
</head>
<body>
<main>
  <h1><span>Pulsar</span> RP2350A</h1>
  <p class="sub">USB Web IMU: tilt the board</p>
  <div class="card">
    <div class="stage">
      <div class="board" id="board">
        <div class="usb"></div><div class="chip"></div><div class="name">PULSAR</div>
        <div class="led" style="left:30px"></div><div class="led" style="left:54px"></div>
        <div class="led" style="left:78px"></div>
      </div>
    </div>
    <div class="angles">
      <div><b id="roll">--</b><span>roll</span></div>
      <div><b id="pitch">--</b><span>pitch</span></div>
      <div><b id="yaw">--</b><span>yaw</span></div>
    </div>
    <div style="text-align:center;margin-top:12px">
      <button id="center" title="Set the current direction as yaw 0">Center</button>
    </div>
  </div>
  <div class="card">
    <h2>Acceleration (g)</h2>
    <div class="grid" id="acc"></div>
    <h2 style="margin-top:16px">Rotation (deg/s)</h2>
    <div class="grid" id="gyr"></div>
    <div class="status" style="margin-top:16px"><span class="dot" id="dot"></span><span id="st">Connecting...</span></div>
  </div>
</main>
<script>
const $ = id => document.getElementById(id);

function rows(id, keys) {
  $(id).innerHTML = keys.map(k =>
    '<span class="k">' + k[1] + '</span><div class="bar"><div id="b' + k[0] + '"></div></div>' +
    '<span class="v" id="v' + k[0] + '">--</span>').join('');
}
rows('acc', [['ax', 'X'], ['ay', 'Y'], ['az', 'Z']]);
rows('gyr', [['gx', 'X'], ['gy', 'Y'], ['gz', 'Z']]);

// A bar that grows left or right from the middle
function bar(key, value, full, digits) {
  const f = Math.max(-1, Math.min(1, value / full));
  const b = $('b' + key);
  b.style.width = Math.abs(f) * 50 + '%';
  b.style.left = (f < 0 ? 50 + f * 50 : 50) + '%';
  $('v' + key).textContent = value.toFixed(digits);
}

async function tick() {
  try {
    const r = await fetch('/imu', { cache: 'no-store' });
    const j = await r.json();
    $('board').style.transform = 'rotateX(' + (-j.pitch) + 'deg) rotateY(' + j.roll + 'deg) rotateZ(' + (-j.yaw) + 'deg)';
    $('roll').textContent = j.roll.toFixed(0) + '°';
    $('pitch').textContent = j.pitch.toFixed(0) + '°';
    $('yaw').textContent = j.yaw.toFixed(0) + '°';
    ['ax', 'ay', 'az'].forEach(k => bar(k, j[k], 1.5, 2));
    ['gx', 'gy', 'gz'].forEach(k => bar(k, j[k], 250, 0));
    $('dot').className = 'dot on';
    $('st').textContent = j.ok ? 'Live from the Pulsar' : 'BMI270 not found';
  } catch (e) {
    $('dot').className = 'dot';
    $('st').textContent = 'Pulsar not responding';
  }
  setTimeout(tick, 50);
}
$('center').onclick = () => fetch('/center', { method: 'POST' });
tick();
</script>
</body>
</html>
)rawliteral";
